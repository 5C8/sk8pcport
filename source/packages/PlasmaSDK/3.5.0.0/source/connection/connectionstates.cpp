// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The connection states every platform shares: connecting (LAN and FESL), login, account and sub-account creation
/// with the suggested names, the auxiliary connections and subsystems, idle, and disconnecting.

#include "fesl/internal/connection/connectionstates.h"
#include "netconn.h"
#include "fesl/error.h"
#include "fesl/feslgeneral.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/accountserviceinternal.h"
#include "fesl/internal/communicator/plasmausermanagerimpl.h"
#include "fesl/internal/connection/connectiondata.h"
#include "fesl/internal/connection/connectionimpl.h"
#include "fesl/internal/connection/connectionlists.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/threads.h"
#include <string.h>
namespace Fesl { namespace ConnectionStates {
// 0x8329F968
bool ConnState::SilentLoginFailed(int err)
{
    const ConnectionParameters *params = GetFSM()->GetData()->GetConnectionParameters();
    if (params->IsSilentLoginMode() && !GetFSM()->WasAuthenticateCalled())
    {
        if (params->IsLoginMode(ConnectionParameters::SILENT_LOGIN_NO_DISCONNECT))
        {
            GetFSM()->NonAuthIdle(err);
        }
        else
        {
            GetFSM()->ReportError(ConnError_ConnFail, CONN_ERR_SILENT_LOGIN_FAILED, 0);
        }
        return true;
    }

    return false;
}





// 0x8329FA40
void Init::OnEntry(const Fesl::FSM::StateParameters *params)
{
}
// 0x8329FA68
void Init::OnActionConnect()
{
    GetFSM()->NextState(CONNSID_Preconnect, NULL);
}
// 0x8329FAC0
void Init::OnActionLANConnect()
{
    GetFSM()->NextState(CONNSID_PreconnectLAN, NULL);
}



/// Runs the title's connect allocations, then the platform's DirtySock connect (with these parameters).
// 0x8329FB18
void Preconnect::OnEntry(const Fesl::FSM::StateParameters *params)
{
    static_cast<ServiceRegistrarImpl *>(GetServiceHubImpl()->GetTitleParameters()->GetServiceRegistrar())->ExecuteConnectAllocations();


    GetFSM()->NextState(CONNSID_DirtyConnect, params);
}
// 0x8329FBA8
void PreconnectLAN::OnEntry(const Fesl::FSM::StateParameters *params)
{
    static_cast<ServiceRegistrarImpl *>(GetServiceHubImpl()->GetTitleParameters()->GetServiceRegistrar())->ExecuteConnectAllocations();
    GetFSM()->NextState(CONNSID_DirtyConnectLAN, NULL);
}


/// Connects the subsystems for LAN play; once every one is connected (or has nothing to do) the LAN connection is
/// ready and Idle comes next. A failed subsystem fails the LAN connection.
// 0x8329FC38
void ConnectToLAN::OnEntry(const Fesl::FSM::StateParameters *)
{
    GetFSM()->SetLANConnectionStatus(LAN_CONNECTION_CONNECTING);

    // Connect the subsystems, then check them.

    ConnectionImpl::Instance()->GetSubSystemDispatcher()->Dispatch(&ConnSubSystemListener::OnSubSystemLANConnect);


    bool connectionComplete = true;
    Dispatcher<ConnSubSystemListener,8> *dispatcher = ConnectionImpl::Instance()->GetSubSystemDispatcher();
    for (unsigned int counter = 0; connectionComplete && counter < dispatcher->GetListenerCount(); ++counter)
    {
        ConnSubSystemListener *listener = dispatcher->GetListenerAtIndex(counter);
        ConnSubSystemState state = listener->GetLANSubSystemState();

        if (state == SUBSYSTEM_STATE_ERROR)
        {
            // That subsystem's error is the LAN connection's.

            GetFSM()->ReportError(ConnError_LANConnFail, listener->GetLANSubSystemError(), 0);
            return;
        }
        else
        {
            // Not connected yet: wait (the loop stops).
            connectionComplete = (state == SUBSYSTEM_STATE_NULL || state == SUBSYSTEM_STATE_CONNECTED);
        }
    }


    if (connectionComplete)
    {
        GetFSM()->SetLANConnectionStatus(LAN_CONNECTION_READY);

        GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionLANReady);

        GetFSM()->NextState(CONNSID_Idle, NULL);
    }
}



// 0x8329FE10
ConnectToFesl::ConnectToFesl(Fesl::ConnectionFSM *fsm) : ConnState(fsm, 0)
{
}
/// Opens the FESL connection; the state machine follows the FESL connection's state changes (ConnectionFSM is a
/// listener of the transactor's state machine).
// 0x8329FE60
void ConnectToFesl::OnEntry(const Fesl::FSM::StateParameters *)
{
    GetFSM()->SetConnectionStatus(CONNECTION_CONNECTING);

    // The FSM listens to the FESL connection's state machine.

    GetServiceHubImpl()->GetFeslConnTransactorImpl()->GetStateMachine()->AddListener(GetFSM(), GetServiceHubImpl()->GetFeslConnTransactorImpl());




    GetServiceHubImpl()->FeslConnect();
}

/// Connected to FESL: the connection's post-connect work, then the login.
// 0x8329FF28
void ConnectToFesl::OnActionConnectReady()
{
    ConnectionImpl::Instance()->PostConnect();
    GetFSM()->NextState(CONNSID_PromptLogin, NULL);
}





// 0x8329FFA8
PromptLogin::PromptLogin(Fesl::ConnectionFSM *fsm) : ConnState(fsm, 0), mLoginTxnRequest(0)
{
}
/// Logs in with the persisted login info when there is one (unless Authenticate was called); a silent login without it
/// fails; otherwise logs in with the given name and password, or has the title show the login display.
// 0x832A0008
void PromptLogin::OnEntry(const Fesl::FSM::StateParameters *params)
{
    mLoginTxnRequest = 0;

    const ConnectionParameters *connParams = GetFSM()->GetData()->GetConnectionParameters();

    if (!GetFSM()->WasAuthenticateCalled())
    {
        // A login from an earlier session.

        const char *encryptedLoginInfo = connParams->GetPersistedLoginInfo()->GetEncryptedLoginInfo();
        if (encryptedLoginInfo[0] != '\0')
        {
            Login(NULL, NULL, encryptedLoginInfo, true);
            return;
        }
        else if (connParams->IsSilentLoginMode())
        {
            SilentLoginFailed(CONN_ERR_SILENT_LOGIN_FAILED);
            return;
        }
    }


    if (params == NULL)
    {
        GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisplayLoginAccount);
    }
    else
    {
        const PromptLoginParams *loginParams = PromptLoginParams::Cast(params);
        Login(loginParams->mName, loginParams->mPassword, NULL, loginParams->mReturnEncryptedInfo);
    }
}


