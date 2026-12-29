/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * JavaScript execution policy: public HTTP allowlist pinned to DNS answers,
 * plus separate LAN, localhost, and file:// toggles.
 */
#include "nsJavascriptSitePolicy.h"

#include "nsSiteDNSClient.h"
#include "nsIURI.h"
#include "nsIPrefService.h"
#include "nsIServiceManager.h"
#include "nsXPIDLString.h"
#include "nsCRT.h"
#include "plstr.h"
#include "prprf.h"
#include "prinrval.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <arpa/inet.h>

namespace {

const char* const kPrefList = "javascript.siteallow.list";
const char* const kPrefAllowLAN = "javascript.allow.lan";
const char* const kPrefAllowLocalhost = "javascript.allow.localhost";
const char* const kPrefAllowFile = "javascript.allow.file";
const PRUint32 kRuntimeValidationSeconds = 5;

static void LowerASCII(std::string& aValue) {
    for (size_t i = 0; i < aValue.size(); ++i) {
        if (aValue[i] >= 'A' && aValue[i] <= 'Z')
            aValue[i] = (char)(aValue[i] - 'A' + 'a');
    }
}

static std::string Trim(const std::string& aValue) {
    size_t start = 0;
    while (start < aValue.size() &&
           (aValue[start] == ' ' || aValue[start] == '\t' ||
            aValue[start] == '\r' || aValue[start] == '\n'))
        ++start;
    size_t end = aValue.size();
    while (end > start &&
           (aValue[end - 1] == ' ' || aValue[end - 1] == '\t' ||
            aValue[end - 1] == '\r' || aValue[end - 1] == '\n'))
        --end;
    return aValue.substr(start, end - start);
}

static bool IsIPv4Private(const unsigned char* p) {
    return p[0] == 10 ||
           (p[0] == 172 && p[1] >= 16 && p[1] <= 31) ||
           (p[0] == 192 && p[1] == 168) ||
           (p[0] == 169 && p[1] == 254);
}

static bool IsIPv6Local(const unsigned char* p) {
    if ((p[0] & 0xFE) == 0xFC) // fc00::/7 ULA
        return true;
    if (p[0] == 0xFE && (p[1] & 0xC0) == 0x80) // fe80::/10
        return true;
    return false;
}

static bool IsLoopbackHost(const std::string& aHost) {
    std::string h = aHost;
    if (h.size() >= 2 && h[0] == '[' && h[h.size() - 1] == ']')
        h = h.substr(1, h.size() - 2);
    if (h == "localhost" || (h.size() > 10 &&
        h.compare(h.size() - 10, 10, ".localhost") == 0))
        return true;
    unsigned char buf[16];
    if (inet_pton(AF_INET, h.c_str(), buf) == 1 && buf[0] == 127)
        return true;
    if (inet_pton(AF_INET6, h.c_str(), buf) == 1) {
        static const unsigned char lo[16] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1};
        if (memcmp(buf, lo, 16) == 0)
            return true;
    }
    return false;
}

static bool IsLANHost(const std::string& aHost) {
    std::string h = aHost;
    if (h.size() >= 2 && h[0] == '[' && h[h.size() - 1] == ']')
        h = h.substr(1, h.size() - 2);
    unsigned char buf[16];
    if (inet_pton(AF_INET, h.c_str(), buf) == 1)
        return IsIPv4Private(buf);
    if (inet_pton(AF_INET6, h.c_str(), buf) == 1)
        return IsIPv6Local(buf);
    if (h.size() >= 6 && h.compare(h.size() - 6, 6, ".local") == 0)
        return true;
    if (h.size() >= 11 && h.compare(h.size() - 11, 11, ".home.arpa") == 0)
        return true;
    if (h.find('.') == std::string::npos)
        return true;
    return false;
}

