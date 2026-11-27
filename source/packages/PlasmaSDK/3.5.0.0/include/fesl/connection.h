// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Connection: the connection to the FESL server (login, account and sub-account creation),
/// its parameters and the listener interface it reports to.

#ifndef FESL_CONNECTION_H
#define FESL_CONNECTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "date.h"
#include "namevaluepair.h"

#include <stddef.h>

struct SceNpUserInfo;

namespace Fesl {

class Transaction;

/// Status of the Plasma connection, from none through connecting to ready.
enum ConnectionStatus
{
    CONNECTION_NONE = 0,
    CONNECTION_STARTED = 1,
    CONNECTION_CONNECTING = 2,
    CONNECTION_NON_AUTH_READY = 3,
    CONNECTION_CONNECTED = 4,
    CONNECTION_READY = 5,
};

/// Status of the LAN connection (Connection::ConnectLAN, no FESL server).
enum LANConnectionStatus
{
    LAN_CONNECTION_NONE = 0,
    LAN_CONNECTION_CONNECTING = 1,
    LAN_CONNECTION_READY = 2,
};

/// Reason sent with the goodbye transaction when the client disconnects.
enum GoodbyeReason
{
    GOODBYE_CLIENT_NORMAL = 5,
};

/// A user's saved login: the encrypted login info and the sub-account name. The connection hands it
/// out when ready (ConnectionListener::OnConnectionReady) and takes it back in ConnectionParameters to
/// log in silently.
class PersistedLoginInfo
{
    char mEncryptedLoginInfo[1024];
    char mSubAccount[32];

public:
    PersistedLoginInfo(const char *encryptedLoginInfo, const char *subacct);

    PersistedLoginInfo();

    // 0x832A6908
    const char *GetEncryptedLoginInfo() const
    {
        return mEncryptedLoginInfo;
    }

    // 0x832A6938
    const char *GetSubAccountName() const
    {
        return mSubAccount;
    }

    PersistedLoginInfo &operator=(const PersistedLoginInfo &params);
};

/// How Connection::Connect connects: login mode, active user, saved login, locale and the switches
/// for sub-accounts, terms of service, latency check and firewall detection.
class ConnectionParameters
{
public:
    enum LoginMode
    {
        SILENT_LOGIN = 0,
        SILENT_LOGIN_NO_DISCONNECT = 1,
        REQUIRES_LOGIN = 2,
    };

private:
    ConnectionParameters::LoginMode mLoginMode;
    int mActiveUserIndex;
    PersistedLoginInfo mPersistedLoginInfo;
    bool mIgnoreSubAcct;
    bool mDebugNoTOSOnCreate;
    bool mDeactivateLatencyCheck;
    bool mDeactivateFirewallDetection;
    char mLocale[16];

public:
    ConnectionParameters(const char *, ConnectionParameters::LoginMode, int, const PersistedLoginInfo *);

    ConnectionParameters::LoginMode GetLoginMode() const;

    bool IsLoginMode(const ConnectionParameters::LoginMode) const;

    // 0x832706D0
    bool IsSilentLoginMode() const
    {
        return mLoginMode == SILENT_LOGIN || mLoginMode == SILENT_LOGIN_NO_DISCONNECT;
    }

    bool IsRequiresLoginMode() const;

    // 0x832AA058
    int GetActiveUserIndex() const
    {
        return mActiveUserIndex;
    }

    // 0x832A8420
    const PersistedLoginInfo *GetPersistedLoginInfo() const
    {
        return &mPersistedLoginInfo;
    }

    // 0x832A84C8
    bool IsIgnoreSubAccount() const
    {
        return mIgnoreSubAcct;
    }

    void SetIgnoreSubAccount(bool);

    // 0x832A8768
    bool IsDebugNoTOSOnAccountCreate() const
    {
        return mDebugNoTOSOnCreate;
    }

    void SetDebugNoTOSOnAccountCreate(bool);

    // 0x832C8230
    bool IsLatencyCheckDeactivated() const
    {
        return mDeactivateLatencyCheck;
    }

    void DeactivateLatencyCheck(bool);

    bool IsFirewallDetectionDeactivated() const;

    void DeactivateFirewallDetection(bool);

    void SetLocale(const char *locale);

    // 0x8325DA40
    const char *GetLocale() const
    {
        return mLocale;
    }
};

/// The fields of a new EA account for Connection::CreateAccount: name, password, email addresses,
/// country, zip code, birth date, email permissions and the keywords for name suggestions.
class CreateAccountParameters
{
    char mName[32];
    char mPassword[32];
    char mEmail[64];
    char mParentalEmail[64];
    char mISOCode[4];
    char mZipCode[21];
    FeslDate mBirthDate;
    bool mSuggestNames;
    char **mNameKeywords;
    int mNumKeywords;
    bool mAllowEAEmail;
    bool mAllowThirdPartyEmail;

public:
    CreateAccountParameters(const CreateAccountParameters &params);