enum { kAccountTxnTimeoutMillis = 20000, kTOSTimeoutMillis = 30000 }; // timeouts (names guessed)
// 0x832A0140
void PromptLogin::OnActionLogin(const char *name, const char *password, const char *encryptedInfo, bool returnEncryptedInfo)
{
    Login(name, password, encryptedInfo, returnEncryptedInfo);
}
/// Sends the login (with the encrypted login info when there is one, else name and password) unless one is on its way;
/// OnLoginCb gets the answer.
// 0x832A0188
void PromptLogin::Login(const char *name, const char *password, const char *encryptedInfo, bool returnEncryptedInfo)
{
    if (mLoginTxnRequest == 0)
    {
        Utilities::StringCopy(mLoginName, sizeof(mLoginName), name);

        char txnBuf[1024];
        Transaction txn(txnBuf, sizeof(txnBuf));

        bool encryptedLogin = encryptedInfo != NULL;

        if (encryptedLogin)
        {
            // The persisted login: no name or password.




            GetServiceHubImpl()->GetAccountServiceInternal()->Login(&txn, NULL, NULL, returnEncryptedInfo, encryptedInfo);
        }
        else
        {
            // Name and password.




            GetServiceHubImpl()->GetAccountServiceInternal()->Login(&txn, name, password, returnEncryptedInfo, NULL);
        }

        GetServiceHubImpl()->GetAccountService()->GetTransactor()->Nonblock(&txn, this, &PromptLogin::OnLoginCb, NULL, kAccountTxnTimeoutMillis);
        mLoginTxnRequest = txn.GetId();
    }
}



// 0x832A0350
void PromptLogin::OnActionReprompt()
{
    GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisplayLoginAccount);
}

// 0x832A0398
void PromptLogin::OnActionBeginCreateUser()
{
    GetFSM()->NextState(CONNSID_PrepareForCreateAccount, NULL);
}
/// The login answer: the master Plasma user, then the auxiliary connections or the sub-account login; rejected
/// fields go to the listeners; other errors are reported (unless the login was silent).
// 0x832A03F0
void PromptLogin::OnLoginCb(Fesl::Transaction *res, void *)
{
    AllocNamePusher tempMemPusher("PromptLogin::OnLoginCb");

    mLoginTxnRequest = 0;

    const ConnectionParameters *params = GetFSM()->GetData()->GetConnectionParameters();

    if (res->GetErrorCode() == 0)
    {
        AccountLoginResult loginRes(res);
        GetFSM()->GetData()->SetEncryptedLoginInfo(loginRes.GetEncryptedInfo());
        PlasmaUserManagerImpl *userMgrImpl = static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager());
        userMgrImpl->CreateUser(PLASMA_USER_SOURCE_LOCAL_MASTER, loginRes.GetDisplayName(), loginRes.GetUserId());
        GetFSM()->SetMasterAccountData(loginRes);
        Utilities::StringCopy(mLoginName, sizeof(mLoginName), loginRes.GetDisplayName());

        // No sub-accounts: the master account is the user.

        if (params->IsIgnoreSubAccount())
        {
            GetFSM()->LoginPlasmaUser(loginRes.GetLkey(), mLoginName, loginRes.GetUserId());
            GetFSM()->NextState(CONNSID_MakeAuxiliaryConnections, NULL);
            return;
        }

        // The sub-account of the persisted login, unless Authenticate was called.

        if (!GetFSM()->WasAuthenticateCalled())
        {
            const char *subAccountName = params->GetPersistedLoginInfo()->GetSubAccountName();
            if (subAccountName[0] != '\0')
            {
                PromptLoginSubAccountParams loginParams(PromptLoginSubAccountParams::LOGIN_SUBACCOUNT);



                Utilities::StringCopy(loginParams.mName, sizeof(loginParams.mName), params->GetPersistedLoginInfo()->GetSubAccountName());

                GetFSM()->NextState(CONNSID_PromptLoginSubAccount, &loginParams);
                return;
            }
            else if (params->IsSilentLoginMode())
            {
                // A silent login has nobody to pick a sub-account.
                SilentLoginFailed(CONN_ERR_SILENT_LOGIN_FAILED);
                return;
            }
        }

        // The title lets the user pick the sub-account.
        GetFSM()->NextState(CONNSID_PromptLoginSubAccount, NULL);
    }
    else
    {
        if (SilentLoginFailed(res->GetErrorCode()))
        {
            return;
        }
        else if (res->GetErrorCode() == ERR_INVALID_PARAMS)
        {
            // The rejected fields with their codes, for the listeners (the names copied, since the response goes away).

            AccountValidationErrorResponse validationRes(res);
            char buf[128];
            const int MAX_VALIDATION_ERRORS = 32;
            NameValuePair<int> validationErrors[MAX_VALIDATION_ERRORS];
            char *fieldNames[MAX_VALIDATION_ERRORS];

            int numValidationErrors = 0, validationCode = 0;
            while (validationRes.GetNextFieldValidationError(buf, validationCode, sizeof(buf)))
            {

                fieldNames[numValidationErrors] = (char *)AllocatorImpl::InternalInstance()->Alloc(strlen(buf) + 1, ALLOCATION_TYPE_TEMPORARY_USE);

                strcpy(fieldNames[numValidationErrors], buf);
                validationErrors[numValidationErrors].SetName(fieldNames[numValidationErrors]);
                validationErrors[numValidationErrors].SetValue(validationCode);
                ++numValidationErrors;
                if (numValidationErrors >= MAX_VALIDATION_ERRORS)
                {
                    break;
                }
            }

            // Report the error first, then hand the fields to the listeners.
            GetFSM()->ReportError(ConnError_Custom, res->GetErrorCode(), 0);



            GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionLoginAccountError, res->GetErrorCode(), numValidationErrors, (const NameValuePair<int> *)validationErrors);


            for (int i = 0; i < numValidationErrors; ++i)
            {
                AllocatorImpl::InternalInstance()->Free(fieldNames[i], ALLOCATION_TYPE_TEMPORARY_USE);
            }
        }
        else
        {

            GetFSM()->ReportError(ConnError_LoginAccount, res->GetErrorCode(), 0);
        }
    }
}