static bool ValidHostname(const std::string& aHost) {
    if (aHost.empty() || aHost.size() > 253)
        return false;
    if (aHost[0] == '.' || aHost[aHost.size() - 1] == '.')
        return false;
    size_t labelStart = 0;
    for (size_t i = 0; i <= aHost.size(); ++i) {
        if (i == aHost.size() || aHost[i] == '.') {
            size_t len = i - labelStart;
            if (len == 0 || len > 63)
                return false;
            if (aHost[labelStart] == '-' || aHost[i - 1] == '-')
                return false;
            labelStart = i + 1;
        } else {
            char c = aHost[i];
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                  c == '-'))
                return false;
        }
    }
    return true;
}

// Returns nsnull on success or a stable error code.
static const char* ParseSiteInput(const nsACString& aInput, std::string& aHost,
                                  PRUint32& aPort) {
    nsCAutoString input(aInput);
    std::string s = Trim(std::string(input.get()));
    if (s.empty())
        return "invalid";
    std::string rest = s;
    size_t schemePos = rest.find("://");
    if (schemePos != std::string::npos) {
        std::string scheme = rest.substr(0, schemePos);
        LowerASCII(scheme);
        if (scheme != "http")
            return "scheme";
        rest = rest.substr(schemePos + 3);
    }
    size_t slash = rest.find_first_of("/?#");
    if (slash != std::string::npos)
        rest = rest.substr(0, slash);
    if (rest.empty())
        return "invalid";
    if (rest.find('@') != std::string::npos)
        return "invalid";
    if (rest[0] == '[') {
        return "literal";
    }
    std::string host = rest;
    std::string portStr;
    size_t colon = rest.rfind(':');
    if (colon != std::string::npos) {
        if (rest.find(':') != colon)
            return "literal";
        host = rest.substr(0, colon);
        portStr = rest.substr(colon + 1);
        if (portStr.empty())
            return "invalid";
        for (size_t i = 0; i < portStr.size(); ++i)
            if (portStr[i] < '0' || portStr[i] > '9')
                return "invalid";
        unsigned long p = strtoul(portStr.c_str(), nsnull, 10);
        if (p == 0 || p > 65535)
            return "invalid";
        aPort = (PRUint32)p;
    } else {
        aPort = 80;
    }
    LowerASCII(host);
    unsigned char ipbuf[16];
    if (inet_pton(AF_INET, host.c_str(), ipbuf) == 1 ||
        inet_pton(AF_INET6, host.c_str(), ipbuf) == 1)
        return "literal";
    if (!ValidHostname(host))
        return "invalid";
    if (host == "localhost" || host.find('.') == std::string::npos ||
        (host.size() >= 6 && host.compare(host.size() - 6, 6, ".local") == 0) ||
        (host.size() >= 11 &&
         host.compare(host.size() - 11, 11, ".home.arpa") == 0))
        return "local";
    aHost = host;
    return nsnull;
}

} // namespace

NS_IMPL_ISUPPORTS1(nsJavascriptSitePolicy, nsIJavascriptSitePolicy)

nsJavascriptSitePolicy::nsJavascriptSitePolicy()
    : mLoaded(PR_FALSE) {
    NS_INIT_REFCNT();
}

nsJavascriptSitePolicy::~nsJavascriptSitePolicy() {
    for (std::vector<SiteEntry*>::iterator it = mSites.begin();
         it != mSites.end(); ++it)
        delete *it;
    mSites.clear();
}

nsresult nsJavascriptSitePolicy::EnsurePrefBranch() {
    if (mPrefBranch)
        return NS_OK;
    nsresult rv;
    nsCOMPtr<nsIPrefService> prefService =
        do_GetService(NS_PREFSERVICE_CONTRACTID, &rv);
    if (NS_FAILED(rv) || !prefService)
        return NS_ERROR_FAILURE;
    rv = prefService->GetBranch(nsnull, getter_AddRefs(mPrefBranch));
    return rv;
}

