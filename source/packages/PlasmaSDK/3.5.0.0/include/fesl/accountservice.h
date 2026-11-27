// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AccountService: the FESL account service interface (login name and password, terms of
/// service, registration, account and credit card details, user lookup, telemetry token) and the
/// classes that read its transactions' results.

#ifndef FESL_ACCOUNTSERVICE_H
#define FESL_ACCOUNTSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "service.h"
#include "transaction.h"

#include <string.h>

namespace Fesl {

class Owner;
class ServiceHubImpl;

/// One entry of a GetCreditCardTypes result: a credit card type number and its name.
class AccountCreditCardTypesItem
{
    int mType;
    char mName[128];

public:
    AccountCreditCardTypesItem();

    // 0x83255B98
    void Clear()
    {
        mType = 0;
        mName[0] = 0;
    }

    int GetType() const;

    const char *GetName() const;

    // 0x83255BD0
    void SetType(int type)
    {
        mType = type;
    }

    void SetName(char *name);
};

/// The result of GetAccount: the account's user id, date of birth, email addresses, country and
/// mail opt-ins, read from the transaction when constructed.
class AccountGetAccountResult
{
    Transaction *mTransaction;
    __int64 mUserId;
    int mDOBMonth;
    int mDOBDay;
    int mDOBYear;
    char mEmail[64];
    char mParentalEmail[64];
    char mCountryCode[4];
    char mCountryDesc[128];
    bool mAllowEAEmail;
    bool mAllowThirdPartyEmail;

public:
    // 0x82CBD898
    AccountGetAccountResult(Transaction *ft)
    : mTransaction(ft)
    {
        mUserId    = mTransaction->GetInt64("userId", 0);
        mDOBMonth  = mTransaction->GetInt("DOBMonth", 0);
        mDOBDay    = mTransaction->GetInt("DOBDay", 0);
        mDOBYear   = mTransaction->GetInt("DOBYear", 0);
        mTransaction->GetString("email", mEmail, sizeof(mEmail));
        mTransaction->GetString("parentalEmail", mParentalEmail, sizeof(mParentalEmail));
        mTransaction->GetString("countryCode", mCountryCode, sizeof(mCountryCode));
        mTransaction->GetString("countryDesc", mCountryDesc, sizeof(mCountryDesc));
        mAllowEAEmail         = mTransaction->GetBool("eaMailFlag", false);
        mAllowThirdPartyEmail = mTransaction->GetBool("thirdPartyMailFlag", false);
    }

    __int64 GetUserId() const;

    int GetDOBMonth() const;

    int GetDOBDay() const;

    int GetDOBYear() const;

    const char *GetEmail() const;

    const char *GetParentalEmail() const;

    const char *GetCountryCode() const;

    const char *GetCountryDescription() const;

    // 0x82CBDA20
    bool AllowEAEmail() const
    {
        return mAllowEAEmail;
    }

    // 0x82CBDA30
    bool AllowThirdPartyEmail() const
    {
        return mAllowThirdPartyEmail;
    }
};

/// Credit card data of a GetCreditCardInfo transaction result: name, address, card type and
/// number, expiry, start date and issue number.
class AccountGetCreditCardInfoResult
{
    Transaction *mTransaction;
    char mFirstName[51];
    char mLastName[51];
    char mAddress[256];
    char mAddress2[256];
    char mCity[64];
    char mStateProvince[64];
    char mCountry[4];
    char mPostalCode[21];
    char mPhone[16];
    int mCCType;
    char mCCNumber[32];
    int mExpirationMonth;
    int mExpirationYear;
    int mStartMonth;
    int mStartYear;
    char mIssueNumber[32];

public:
    AccountGetCreditCardInfoResult(Transaction *ft);

    const char *GetFirstName() const;

    const char *GetLastName() const;

    const char *GetAddress() const;

    const char *GetAddress2() const;

    const char *GetCity() const;

    const char *GetStateProvince() const;

    const char *GetCountry() const;

    const char *GetPostalCode() const;

    const char *GetPhone() const;

    int GetCreditCardType() const;

    const char *GetCCNumber() const;

    int GetExpirationMonth() const;

    int GetExpirationYear() const;

    int GetStartMonth() const;

    int GetStartYear() const;

    const char *GetIssueNumber() const;
};

/// Reads the accepted credit card types out of a GetCreditCardTypes transaction result, one item per call.
class AccountGetCreditCardTypesResult
{
    Transaction *mTransaction;
    int mIndex;

public:
    AccountGetCreditCardTypesResult(Transaction *);

    void Reset();

    bool GetNextCreditCardType(AccountCreditCardTypesItem *crdt);
};

/// The result of GetTelemetryToken: the telemetry token and the lists of countries telemetry is
/// enabled and disabled for.
class AccountGetTelemetryTokenResult
{
    char mToken[256];
    char mEnabledCountries[1024];
    char mDisabledCountries[1024];

public:
    AccountGetTelemetryTokenResult(Transaction *ft);

    // 0x83270640
    const char *GetTelemetryToken() const
    {
        return mToken;
    }

    // 0x83270670
    const char *GetEnabledCountries() const
    {
        return mEnabledCountries;
    }