// 0x832A08F0
PrepareForCreate::PrepareForCreate(Fesl::ConnectionFSM *fsm, bool getCountryList, bool disconnectOnBack) : ConnState(fsm, 0), mGetCountryList(getCountryList), mDisconnectOnBack(disconnectOnBack)
{
}
// 0x832A0960
PrepareForCreate::~PrepareForCreate()
{
}
// 0x832A0998
void PrepareForCreate::OnEntry(const Fesl::FSM::StateParameters *params)
{
    if (GetFSM()->GetData()->GetConnectionParameters()->IsDebugNoTOSOnAccountCreate())
    {

        GetFSM()->NextState(CONNSID_PromptCreateUser, NULL);
        return;
    }
    else
    {
        if (mGetCountryList)
            GetCountryList();
        else
            GetTOS();
    }
}
// 0x832A0A40
void PrepareForCreate::OnExit(int nextStateId)
{
    if (nextStateId != CONNSID_PromptCreateUser)
    {

        GetFSM()->GetData()->GetCreateAccountCountryList()->Free();
        GetFSM()->GetData()->FreeTOSBuffer();
    }
}
/// Back out: disconnects and reconnects to the internet (through the sign-in UI), or goes back to the login.
// 0x832A0A98
void PrepareForCreate::OnActionNavigateBack()
{
    if (mDisconnectOnBack)
    {

        DisconnectFromFeslParams params(ConnError_None, 0, DisconnectFromFeslParams::ReconnectInternet, true);
        GetFSM()->NextState(CONNSID_DisconnectFromFesl, &params);
    }
    else
    {
        GetFSM()->NextState(CONNSID_PromptLogin, NULL);
    }
}
// 0x832A0B68
void PrepareForCreate::OnActionReprompt()
{

    if (mGetCountryList)
        GetCountryList();
    else
        GetTOS();
}
// 0x832A0BB0
void PrepareForCreate::GetCountryList()
{
    char buf1[1024];



    Transaction ft1(buf1, sizeof(buf1));

    GetServiceHubImpl()->GetAccountServiceInternal()->GetCountryList(&ft1);
    GetServiceHubImpl()->GetAccountService()->GetTransactor()->Nonblock(&ft1, this, &PrepareForCreate::OnCountryListCb, NULL, DEFAULT_TIMEOUT);
}
/// Keeps the country list in the connection data (counted first, then copied), then asks for the Terms of Service.
// 0x832A0CC0
void PrepareForCreate::OnCountryListCb(Fesl::Transaction *res, void *autoCreate)
{
    if (res->GetErrorCode() == 0)
    {
        AccountGetCountryListResult listResult(res);
        AccountCountryListItem item;




        int numCountries = 0;

        while (listResult.GetNextCountryListItem(&item))
            ++numCountries;


        CreateAccountCountryListImpl *list = GetFSM()->GetData()->GetCreateAccountCountryList();
        list->Allocate(numCountries);

        listResult.Reset();
        while (listResult.GetNextCountryListItem(&item))
        {
            list->Add(&item);
        }


        GetTOS();
    }
    else
    {

        GetFSM()->ReportError(ConnError_PrepareForCreateAccount, res->GetErrorCode(), 0);
    }
}
// 0x832A0DF0
void PrepareForCreate::GetTOS()
{
    char buf1[1024];
    Transaction ft1(buf1, sizeof(buf1));

    GetServiceHubImpl()->GetAccountService()->GetTermsOfService(&ft1, NULL);



    GetServiceHubImpl()->GetAccountService()->GetTransactor()->Nonblock(&ft1, this, &PrepareForCreate::OnTOSCb, NULL, kTOSTimeoutMillis);
}
/// Keeps the Terms of Service in the connection data, then goes on to the account creation.
// 0x832A0F20
void PrepareForCreate::OnTOSCb(Fesl::Transaction *res, void *autoCreate)
{
    if (res->GetErrorCode() == 0)
    {
        AccountGetTermsOfServiceResult tos(res);
        int tosSize = tos.GetTosSize();

        char *tosText = GetFSM()->GetData()->AllocateTOSBuffer(tosSize);
        if (tosText != NULL)
        {
            tos.GetTos(tosText, tosSize);
        }

        GetFSM()->NextState(CONNSID_PromptCreateUser, NULL);
    }

    else
    {

        GetFSM()->ReportError(ConnError_PrepareForCreateAccount, res->GetErrorCode(), 0);
    }
}







// 0x832A1038
PromptCreateUser::PromptCreateUser(Fesl::ConnectionFSM *fsm) : ConnState(fsm, 0), mCreateUserTxnId(0)
{
}
// 0x832A10A0
PromptCreateUser::~PromptCreateUser()
{
}

/// Creates the account with the given parameters, or has the title show the account creation (Terms of Service and
/// countries).
// 0x832A10E8
void PromptCreateUser::OnEntry(const Fesl::FSM::StateParameters *params)
{
    if (params != NULL)
    {

        CreateUser(&PromptCreateAccountParams::Cast(params)->mParams);
    }
    else
    {
        CreateAccountCountryList *list = GetFSM()->GetData()->GetCreateAccountCountryList();


        GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisplayCreateAccount, (const char *)GetFSM()->GetData()->GetTOSBuffer(), (const CreateAccountCountryList *)list);
    }

}

// 0x832A1188
void PromptCreateUser::OnActionCreateUser(const Fesl::CreateAccountParameters *params)
{
    CreateUser(params);
}

// 0x832A11B8
void PromptCreateUser::OnActionNavigateBack()
{
    GetFSM()->NextState(CONNSID_PromptLogin, NULL);
}