nsresult nsJavascriptSitePolicy::EnsureLoaded() {
    if (mLoaded)
        return NS_OK;
    nsresult rv = EnsurePrefBranch();
    if (NS_FAILED(rv))
        return rv;
    nsXPIDLCString list;
    rv = mPrefBranch->GetCharPref(kPrefList, getter_Copies(list));
    if (NS_SUCCEEDED(rv) && list) {
        std::string raw(list.get());
        size_t recStart = 0;
        while (recStart < raw.size()) {
            size_t semi = raw.find(';', recStart);
            if (semi == std::string::npos)
                semi = raw.size();
            std::string rec = raw.substr(recStart, semi - recStart);
            recStart = semi + 1;
            if (rec.empty())
                continue;
            std::vector<std::string> fields;
            size_t fStart = 0;
            while (fStart <= rec.size()) {
                size_t bar = rec.find('|', fStart);
                if (bar == std::string::npos)
                    bar = rec.size();
                fields.push_back(rec.substr(fStart, bar - fStart));
                if (bar == rec.size())
                    break;
                fStart = bar + 1;
            }
            if (fields.size() != 6)
                continue;
            unsigned long port = strtoul(fields[1].c_str(), nsnull, 10);
            unsigned long state = strtoul(fields[4].c_str(), nsnull, 10);
            if (port == 0 || port > 65535)
                continue;
            nsSiteAddressSet check;
            if (!fields[2].empty() && !nsSiteAddressSet::Parse(fields[2].c_str(), check))
                continue;
            SiteEntry* e = new SiteEntry();
            if (!e)
                continue;
            e->mHost = fields[0].c_str();
            e->mPort = (PRUint32)port;
            e->mApproved = fields[2].c_str();
            e->mObserved = fields[3].c_str();
            e->mState = (state == 0) ? 0 : 1;
            e->mError = fields[5].c_str();
            e->mLastCheck = 0;
            e->mLastCheckOK = PR_FALSE;
            mSites.push_back(e);
        }
    }
    mLoaded = PR_TRUE;
    return NS_OK;
}

nsresult nsJavascriptSitePolicy::PersistSites() {
    nsresult rv = EnsurePrefBranch();
    if (NS_FAILED(rv))
        return rv;
    std::string out;
    for (std::vector<SiteEntry*>::iterator it = mSites.begin();
         it != mSites.end(); ++it) {
        SiteEntry* e = *it;
        char portBuf[16], stateBuf[8];
        PR_snprintf(portBuf, sizeof(portBuf), "%u", (unsigned int)e->mPort);
        PR_snprintf(stateBuf, sizeof(stateBuf), "%u", (unsigned int)e->mState);
        if (!out.empty())
            out += ";";
        out += e->mHost.get();
        out += "|";
        out += portBuf;
        out += "|";
        out += e->mApproved.get();
        out += "|";
        out += e->mObserved.get();
        out += "|";
        out += stateBuf;
        out += "|";
        out += e->mError.get();
    }
    return mPrefBranch->SetCharPref(kPrefList, out.c_str());
}

PRBool nsJavascriptSitePolicy::GetBoolPref(const char* aName) {
    if (NS_FAILED(EnsurePrefBranch()) || !mPrefBranch)
        return PR_FALSE;
    PRBool value = PR_FALSE;
    if (NS_FAILED(mPrefBranch->GetBoolPref(aName, &value)))
        return PR_FALSE;
    return value;
}

void nsJavascriptSitePolicy::SetBoolPref(const char* aName, PRBool aValue) {
    if (NS_SUCCEEDED(EnsurePrefBranch()) && mPrefBranch)
        mPrefBranch->SetBoolPref(aName, aValue);
}

nsJavascriptSitePolicy::SiteEntry*
nsJavascriptSitePolicy::FindSite(const nsACString& aHost, PRUint32 aPort) {
    nsCAutoString host(aHost);
    std::string h(host.get());
    LowerASCII(h);
    for (std::vector<SiteEntry*>::iterator it = mSites.begin();
         it != mSites.end(); ++it) {
        if ((*it)->mPort == aPort &&
            PL_strcasecmp((*it)->mHost.get(), h.c_str()) == 0)
            return *it;
    }
    return nsnull;
}

