/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * Security-focused direct DNS resolution helpers for the JavaScript site policy.
 */
#include "nsSiteDNSClient.h"

#include "prio.h"
#include "prnetdb.h"
#include "prinrval.h"
#include "prrng.h"
#include "prerror.h"
#include "nscore.h"

#include <algorithm>
#include <cstring>
#include <sstream>
#include <vector>
#include <arpa/inet.h>

namespace {

const PRUint16 kTypeA = 1;
const PRUint16 kTypeAAAA = 28;
const PRUint16 kClassIN = 1;
const PRUint32 kQueryTimeoutMs = 1500;
const int kMaxAttempts = 2;
const int kMaxAnswerCount = 256;
const int kMaxNameJumps = 32;

PRUint16 NextTransactionId() {
    static PRUint32 sCounter = 0x13572468;
    PRUint16 noise = 0;
    PRSize got = PR_GetRandomNoise(&noise, sizeof(noise));
    ++sCounter;
    if (got != sizeof(noise)) {
        noise = (PRUint16)((PR_IntervalNow() ^ sCounter ^ (PRUint32)(size_t)&sCounter) & 0xFFFF);
    }
    return noise;
}

PRBool EncodeName(const char* aHost, std::vector<unsigned char>& aOut) {
    size_t len = strlen(aHost);
    if (len == 0 || len > 253)
        return PR_FALSE;
    size_t pos = 0;
    while (pos < len) {
        size_t dot = pos;
        while (dot < len && aHost[dot] != '.')
            ++dot;
        size_t labelLen = dot - pos;
        if (labelLen == 0 || labelLen > 63)
            return PR_FALSE;
        aOut.push_back((unsigned char)labelLen);
        for (size_t i = pos; i < dot; ++i)
            aOut.push_back((unsigned char)aHost[i]);
        if (dot == len)
            break;
        pos = dot + 1;
        if (pos == len) // reject trailing dot
            return PR_FALSE;
    }
    aOut.push_back(0);
    return PR_TRUE;
}

PRBool ReadName(const unsigned char* aBuf, size_t aLen, size_t& aPos,
                std::string* aOut) {
    size_t pos = aPos;
    size_t afterPos = 0;
    PRBool jumped = PR_FALSE;
    int jumps = 0;
    std::string result;
    while (1) {
        if (pos >= aLen)
            return PR_FALSE;
        unsigned char len = aBuf[pos];
        if ((len & 0xC0) == 0xC0) {
            if (pos + 1 >= aLen)
                return PR_FALSE;
            if (++jumps > kMaxNameJumps)
                return PR_FALSE;
            size_t offset = ((size_t)(len & 0x3F) << 8) | aBuf[pos + 1];
            if (offset >= aLen)
                return PR_FALSE;
            if (!jumped) {
                afterPos = pos + 2;
                jumped = PR_TRUE;
            }
            pos = offset;
            continue;
        }
        if (len & 0xC0)
            return PR_FALSE;
        ++pos;
        if (len == 0) {
            if (!jumped)
                afterPos = pos;
            break;
        }
        if (pos + len > aLen)
            return PR_FALSE;
        if (result.size() + len + 1 > 255)
            return PR_FALSE;
        if (!result.empty())
            result.push_back('.');
        for (size_t i = 0; i < len; ++i) {
            unsigned char c = aBuf[pos + i];
            if (c >= 'A' && c <= 'Z')
                c = (unsigned char)(c - 'A' + 'a');
            else if (c >= 0x80)
                return PR_FALSE;
            result.push_back((char)c);
        }
        pos += len;
    }
    if (aOut)
        *aOut = result;
    aPos = afterPos;
    return PR_TRUE;
}

void LowerASCII(std::string& aStr) {
    for (size_t i = 0; i < aStr.size(); ++i) {
        if (aStr[i] >= 'A' && aStr[i] <= 'Z')
            aStr[i] = (char)(aStr[i] - 'A' + 'a');
    }
}

PRBool SameIPv4(const PRNetAddr& aLeft, const PRNetAddr& aRight) {
    return aLeft.raw.family == PR_AF_INET &&
           aRight.raw.family == PR_AF_INET &&
           aLeft.inet.ip == aRight.inet.ip;
}

const char* QueryServerType(const char* aHost, const char* aServer,
                            PRUint16 aQType,
                            std::set<std::string>& aOut) {
    std::vector<unsigned char> query;
    query.push_back(0);
    query.push_back(0);
    PRUint16 qid = NextTransactionId();
    query[0] = (unsigned char)(qid >> 8);
    query[1] = (unsigned char)(qid & 0xFF);
    // RD=1
    query.push_back(0x01);
    query.push_back(0x00);
    query.push_back(0); query.push_back(1); // QDCOUNT
    query.push_back(0); query.push_back(0);
    query.push_back(0); query.push_back(0);
    query.push_back(0); query.push_back(0);
    if (!EncodeName(aHost, query))
        return "invalid-host";
    query.push_back((unsigned char)(aQType >> 8));
    query.push_back((unsigned char)(aQType & 0xFF));
    query.push_back((unsigned char)(kClassIN >> 8));
    query.push_back((unsigned char)(kClassIN & 0xFF));

    PRNetAddr server;
    memset(&server, 0, sizeof(server));
    if (PR_StringToNetAddr(aServer, &server) != PR_SUCCESS)
        return "dns-server";
    server.inet.port = PR_htons(53);

    PRFileDesc* fd = PR_OpenUDPSocket(PR_AF_INET);
    if (!fd)
        return "dns-socket";

    const char* error = "dns-timeout";
    unsigned char response[2048];
    for (int attempt = 0; attempt < kMaxAttempts; ++attempt) {
        PRInt32 sent = PR_SendTo(fd, &query[0], (PRInt32)query.size(), 0,
                                 &server, PR_MillisecondsToInterval(1000));
        if (sent < 0) {
            error = "dns-send";
            continue;
        }
        PRIntervalTime deadline = PR_IntervalNow() +
            PR_MillisecondsToInterval(kQueryTimeoutMs);
        while (PR_TRUE) {
            PRIntervalTime now = PR_IntervalNow();
            if ((PRInt32)(deadline - now) <= 0) {
                error = "dns-timeout";
                break;
            }
            PRNetAddr from;
            memset(&from, 0, sizeof(from));
            PRInt32 got = PR_RecvFrom(fd, response, sizeof(response), 0,
                                      &from, PR_MillisecondsToInterval(250));
            if (got <= 0) {
                PRErrorCode err = PR_GetError();
                if (err == PR_WOULD_BLOCK_ERROR ||
                    err == PR_IO_TIMEOUT_ERROR)
                    continue;
                error = "dns-recv";
                break;
            }
            if (!SameIPv4(from, server))
                continue;
            if (got < 12)
                continue;
            if ((((PRUint16)response[0] << 8) | response[1]) != qid)
                continue;
            PRUint16 flags = ((PRUint16)response[2] << 8) | response[3];
            if (!(flags & 0x8000)) // QR must be set
                continue;
            PRUint16 rcode = flags & 0x000F;
            if (rcode != 0) {
                error = (rcode == 2) ? "dns-servfail" :
                        (rcode == 3) ? "dns-nxdomain" : "dns-rcode";
                goto done;
            }
            if (flags & 0x0200) {
                error = "dns-truncated";
                goto done;
            }
            PRUint16 qdcount = ((PRUint16)response[4] << 8) | response[5];
            PRUint16 ancount = ((PRUint16)response[6] << 8) | response[7];
            PRUint16 nscount = ((PRUint16)response[8] << 8) | response[9];
            PRUint16 arcount = ((PRUint16)response[10] << 8) | response[11];
            if (qdcount != 1 || ancount > kMaxAnswerCount ||
                nscount > kMaxAnswerCount || arcount > kMaxAnswerCount) {
                error = "dns-malformed";
                goto done;
            }
            size_t pos = 12;
            std::string qname;
            if (!ReadName(response, (size_t)got, pos, &qname) ||
                pos + 4 > (size_t)got) {
                error = "dns-malformed";
                goto done;
            }
            PRUint16 qtype = ((PRUint16)response[pos] << 8) | response[pos + 1];
            PRUint16 qclass = ((PRUint16)response[pos + 2] << 8) | response[pos + 3];
            pos += 4;
            std::string expectedHost(aHost);
            LowerASCII(expectedHost);
            if (qname != expectedHost || qtype != aQType || qclass != kClassIN) {
                error = "dns-malformed";
                goto done;
            }
            for (PRUint16 i = 0; i < ancount; ++i) {
                if (!ReadName(response, (size_t)got, pos, nsnull) ||
                    pos + 10 > (size_t)got) {
                    error = "dns-malformed";
                    goto done;
                }
                PRUint16 type = ((PRUint16)response[pos] << 8) | response[pos + 1];
                PRUint16 cls = ((PRUint16)response[pos + 2] << 8) | response[pos + 3];
                PRUint32 ttl = ((PRUint32)response[pos + 4] << 24) |
                               ((PRUint32)response[pos + 5] << 16) |
                               ((PRUint32)response[pos + 6] << 8) |
                               (PRUint32)response[pos + 7];
                (void)ttl;
                PRUint16 rdlen = ((PRUint16)response[pos + 8] << 8) | response[pos + 9];
                pos += 10;
                if (pos + rdlen > (size_t)got) {
                    error = "dns-malformed";
                    goto done;
                }
                if (cls == kClassIN && type == aQType) {
                    char ipbuf[64];
                    PRNetAddr addr;
                    memset(&addr, 0, sizeof(addr));
                    if (aQType == kTypeA && rdlen == 4) {
                        addr.inet.family = PR_AF_INET;
                        memcpy(&addr.inet.ip, response + pos, 4);
                        if (PR_NetAddrToString(&addr, ipbuf, sizeof(ipbuf)) == PR_SUCCESS)
                            aOut.insert(ipbuf);
                    } else if (aQType == kTypeAAAA && rdlen == 16) {
                        addr.ipv6.family = PR_AF_INET6;
                        memcpy(&addr.ipv6.ip, response + pos, 16);
                        if (PR_NetAddrToString(&addr, ipbuf, sizeof(ipbuf)) == PR_SUCCESS)
                            aOut.insert(ipbuf);
                    }
                }
                pos += rdlen;
            }
            error = nsnull;
            goto done;
        }
    }

done:
    PR_Close(fd);
    return error;
}

const char* ResolveSystemFamily(const char* aHost, PRUint16 aFamily,
                                std::set<std::string>& aOut) {
    char buf[PR_NETDB_BUF_SIZE];
    PRHostEnt hostent;
    memset(&hostent, 0, sizeof(hostent));
    if (PR_GetIPNodeByName(aHost, aFamily, 0, buf, sizeof(buf), &hostent)
        != PR_SUCCESS) {
        return "dns-system";
    }
    PRIntn index = 0;
    PRNetAddr addr;
    while ((index = PR_EnumerateHostEnt(index, &hostent, 0, &addr)) > 0) {
        char ipbuf[64];
        if (PR_NetAddrToString(&addr, ipbuf, sizeof(ipbuf)) == PR_SUCCESS)
            aOut.insert(ipbuf);
    }
    return nsnull;
}

PRBool IsPublicIPv4(const unsigned char* p) {
    if (p[0] == 0 || p[0] == 10 || p[0] == 127)
        return PR_FALSE;
    if (p[0] == 100 && p[1] >= 64 && p[1] <= 127)
        return PR_FALSE;
    if (p[0] == 169 && p[1] == 254)
        return PR_FALSE;
    if (p[0] == 172 && p[1] >= 16 && p[1] <= 31)
        return PR_FALSE;
    if (p[0] == 192 && p[1] == 168)
        return PR_FALSE;
    if (p[0] == 192 && p[1] == 0 && p[2] == 2)
        return PR_FALSE;
    if (p[0] == 192 && p[1] == 0 && p[2] == 0)
        return PR_FALSE;
    if (p[0] == 198 && (p[1] == 18 || p[1] == 19))
        return PR_FALSE;
    if (p[0] == 198 && p[1] == 51 && p[2] == 100)
        return PR_FALSE;
    if (p[0] == 203 && p[1] == 0 && p[2] == 113)
        return PR_FALSE;
    if (p[0] >= 224)
        return PR_FALSE;
    return PR_TRUE;
}

PRBool IsPublicIPv6(const unsigned char* p) {
    static const unsigned char loopback[16] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1};
    static const unsigned char unspec[16] = {0};
    if (memcmp(p, loopback, 16) == 0 || memcmp(p, unspec, 16) == 0)
        return PR_FALSE;
    if ((p[0] & 0xFE) == 0xFC) // fc00::/7 ULA
        return PR_FALSE;
    if (p[0] == 0xFE && (p[1] & 0xC0) == 0x80) // fe80::/10
        return PR_FALSE;
    if (p[0] == 0xFF) // multicast
        return PR_FALSE;
    if (p[0] == 0x20 && p[1] == 0x01 && p[2] == 0x0D && p[3] == 0xB8) // doc
        return PR_FALSE;
    // IPv4-mapped ::ffff:a.b.c.d
    PRBool mapped = PR_TRUE;
    for (int i = 0; i < 10; ++i)
        if (p[i] != 0) { mapped = PR_FALSE; break; }
    if (mapped && p[10] == 0xFF && p[11] == 0xFF)
        return IsPublicIPv4(p + 12);
    // 6to4 2002::/16: require embedded IPv4 public
    if (p[0] == 0x20 && p[1] == 0x02)
        return IsPublicIPv4(p + 2);
    return PR_TRUE;
}

} // namespace