// 0x832A1210
void PromptCreateUser::OnActionReprompt()
{



    GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisplayCreateAccount, (const char *)GetFSM()->GetData()->GetTOSBuffer(), (const CreateAccountCountryList *)GetFSM()->GetData()->GetCreateAccountCountryList());
}
/// Sends the account creation unless one is on its way (OnCreateUserCb gets the answer).
// 0x832A1278
void PromptCreateUser::CreateUser(const Fesl::CreateAccountParameters *acctParams)
{
    if (mCreateUserTxnId == 0)
    {
        char buf1[1024];

        Transaction ft1(buf1, sizeof(buf1));



        if (acctParams != &mStoredParams)
        {
            mStoredParams = *acctParams;
        }

        // Name, password, e-mail, birth date, zip code, country, parent's e-mail and the e-mail choices.





        GetServiceHubImpl()->GetAccountServiceInternal()->AddAccount(&ft1, acctParams->GetName(), acctParams->GetPassword(), acctParams->GetEmail(), acctParams->GetBirthDate().GetDay(), acctParams->GetBirthDate().GetMonth(), acctParams->GetBirthDate().GetYear(), acctParams->GetZipCode(), acctParams->GetISOCountryCode(), acctParams->GetParentalEmail(), acctParams->IsEAEmailAllowed(), acctParams->IsThirdPartyEmailAllowed());
        GetServiceHubImpl()->GetAccountService()->GetTransactor()->Nonblock(&ft1, this, &PromptCreateUser::OnCreateUserCb, NULL, kAccountTxnTimeoutMillis);
        mCreateUserTxnId = ft1.GetId();
    }
}
/// Creation answer: log in; a taken name: suggested names; rejected fields to the listeners.
// 0x832A14B0
void PromptCreateUser::OnCreateUserCb(Fesl::Transaction *res, void *)
{
    AllocNamePusher tempMemPusher("PromptCreateUser::OnCreateUserCb");

    mCreateUserTxnId = 0;

    int errCode = res->GetErrorCode();
    if (errCode == 0)
    {
        // Created: log in with it.



        PromptLoginParams loginParams(mStoredParams.GetName(), mStoredParams.GetPassword(), NULL, false);

        GetFSM()->NextState(CONNSID_PromptLogin, &loginParams);

    }
    else if (errCode == ACCOUNT_ERR_NAME_ALREADY_IN_USE && mStoredParams.IsSuggestedNamesSpecified())
    {
        // The name is taken: offer others.

        PromptSuggestedAccountNamesParams params(&mStoredParams);

        GetFSM()->NextState(CONNSID_PromptSuggestedAccountNames, &params);
    }
    else if (errCode == ERR_INVALID_PARAMS)
    {
        // The rejected fields with their codes, for the listeners (the names copied, since the response goes away).
        AccountValidationErrorResponse validationRes(res);
        char buf[128];
        const int MAX_VALIDATION_ERRORS = 32;

        NameValuePair<int> validationErrors[MAX_VALIDATION_ERRORS];
        char *fieldNames[MAX_VALIDATION_ERRORS];

        int numValidationErrors = 0, validationCode = 0;
        while (validationRes.GetNextFieldValidationError(buf, validationCode, sizeof(buf)))
        {
            fieldNames[numValidationErrors] = (char *)AllocatorImpl::InternalInstance()->Alloc(strlen(buf) + 1, ALLOCATION_TYPE_TEMPORARY_USE);
            strcpy(fieldNames[numValidationErrors], buf);
            validationErrors[numValidationErrors].SetName(fieldNames[numValidationErrors]);
            validationErrors[numValidationErrors].SetValue(validationCode);
            ++numValidationErrors;
            if (numValidationErrors >= MAX_VALIDATION_ERRORS)
            {
                break;
            }
        }
        GetFSM()->ReportError(ConnError_Custom, errCode, 0);



        GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionCreateAccountError, errCode, numValidationErrors, (const NameValuePair<int> *)validationErrors);


        for (int i = 0; i < numValidationErrors; ++i)
        {
            AllocatorImpl::InternalInstance()->Free(fieldNames[i], ALLOCATION_TYPE_TEMPORARY_USE);
        }
    }
    else
    {
        GetFSM()->ReportError(ConnError_CreateAccount, errCode, 0);
    }

}
/// Frees the country list and the Terms of Service, unless the suggested names (which come back here) are next.
// 0x832A17E0
void PromptCreateUser::OnExit(int nextStateId)
{
    if (nextStateId != CONNSID_PromptSuggestedAccountNames)
    {
        GetFSM()->GetData()->GetCreateAccountCountryList()->Free();
        GetFSM()->GetData()->FreeTOSBuffer();
    }
}







// 0x832A1838
PromptSuggestedAccountNames::PromptSuggestedAccountNames(Fesl::ConnectionFSM *fsm) : ConnState(fsm, 0), mStoredParams(NULL), mSuggestNamesTxnId(0)
{
}

// 0x832A18A0
PromptSuggestedAccountNames::~PromptSuggestedAccountNames()
{
    if (mStoredParams != NULL)
    {
        mStoredParams->~CreateAccountParameters();
        AllocatorImpl::InternalInstance()->Free(mStoredParams, ALLOCATION_TYPE_DEFAULT);
    }
}
/// Keeps the parameters and asks for names like the one taken (OnNameQueryCb gets them).
// 0x832A1930
void PromptSuggestedAccountNames::OnEntry(const Fesl::FSM::StateParameters *params)
{
    AllocNamePusher tempMemPusher("PromptSuggestedAccountNames::OnEntry");


    const CreateAccountParameters *acctParams = &PromptSuggestedAccountNamesParams::Cast(params)->mParams;


    mStoredParams = (CreateAccountParameters *)AllocatorImpl::InternalInstance()->Alloc(sizeof(CreateAccountParameters), ALLOCATION_TYPE_DEFAULT);
    new (mStoredParams) CreateAccountParameters;
    *mStoredParams = *acctParams;

    char buf1[1024];

    Transaction ft1(buf1, sizeof(buf1));


    GetServiceHubImpl()->GetAccountServiceInternal()->SuggestScreenNames(&ft1, acctParams->GetName(), acctParams->GetSuggestNameKeywords(), acctParams->GetNumSuggestedNameKeywords(), MAX_SUGGESTED_NAMES);
    GetServiceHubImpl()->GetAccountService()->GetTransactor()->Nonblock(&ft1, this, &PromptSuggestedAccountNames::OnNameQueryCb, NULL, DEFAULT_TIMEOUT);
    mSuggestNamesTxnId = ft1.GetId();
}
/// Frees the copy of the account parameters and the suggested names.
// 0x832A1B28
void PromptSuggestedAccountNames::OnExit(int nextStateId)
{
    if (mStoredParams != NULL)
    {

        mStoredParams->~CreateAccountParameters();
        AllocatorImpl::InternalInstance()->Free(mStoredParams, ALLOCATION_TYPE_DEFAULT);
        mStoredParams = NULL;
    }


    GetFSM()->GetData()->GetCreateAccountSuggestedNameList()->Free();
}
/// Creates the account with the name picked (once the suggestions are in).
// 0x832A1BC8
void PromptSuggestedAccountNames::OnActionCreateUser(const Fesl::CreateAccountParameters *params)
{
    if (mSuggestNamesTxnId == 0)
    {
        PromptCreateAccountParams accountParams(params);
        GetFSM()->NextState(CONNSID_PromptCreateUser, &accountParams);
    }
}

