// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Xbox 360 connection states: DirtySock's Xbox LIVE connection (signing a profile in first when needed), the
/// sign-in UI, the Xbox LIVE login to FESL, account creation from the Xbox LIVE account and the idle state.

#include "dirtydefs.h"
#include "dirtynet.h"
#include "netconn.h"
#include "fesl/error.h"
#include "fesl/internal/accountserviceinternal.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/connection/connectiondata.h"
#include "fesl/internal/connection/connectionimpl.h"
#include "fesl/internal/connection/xb360connectionstates.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/titleparametersimpl.h"
#include "fesl/transactor.h"
#include <stdlib.h>
#include <string.h>
#include <xtl.h>

namespace Fesl {
namespace ConnectionStates {
// 0x832A5070
void Xb360Idle::UpdateAccount(_GET_USER_INFO_RESPONSE *userInfo)
{
    char buf1[1024];
    Transaction ft1(buf1, sizeof(buf1));
    int activeUserIndex = GetFSM()->GetActiveUserIndex();

    GetServiceHubImpl()->GetAccountServiceInternal()->XBL360UpdateAccount(&ft1, activeUserIndex, userInfo);
    GetServiceHubImpl()->GetAccountService()->GetTransactor()->Nonblock(&ft1);

}
/// Once online, asks DirtySock for the Xbox LIVE account information (once) and sends it to FESL.
// 0x832A5180
void Xb360Idle::Update()
{
    if (mXGetInfoResponse == NULL && NetConnStatus('onln', 0, NULL, 0) != 0 && NetConnStatus('xnfo', 0, &mXGetInfoResponse, sizeof(mXGetInfoResponse)) == 0)
    {




        UpdateAccount(mXGetInfoResponse);
    }

}
// 0x832A5208
void Xb360Idle::OnActionLANConnect()
{
    GetFSM()->NextState(CONNSID_DirtyConnectLAN, NULL);
}

/// Starts the connection: the active user must be signed in to Xbox LIVE (or the parameters force the sign-in UI),
/// otherwise the sign-in UI comes up, unless the user just came back from it or the login is silent (both errors).
// 0x832A5260
void Xb360DirtyConnect::OnEntry(const Fesl::FSM::StateParameters *params)
{
    mConnecting = false;

    bool lastStateWasSignOn = GetFSM()->GetLastStateId() == XB360CONNSID_ShowSigninUI;

    GetFSM()->SetConnectionStatus(CONNECTION_STARTED);


    DWORD dwUserMask = 0; // the controllers signed in to Xbox LIVE
    DWORD dwNumActive, dwLastActiveIndex;
    dwLastActiveIndex = 0, dwNumActive = 0;
    for (int index = XUSER_MAX_COUNT - 1; index >= 0; --index)
    {
        if (XUserGetSigninState(index) == eXUserSigninState_SignedInToLive)
        {
            dwUserMask |= 1 << index;
            dwLastActiveIndex = index;
            ++dwNumActive;
        }
    }

    const ConnectionParameters *connParams = GetFSM()->GetData()->GetConnectionParameters();
    int activeUserIndex = connParams->GetActiveUserIndex();
    bool isUserSignedIn = (dwUserMask & (1 << activeUserIndex)) != 0;


    const DirtyConnectParams *dirtyConnParams = DirtyConnectParams::Cast(params);
    if (!isUserSignedIn || (dirtyConnParams != NULL && dirtyConnParams->mForceSignIn))
    {
        if (lastStateWasSignOn || connParams->IsSilentLoginMode())
        {
            // No sign-in UI: the user has seen it already, or the login must not show UI.

            if (connParams->IsSilentLoginMode())
            {

                GetFSM()->ReportError(ConnError_ConnFail, CONN_ERR_SILENT_LOGIN_FAILED, 0);
            }
            else
            {
                GetFSM()->ReportError(ConnError_ConnFail, CONN_ERR_XBL_NO_VALID_PROFILE, 0);
            }
        }
        else
        {
            GetFSM()->NextState(XB360CONNSID_ShowSigninUI, NULL);
        }
    }
}
/// Connects to Xbox LIVE once the network is up, then waits: online starts FESL, a failure is reported.
// 0x832A5470
void Xb360DirtyConnect::Update()
{
    unsigned int stat = NetConnStatus('conn', 0, NULL, 0);
    if (!mConnecting)
    {

        if ((stat >> 24) == '+')
        {
            char serviceIDStr[16]; // the FESL service id, in hex
            itoa(static_cast<ServerInfoImpl *>(GetServiceHubImpl()->GetTitleParameters()->GetServerInfo())->GetXb360FeslServiceId(), serviceIDStr, 16);

            int activeUserIndex = GetFSM()->GetData()->GetConnectionParameters()->GetActiveUserIndex();
            ConnectionImpl::Instance()->SwitchActiveUserIndex(activeUserIndex);
            if (NetConnConnect(NULL, serviceIDStr) <= 0)
            {
                GetFSM()->ReportError(ConnError_ConnFail, CONN_ERR_CONNECT_FAILED, 0);
            }
            mConnecting = true;
        }
        else if ((stat >> 24) == '-')
        {
            GetFSM()->ReportError(ConnError_ConnFail, CONN_ERR_CONNECT_FAILED, stat);
        }
    }
    else
    {
        if (stat == '+xbl' || stat == '+onl')
        {
            // Connected (to Xbox LIVE, or online without it).

            GetFSM()->NextState(CONNSID_ConnectToFesl, NULL);
            return;
        }
        else if (stat == '-svc')
        {
            // Not an error: keep waiting.
        }
        else if ((stat >> 24) == '-')
        {
            GetFSM()->ReportError(ConnError_ConnFail, CONN_ERR_XBL_NOT_AVAILABLE, stat);
        }
    }
}

/// Connects DirtySock, or goes on to the LAN connection at once when the connection is up already.
// 0x832A5688
void Xb360DirtyConnectLAN::OnEntry(const Fesl::FSM::StateParameters *)
{
    if (GetFSM()->GetConnectionStatus() != CONNECTION_READY)
    {

        NetConnConnect(NULL, NULL);
    }
    else
    {
        GetFSM()->NextState(CONNSID_ConnectToLAN, NULL);
    }
}
// 0x832A5708
void Xb360DirtyConnectLAN::Update()
{
    enum { kLoopbackAddr = 0x7F000001 }; // 127.0.0.1
    unsigned int stat = NetConnStatus('conn', 0, NULL, 0);
    if (stat == '-svc' || stat == '+onl' || stat == '+xbl')
    {
        SocketAddrMapT socketAddrMapping[1];


        memset(socketAddrMapping, 0, sizeof(socketAddrMapping));
        socketAddrMapping[0].uAddr = kLoopbackAddr;
        socketAddrMapping[0].uMask = 0xFFFFFFFF;
        socketAddrMapping[0].uRemap = kLoopbackAddr;
        SocketControl(NULL, 'xmap', 1, socketAddrMapping, NULL);
        SocketControl(NULL, 'xdns', kLoopbackAddr, NULL, NULL);



        GetFSM()->NextState(CONNSID_ConnectToLAN, NULL);
        return;
    }
    else if ((stat >> 24) == '-')
    {
        GetFSM()->ReportError(ConnError_ConnFail, CONN_ERR_CONNECT_FAILED, stat);
    }
}

/// Shows the Xbox sign-in UI (one pane, online-enabled profiles only), remembering who was signed in before.
// 0x832A5880
void Xb360ShowSigninUI::OnEntry(const Fesl::FSM::StateParameters *)
{
    mSigninChange = false;
    mUIgone = false;

    int userIndex = GetFSM()->GetData()->GetConnectionParameters()->GetActiveUserIndex();
    if (userIndex >= 0 && userIndex <= XUSER_MAX_COUNT - 1)
    {
        mXUserState = XUserGetSigninState(userIndex);
        XUserGetXUID(userIndex, &mCurrentSignInId);
    }
    else
    {
        mXUserState = eXUserSigninState_NotSignedIn;
    }

    XShowSigninUI(1, XSSUI_FLAGS_SHOWONLYONLINEENABLED);
}

// 0x832A5938
void Xb360ShowSigninUI::OnXNotifySysSignInChanged(unsigned long)
{
    mSigninChange = true;
}

// 0x832A5968
void Xb360ShowSigninUI::OnXNotifySysUI(bool isShow)
{
    mUIgone = !isShow;
}
/// Sign-in UI closed: announce a newly signed-in profile, otherwise back to the state before.
// 0x832A59A8
void Xb360ShowSigninUI::Update()
{
    if (mUIgone)
    {


        mUIgone = false;

        // Who is signed in now.

        unsigned __int64 signInId = 0;
        XUSER_SIGNIN_STATE signInState = eXUserSigninState_NotSignedIn;
        int userIndex = GetFSM()->GetData()->GetConnectionParameters()->GetActiveUserIndex();
        if (userIndex >= 0 && userIndex <= XUSER_MAX_COUNT - 1)
        {
            signInState = XUserGetSigninState(userIndex);
            XUserGetXUID(userIndex, &signInId);
        }

        // Someone else signed in: the title handles the new profile first.
        if (signInState != eXUserSigninState_NotSignedIn && signInId != mCurrentSignInId)
        {
            GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionProfileSelected);
        }
        else
        {
            GetFSM()->NextState(GetFSM()->GetLastStateId(), NULL);
        }
    }
}
// 0x832A5AE8
void Xb360ShowSigninUI::OnActionProfileSelectedHandlingFinished()
{
    GetFSM()->NextState(GetFSM()->GetLastStateId(), NULL);
}



/// Logs in to FESL with the active user's Xbox LIVE account (OnLoginCb gets the answer).
// 0x832A5B50
void Xb360Login::OnEntry(const Fesl::FSM::StateParameters *params)
{
    char buf1[256];

    Transaction ft1(buf1, sizeof(buf1));

    int activeUserIndex = GetFSM()->GetActiveUserIndex();


    GetServiceHubImpl()->GetAccountServiceInternal()->XBL360Login(&ft1, activeUserIndex);
    GetServiceHubImpl()->GetAccountService()->GetTransactor()->Nonblock(&ft1, this, &Xb360Login::OnLoginCb, NULL, DEFAULT_TIMEOUT);
}
/// Login answer: the gamertag is the Plasma user; unknown account: create one; errors reported.
// 0x832A5C78
void Xb360Login::OnLoginCb(Fesl::Transaction *res, void *)
{
    char buf1[1024];
    Transaction ft1(buf1, sizeof(buf1));

    if (res->GetErrorCode() == 0)
    {
        AccountXBL360LoginResult loginResult(res);

        int activeUserIndex = GetFSM()->GetActiveUserIndex();
        char username[32];

        XUserGetName(activeUserIndex, username, sizeof(username));

        GetFSM()->LoginPlasmaUser(loginResult.GetLkey(), username, loginResult.GetUserId());


        GetFSM()->NextState(CONNSID_MakeAuxiliaryConnections, NULL);
        return;
    }












    if (res->GetErrorCode() == ACCOUNT_ERR_ACCOUNT_NOT_FOUND)
    {
        if (SilentLoginFailed(res->GetErrorCode()))
        {
            return;
        }
        else
        {
            GetFSM()->NextState(CONNSID_PrepareForCreateAccount, NULL);
            return;
        }
    }

    GetFSM()->ReportError(ConnError_LoginAccount, res->GetErrorCode(), 0);
}
// 0x832A5E20
void Xb360Login::OnActionReprompt()
{
    DisconnectFromFeslParams params(ConnError_None, 0, DisconnectFromFeslParams::ReconnectInternet, true);
    GetFSM()->NextState(CONNSID_DisconnectFromFesl, &params);
}



/// Shows the account creation (with the Terms of Service text kept in the connection data).
// 0x832A5EB0
void Xb360PromptCreateUser::OnEntry(const Fesl::FSM::StateParameters *)
{
    char buf1[1024];
    Transaction ft1(buf1, sizeof(buf1));

    mCreateUserTxnId = 0;
    mXGetInfoRequest = NULL;
    mXGetInfoResponse = NULL;


    GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisplayCreateAccount, GetFSM()->GetData()->GetTOSBuffer(), (const CreateAccountCountryList *)NULL);
}
/// Reads the Xbox LIVE account information (Update finishes), or creates the account at once.
// 0x832A5F88
void Xb360PromptCreateUser::OnActionCreateUser(const Fesl::CreateAccountParameters *acctParams)
{
    AllocNamePusher tempMemPusher("Xb360PromptCreateUser::OnActionCreateUser");


    if (mCreateUserTxnId == 0 && mXGetInfoRequest == NULL)
    {

        DWORD cbResults = XAccountGetUserInfoResponseSize();
        int errCode = 0;
        if (cbResults == 0)
        {
            errCode = CreateUser(acctParams, NULL);
        }
        else
        {
            mCreateParams = *acctParams; // for CreateUser, called from Update

            mXGetInfoResponse = (_GET_USER_INFO_RESPONSE *)AllocatorImpl::InternalInstance()->Alloc(cbResults, ALLOCATION_TYPE_DEFAULT);
            mXGetInfoRequest = (_XOVERLAPPED *)AllocatorImpl::InternalInstance()->Alloc(sizeof(XOVERLAPPED), ALLOCATION_TYPE_DEFAULT);
            memset(mXGetInfoRequest, 0, sizeof(XOVERLAPPED));

            int activeUserIndex = GetFSM()->GetActiveUserIndex();



            DWORD status = _XAccountGetUserInfo(activeUserIndex, cbResults, mXGetInfoResponse, mXGetInfoRequest);
            if (status != ERROR_SUCCESS && status != ERROR_IO_PENDING)
                errCode = ACCOUNT_ERR_XBL_BILLING_IS_NOT_AVAILABLE;
        }

        if (errCode != 0)
        {
            GetFSM()->ReportError(ConnError_CreateAccount, errCode, 0);
            return;
        }
    }
    else
    {
        FESL_VERIFY(false && "ConnMgr: Action in progress.");
    }
}
/// Once XAccountGetUserInfo has finished: creates the account with the information (or reports the failure).
// 0x832A61C8
void Xb360PromptCreateUser::Update()
{
    if (mXGetInfoRequest != NULL && XHasOverlappedIoCompleted(mXGetInfoRequest) == TRUE)
    {
        unsigned long status = XGetOverlappedExtendedError(mXGetInfoRequest);

        AllocatorImpl::InternalInstance()->Free(mXGetInfoRequest, ALLOCATION_TYPE_DEFAULT);
        mXGetInfoRequest = NULL;

        if (status == ERROR_SUCCESS)
        {
            int errCode = CreateUser(&mCreateParams, mXGetInfoResponse);
            if (errCode != 0)
            {
                GetFSM()->ReportError(ConnError_CreateAccount, errCode, 0);
            }
        }
        else
        {
            GetFSM()->ReportError(ConnError_CreateAccount, ACCOUNT_ERR_XBL_BILLING_IS_NOT_AVAILABLE, 0);
        }

        if (mXGetInfoResponse != NULL)
        {
            AllocatorImpl::InternalInstance()->Free(mXGetInfoResponse, ALLOCATION_TYPE_DEFAULT);
            mXGetInfoResponse = NULL;
        }
    }
}
/// Sends the account creation to FESL; its error code, or 0 (OnCreateUserCb gets the answer).
// 0x832A6338
int Xb360PromptCreateUser::CreateUser(const Fesl::CreateAccountParameters *params, _GET_USER_INFO_RESPONSE *userInfo)
{
    char buf1[1024];

    Transaction ft1(buf1, sizeof(buf1));

    int activeUserIndex = GetFSM()->GetActiveUserIndex();





    GetServiceHubImpl()->GetAccountServiceInternal()->XBL360AddAccount(&ft1, activeUserIndex, params->IsEAEmailAllowed(), params->IsThirdPartyEmailAllowed(), userInfo);

    if (!ft1.IsInError())
    {
        GetServiceHubImpl()->GetAccountService()->GetTransactor()->Nonblock(&ft1, this, &Xb360PromptCreateUser::OnCreateUserCb, NULL, DEFAULT_TIMEOUT);
        mCreateUserTxnId = ft1.GetId();
        return 0;
    }

    return ft1.GetErrorCode();
}