    CreateAccountParameters(const char *name, const char *password, const char *email, FeslDate *birthDate, const char *zipCode, const char *isoCountryCode, const char *parentalEmail, bool allowEAEmail, bool allowThirdPartyEmail, bool suggestNames, const char *nameKeywords[], int numKeywords);

    CreateAccountParameters();

    ~CreateAccountParameters();

    // 0x832A8888
    const char *GetName() const
    {
        return mName;
    }

    // 0x832A88B8
    const char *GetPassword() const
    {
        return mPassword;
    }

    // 0x832A88E8
    const char *GetEmail() const
    {
        return mEmail;
    }

    // 0x832A8918
    const char *GetParentalEmail() const
    {
        return mParentalEmail;
    }

    // 0x832A8948
    const char *GetISOCountryCode() const
    {
        return mISOCode;
    }

    // 0x832A8978
    const char *GetZipCode() const
    {
        return mZipCode;
    }

    // 0x832A89A8
    FeslDate GetBirthDate() const
    {
        return mBirthDate;
    }

    // 0x832A89E8
    bool IsEAEmailAllowed() const
    {
        return mAllowEAEmail;
    }

    // 0x832A8A18
    bool IsThirdPartyEmailAllowed() const
    {
        return mAllowThirdPartyEmail;
    }

    void SetName(const char *name);

    void SetPassword(const char *password);

    void SetEmail(const char *email);

    void SetParentalEmail(const char *email);

    void SetISOCountryCode(const char *code);

    void SetZipCode(const char *zip);

    void SetBirthDate(const FeslDate);

    void SetEAEmailAllowed(const bool);

    void SetThirdPartyEmailAllowed(const bool);

    void SetSuggestNames(const bool);

    // 0x832A8A48
    bool IsSuggestedNamesSpecified() const
    {
        return mSuggestNames;
    }

    // 0x832A8C28
    int GetNumSuggestedNameKeywords() const
    {
        return mNumKeywords;
    }

    // 0x832A8C58
    const char **GetSuggestNameKeywords() const
    {
        return (const char **)mNameKeywords;
    }

    CreateAccountParameters &operator=(const CreateAccountParameters &params);

    void SetSuggestNameKeywords(const char *names[], int num);
};

/// The name of a new sub-account (persona) for Connection::CreateSubAccount, or the keywords for
/// name suggestions.
class CreateSubAccountParameters
{
    char mName[32];
    char **mNameKeywords;
    int mNumKeywords;
    bool mSuggestNames;

public:
    CreateSubAccountParameters(const CreateSubAccountParameters &params);

    CreateSubAccountParameters(const char *name, bool suggestNames, const char *nameKeywords[], int numKeywords);

    CreateSubAccountParameters();

    ~CreateSubAccountParameters();

    // 0x832A8E08
    const char *GetName() const
    {
        return mName;
    }

    // 0x832A8F50
    bool IsSuggestedNamesSpecified() const
    {
        return mSuggestNames;
    }

    // 0x832A9050
    int GetNumSuggestedNameKeywords() const
    {
        return mNumKeywords;
    }

    // 0x832A9080
    const char **GetSuggestNameKeywords() const
    {
        return (const char **)mNameKeywords;
    }

    CreateSubAccountParameters &operator=(const CreateSubAccountParameters &params);

private:
    void SetNameKeywords(const char *names[], int num);
};

/// CreateAccountParameters for the Xbox 360 account creation: only the two email permissions are
/// set.
class Xb360CreateAccountParameters : public CreateAccountParameters
{
public:
    // 0x82CBDE38
    Xb360CreateAccountParameters(bool allowEAEmail, bool allowThirdPartyEmail)
        : CreateAccountParameters(NULL, NULL, NULL, NULL, NULL, NULL, NULL, allowEAEmail, allowThirdPartyEmail, false, NULL, 0)
    {
    }
};

/// A country of the account creation list: description, ISO code, and the ages below which
/// parental control and registration restrictions apply.
class AccountCountryListItem
{
    char mDescription[128];
    char mISOCode[4];
    int mParentalControlAgeLimit;
    int mRegistrationAgeLimit;

public:
    bool Init(const Transaction *ft, int index);

    const char *GetDescription() const;

    // 0x832A7938
    const char *GetISOCode() const
    {
        return mISOCode;
    }

    // 0x832A7968
    int GetParentalControlAgeLimit() const
    {
        return mParentalControlAgeLimit;
    }

    // 0x832A7998
    int GetRegistrationAgeLimit() const
    {
        return mRegistrationAgeLimit;
    }
};

/// The countries offered when creating an account (ConnectionListener::OnConnectionDisplayCreateAccount),
/// with the age checks of the selected country.
class CreateAccountCountryList
{
public:
    // 0x832A7230
    virtual ~CreateAccountCountryList()
    {
    }

    virtual unsigned int GetCount() const = 0;

    virtual const AccountCountryListItem *GetByIndex(unsigned int) const = 0;

    virtual bool RequiresParentalEmail(const char *, int, int, int) const = 0;

    virtual bool CheckAgeRestriction(const char *, int, int, int) const = 0;