// 0x832A1C68
void PromptSuggestedAccountNames::OnActionReprompt()
{


    GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisplaySuggestedAccountNames, (const CreateAccountSuggestedNameList *)GetFSM()->GetData()->GetCreateAccountSuggestedNameList(), mStoredParams);
}

// 0x832A1CC0
void PromptSuggestedAccountNames::OnActionNavigateBack()
{
    GetFSM()->NextState(CONNSID_PromptCreateUser, NULL);
}
/// Keeps the suggested names in the connection data and has the title show them.
// 0x832A1D18
void PromptSuggestedAccountNames::OnNameQueryCb(Fesl::Transaction *res, void *)
{
    mSuggestNamesTxnId = 0;
    if (res->GetErrorCode() == 0)
    {
        AccountSuggestScreenNamesResult namesList(res);


        CreateAccountSuggestedNameListImpl *list = GetFSM()->GetData()->GetCreateAccountSuggestedNameList();
        list->Allocate(MAX_SUGGESTED_NAMES);

        char name[256];
        while (namesList.GetNextSuggestion(name, sizeof(name)))
        {
            plasma_eastl::basic_string<char> nameString(name);
            list->Add(&nameString);
        }


        GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisplaySuggestedAccountNames, (const CreateAccountSuggestedNameList *)list, mStoredParams);

    }
    else
    {

        GetFSM()->ReportError(ConnError_CreateAccount, res->GetErrorCode(), 0);
    }
}











// 0x832A1E60
PromptLoginSubAccount::PromptLoginSubAccount(Fesl::ConnectionFSM *fsm) : ConnState(fsm, 0), mStoredParams(NULL), mLoginTxnId(0), mCreateTxnId(0), mDisableTxnId(0)
{
    mLoginName[0] = '\0';
}
// 0x832A1EF0
PromptLoginSubAccount::~PromptLoginSubAccount()
{
    if (mStoredParams != NULL)
    {
        mStoredParams->~CreateSubAccountParameters();
        AllocatorImpl::InternalInstance()->Free(mStoredParams, ALLOCATION_TYPE_DEFAULT);
    }
}
// 0x832A1F80
void PromptLoginSubAccount::OnEntry(const Fesl::FSM::StateParameters *params)
{


    const PromptLoginSubAccountParams *loginParams = PromptLoginSubAccountParams::Cast(params);

    PromptLoginSubAccountParams::Task task = loginParams != NULL ? loginParams->mTask : PromptLoginSubAccountParams::DISPLAY_SUBACCOUNTS;
    mLoginName[0] = '\0';

    switch (task)
    {
        case PromptLoginSubAccountParams::DISPLAY_SUBACCOUNTS:
        {
            // The list comes to OnSubAccountEnumCb.
            char buf1[128];
            Transaction ft1(buf1, sizeof(buf1));

            GetServiceHubImpl()->GetAccountServiceInternal()->GetSubAccounts(&ft1);
            GetServiceHubImpl()->GetAccountService()->GetTransactor()->Nonblock(&ft1, this, &PromptLoginSubAccount::OnSubAccountEnumCb, NULL, DEFAULT_TIMEOUT);
            break;
        }

        case PromptLoginSubAccountParams::CREATE_SUBACCOUNT:
            CreateSubAccount(&loginParams->mCreateParams);
            break;

        case PromptLoginSubAccountParams::LOGIN_SUBACCOUNT:
            LoginSubAccount(loginParams->mName);
            break;

        default:

            FESL_VERIFY(0 && "Unimplemented task for PromptLoginSubAccount");
    }

}
/// Frees the copy of the sub-account parameters and the sub-account list.
// 0x832A2188
void PromptLoginSubAccount::OnExit(int nextStateId)
{
    if (mStoredParams != NULL)
    {

        mStoredParams->~CreateSubAccountParameters();
        AllocatorImpl::InternalInstance()->Free(mStoredParams, ALLOCATION_TYPE_DEFAULT);
        mStoredParams = NULL;
    }


    GetFSM()->GetData()->GetSubAccountList()->Free();
}

// 0x832A2228
void PromptLoginSubAccount::OnActionCreateSubAccount(const Fesl::CreateSubAccountParameters *params)
{
    if (mCreateTxnId == 0)
    {
        CreateSubAccount(params);
    }
}
/// Sends the sub-account creation, keeping the parameters (OnSubAccountCreateCb answers).
// 0x832A2268
void PromptLoginSubAccount::CreateSubAccount(const Fesl::CreateSubAccountParameters *params)
{
    AllocNamePusher tempMemPusher("PromptLoginSubAccount::CreateSubAccount");

    char buf1[128];
    Transaction ft1(buf1, sizeof(buf1));


    mStoredParams = (CreateSubAccountParameters *)AllocatorImpl::InternalInstance()->Alloc(sizeof(CreateSubAccountParameters), ALLOCATION_TYPE_DEFAULT);
    new (mStoredParams) CreateSubAccountParameters;
    *mStoredParams = *params;

    GetServiceHubImpl()->GetAccountServiceInternal()->AddSubAccount(&ft1, params->GetName());
    GetServiceHubImpl()->GetAccountService()->GetTransactor()->Nonblock(&ft1, this, &PromptLoginSubAccount::OnSubAccountCreateCb, NULL, DEFAULT_TIMEOUT);
    mCreateTxnId = ft1.GetId();
}