void nsJavascriptSitePolicy::EraseSite(SiteEntry* aEntry) {
    for (std::vector<SiteEntry*>::iterator it = mSites.begin();
         it != mSites.end(); ++it) {
        if (*it == aEntry) {
            mSites.erase(it);
            delete aEntry;
            return;
        }
    }
}

NS_IMETHODIMP nsJavascriptSitePolicy::GetAllowLAN(PRBool* aAllow) {
    NS_ENSURE_ARG_POINTER(aAllow);
    *aAllow = GetBoolPref(kPrefAllowLAN);
    return NS_OK;
}
NS_IMETHODIMP nsJavascriptSitePolicy::SetAllowLAN(PRBool aAllow) {
    SetBoolPref(kPrefAllowLAN, aAllow);
    return NS_OK;
}
NS_IMETHODIMP nsJavascriptSitePolicy::GetAllowLocalhost(PRBool* aAllow) {
    NS_ENSURE_ARG_POINTER(aAllow);
    *aAllow = GetBoolPref(kPrefAllowLocalhost);
    return NS_OK;
}
NS_IMETHODIMP nsJavascriptSitePolicy::SetAllowLocalhost(PRBool aAllow) {
    SetBoolPref(kPrefAllowLocalhost, aAllow);
    return NS_OK;
}
NS_IMETHODIMP nsJavascriptSitePolicy::GetAllowFile(PRBool* aAllow) {
    NS_ENSURE_ARG_POINTER(aAllow);
    *aAllow = GetBoolPref(kPrefAllowFile);
    return NS_OK;
}
NS_IMETHODIMP nsJavascriptSitePolicy::SetAllowFile(PRBool aAllow) {
    SetBoolPref(kPrefAllowFile, aAllow);
    return NS_OK;
}

NS_IMETHODIMP nsJavascriptSitePolicy::GetSiteCount(PRUint32* aCount) {
    NS_ENSURE_ARG_POINTER(aCount);
    EnsureLoaded();
    *aCount = (PRUint32)mSites.size();
    return NS_OK;
}

// SiteEntry is private; use accessor methods below with bounds checks.
#define SITE_AT(index) ((index) < mSites.size() ? mSites[index] : nsnull)

NS_IMETHODIMP nsJavascriptSitePolicy::GetSiteHost(PRUint32 aIndex,
                                                  nsACString& aHost) {
    EnsureLoaded();
    SiteEntry* e = SITE_AT(aIndex);
    if (!e) { aHost.Truncate(); return NS_OK; }
    aHost.Assign(e->mHost);
    return NS_OK;
}
NS_IMETHODIMP nsJavascriptSitePolicy::GetSitePort(PRUint32 aIndex,
                                                  PRUint32* aPort) {
    NS_ENSURE_ARG_POINTER(aPort);
    EnsureLoaded();
    SiteEntry* e = SITE_AT(aIndex);
    *aPort = e ? e->mPort : 0;
    return NS_OK;
}
NS_IMETHODIMP nsJavascriptSitePolicy::GetSiteApprovedIPs(PRUint32 aIndex,
                                                         nsACString& aIPs) {
    EnsureLoaded();
    SiteEntry* e = SITE_AT(aIndex);
    if (!e) { aIPs.Truncate(); return NS_OK; }
    aIPs.Assign(e->mApproved);
    return NS_OK;
}
NS_IMETHODIMP nsJavascriptSitePolicy::GetSiteObservedIPs(PRUint32 aIndex,
                                                         nsACString& aIPs) {
    EnsureLoaded();
    SiteEntry* e = SITE_AT(aIndex);
    if (!e) { aIPs.Truncate(); return NS_OK; }
    aIPs.Assign(e->mObserved);
    return NS_OK;
}
NS_IMETHODIMP nsJavascriptSitePolicy::GetSiteState(PRUint32 aIndex,
                                                   PRUint32* aState) {
    NS_ENSURE_ARG_POINTER(aState);
    EnsureLoaded();
    SiteEntry* e = SITE_AT(aIndex);
    *aState = e ? e->mState : 1;
    return NS_OK;
}
NS_IMETHODIMP nsJavascriptSitePolicy::GetSiteError(PRUint32 aIndex,
                                                   nsACString& aError) {
    EnsureLoaded();
    SiteEntry* e = SITE_AT(aIndex);
    if (!e) { aError.Truncate(); return NS_OK; }
    aError.Assign(e->mError);
    return NS_OK;
}

