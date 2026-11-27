// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AccountServiceInternal: the Account service interface used inside the SDK, and the readers of its results.

#ifndef FESL_INTERNAL_ACCOUNTSERVICEINTERNAL_H
#define FESL_INTERNAL_ACCOUNTSERVICEINTERNAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/accountservice.h"

namespace Fesl {

class AccountCountryListItem;

/// An entitled game feature of a login result: feature id, entitlement status, message, and the days to and date of
/// its expiry.
class AccountEntitledGameFeature
{
public:
    enum ServiceEntitlementStatusType
    {
        ENTITLMENT_ACTIVE = 0,
        ENTITLEMENT_SUSPENDED = 1,
        ENTITLEMENT_UNKNOWN = 2,
    };

private:
    char mGameFeatureId[64];
    AccountEntitledGameFeature::ServiceEntitlementStatusType mStatus;
    char mMessage[128];
    int mEntitlementExpirationDays;
    char mEntitlementExpirationDate[16];

public:
    AccountEntitledGameFeature();

    void Clear()
    {
        mGameFeatureId[0] = 0;
        mStatus = ENTITLEMENT_UNKNOWN;
        mMessage[0] = 0;
        mEntitlementExpirationDays = 0;
        mEntitlementExpirationDate[0] = 0;
    }

    void SetGameFeatureId(const char *gameFeatureId);

    void SetStatus(AccountEntitledGameFeature::ServiceEntitlementStatusType status)
    {
        mStatus = status;
    }

    void SetMessage(const char *message);

    void SetEntitlementExpirationDays(int days)
    {
        mEntitlementExpirationDays = days;
    }

    void SetEntitlementExpirationDate(const char *date);

    const char *GetGameFeatureId() const;

    AccountEntitledGameFeature::ServiceEntitlementStatusType GetStatus() const;

    const char *GetMessage() const;

    int GetEntitlementExpirationDays();

    const char *GetEntitlementExpirationDate() const;
};

/// Reads the entitled game features out of a transaction result, one item per call.
class AccountEntitledGameFeaturesResult
{
    Transaction *mTransaction;
    int mIndex;

public:
    AccountEntitledGameFeaturesResult(Transaction *ft);

    void Reset();

    bool GetNextEntitledGameFeaturesItem(AccountEntitledGameFeature *aegf);
};

/// Reads the country list out of a GetCountryList result, one entry per call (Reset starts over).
class AccountGetCountryListResult
{
    Transaction *mTransaction;
    int mIndex;
    int mCount;

public:
    AccountGetCountryListResult(Transaction *ft);

    void Reset()
    {
        mIndex = 0;
    }

    int GetListCount() const;

    bool GetNextCountryListItem(AccountCountryListItem *li);
};

/// Reads the sub-account names out of a GetSubAccounts result, one per call (Reset starts over).
class AccountGetSubAccountsResult
{
    Transaction *mTransaction;
    int mIndex;
    int mCount;

public:
    AccountGetSubAccountsResult(Transaction *ft);

    void Reset()
    {
        mIndex = 0;
    }

    int GetListCount() const;

    bool GetNextSubAccount(char *subAccount, unsigned int size);
};

/// Result of a Login transaction: lkey (login key), display name, user id, the encrypted login info (empty when not
/// returned) and the entitled game features.
class AccountLoginResult
{
    Transaction *mTransaction;
    char mLkey[128];
    char mDisplayName[32];
    __int64 mUserID;
    char mEncryptedLoginInfo[1024];
    AccountEntitledGameFeaturesResult mEntitledGameFeatures;

public:
    // 0x832A8548
    AccountLoginResult(Transaction *ft)
        : mTransaction(ft),
          mEntitledGameFeatures(ft)
    {
        mTransaction->GetString("lkey", mLkey, sizeof(mLkey));
        mTransaction->GetString("displayName", mDisplayName, sizeof(mDisplayName));
        mUserID = mTransaction->GetInt64("userId", 0);

        if (!mTransaction->GetString("encryptedLoginInfo", mEncryptedLoginInfo, sizeof(mEncryptedLoginInfo)))
            mEncryptedLoginInfo[0] = 0;
    }

    // 0x832A8630
    ~AccountLoginResult()
    {
    }

    bool GetNextEntitledGameFeature(AccountEntitledGameFeature *aegf);

    const char *GetLkey() const
    {
        return mLkey;
    }

    const char *GetDisplayName() const
    {
        return mDisplayName;
    }

    __int64 GetUserId() const
    {
        return mUserID;
    }