// 0x832A2428
void PromptLoginSubAccount::OnActionLoginSubAccount(const char *name)
{
    LoginSubAccount(name);
}
/// Sends the sub-account login unless one is on its way (OnSubAccountLoginCb gets the answer).
// 0x832A2458
void PromptLoginSubAccount::LoginSubAccount(const char *name)
{
    if (mLoginTxnId == 0)
    {
        Utilities::StringCopy(mLoginName, sizeof(mLoginName), name);

        char buf1[256];
        Transaction ft1(buf1, sizeof(buf1));
        GetServiceHubImpl()->GetAccountServiceInternal()->LoginSubAccount(&ft1, name);
        GetServiceHubImpl()->GetAccountService()->GetTransactor()->Nonblock(&ft1, this, &PromptLoginSubAccount::OnSubAccountLoginCb, NULL, DEFAULT_TIMEOUT);
        mLoginTxnId = ft1.GetId();
    }
}
/// Sends the disabling of a sub-account unless one is on its way (OnSubAccountDisableCb gets the answer).
// 0x832A25A8
void PromptLoginSubAccount::OnActionDisableSubAccount(const char *name)
{
    if (mDisableTxnId == 0)
    {
        char buf1[256];
        Transaction ft1(buf1, sizeof(buf1));
        GetServiceHubImpl()->GetAccountServiceInternal()->DisableSubAccount(&ft1, name);
        GetServiceHubImpl()->GetAccountService()->GetTransactor()->Nonblock(&ft1, this, &PromptLoginSubAccount::OnSubAccountDisableCb, NULL, DEFAULT_TIMEOUT);
        mDisableTxnId = ft1.GetId();
    }
}

// 0x832A26E0
void PromptLoginSubAccount::OnActionNavigateBack()
{
    GetFSM()->NextState(CONNSID_PromptLogin, NULL);
}

// 0x832A2738
void PromptLoginSubAccount::OnActionReprompt()
{

    GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisplaySubAccounts, (const SubAccountList *)GetFSM()->GetData()->GetSubAccountList());
}
/// Keeps the sub-account names (none on an error) and has the title show them.
// 0x832A27A0
void PromptLoginSubAccount::OnSubAccountEnumCb(Fesl::Transaction *res, void *)
{
    AccountGetSubAccountsResult enumRes(res);

    SubAccountListImpl *list = GetFSM()->GetData()->GetSubAccountList();

    int err = res->GetErrorCode();
    if (err != 0)
    {
        Debug::Instance()->Logf(128, "ConnMgr: Error enumerating subaccounts (%d)\n", err);
        list->Free();
    }
    else
    {
        char name[256];
        int size = 0;
        while (enumRes.GetNextSubAccount(name, sizeof(name)))
        {
            ++size;
        }
        list->Allocate(size);
        enumRes.Reset();
        while (enumRes.GetNextSubAccount(name, sizeof(name)))
        {
            plasma_eastl::basic_string<char> nameString(name);
            list->Add(&nameString);
        }
    }


    GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisplaySubAccounts, (const SubAccountList *)list);
}
/// Sub-account login answer: the Plasma user, then the auxiliary connections; errors reported.
// 0x832A2948
void PromptLoginSubAccount::OnSubAccountLoginCb(Fesl::Transaction *res, void *)
{
    mLoginTxnId = 0;

    int err = res->GetErrorCode();
    if (err == 0)
    {
        AccountLoginSubAccountResult loginRes(res);

        GetFSM()->GetData()->SetAuthenticatedSubAccountName(mLoginName);
        GetFSM()->LoginPlasmaUser(loginRes.GetLkey(), mLoginName, loginRes.GetUserId());
        GetFSM()->NextState(CONNSID_MakeAuxiliaryConnections, NULL);
    }
    else
    {
        if (SilentLoginFailed(res->GetErrorCode()))
        {
            return;
        }
        else
        {
            GetFSM()->ReportError(ConnError_LoginSubAccount, err, 0);
        }
    }
}
/// The answer to the disabling: back to the sub-account list, or the error.
// 0x832A2A90
void PromptLoginSubAccount::OnSubAccountDisableCb(Fesl::Transaction *res, void *)
{
    mDisableTxnId = 0;

    int err = res->GetErrorCode();
    if (err == 0)
    {
        GetFSM()->NextState(CONNSID_PromptLoginSubAccount, NULL);
    }
    else
    {
        GetFSM()->ReportError(ConnError_DisableSubAccount, err, 0);
    }
}
/// Sub-account creation answer: back to the list; a taken name: suggested names; errors reported.
// 0x832A2B40
void PromptLoginSubAccount::OnSubAccountCreateCb(Fesl::Transaction *res, void *)
{
    mCreateTxnId = 0;

    int err = res->GetErrorCode();
    if (err == 0)
    {
        GetFSM()->NextState(CONNSID_PromptLoginSubAccount, NULL);
    }
    else if (err == ACCOUNT_ERR_NAME_ALREADY_IN_USE && mStoredParams->IsSuggestedNamesSpecified())
    {


        PromptSuggestedSubAccountNamesParams params(mStoredParams);

        GetFSM()->NextState(CONNSID_PromptSuggestedSubAccountNames, &params);
    }
    else
    {

        GetFSM()->ReportError(ConnError_CreateSubAccount, err, 0);
    }

}






// 0x832A2C78
PromptSuggestedSubAccountNames::PromptSuggestedSubAccountNames(Fesl::ConnectionFSM *fsm) : ConnState(fsm, 0), mStoredParams(NULL), mSuggestNamesTxnId(0)
{
}