#undef SITE_AT

NS_IMETHODIMP nsJavascriptSitePolicy::AddSite(const nsACString& aInput,
                                              nsACString& aResult) {
    aResult.Truncate();
    EnsureLoaded();
    std::string host;
    PRUint32 port = 80;
    const char* parseErr = ParseSiteInput(aInput, host, port);
    if (parseErr) {
        aResult.Assign(parseErr);
        return NS_OK;
    }
    nsSiteAddressSet set;
    const char* dnsErr = nsSiteDNSResolveConsensus(host.c_str(), set);
    if (dnsErr) {
        aResult.Assign(dnsErr);
        return NS_OK;
    }
    SiteEntry* e = FindSite(nsCAutoString(host.c_str()), port);
    if (!e) {
        e = new SiteEntry();
        if (!e) return NS_ERROR_OUT_OF_MEMORY;
        e->mHost = host.c_str();
        e->mPort = port;
        mSites.push_back(e);
    }
    e->mApproved = set.Serialize().c_str();
    e->mObserved.Truncate();
    e->mState = 0;
    e->mError.Truncate();
    e->mLastCheck = 0;
    e->mLastCheckOK = PR_FALSE;
    PersistSites();
    return NS_OK;
}

NS_IMETHODIMP nsJavascriptSitePolicy::ReapproveSite(const nsACString& aHost,
                                                    PRUint32 aPort,
                                                    nsACString& aResult) {
    aResult.Truncate();
    EnsureLoaded();
    nsCAutoString host(aHost);
    std::string h(host.get());
    LowerASCII(h);
    SiteEntry* e = FindSite(nsCAutoString(h.c_str()), aPort);
    if (!e) {
        aResult.Assign("missing");
        return NS_OK;
    }
    nsSiteAddressSet set;
    const char* dnsErr = nsSiteDNSResolveConsensus(h.c_str(), set);
    if (dnsErr) {
        e->mState = 1;
        e->mObserved.Truncate();
        e->mError.Assign(dnsErr);
        e->mLastCheck = 0;
        e->mLastCheckOK = PR_FALSE;
        PersistSites();
        aResult.Assign(dnsErr);
        return NS_OK;
    }
    e->mApproved = set.Serialize().c_str();
    e->mObserved.Truncate();
    e->mState = 0;
    e->mError.Truncate();
    e->mLastCheck = 0;
    e->mLastCheckOK = PR_FALSE;
    PersistSites();
    return NS_OK;
}

NS_IMETHODIMP nsJavascriptSitePolicy::RemoveSite(const nsACString& aHost,
                                                 PRUint32 aPort) {
    EnsureLoaded();
    nsCAutoString host(aHost);
    std::string h(host.get());
    LowerASCII(h);
    SiteEntry* e = FindSite(nsCAutoString(h.c_str()), aPort);
    if (e) {
        EraseSite(e);
        PersistSites();
    }
    return NS_OK;
}