    const char *GetEncryptedInfo() const
    {
        return mEncryptedLoginInfo;
    }
};

/// Result of a LoginSubAccount transaction: lkey and user id.
class AccountLoginSubAccountResult
{
    Transaction *mTransaction;
    char mLkey[128];
    __int64 mUserId;

public:
    // 0x832A8E38
    AccountLoginSubAccountResult(Transaction *ft)
    : mTransaction(ft)
    {
        mTransaction->GetString("lkey", mLkey, sizeof(mLkey));
        mUserId = mTransaction->GetInt64("userId", 0);
    }

    const char *GetLkey() const
    {
        return mLkey;
    }

    __int64 GetUserId() const
    {
        return mUserId;
    }
};

/// The Account service as the SDK uses it internally (the connection state machine; implemented by AccountServiceImpl):
/// login by name and password or as a sub-account, account and sub-account creation, the country list, screen name
/// suggestions, Xbox 360 and PS3 login and account creation, and the telemetry token.
class AccountServiceInternal : public AccountService
{
public:
    virtual void Login(Transaction *ft, const char *name, const char *password, bool returnEncryptedInfo, const char *encryptedInfo) = 0;

    virtual void LoginSubAccount(Transaction *ft, const char *name) = 0;

    virtual void AddAccount(Transaction *ft, const char *name, const char *password, const char *email, int dobDay, int dobMonth, int dobYear, const char *zipCode, const char *isoCountryCode, const char *parentalEmail, bool allowEAEmail, bool allowThirdPartyEmail) = 0;

    virtual void AddSubAccount(Transaction *ft, const char *name) = 0;

    virtual void DisableSubAccount(Transaction *ft, const char *name) = 0;

    virtual void GetCountryList(Transaction *ft) = 0;

    virtual void SuggestScreenNames(Transaction *ft, const char *name, const char **keywords, int numKeywords, int maxSuggestions) = 0;

    virtual void SuggestSubScreenNames(Transaction *ft, const char *name, const char **keywords, int numKeywords, int maxSuggestions) = 0;

    virtual void GetSubAccounts(Transaction *ft) = 0;

    virtual void XBL360Login(Transaction *ft, int userIndex) = 0;

    virtual void XBL360UpdateAccount(Transaction *ft, int userIndex, void *extraInfo) = 0;

    virtual void XBL360AddAccount(Transaction *ft, int userIndex, bool allowEAEmail, bool allowThirdPartyEmail, void *extraInfo) = 0;

    virtual void PS3Login(Transaction *ft, const unsigned char *ticket, int ticketLen, const char *macaddr) = 0;

    virtual void PS3AddAccount(Transaction *ft, const unsigned char *ticket, int ticketLen, bool allowEAEmail, bool allowThirdPartyEmail) = 0;

    virtual void GetTelemetryToken(Transaction *ft) = 0;
};

/// Reads the suggested screen names out of a SuggestScreenNames result, one per call (Reset starts over).
class AccountSuggestScreenNamesResult
{
    Transaction *mTransaction;
    int mIndex;
    int mCount;

public:
    AccountSuggestScreenNamesResult(Transaction *ft);

    void Reset()
    {
        mIndex = 0;
    }

    int GetListCount() const;

    bool GetNextSuggestion(char *suggestion, unsigned int size);
};

/// Reads the suggested sub-account screen names out of a SuggestSubScreenNames result, one per call (Reset starts over).
class AccountSuggestSubScreenNamesResult
{
    Transaction *mTransaction;
    int mIndex;
    int mCount;

public:
    AccountSuggestSubScreenNamesResult(Transaction *ft);

    void Reset()
    {
        mIndex = 0;
    }

    int GetListCount() const;

    bool GetNextSuggestion(char *suggestion, unsigned int size);
};

/// Result of an Xbox 360 login transaction (XBL360Login): lkey and user id.
class AccountXBL360LoginResult
{
protected:
    Transaction *mTransaction;
    char mLkey[128];
    __int64 mUserId;

public:
    // 0x832AA0E8
    AccountXBL360LoginResult(Transaction *ft)
    : mTransaction(ft)
    {
        mTransaction->GetString("lkey", mLkey, sizeof(mLkey));
        mUserId = mTransaction->GetInt64("userId", 0);
    }

    const char *GetLkey() const
    {
        return mLkey;
    }

    __int64 GetUserId() const
    {
        return mUserId;
    }
};

} // namespace Fesl

#endif // FESL_INTERNAL_ACCOUNTSERVICEINTERNAL_H