    // 0x832706A0
    const char *GetDisabledCountries() const
    {
        return mDisabledCountries;
    }
};

/// The result of GetTermsOfService: the terms of service text of the transaction.
class AccountGetTermsOfServiceResult
{
    Transaction *mTransaction;

public:
    // 0x82CBD828
    AccountGetTermsOfServiceResult(Transaction *ft)
    : mTransaction(ft)
    {
    }

    /// The length of the transaction's text buffer, the size GetTos needs (without the terminator).
    // 0x82CBD838
    unsigned int GetTosSize()
    {
        return (unsigned int)strlen(mTransaction->GetBuffer());
    }

    // 0x82CBD870
    void GetTos(char *buffer, unsigned int size)
    {
        mTransaction->GetString("tos", buffer, size);
    }
};

/// One user of a LookupUserInfo result: the user name, user id and XUID.
class AccountLookupUserInfo
{
    friend class AccountLookupUserInfoResult; // GetUserInfoAtIndex fills the members

    char mUserName[32];
    __int64 mUserId;
    unsigned __int64 mXUID;

public:
    AccountLookupUserInfo();

    // 0x8337AD80
    const char *GetUsername() const
    {
        return mUserName;
    }

    // 0x82CBDA40
    __int64 GetUserId() const
    {
        return mUserId;
    }

    // 0x82CBDA50
    const unsigned __int64 *GetXUID() const
    {
        return &mXUID;
    }
};

/// The result of LookupUserInfo: the number of users found, each read from the transaction by
/// GetUserInfoAtIndex.
class AccountLookupUserInfoResult
{
    unsigned int mUserInfoCount;
    Transaction *mTransaction;

public:
    AccountLookupUserInfoResult(Transaction *txn);

    // 0x82CBDA60
    unsigned int GetUserInfoCount() const
    {
        return mUserInfoCount;
    }

    bool GetUserInfoAtIndex(unsigned int index, AccountLookupUserInfo *result) const;
};

/// Result of SearchOwners: number of owners found, owner name and Owner by index, and whether more
/// chunks are available.
class AccountSearchOwnersResult
{
    Transaction *mTransaction;
    unsigned int mCount;
    bool mMoreChunks;

public:
    AccountSearchOwnersResult(Transaction *ft);

    unsigned int GetCount() const;

    bool GetAtIndex(unsigned int index, char ownerName[], Owner *owner) const;

    bool ThereAreMoreChunks();
};

/// The account service interface (implemented by AccountServiceImpl, created by
/// CreateAccountService): each method sends the request of its name in the given Transaction.
class AccountService : public Service
{
public:
    virtual ~AccountService();

    virtual void SendAccountName(Transaction *, const char *) = 0;

    virtual void SendPassword(Transaction *, const char *) = 0;

    virtual void GetTermsOfService(Transaction *, const char *) = 0;

    virtual void RegisterGame(Transaction *, const char *, const char *, const char *, const char *, const char *, const char *) = 0;

    virtual void UpdatePassword(Transaction *, const char *, const char *, bool) = 0;

    virtual void GetAccount(Transaction *) = 0;

    virtual void UpdateAccount(Transaction *, const char *, const char *, const char *, bool, bool) = 0;

    virtual void GameSpyPreAuth(Transaction *) = 0;

    virtual void GetCreditCardTypes(Transaction *, const char *) = 0;

    virtual void UpdateCreditCardInfo(Transaction *, const char *, const char *, const char *, const char *, const char *, const char *, const char *, const char *, const char *, int, const char *, int, int, int, int, const char *) = 0;

    virtual void GetCreditCardInfo(Transaction *) = 0;

    virtual void LookupUserInfo(Transaction *, const __int64 *, unsigned int, const char **, unsigned int, const unsigned __int64 *, unsigned int) = 0;

    virtual void SearchOwners(Transaction *, const char *, int, bool, int) = 0;

    virtual void GetTelemetryToken(Transaction *) = 0;
};

/// The result of UpdatePassword: the encrypted login information to store in place of the
/// password.
class AccountUpdatePasswordResult
{
    Transaction *mTransaction;

    AccountUpdatePasswordResult();

public:
    AccountUpdatePasswordResult(Transaction *);

    unsigned int GetEncryptedLoginInfoSize();

    // 0x83255E00
    void GetEncryptedLoginInfo(char *buffer, unsigned int size)
    {
        mTransaction->GetString("encryptedPasswordInfo", buffer, size);
    }
};

/// The field validation errors of a failed account transaction, read one at a time by
/// GetNextFieldValidationError (Reset starts over).
class AccountValidationErrorResponse
{
    Transaction *mTransaction;
    int mIndex;

public:
    // 0x832A8480: mIndex is stored before mTransaction, so mTransaction is set in the body.
    AccountValidationErrorResponse(Transaction *ft)
    : mIndex(0)
    {
        mTransaction = ft;
    }

    void Reset();

    bool GetNextFieldValidationError(char *errorStr, int &errorCode, unsigned int size);
};

Service *CreateAccountService(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_ACCOUNTSERVICE_H