// 0x832A2CE0
PromptSuggestedSubAccountNames::~PromptSuggestedSubAccountNames()
{
    if (mStoredParams != NULL)
    {
        mStoredParams->~CreateSubAccountParameters();
        AllocatorImpl::InternalInstance()->Free(mStoredParams, ALLOCATION_TYPE_DEFAULT);
    }
}
/// Keeps the sub-account parameters and asks for names like the one taken (OnNameQueryCb).
// 0x832A2D70
void PromptSuggestedSubAccountNames::OnEntry(const Fesl::FSM::StateParameters *params)
{
    AllocNamePusher tempMemPusher("PromptSuggestedSubAccountNames::OnEntry");



    const CreateSubAccountParameters *acctParams = &PromptSuggestedSubAccountNamesParams::Cast(params)->mParams;


    mStoredParams = (CreateSubAccountParameters *)AllocatorImpl::InternalInstance()->Alloc(sizeof(CreateSubAccountParameters), ALLOCATION_TYPE_DEFAULT);
    new (mStoredParams) CreateSubAccountParameters;
    *mStoredParams = *acctParams;

    char buf1[1024];

    Transaction ft1(buf1, sizeof(buf1));


    GetServiceHubImpl()->GetAccountServiceInternal()->SuggestSubScreenNames(&ft1, acctParams->GetName(), acctParams->GetSuggestNameKeywords(), acctParams->GetNumSuggestedNameKeywords(), MAX_SUGGESTED_NAMES);

    GetServiceHubImpl()->GetAccountService()->GetTransactor()->Nonblock(&ft1, this, &PromptSuggestedSubAccountNames::OnNameQueryCb, NULL, DEFAULT_TIMEOUT);
    mSuggestNamesTxnId = ft1.GetId();
}
/// Frees the copy of the sub-account parameters and the suggested sub-account names.
// 0x832A2F68
void PromptSuggestedSubAccountNames::OnExit(int nextStateId)
{
    if (mStoredParams != NULL)
    {

        mStoredParams->~CreateSubAccountParameters();
        AllocatorImpl::InternalInstance()->Free(mStoredParams, ALLOCATION_TYPE_DEFAULT);
        mStoredParams = NULL;
    }


    GetFSM()->GetData()->GetCreateSubAccountSuggestedNameList()->Free();
}
/// Creates the sub-account with the name picked (once the suggestions are in), through PromptLoginSubAccount.
// 0x832A3008
void PromptSuggestedSubAccountNames::OnActionCreateSubAccount(const Fesl::CreateSubAccountParameters *params)
{
    if (mSuggestNamesTxnId == 0)
    {
        PromptLoginSubAccountParams loginParams(PromptLoginSubAccountParams::CREATE_SUBACCOUNT);
        loginParams.mCreateParams = *params;
        GetFSM()->NextState(CONNSID_PromptLoginSubAccount, &loginParams);
    }
}
// 0x832A30B8
void PromptSuggestedSubAccountNames::OnActionReprompt()
{


    GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisplaySuggestedSubAccountNames, (const CreateAccountSuggestedNameList *)GetFSM()->GetData()->GetCreateSubAccountSuggestedNameList(), (CreateAccountParameters *)mStoredParams);
}

// 0x832A3110
void PromptSuggestedSubAccountNames::OnActionNavigateBack()
{
    GetFSM()->NextState(CONNSID_PromptLoginSubAccount, NULL);
}
/// Shows the suggested names (kept, as in the binary, in the account creation's name list).
// 0x832A3168
void PromptSuggestedSubAccountNames::OnNameQueryCb(Fesl::Transaction *res, void *)
{
    mSuggestNamesTxnId = 0;
    if (res->GetErrorCode() == 0)
    {
        AccountSuggestSubScreenNamesResult namesList(res);


        CreateAccountSuggestedNameListImpl *list = GetFSM()->GetData()->GetCreateAccountSuggestedNameList();
        list->Allocate(MAX_SUGGESTED_NAMES);

        char name[256];
        while (namesList.GetNextSuggestion(name, sizeof(name)))
        {
            plasma_eastl::basic_string<char> nameString(name);
            list->Add(&nameString);
        }



        GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisplaySuggestedSubAccountNames, (const CreateAccountSuggestedNameList *)list, (CreateAccountParameters *)mStoredParams);

    }
    else
    {

        GetFSM()->ReportError(ConnError_CreateAccount, res->GetErrorCode(), 0);
    }
}




// 0x832A32B0
MakeAuxiliaryConnections::MakeAuxiliaryConnections(Fesl::ConnectionFSM *fsm) : ConnState(fsm, 0), mTheaterConnected(false), mMessengerConnected(false)
{
}
// 0x832A3338
void MakeAuxiliaryConnections::OnEntry(const Fesl::FSM::StateParameters *)
{
    ServiceHubImpl *sh = ServiceHubImpl::Instance();


    GetFSM()->SetConnectionStatus(CONNECTION_CONNECTED);


    if (sh->GetCommunicatorBase() != NULL)
    {
        // OnStateChange follows the messenger connection.

        sh->GetMessengerConnTransactorImpl()->GetStateMachine()->AddListener(this, sh->GetMessengerConnTransactorImpl());
        sh->MessengerConnect();
        mMessengerConnected = false;
    }
    else
    {

        mMessengerConnected = true;
    }

    if (sh->GetGameBrowserBase() != NULL)
    {
        // OnStateChange follows the theater connection.

        sh->GetTheaterConnTransactorImpl()->GetStateMachine()->AddListener(this, sh->GetTheaterConnTransactorImpl());
        sh->TheaterConnect();
        mTheaterConnected = false;
    }
    else
    {

        mTheaterConnected = true;
    }
}
// 0x832A34B0
void MakeAuxiliaryConnections::Update()
{
    if (mTheaterConnected && mMessengerConnected)
    {

        GetFSM()->NextState(CONNSID_ConnectToSubsystems, NULL);
    }
}
// 0x832A3528
void MakeAuxiliaryConnections::OnStateChange(int state, void *listenerInfo, void *eventInfo)
{
    ServiceHubImpl *sh = ServiceHubImpl::Instance();
    if (state == kFeslConnDisconnected)
    {

        int error = CONN_ERR_CONNECT_FAILED;
        if (eventInfo != NULL)
        {
            error = static_cast<ErrorEvent *>(eventInfo)->GetCode();
        }

        GetFSM()->ReportError(ConnError_ConnFail, error, 0);
        return;
    }
    else if (state == kFeslConnConnected)
    {
        // The listener info is the transactor whose connection this is.

        if (sh->GetMessengerConnTransactorImpl() == listenerInfo)
        {
            mMessengerConnected = true;

            // Hand the connection over to the FSM.
            sh->GetMessengerConnTransactorImpl()->GetStateMachine()->RemoveListener(this);

            sh->GetMessengerConnTransactorImpl()->GetStateMachine()->AddListener(GetFSM(), sh->GetMessengerConnTransactorImpl());
        }
        else if (sh->GetTheaterConnTransactorImpl() == listenerInfo)
        {
            mTheaterConnected = true;


            sh->GetTheaterConnTransactorImpl()->GetStateMachine()->RemoveListener(this);

            sh->GetTheaterConnTransactorImpl()->GetStateMachine()->AddListener(GetFSM(), sh->GetTheaterConnTransactorImpl());
        }
    }
}