NS_IMETHODIMP nsJavascriptSitePolicy::RefreshSites() {
    EnsureLoaded();
    PRBool changed = PR_FALSE;
    for (std::vector<SiteEntry*>::iterator it = mSites.begin();
         it != mSites.end(); ++it) {
        SiteEntry* e = *it;
        nsSiteAddressSet current;
        const char* err = nsSiteDNSResolveSystem(e->mHost.get(), current);
        std::string currentStr = err ? "" : current.Serialize();
        if (err) {
            if (e->mState != 1 || !e->mObserved.IsEmpty() ||
                !e->mError.Equals(err)) {
                e->mState = 1;
                e->mObserved.Truncate();
                e->mError.Assign(err);
                changed = PR_TRUE;
            }
        } else if (e->mState == 0) {
            if (currentStr != e->mApproved.get()) {
                e->mState = 1;
                e->mObserved.Assign(currentStr.c_str());
                e->mError.Assign("ip-mismatch");
                changed = PR_TRUE;
            }
        } else {
            // Already awaiting review: refresh details, never auto-enable.
            if (currentStr == e->mApproved.get()) {
                if (!e->mError.Equals("reapproval-required") ||
                    !e->mObserved.Equals(currentStr.c_str())) {
                    e->mObserved.Assign(currentStr.c_str());
                    e->mError.Assign("reapproval-required");
                    changed = PR_TRUE;
                }
            } else {
                if (!e->mError.Equals("ip-mismatch") ||
                    !e->mObserved.Equals(currentStr.c_str())) {
                    e->mObserved.Assign(currentStr.c_str());
                    e->mError.Assign("ip-mismatch");
                    changed = PR_TRUE;
                }
            }
        }
        e->mLastCheck = PR_IntervalNow();
        e->mLastCheckOK = (err == nsnull && e->mState == 0) ? PR_TRUE : PR_FALSE;
    }
    if (changed)
        PersistSites();
    return NS_OK;
}

PRBool nsJavascriptSitePolicy::ValidateRuntimeEntry(SiteEntry* aEntry) {
    if (!aEntry || aEntry->mState != 0)
        return PR_FALSE;
    PRIntervalTime now = PR_IntervalNow();
    if (aEntry->mLastCheck && aEntry->mLastCheckOK &&
        (PRIntervalTime)(now - aEntry->mLastCheck) <
            PR_SecondsToInterval(kRuntimeValidationSeconds))
        return PR_TRUE;
    nsSiteAddressSet current;
    const char* err = nsSiteDNSResolveSystem(aEntry->mHost.get(), current);
    std::string currentStr = err ? "" : current.Serialize();
    if (err || currentStr != aEntry->mApproved.get()) {
        aEntry->mState = 1;
        aEntry->mObserved.Assign(currentStr.c_str());
        aEntry->mError.Assign(err ? err : "ip-mismatch");
        aEntry->mLastCheck = now;
        aEntry->mLastCheckOK = PR_FALSE;
        PersistSites();
        return PR_FALSE;
    }
    aEntry->mLastCheck = now;
    aEntry->mLastCheckOK = PR_TRUE;
    return PR_TRUE;
}

NS_IMETHODIMP nsJavascriptSitePolicy::IsURLAllowed(nsIURI* aURI,
                                                   PRBool* aAllowed) {
    NS_ENSURE_ARG_POINTER(aAllowed);
    *aAllowed = PR_FALSE;
    if (!aURI)
        return NS_OK;
    EnsureLoaded();
    PRBool isFile = PR_FALSE;
    aURI->SchemeIs("file", &isFile);
    if (isFile) {
        *aAllowed = GetBoolPref(kPrefAllowFile);
        return NS_OK;
    }
    PRBool isHttp = PR_FALSE;
    aURI->SchemeIs("http", &isHttp);
    if (!isHttp)
        return NS_OK;
    nsCAutoString host;
    if (NS_FAILED(aURI->GetHost(host)) || host.IsEmpty())
        return NS_OK;
    std::string h(host.get());
    LowerASCII(h);
    if (IsLoopbackHost(h)) {
        *aAllowed = GetBoolPref(kPrefAllowLocalhost);
        return NS_OK;
    }
    if (IsLANHost(h)) {
        *aAllowed = GetBoolPref(kPrefAllowLAN);
        return NS_OK;
    }
    PRInt32 port = -1;
    aURI->GetPort(&port);
    if (port <= 0)
        port = 80;
    SiteEntry* e = FindSite(nsCAutoString(h.c_str()), (PRUint32)port);
    if (!e || e->mState != 0)
        return NS_OK;
    *aAllowed = ValidateRuntimeEntry(e);
    return NS_OK;
}
