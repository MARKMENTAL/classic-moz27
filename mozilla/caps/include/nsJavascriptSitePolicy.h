/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 */
#ifndef nsJavascriptSitePolicy_h__
#define nsJavascriptSitePolicy_h__

#include "nsIJavascriptSitePolicy.h"
#include "nsCOMPtr.h"
#include "nsString.h"
#include "nsIPrefBranch.h"
#include "prinrval.h"
#include <vector>

class nsIURI;

class nsJavascriptSitePolicy : public nsIJavascriptSitePolicy
{
public:
    NS_DECL_ISUPPORTS
    NS_DECL_NSIJAVASCRIPTSITEPOLICY

    nsJavascriptSitePolicy();
    virtual ~nsJavascriptSitePolicy();

private:
    struct SiteEntry {
        nsCString mHost;
        PRUint32 mPort;
        nsCString mApproved;
        nsCString mObserved;
        PRUint32 mState;
        nsCString mError;
        PRIntervalTime mLastCheck;
        PRBool mLastCheckOK;
    };

    nsresult EnsureLoaded();
    nsresult EnsurePrefBranch();
    nsresult PersistSites();
    PRBool GetBoolPref(const char* aName);
    void SetBoolPref(const char* aName, PRBool aValue);
    SiteEntry* FindSite(const nsACString& aHost, PRUint32 aPort);
    PRBool ValidateRuntimeEntry(SiteEntry* aEntry);
    void EraseSite(SiteEntry* aEntry);

    std::vector<SiteEntry*> mSites;
    nsCOMPtr<nsIPrefBranch> mPrefBranch;
    PRBool mLoaded;
};

#endif