std::string nsSiteAddressSet::Serialize() const {
    std::vector<std::string> all;
    for (std::set<std::string>::const_iterator it = mIPv4.begin();
         it != mIPv4.end(); ++it)
        all.push_back(*it);
    for (std::set<std::string>::const_iterator it = mIPv6.begin();
         it != mIPv6.end(); ++it)
        all.push_back(*it);
    std::sort(all.begin(), all.end());
    std::string result;
    for (size_t i = 0; i < all.size(); ++i) {
        if (i)
            result += ",";
        result += all[i];
    }
    return result;
}

PRBool nsSiteAddressSet::Parse(const char* aSerialized, nsSiteAddressSet& aOut) {
    aOut.Clear();
    if (!aSerialized || !*aSerialized)
        return PR_TRUE;
    std::string str(aSerialized);
    size_t start = 0;
    while (start <= str.size()) {
        size_t comma = str.find(',', start);
        if (comma == std::string::npos)
            comma = str.size();
        std::string item = str.substr(start, comma - start);
        if (item.empty())
            return PR_FALSE;
        unsigned char buf[16];
        if (inet_pton(AF_INET, item.c_str(), buf) == 1)
            aOut.mIPv4.insert(item);
        else if (inet_pton(AF_INET6, item.c_str(), buf) == 1)
            aOut.mIPv6.insert(item);
        else
            return PR_FALSE;
        if (comma == str.size())
            break;
        start = comma + 1;
    }
    return PR_TRUE;
}