// 0x832A64E0
void Xb360PromptCreateUser::OnActionReprompt()
{


    GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisplayCreateAccount, GetFSM()->GetData()->GetTOSBuffer(), (const CreateAccountCountryList *)NULL);
}
/// Back out of account creation: disconnects and reconnects to the internet, through the sign-in UI.
// 0x832A6548
void Xb360PromptCreateUser::OnActionNavigateBack()
{
    DisconnectFromFeslParams params(ConnError_None, 0, DisconnectFromFeslParams::ReconnectInternet, true);
    GetFSM()->NextState(CONNSID_DisconnectFromFesl, &params);
}
/// The Terms of Service: kept in the connection data and shown with the account creation.
// 0x832A65D8
void Xb360PromptCreateUser::OnTOSCb(Fesl::Transaction *res, void *)
{
    if (res->GetErrorCode() == 0)
    {
        AccountGetTermsOfServiceResult tos(res);
        unsigned int tosSize = tos.GetTosSize();
        char *tosText = GetFSM()->GetData()->AllocateTOSBuffer(tosSize);
        if (tosText != NULL)
        {
            tos.GetTos(tosText, tosSize);
        }


        GetFSM()->GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisplayCreateAccount, (const char *)tosText, (const CreateAccountCountryList *)NULL);
    }
    else
    {

        GetFSM()->ReportError(ConnError_CreateAccount, res->GetErrorCode(), 0);
    }
}
// 0x832A66F0
void Xb360PromptCreateUser::OnCreateUserCb(Fesl::Transaction *res, void *)
{
    mCreateUserTxnId = 0;

    int errCode = res->GetErrorCode();
    if (errCode == 0)
    {

        GetFSM()->NextState(CONNSID_PromptLogin, NULL);
    }
    else
    {
        // Rejected fields: the server names them in errorContainer.


        if (errCode == ERR_INVALID_PARAMS)
        {

            if (res->GetInt("errorContainer.[]", 0) > 0)
            {
                char buf[128];
                if (res->GetString("errorContainer.0.fieldName", buf, sizeof(buf)))
                {
                    if (stricmp(buf, "Account.BirthDate") == 0)
                        errCode = ACCOUNT_ERR_INVALID_BIRTHDATE;
                }
            }
        }

        GetFSM()->ReportError(ConnError_CreateAccount, errCode, 0);
    }
}
/// Frees the Xbox LIVE account information and its request (cancelled if still running) and the Terms of Service.
// 0x832A6828
void Xb360PromptCreateUser::OnExit(int)
{
    if (mXGetInfoResponse != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mXGetInfoResponse, ALLOCATION_TYPE_DEFAULT);
        mXGetInfoResponse = NULL;
    }
    if (mXGetInfoRequest != NULL)
    {
        XCancelOverlapped(mXGetInfoRequest);
        AllocatorImpl::InternalInstance()->Free(mXGetInfoRequest, ALLOCATION_TYPE_DEFAULT);
        mXGetInfoRequest = NULL;
    }

    GetFSM()->GetData()->FreeTOSBuffer();
}

} // namespace ConnectionStates
} // namespace Fesl