    virtual void MoveCountryToIndex(const char *, unsigned int) = 0;
};

/// Names the server suggests for a new account or sub-account when the requested one is taken.
class CreateAccountSuggestedNameList
{
public:
    // 0x832A7348
    virtual ~CreateAccountSuggestedNameList()
    {
    }

    virtual int GetCount() const = 0;

    virtual const char *GetByIndex(int) const = 0;
};

/// The sub-accounts (personas) of the logged-in account, offered to pick one
/// (ConnectionListener::OnConnectionDisplaySubAccounts).
class SubAccountList
{
public:
    // 0x832A7460
    virtual ~SubAccountList()
    {
    }

    virtual int GetCount() const = 0;

    virtual const char *GetByIndex(int) const = 0;
};

/// Receives the connection's events: ready, disconnect, failures and losses, the login and account
/// creation prompts, Xbox 360 game invites and PS3 NP events.
class ConnectionListener
{
public:
    // 0x82CBDEB8
    virtual ~ConnectionListener()
    {
    }

    virtual void OnXb360ConnectionGameInviteAccepted(int, const unsigned __int64 *) = 0;

    virtual void OnConnectionReady(const PersistedLoginInfo *) = 0;

    virtual void OnConnectionLANReady() = 0;

    virtual void OnConnectionNoAuthReady() = 0;

    virtual void OnConnectionDisconnect() = 0;

    virtual void OnConnectionFail(int) = 0;

    virtual void OnConnectionLANFail(int) = 0;

    virtual void OnConnectionLost(int) = 0;

    virtual void OnConnectionPrepareForCreateAccountError(int) = 0;

    virtual void OnConnectionCreateAccountError(int, int, const NameValuePair<int> *) = 0;

    virtual void OnConnectionCreateSubAccountError(int) = 0;

    virtual void OnConnectionLoginAccountError(int, int, const NameValuePair<int> *) = 0;

    virtual void OnConnectionLoginSubAccountError(int) = 0;

    virtual void OnConnectionDisableSubAccountError(int) = 0;

    virtual void OnConnectionDisplayLoginAccount() = 0;

    virtual void OnConnectionProfileSelected() = 0;

    virtual void OnConnectionDisplayCreateAccount(const char *, const CreateAccountCountryList *) = 0;

    virtual void OnConnectionDisplaySubAccounts(const SubAccountList *) = 0;

    virtual void OnConnectionDisplaySuggestedAccountNames(const CreateAccountSuggestedNameList *, CreateAccountParameters *) = 0;

    virtual void OnConnectionDisplaySuggestedSubAccountNames(const CreateAccountSuggestedNameList *, CreateAccountParameters *) = 0;

    virtual void OnPS3ConnectionNpBasicEvent(int, int, unsigned int) = 0;

    virtual void OnPS3ConnectionNpBasicEventData(int, const SceNpUserInfo *, void *, unsigned int) = 0;
};

/// The FESL connection (ConnectionImpl implements it): connects with ConnectionParameters (or to
/// the LAN), logs in or creates accounts and sub-accounts, reports to its ConnectionListeners and
/// keeps the server time.
class Connection
{
public:
    // 0x832A6B78
    virtual ~Connection()
    {
    }

    virtual void AddListener(ConnectionListener *) = 0;

    virtual void RemoveListener(ConnectionListener *) = 0;

    virtual ConnectionStatus GetStatus() const = 0;

    virtual LANConnectionStatus GetLANStatus() const = 0;

    virtual void SwitchActiveUserIndex(int) = 0;

    virtual int GetActiveUserIndex() const = 0;

    virtual void Connect(const ConnectionParameters *) = 0;

    virtual void ConnectLAN(const char *) = 0;

    virtual void Authenticate() = 0;

    virtual void RepromptDisplay() = 0;

    virtual void BackDisplay() = 0;

    virtual void CancelLoginToEA() = 0;

    virtual void ProfileSelectedHandlingFinished() = 0;

    virtual void CreateAccount(const CreateAccountParameters *) = 0;

    virtual void PrepareForCreateAccount() = 0;

    virtual void LoginAccount(const char *, const char *, bool) = 0;

    virtual void LoginAccount(const char *) = 0;

    virtual void CreateSubAccount(const CreateSubAccountParameters *) = 0;

    virtual void LoginSubAccount(const char *) = 0;

    virtual void DisableSubAccount(const char *) = 0;

    virtual void Disconnect(GoodbyeReason, const char *) = 0;

    virtual void PS3SysutilEvent(unsigned __int64, unsigned __int64) = 0;

    virtual const char *GetLkey() const = 0;

    virtual const char *GetMasterAccountLkey() const = 0;

    virtual const FeslDateTime *GetServerTimeUTC() = 0;

    virtual const FeslDateTime *GetServerTimeLocalTZ() = 0;

    virtual __int64 GetTimeDifference() const = 0;

    virtual const char *GetLocale() const = 0;
};

// 0x832A77E8
inline bool ConnectionParameters::IsLoginMode(const ConnectionParameters::LoginMode loginMode) const
{
    return mLoginMode == loginMode;
}

} // namespace Fesl

#endif // FESL_CONNECTION_H