const char* nsSiteDNSResolveSystem(const char* aHost, nsSiteAddressSet& aOut) {
    aOut.Clear();
    std::string host(aHost);
    LowerASCII(host);
    std::set<std::string> v4, v6;
    const char* err4 = ResolveSystemFamily(host.c_str(), PR_AF_INET, v4);
    const char* err6 = ResolveSystemFamily(host.c_str(), PR_AF_INET6, v6);
    aOut.mIPv4.swap(v4);
    aOut.mIPv6.swap(v6);
    if (aOut.IsEmpty())
        return (err4 && err6) ? "dns-system" : "dns-empty";
    return nsnull;
}

const char* nsSiteDNSResolveServer(const char* aHost, const char* aServer,
                                   nsSiteAddressSet& aOut) {
    aOut.Clear();
    std::string host(aHost);
    LowerASCII(host);
    const char* err = QueryServerType(host.c_str(), aServer, kTypeA, aOut.mIPv4);
    if (err)
        return err;
    err = QueryServerType(host.c_str(), aServer, kTypeAAAA, aOut.mIPv6);
    if (err)
        return err;
    if (aOut.IsEmpty())
        return "dns-empty";
    return nsnull;
}

const char* nsSiteDNSResolveConsensus(const char* aHost, nsSiteAddressSet& aOut) {
    aOut.Clear();
    nsSiteAddressSet systemSet;
    const char* err = nsSiteDNSResolveSystem(aHost, systemSet);
    if (err)
        return err;
    static const char* kServers[] = { "1.1.1.1", "8.8.8.8" };
    for (int i = 0; i < 2; ++i) {
        nsSiteAddressSet serverSet;
        err = nsSiteDNSResolveServer(aHost, kServers[i], serverSet);
        if (err)
            return err;
        if (!systemSet.Equals(serverSet))
            return "dns-mismatch";
    }
    if (!nsSiteAddressSetIsPublic(systemSet))
        return "dns-private";
    aOut = systemSet;
    return nsnull;
}

PRBool nsSiteAddressSetIsPublic(const nsSiteAddressSet& aSet) {
    if (aSet.IsEmpty())
        return PR_FALSE;
    for (std::set<std::string>::const_iterator it = aSet.mIPv4.begin();
         it != aSet.mIPv4.end(); ++it) {
        unsigned char buf[4];
        if (inet_pton(AF_INET, it->c_str(), buf) != 1 || !IsPublicIPv4(buf))
            return PR_FALSE;
    }
    for (std::set<std::string>::const_iterator it = aSet.mIPv6.begin();
         it != aSet.mIPv6.end(); ++it) {
        unsigned char buf[16];
        if (inet_pton(AF_INET6, it->c_str(), buf) != 1 || !IsPublicIPv6(buf))
            return PR_FALSE;
    }
    return PR_TRUE;
}
