/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * Security-focused direct DNS resolution helpers for the JavaScript site policy.
 */
#ifndef nsSiteDNSClient_h__
#define nsSiteDNSClient_h__

#include "prtypes.h"
#include <set>
#include <string>

struct nsSiteAddressSet {
    std::set<std::string> mIPv4;
    std::set<std::string> mIPv6;

    PRBool IsEmpty() const {
        return mIPv4.empty() && mIPv6.empty();
    }
    PRBool Equals(const nsSiteAddressSet& aOther) const {
        return mIPv4 == aOther.mIPv4 && mIPv6 == aOther.mIPv6;
    }
    void Clear() {
        mIPv4.clear();
        mIPv6.clear();
    }
    std::string Serialize() const;
    static PRBool Parse(const char* aSerialized, nsSiteAddressSet& aOut);
};

// Error codes are stable static strings; nsnull means success.
const char* nsSiteDNSResolveSystem(const char* aHost, nsSiteAddressSet& aOut);
const char* nsSiteDNSResolveServer(const char* aHost, const char* aServer,
                                   nsSiteAddressSet& aOut);
const char* nsSiteDNSResolveConsensus(const char* aHost, nsSiteAddressSet& aOut);
PRBool nsSiteAddressSetIsPublic(const nsSiteAddressSet& aSet);

#endif
