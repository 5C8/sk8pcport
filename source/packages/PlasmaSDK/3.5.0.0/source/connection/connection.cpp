// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The connection: the connect, login and account creation parameters (ConnectionParameters,
/// PersistedLoginInfo, CreateAccountParameters, CreateSubAccountParameters) and ConnectionImpl, the
/// connection singleton that forwards the title's requests to the current state of the connection state machine.

#include "dirtydefs.h"
#include "netconn.h"
#include "fesl/debug.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/connection/connectiondata.h"
#include "fesl/internal/connection/connectionstates.h"
#if defined(EA_PLATFORM_XENON)
#include "fesl/internal/connection/xb360connectionimpl.h"
#elif defined(EA_PLATFORM_WINDOWS)
#include "fesl/internal/connection/winconnectionimpl.h"
#endif
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/telemetrymanagerimpl.h"
#include "fesl/juice/juiceplasmaapi.h"
#include "fesl/feslgeneral.h"

#include <time.h>

namespace Fesl {

// The connection singleton (Create, Destroy).
ConnectionImpl *ConnectionImpl::msInstance;






/**
  \brief Sets up the connect parameters.
  \param locale           The locale (validated by SetLocale).
  \param loginMode        Silent or prompted login.
  \param activeUserIndex  The controller of the signed-in user.
  \param loginInfo        Login info saved by an earlier login, or NULL.
*/
// 0x8329B618
ConnectionParameters::ConnectionParameters(const char *locale, ConnectionParameters::LoginMode loginMode, int activeUserIndex, const PersistedLoginInfo *loginInfo) : mLoginMode(loginMode), mActiveUserIndex(activeUserIndex), mIgnoreSubAcct(false), mDebugNoTOSOnCreate(false), mDeactivateLatencyCheck(false), mDeactivateFirewallDetection(false)
{
    if (loginInfo != NULL)
    {
        mPersistedLoginInfo = *loginInfo;
    }
    mLocale[0] = '\0';
    SetLocale(locale);
}
// 0x8329B6E0
void ConnectionParameters::SetLocale(const char *locale)
{
    FESL_VERIFY(FeslLocale::Validate(locale));
    Utilities::StringCopy(mLocale, sizeof(mLocale), locale);
}
/// Creates empty login info.
// 0x8329B780
PersistedLoginInfo::PersistedLoginInfo()
{
    mEncryptedLoginInfo[0] = '\0';
    mSubAccount[0] = '\0';
}
// 0x8329B7C8
PersistedLoginInfo::PersistedLoginInfo(const char *encryptedLoginInfo, const char *subacct)
{
    if (encryptedLoginInfo != NULL)
    {
        Utilities::StringCopy(mEncryptedLoginInfo, sizeof(mEncryptedLoginInfo), encryptedLoginInfo);
    }
    else
    {
        mEncryptedLoginInfo[0] = '\0';
    }

    if (subacct != NULL)
    {
        Utilities::StringCopy(mSubAccount, sizeof(mSubAccount), subacct);
    }
    else
    {
        mSubAccount[0] = '\0';
    }

}

// 0x8329B858
PersistedLoginInfo &PersistedLoginInfo::operator=(const PersistedLoginInfo &params)
{
    Utilities::StringCopy(mEncryptedLoginInfo, sizeof(mEncryptedLoginInfo), params.GetEncryptedLoginInfo());
    Utilities::StringCopy(mSubAccount, sizeof(mSubAccount), params.GetSubAccountName());
    return *this;
}





/**
  \brief Creates empty account parameters.
*/
// 0x8329B8C0
CreateAccountParameters::CreateAccountParameters() : mSuggestNames(false), mNameKeywords(NULL), mNumKeywords(0), mAllowEAEmail(false), mAllowThirdPartyEmail(false)
{
    mName[0] = '\0';
    mPassword[0] = '\0';
    mEmail[0] = '\0';
    mParentalEmail[0] = '\0';
    mISOCode[0] = '\0';
    mZipCode[0] = '\0';
}











/**
  \brief Creates the parameters of a new account; NULL strings and birth date are left empty.
  \param nameKeywords  Keywords for suggested names (at most MAX_SUGGESTED_NAMES are kept).
  \param numKeywords   Number of keywords.
*/
// 0x8329B980
CreateAccountParameters::CreateAccountParameters(const char *name, const char *password, const char *email, FeslDate *birthDate, const char *zipCode, const char *isoCountryCode, const char *parentalEmail, bool allowEAEmail, bool allowThirdPartyEmail, bool suggestNames, const char *nameKeywords[], int numKeywords) : mSuggestNames(suggestNames), mNameKeywords(NULL), mNumKeywords(0), mAllowEAEmail(allowEAEmail), mAllowThirdPartyEmail(allowThirdPartyEmail)
{
    mName[0] = '\0';
    mPassword[0] = '\0';
    mEmail[0] = '\0';
    mParentalEmail[0] = '\0';
    mISOCode[0] = '\0';
    mZipCode[0] = '\0';

    if (name != NULL)
    {
        Utilities::StringCopy(mName, sizeof(mName), name);
    }
    if (password != NULL)
    {
        Utilities::StringCopy(mPassword, sizeof(mPassword), password);
    }
    if (email != NULL)
    {
        Utilities::StringCopy(mEmail, sizeof(mEmail), email);
    }
    if (parentalEmail != NULL)
    {
        Utilities::StringCopy(mParentalEmail, sizeof(mParentalEmail), parentalEmail);
    }
    if (isoCountryCode != NULL)
    {
        Utilities::StringCopy(mISOCode, sizeof(mISOCode), isoCountryCode);
    }
    if (birthDate != NULL)
    {
        mBirthDate = *birthDate;
    }
    if (zipCode != NULL)
    {
        Utilities::StringCopy(mZipCode, sizeof(mZipCode), zipCode);
    }

    SetSuggestNameKeywords(nameKeywords, numKeywords);
}



// 0x8329BB40
CreateAccountParameters::CreateAccountParameters(const CreateAccountParameters &params) : mSuggestNames(false), mNameKeywords(NULL), mNumKeywords(0)
{
    *this = params;
}

// 0x8329BBB0
CreateAccountParameters::~CreateAccountParameters()
{
    SetSuggestNameKeywords(NULL, 0);
}
/// Copies the parameters, with copies of the name keywords.
// 0x8329BBF0
CreateAccountParameters &CreateAccountParameters::operator=(const CreateAccountParameters &params)
{
    Utilities::StringCopy(mName, sizeof(mName), params.mName);
    Utilities::StringCopy(mPassword, sizeof(mPassword), params.mPassword);
    Utilities::StringCopy(mEmail, sizeof(mEmail), params.mEmail);
    Utilities::StringCopy(mParentalEmail, sizeof(mParentalEmail), params.mParentalEmail);
    Utilities::StringCopy(mISOCode, sizeof(mISOCode), params.mISOCode);
    mBirthDate.SetDate(params.mBirthDate.GetMonth(), params.mBirthDate.GetDay(), params.mBirthDate.GetYear());
    Utilities::StringCopy(mZipCode, sizeof(mZipCode), params.mZipCode);
    mAllowEAEmail = params.mAllowEAEmail;
    mAllowThirdPartyEmail = params.mAllowThirdPartyEmail;

    mSuggestNames = params.mSuggestNames;
    SetSuggestNameKeywords(const_cast<const char **>(params.mNameKeywords), params.mNumKeywords);

    return *this;
}

/// Replaces the name keywords with copies of the given ones (at most MAX_SUGGESTED_NAMES; num 0 only frees them).
// 0x8329BD28
void CreateAccountParameters::SetSuggestNameKeywords(const char *names[], int num)
{
    AllocNamePusher tempMemPusher("CreateAccountParameters::SetNameKeywords");

    if (mNumKeywords > 0)
    {
        // Free the old copies first.
        for (int i = 0; i < mNumKeywords; ++i)
        {
            AllocatorImpl::InternalInstance()->Free(mNameKeywords[i], ALLOCATION_TYPE_DEFAULT);
        }
        AllocatorImpl::InternalInstance()->Free(mNameKeywords, ALLOCATION_TYPE_DEFAULT);
        mNameKeywords = NULL;
        mNumKeywords = 0;
    }

    if (num > 0)
    {
        FESL_VERIFY((unsigned int) num <= ConnectionStates::MAX_SUGGESTED_NAMES);
        if (num > ConnectionStates::MAX_SUGGESTED_NAMES)
            num = ConnectionStates::MAX_SUGGESTED_NAMES;

        mNameKeywords = static_cast<char **>(AllocatorImpl::InternalInstance()->Alloc(num * sizeof(char *), ALLOCATION_TYPE_DEFAULT));

        for (int i = 0; i < num; ++i)
        {
            mNameKeywords[i] = Utilities::StringDup(names[i]);
        }
        mNumKeywords = num;
    }
}
// 0x8329BF60
void CreateAccountParameters::SetName(const char *name)
{
    Utilities::StringCopy(mName, sizeof(mName), name);
}
void CreateAccountParameters::SetPassword(const char *password)  // 0x8329BF98
{
    Utilities::StringCopy(mPassword, sizeof(mPassword), password);
}
void CreateAccountParameters::SetEmail(const char *email)  // 0x8329BFD0
{
    Utilities::StringCopy(mEmail, sizeof(mEmail), email);
}
void CreateAccountParameters::SetParentalEmail(const char *email)  // 0x8329C008
{
    Utilities::StringCopy(mParentalEmail, sizeof(mParentalEmail), email);
}
void CreateAccountParameters::SetISOCountryCode(const char *code)  // 0x8329C040
{
    Utilities::StringCopy(mISOCode, sizeof(mISOCode), code);
}
void CreateAccountParameters::SetZipCode(const char *zip)  // 0x8329C078
{
    Utilities::StringCopy(mZipCode, sizeof(mZipCode), zip);
}


/**
  \brief Creates empty sub-account parameters.
*/
// 0x8329C0B0
CreateSubAccountParameters::CreateSubAccountParameters() : mNameKeywords(NULL), mNumKeywords(0), mSuggestNames(false)
{
    mName[0] = '\0';
}



/**
  \brief Creates the parameters of a new sub-account (the name is left unset when it is NULL).
*/
// 0x8329C110
CreateSubAccountParameters::CreateSubAccountParameters(const char *name, bool suggestNames, const char *nameKeywords[], int numKeywords) : mNameKeywords(NULL), mNumKeywords(0), mSuggestNames(suggestNames)
{
    if (name != NULL)
    {
        Utilities::StringCopy(mName, sizeof(mName), name);
    }

    SetNameKeywords(nameKeywords, numKeywords);
}




// 0x8329C1A0
CreateSubAccountParameters::CreateSubAccountParameters(const CreateSubAccountParameters &params) : mNameKeywords(NULL), mNumKeywords(0), mSuggestNames(false)
{
    *this = params;
}

// 0x8329C200
CreateSubAccountParameters::~CreateSubAccountParameters()
{
    SetNameKeywords(NULL, 0);
}

// 0x8329C230
CreateSubAccountParameters &CreateSubAccountParameters::operator=(const CreateSubAccountParameters &params)
{
    Utilities::StringCopy(mName, sizeof(mName), params.mName);

    mSuggestNames = params.mSuggestNames;
    SetNameKeywords(const_cast<const char **>(params.mNameKeywords), params.mNumKeywords);

    return *this;
}
/// Replaces the name keywords with copies of the given ones (at most MAX_SUGGESTED_NAMES; num 0 only frees them).
// 0x8329C298
void CreateSubAccountParameters::SetNameKeywords(const char *names[], int num)
{
    AllocNamePusher tempMemPusher("CreateSubAccountParameters::SetNameKeywords");

    if (mNumKeywords > 0)
    {
        // The copies go back as default memory, the array as temporary memory (CreateAccountParameters frees both as default).
        for (int i = 0; i < mNumKeywords; ++i)
        {
            AllocatorImpl::InternalInstance()->Free(mNameKeywords[i], ALLOCATION_TYPE_DEFAULT);
        }
        AllocatorImpl::InternalInstance()->Free(mNameKeywords, ALLOCATION_TYPE_TEMPORARY_USE);
        mNameKeywords = NULL;
        mNumKeywords = 0;
    }

    if (num > 0)
    {
        FESL_VERIFY((unsigned int) num <= ConnectionStates::MAX_SUGGESTED_NAMES);
        if (num > ConnectionStates::MAX_SUGGESTED_NAMES)
            num = ConnectionStates::MAX_SUGGESTED_NAMES;
        mNameKeywords = static_cast<char **>(AllocatorImpl::InternalInstance()->Alloc(num * sizeof(char *), ALLOCATION_TYPE_DEFAULT));

        for (int i = 0; i < num; ++i)
        {
            mNameKeywords[i] = Utilities::StringDup(names[i]);
        }
        mNumKeywords = num;
    }
}



/**
  \brief Creates the connection singleton (the Xbox 360 connection and its state machine), starts the state
         machine and DirtySock and hooks up DirtySock's debug output, the network adapter and the telemetry.
  \param hubImpl    The service hub.
  \param initFlags  The title's framework options (FrameworkParameters::Options).
  \return           ERR_OK, the state machine's start error or ERR_INIT_FAIL; on an error the connection is destroyed.
*/
// 0x8329C4D0
int ConnectionImpl::Create(ServiceHubImpl *hubImpl, unsigned int initFlags)
{
    // Only one connection at a time.


    FESL_VERIFY(msInstance == NULL);

    int startErr = ERR_OK;
    if (msInstance == NULL)
    {
        // The Xbox 360 connection, with its state machine.

#if defined(EA_PLATFORM_XENON)
        msInstance = new Xb360ConnectionImpl(new ConnectionFSM(hubImpl, initFlags));
#elif defined(EA_PLATFORM_WINDOWS)
        msInstance = new WinConnectionImpl(new ConnectionFSM(hubImpl, initFlags));
#else
        #error "Plasma connection: no implementation for this platform"
#endif





        if (msInstance != NULL)
        {
            msInstance->SetupStates();

            msInstance->mDispatcher.SetDebugListener(Juice::PlasmaApi::cPlasmaBase::Instance()->GetConnectionDebugListener());

            if ((startErr = msInstance->GetFSM()->Start()) == ERR_OK)
            {
                int netRetval = msInstance->NetStartup();
                if (netRetval < 0)
                {
                    startErr = ERR_INIT_FAIL;
                }
                else
                {
                    // Route DirtySock's debug output to the SDK's log unless the title
                    // captures it itself.
                    if ((initFlags & FrameworkParameters::OPTION_DIRTYSOCK_NO_CAPTURE_DEBUG_OUTPUT) == 0)
                        NetPrintfHook(DebugLogger, (void *)"dirty sock");    // VC8 converted the literal to void * implicitly

                    // Bind DirtySock to the network adapter the title chose, if any.

                    TitleParametersImpl *titleParams = ServiceHubImpl::Instance()->GetTitleParameters();
                    if (static_cast<FrameworkParametersImpl *>(titleParams->GetFrameworkParameters())->GetNetworkAdapter()->IsValid())
                    {
                        // DirtySock's 'ladr' control: the local address its sockets bind to.

                        SocketControl(NULL, 'ladr', static_cast<FrameworkParametersImpl *>(titleParams->GetFrameworkParameters())->GetNetworkAdapter()->GetAddress(), NULL, NULL);
                    }
                    ServiceHubImpl::Instance()->GetTitleParameters()->WriteToLog("Logging TitleParameters.");

                    ServiceHubImpl *sh = ServiceHubImpl::Instance();
                    TelemetryManagerImpl *telemetryMgr = static_cast<TelemetryManagerImpl *>(sh->GetTelemetryManagerBase());
                    if (telemetryMgr != NULL)
                    {
                        telemetryMgr->LogInitialHardwareHooks();
                    }
                }
            }


            if (startErr != ERR_OK)
            {
                Destroy();
            }
        }
    }

    Juice::PlasmaApi::cPlasmaBase::Instance()->OnConnInitialization(startErr);

    return startErr;
}
// 0x8329C800
void ConnectionImpl::Destroy()
{
    if (msInstance != NULL)
    {
        // Stop the state machine before the connection goes away.
        ConnectionFSM *fsm = msInstance->GetFSM();
        if (fsm != NULL)
        {
            fsm->Stop();
        }

        // Detach DirtySock's debug output.
        NetPrintfHook(NULL, NULL);

        // The platform's network shutdown (NetShutdownCommon).
        msInstance->NetShutdown();

        delete msInstance;
        msInstance = NULL;
        if (fsm != NULL)
        {
            delete fsm;
        }

        Juice::PlasmaApi::cPlasmaBase::Instance()->OnConnDestruction();
    }
}

/// Creates the connection around its state machine, which then dispatches to this connection's listeners.
// 0x8329C980
ConnectionImpl::ConnectionImpl(ConnectionFSM *fsm) : mFSM(fsm)
{
    // The state machine reports to this connection's listeners.
    if (mFSM != NULL)
    {
        mFSM->SetDispatcher(&mDispatcher);
    }
}

// 0x8329CA28
ConnectionImpl::~ConnectionImpl()
{
    if (mFSM != NULL)
    {
        mFSM->SetDispatcher(NULL);
    }
}


// 0x8329CAB0
void ConnectionImpl::AddListener(ConnectionListener *listener)
{
    if (listener != NULL)
    {
        mDispatcher.AddListener(listener);
    }
}

// 0x8329CAF0
void ConnectionImpl::RemoveListener(ConnectionListener *listener)
{
    if (listener != NULL)
    {
        mDispatcher.RemoveListener(listener);
    }
}
// 0x8329CB30
void ConnectionImpl::AddSubSystemListener(ConnSubSystemListener *listener)
{
    if (listener != NULL)
    {
        mSubSystemDispatcher.AddListener(listener);
    }
}

// 0x8329CB70
void ConnectionImpl::RemoveSubSystemListener(ConnSubSystemListener *listener)
{
    if (listener != NULL)
    {
        mSubSystemDispatcher.RemoveListener(listener);
    }
}
// 0x8329CBB0
bool ConnectionImpl::IsSilentLoginMode() const
{
    if (mFSM != NULL && mFSM->GetData() != NULL)
    {
        return mFSM->GetData()->GetConnectionParameters()->IsSilentLoginMode();
    }
    return false;
}


// 0x8329CC18
void ConnectionImpl::InternalIdle()
{
}
/// Idles DirtySock (unless the title does it), the state machine and the platform part.
// 0x8329CC38
void ConnectionImpl::Idle()
{
    if (mFSM != NULL)
    {
        if ((mFSM->GetConnInitFlags() & FrameworkParameters::OPTION_DIRTYSOCK_NO_AUTO_IDLE) == 0)
        {
            NetConnIdle();
        }

        mFSM->Update();
    }

    InternalIdle();
}
/// Switches the signed-in user the connection works for and tells the subsystems (not allowed once connected).
// 0x8329CCA8
void ConnectionImpl::SwitchActiveUserIndex(int index)
{
    // The user cannot change under a ready connection.
    if (GetStatus() != CONNECTION_READY)
    {
        if (mFSM != NULL && index != mFSM->GetActiveUserIndex())
        {
            mFSM->SetActiveUserIndex(index);

            // The subsystems follow the new user.
            mSubSystemDispatcher.Dispatch(&ConnSubSystemListener::OnSubSystemSwitchActiveUserIndex, index);
        }
    }
    else
    {
        FESL_VERIFY(false);
    }
}
// 0x8329CD98
int ConnectionImpl::GetActiveUserIndex() const
{
    if (mFSM == NULL)
        return 0;

    return mFSM->GetActiveUserIndex();
}

// 0x8329CDE8
ConnectionStatus ConnectionImpl::GetStatus() const
{
    return mFSM != NULL ? mFSM->GetConnectionStatus() : CONNECTION_NONE;
}
// 0x8329CE50
void ConnectionImpl::Connect(const ConnectionParameters *params)
{
    if (mFSM != NULL)
    {
        mFSM->GetData()->SetConnectionParameters(params);
        mFSM->GetCurrentState()->OnActionConnect();
    }
}
// 0x8329CED8
LANConnectionStatus ConnectionImpl::GetLANStatus() const
{
    return mFSM != NULL ? mFSM->GetLANConnectionStatus() : LAN_CONNECTION_NONE;
}

// 0x8329CF40
void ConnectionImpl::ConnectLAN(const char *name)
{
    if (mFSM != NULL)
    {
        mFSM->GetData()->SetLANName(name);
        mFSM->GetCurrentState()->OnActionLANConnect();
    }
}

// 0x8329CFC8
void ConnectionImpl::Authenticate()
{
    if (mFSM != NULL)
    {
        mFSM->GetCurrentState()->OnActionAuthenticate();
    }
}

// 0x8329D030
void ConnectionImpl::Disconnect(GoodbyeReason reason, const char *message)
{
    if (mFSM != NULL)
    {
        mFSM->Disconnect(ERR_OK, ConnError_None, reason, message);
    }
}
// 0x8329D088
void ConnectionImpl::Disconnect(int err, ConnErrorType errType, GoodbyeReason reason, const char *message)
{
    if (mFSM != NULL)
    {
        mFSM->Disconnect(err, errType, reason, message);
    }
}
// 0x8329D0E8
const char *ConnectionImpl::GetLkey() const
{
    if (mFSM != NULL)
    {
        return mFSM->GetLoginKey();
    }

    return NULL;
}
// 0x8329D138
const ConnectionParameters *ConnectionImpl::GetConnectionParameters() const
{
    return mFSM != NULL ? mFSM->GetData()->GetConnectionParameters() : NULL;
}
// 0x8329D1A0
const char *ConnectionImpl::GetLANName() const
{
    if (mFSM != NULL)
    {
        return mFSM->GetData()->GetLANName();
    }

    return NULL;
}
// 0x8329D1F0
const char *ConnectionImpl::GetMasterAccountLkey() const
{
    if (mFSM != NULL)
    {
        return mFSM->GetMasterAccountLkey();
    }

    return NULL;
}
/**
  \brief The server's time now: the local clock corrected by the difference CalculateTimeDifference measured.
*/
// 0x8329D240
const FeslDateTime *ConnectionImpl::GetServerTimeUTC()
{
    // The local clock, in seconds.
    __int64 curTime = Utilities::GetCurrentSeconds();

    // Corrected by how far the server's clock is ahead of the local one.
    curTime += mTimeDifference;

    mTimeServer.SetDate(curTime);

    return &mTimeServer;
}
/**
  \brief The server's time now in the local time zone (plus an hour during daylight saving time).
*/
// 0x8329D2B0
const FeslDateTime *ConnectionImpl::GetServerTimeLocalTZ()
{
    // The local clock, broken down as UTC and converted back as if it were local time.
    time_t curr = time(NULL);
    tm local = *gmtime(&curr);
    time_t utc = mktime(&local);
    double diff = difftime(utc, curr);

    // The local clock's offset from UTC (mktime took the UTC fields as local time).
    __int64 curTime = curr - (int)diff + mTimeDifference;


    if (local.tm_isdst != 0)
        curTime += 60 * 60;

    mTimeLocal.SetDate(curTime);

    return &mTimeLocal;
}

/// Remembers how far the server's clock (time, the server's time now) is ahead of the local one.
// 0x8329D4B0
void ConnectionImpl::CalculateTimeDifference(const FeslDateTime *time)
{
    FeslDateTime now;
    now.SetDate(Utilities::GetCurrentSeconds());
    mTimeDifference = time->ConvertToSeconds() - now.ConvertToSeconds();
}
/**
  \brief Remembers how far the server's clock is ahead of the local one, from the server's time now.
*/
// 0x8329D550
void ConnectionImpl::CalculateTimeDifference(const FeslDateMonth month, const char day, const short year, const char hour, const char min, const char sec)
{
    FeslDateTime time;
    time.SetDate(month, day, year, hour, min, sec);
    mTimeDifference = time.ConvertToSeconds() - Utilities::GetCurrentSeconds();
}

// 0x8329D610
const char *ConnectionImpl::GetLocale() const
{
    if (GetConnectionParameters() != NULL)
        return GetConnectionParameters()->GetLocale();
    return NULL;
}

// 0x8329D660
void ConnectionImpl::ProfileSelectedHandlingFinished()
{
    if (mFSM != NULL)
    {
        mFSM->GetCurrentState()->OnActionProfileSelectedHandlingFinished();
    }
}

// 0x8329D6C8
void ConnectionImpl::CreateAccount(const CreateAccountParameters *params)
{
    if (mFSM != NULL)
    {
        mFSM->GetCurrentState()->OnActionCreateUser(params);
    }
}

// 0x8329D738
void ConnectionImpl::PrepareForCreateAccount()
{
    if (mFSM != NULL)
    {
        mFSM->GetCurrentState()->OnActionBeginCreateUser();
    }
}
// 0x8329D7A0
void ConnectionImpl::LoginAccount(const char *name, const char *password, bool returnEncryptedInfo)
{
    if (mFSM != NULL)
    {
        mFSM->GetCurrentState()->OnActionLogin(name, password, NULL, returnEncryptedInfo);
    }
}

// 0x8329D820
void ConnectionImpl::LoginAccount(const char *encryptedLoginInfo)
{
    if (mFSM != NULL)
    {
        mFSM->GetCurrentState()->OnActionLogin(NULL, NULL, encryptedLoginInfo, false);
    }
}

// 0x8329D898
void ConnectionImpl::LoginSubAccount(const char *name)
{
    if (mFSM != NULL)
    {
        mFSM->GetCurrentState()->OnActionLoginSubAccount(name);
    }
}

// 0x8329D908
void ConnectionImpl::CreateSubAccount(const CreateSubAccountParameters *params)
{
    if (mFSM != NULL)
    {
        mFSM->GetCurrentState()->OnActionCreateSubAccount(params);
    }
}

// 0x8329D978
void ConnectionImpl::DisableSubAccount(const char *name)
{
    if (mFSM != NULL)
    {
        mFSM->GetCurrentState()->OnActionDisableSubAccount(name);
    }
}

// 0x8329D9E8
void ConnectionImpl::RepromptDisplay()
{
    if (mFSM != NULL)
    {
        mFSM->GetCurrentState()->OnActionReprompt();
    }
}

// 0x8329DA50
void ConnectionImpl::BackDisplay()
{
    if (mFSM != NULL)
    {
        mFSM->GetCurrentState()->OnActionNavigateBack();
    }
}

// 0x8329DAB8
void ConnectionImpl::CancelLoginToEA()
{
    if (mFSM != NULL)
    {
        mFSM->GetCurrentState()->OnActionCancelLoginToEA();
    }
}
/**
  \brief Starts DirtySock's network connection unless the title does it or it is open; NetConnStartup's result, or 0.
*/
// 0x8329DB20
int ConnectionImpl::NetStartupCommon(const char *options)
{
    // Only when the SDK runs DirtySock and the connection is not open yet.
    if ((GetFSM()->GetConnInitFlags() & FrameworkParameters::OPTION_DIRTYSOCK_NO_AUTO_INIT) == 0 && NetConnStatus('open', 0, NULL, 0) == 0)
    {
        return NetConnStartup(options);
    }

    return 0;
}
/// Shuts DirtySock's network connection down if the SDK started it and it is open.
// 0x8329DB98
void ConnectionImpl::NetShutdownCommon(int options)
{
    // Only when the SDK runs DirtySock and the connection is open.
    if ((GetFSM()->GetConnInitFlags() & FrameworkParameters::OPTION_DIRTYSOCK_NO_AUTO_INIT) == 0 && NetConnStatus('open', 0, NULL, 0) != 0)
    {
        NetConnShutdown(options);
    }
}

// 0x8329DC00
void ConnectionImpl::PostConnect()
{
    // Nothing to do on this platform.
}
// 0x8329DC20
void ConnectionImpl::PreDisconnect()
{
    // Nothing to do on this platform.
}

} // namespace Fesl