// 0x832A37A8
ConnectToSubsystems::ConnectToSubsystems(Fesl::ConnectionFSM *fsm) : ConnState(fsm, 0)
{
}
// 0x832A37F8
void ConnectToSubsystems::OnEntry(const Fesl::FSM::StateParameters *)
{



    ConnectionImpl::Instance()->GetSubSystemDispatcher()->Dispatch(&ConnSubSystemListener::OnSubSystemConnect);
}
// 0x832A3840
void ConnectToSubsystems::Update()
{


    ConnectionImpl::Instance()->GetSubSystemDispatcher()->Dispatch(&ConnSubSystemListener::OnSubSystemConnIdle, Threads::Instance()->GetCurMillis());


    bool connectionComplete = true;
    Dispatcher<ConnSubSystemListener,8> *dispatcher = ConnectionImpl::Instance()->GetSubSystemDispatcher();
    for (unsigned int counter = 0; connectionComplete && counter < dispatcher->GetListenerCount(); ++counter)
    {
        ConnSubSystemListener *listener = dispatcher->GetListenerAtIndex(counter);
        ConnSubSystemState state = listener->GetSubSystemState();

        if (state == SUBSYSTEM_STATE_ERROR)
        {
            // That subsystem's error is the connection's.

            GetFSM()->ReportError(ConnError_ConnFail, listener->GetSubSystemError(), 0);
            return;
        }
        else
        {
            connectionComplete = (state == SUBSYSTEM_STATE_CONNECTED || state == SUBSYSTEM_STATE_ERROR_CONTINUE);
        }
    }

    if (connectionComplete)
    {
        GetFSM()->SetConnectionStatus(CONNECTION_READY);

        GetFSM()->NextState(CONNSID_Idle, NULL);

        // The login to persist (none without the encrypted login info).
        const char *encryptedLoginInfo = GetFSM()->GetData()->GetEncryptedLoginInfo();
        if (encryptedLoginInfo[0] != '\0')
        {
            PersistedLoginInfo loginInfo(encryptedLoginInfo, GetFSM()->GetData()->GetAuthenticatedSubAccountName());


            GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionReady, (const PersistedLoginInfo *)&loginInfo);
        }
        else
        {

            GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionReady, (const PersistedLoginInfo *)NULL);
        }
    }
}


// 0x832A3AB0
Idle::Idle(Fesl::ConnectionFSM *fsm) : ConnState(fsm, 0)
{
}
// 0x832A3B00
void Idle::OnEntry(const Fesl::FSM::StateParameters *)
{
}
// 0x832A3B28
void Idle::OnActionLANConnect()
{
    GetFSM()->NextState(CONNSID_DirtyConnectLAN, NULL);
}
// 0x832A3B80
void Idle::OnActionNavigateBack()
{
}






// 0x832A3BA0
NonAuthIdle::NonAuthIdle(Fesl::ConnectionFSM *fsm) : ConnState(fsm, 0), mErrCode(0), mDispatchReady(false)
{
}
// 0x832A3C08
void NonAuthIdle::OnEntry(const Fesl::FSM::StateParameters *fsm)
{

    GetFSM()->SetConnectionStatus(CONNECTION_NON_AUTH_READY);


    mDispatchReady = true;

    if (fsm != NULL)
    {
        const NonAuthIdleParams *params = NonAuthIdleParams::Cast(fsm);
        mErrCode = params->mErrCode;
    }
    else
    {
        mErrCode = 0;
    }
}
// 0x832A3C90
void NonAuthIdle::Update()
{
    if (mDispatchReady)
    {
        GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionNoAuthReady);
        mDispatchReady = false;
    }
}
// 0x832A3CF0
void NonAuthIdle::OnActionAuthenticate()
{
    GetFSM()->SetAuthenticateCalled(true);
    GetFSM()->NextState(CONNSID_PromptLogin, NULL);
}







// 0x832A3D58
DisconnectFromFesl::DisconnectFromFesl(Fesl::ConnectionFSM *fsm) : ConnState(fsm, 0), mDisconnectParams(ConnError_None, 0, DisconnectFromFeslParams::ReconnectNone, false), mDisconnectOnUpdate(false)
{
}
// 0x832A3DD0
void DisconnectFromFesl::OnEntry(const Fesl::FSM::StateParameters *p)
{

    if (p != NULL)
    {
        const DisconnectFromFeslParams *params = DisconnectFromFeslParams::Cast(p);
        mDisconnectParams = *params;
    }


    mDisconnectOnUpdate = true;
}


/// Disconnects (unless the state machine blocks it for now): closes the transactors and DirtySock, tells the
/// subsystems, runs the title's connect deallocations, reports the error that caused the disconnect (or tells the
/// listeners it is done), then reconnects as the parameters ask (LAN or internet).
// 0x832A3E80
void DisconnectFromFesl::Update()
{
    if (mDisconnectOnUpdate && !GetFSM()->IsDisconnectStateBlocked())
    {
        if (GetFSM()->GetConnectionStatus() != CONNECTION_NONE || GetFSM()->GetLANConnectionStatus() != LAN_CONNECTION_NONE)
        {
            ConnectionImpl::Instance()->PreDisconnect();

            GetServiceHubImpl()->DisconnectTransactors();



            GetFSM()->SetConnectionStatus(CONNECTION_NONE);
            GetFSM()->SetLANConnectionStatus(LAN_CONNECTION_NONE);
        }

        NetConnDisconnect();


        ConnectionImpl::Instance()->GetSubSystemDispatcher()->Dispatch(&ConnSubSystemListener::OnSubSystemDisconnect);


        static_cast<ServiceRegistrarImpl *>(GetServiceHubImpl()->GetTitleParameters()->GetServiceRegistrar())->ExecuteConnectDeallocations();


        if (mDisconnectParams.mReconnectType == DisconnectFromFeslParams::ReconnectNone)
        {
            if (mDisconnectParams.mErrType == ConnError_None)
            {
                GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisconnect);
            }
            else
            {
                GetFSM()->DispatchError(mDisconnectParams.mErrType, mDisconnectParams.mErrCode);
            }
        }

        GetFSM()->FinishDisconnect();
        mDisconnectOnUpdate = false;


        if (mDisconnectParams.mReconnectType == DisconnectFromFeslParams::ReconnectLAN)
        {
            GetFSM()->NextState(CONNSID_PreconnectLAN, NULL);
        }
        else if (mDisconnectParams.mReconnectType == DisconnectFromFeslParams::ReconnectInternet)
        {
            DirtyConnectParams params(mDisconnectParams.mForceSignIn);
            GetFSM()->NextState(CONNSID_Preconnect, &params);
        }
    }
}

// 0x832A40C8
void DisconnectFromFesl::OnActionConnect()
{
    GetFSM()->NextState(CONNSID_Preconnect, NULL);
}

// 0x832A4120
void DisconnectFromFesl::OnActionLANConnect()
{
    GetFSM()->NextState(CONNSID_PreconnectLAN, NULL);
}

} } // namespace Fesl::ConnectionStates
