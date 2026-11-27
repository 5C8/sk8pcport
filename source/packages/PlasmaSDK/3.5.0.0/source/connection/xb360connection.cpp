// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Xb360ConnectionImpl: the Xbox 360 connection (its states, XNet and DirtySock startup, the XNotify listener
/// whose sign-in and system UI notifications go to the current state, and Xbox LIVE game invites).

#include "fesl/debug.h"
#include "fesl/error.h"
#include "fesl/internal/connection/connectionfsm.h"
#include "fesl/internal/connection/xb360connectionimpl.h"
#include "fesl/internal/connection/xb360connectionstates.h"
#include "fesl/titleparameters.h"

#include "netconn.h"
#include <string.h>
#include <xtl.h>

namespace Fesl {

Xb360ConnectionImpl *Xb360ConnectionImpl::msInstance;
// 0x832A4360
Xb360ConnectionImpl::Xb360ConnectionImpl(ConnectionFSM *fsm) : ConnectionImpl(fsm)
{

    mXNotifyListener = XNotifyCreateListener(XNOTIFY_SYSTEM);

    FESL_VERIFY(msInstance == NULL);
    msInstance = this;
    mLastSignInState = XUserGetSigninState(GetActiveUserIndex());
}

// 0x832A4448
Xb360ConnectionImpl::~Xb360ConnectionImpl()
{
    if (mXNotifyListener != NULL)
    {
        CloseHandle(mXNotifyListener);
    }

    msInstance = NULL;
}
/// Adds the states of the Xbox 360 connection and the names the log shows.
// 0x832A44B0
void Xb360ConnectionImpl::SetupStates()
{
    ConnectionFSM *fsm = GetFSM();

    fsm->AddState(CONNSID_Init, new ConnectionStates::Init(fsm));
    fsm->AddState(CONNSID_Preconnect, new ConnectionStates::Preconnect(fsm));
    fsm->AddState(CONNSID_PreconnectLAN, new ConnectionStates::PreconnectLAN(fsm));
    fsm->AddState(CONNSID_DirtyConnect, new ConnectionStates::Xb360DirtyConnect(fsm));
    fsm->AddState(CONNSID_DirtyConnectLAN, new ConnectionStates::Xb360DirtyConnectLAN(fsm));
    fsm->AddState(XB360CONNSID_ShowSigninUI, new ConnectionStates::Xb360ShowSigninUI(fsm));
    fsm->AddState(CONNSID_ConnectToFesl, new ConnectionStates::ConnectToFesl(fsm));
    fsm->AddState(CONNSID_ConnectToLAN, new ConnectionStates::ConnectToLAN(fsm));
    fsm->AddState(CONNSID_PromptLogin, new ConnectionStates::Xb360Login(fsm));
    fsm->AddState(CONNSID_PrepareForCreateAccount, new ConnectionStates::PrepareForCreate(fsm, false, true));
    fsm->AddState(CONNSID_PromptCreateUser, new ConnectionStates::Xb360PromptCreateUser(fsm));
    fsm->AddState(CONNSID_MakeAuxiliaryConnections, new ConnectionStates::MakeAuxiliaryConnections(fsm));
    fsm->AddState(CONNSID_ConnectToSubsystems, new ConnectionStates::ConnectToSubsystems(fsm));
    fsm->AddState(CONNSID_Idle, new ConnectionStates::Xb360Idle(fsm));
    fsm->AddState(CONNSID_NonAuthIdle, new ConnectionStates::NonAuthIdle(fsm));
    fsm->AddState(CONNSID_DisconnectFromFesl, new ConnectionStates::DisconnectFromFesl(fsm));

    fsm->AddStateName(CONNSID_Init, "CONNSID_Init");
    fsm->AddStateName(CONNSID_Preconnect, "CONNSID_Preconnect");
    fsm->AddStateName(CONNSID_PreconnectLAN, "CONNSID_PreconnectLAN");
    fsm->AddStateName(CONNSID_DirtyConnect, "CONNSID_DirtyConnect");
    fsm->AddStateName(XB360CONNSID_ShowSigninUI, "XB360CONNSID_ShowSigninUI");
    fsm->AddStateName(CONNSID_ConnectToFesl, "CONNSID_ConnectToFesl");
    fsm->AddStateName(CONNSID_PromptLogin, "CONNSID_PromptLogin");
    fsm->AddStateName(CONNSID_PromptCreateUser, "CONNSID_PromptCreateUser");
    fsm->AddStateName(CONNSID_MakeAuxiliaryConnections, "CONNSID_MakeAuxiliaryConnections");
    fsm->AddStateName(CONNSID_ConnectToSubsystems, "CONNSID_ConnectToSubsystems");
    fsm->AddStateName(CONNSID_Idle, "CONNSID_Idle");
    fsm->AddStateName(CONNSID_NonAuthIdle, "CONNSID_NonAuthIdle");
    fsm->AddStateName(CONNSID_DisconnectFromFesl, "CONNSID_DisconnectFromFesl");
}
/// Starts XNet and DirtySock as the title asks; returns the first error or 0.
// 0x832A4A48
int Xb360ConnectionImpl::NetStartup()
{
    int initializeError = 0;



    if ((GetFSM()->GetConnInitFlags() & FrameworkParameters::OPTION_XB360_NETWORK_BYPASS_SECURITY) != 0)
    {
        XNetStartupParams XNetParams;
        memset(&XNetParams, 0, sizeof(XNetParams));
        XNetParams.cfgSizeOfStruct = sizeof(XNetStartupParams);
        XNetParams.cfgKeyRegMax = 4;
        XNetParams.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;


        int retval = XNetStartup(&XNetParams);
        if (retval != 0)
        {
            initializeError = retval;
            Debug::Instance()->Log("XNetStartup failed!\n");
        }
    }

    if ((GetFSM()->GetConnInitFlags() & FrameworkParameters::OPTION_DIRTYSOCK_NO_AUTO_INIT) == 0 && NetConnStatus('open', 0, NULL, 0) == 0)
    {
        if ((GetFSM()->GetConnInitFlags() & FrameworkParameters::OPTION_XB360_NETWORK_USE_SYSTEM_LINK) == 0)
        {
            initializeError = NetConnStartup(NULL);
        }
        else
        {
            initializeError = NetConnStartup("-syslink");
        }
    }

    return initializeError;
}

// 0x832A4BA8
void Xb360ConnectionImpl::NetShutdown()
{
    NetShutdownCommon(0);
}
/// Connection errors, Xbox LIVE game invites, and sign-in and system UI notifications.
// 0x832A4BD8
void Xb360ConnectionImpl::InternalIdle()
{

    if (NetConnStatus('open', 0, NULL, 0) > 0)
    {
        // The '-lst', '-inv', '-bsy' and '-upd' tests compare the status shifted right by 24 bits with whole
        // four-character codes, so they never match (as in the binary): only the last branch runs.
        int connstate = NetConnStatus('conn', 0, NULL, 0);
        if (connstate == '-dup')
        {
            GetFSM()->ReportError(ConnError_ConnLost, CONN_ERR_SERVER_FORCED_LOGOFF, 0);
        }
        else if ((connstate >> 24) == '-lst')
        {
            GetFSM()->ReportError(ConnError_ConnLost, CONN_ERR_XBL_NOT_AVAILABLE, 0);
        }
        else if ((connstate >> 24) == '-inv')
        {
            GetFSM()->ReportError(ConnError_ConnLost, CONN_ERR_XBL_NO_VALID_PROFILE, 0);
        }
        else if ((connstate >> 24) == '-bsy')
        {
            GetFSM()->ReportError(ConnError_ConnLost, CONN_ERR_XBL_SERVICE_BUSY, 0);
        }
        else if ((connstate >> 24) == '-upd')
        {
            GetFSM()->ReportError(ConnError_ConnLost, CONN_ERR_XBL_UPDATE_REQUIRED, 0);
        }
        else GetStatus(); // read and not used

        // Game invites of each controller (DirtySock keeps the one that arrived last).



        for (int i = 0; i < 4; ++i)
        {
            XINVITE_INFO inviteInfo;
            int invtStatus = NetConnStatus('invt', i, &inviteInfo, sizeof(inviteInfo));
            if (invtStatus < 0)
            {

                Debug::Instance()->Log("xb360connection:: 360 invite notification eaten by other listener.\n");
            }

            else if (invtStatus > 0)
            {
                DispatchGameInvite(i, &inviteInfo);
            }
        }
    }


    if (mXNotifyListener != NULL)
    {
        unsigned long notifyID;
        unsigned long notifyParam;



        while (XNotifyGetNext(mXNotifyListener, 0, &notifyID, &notifyParam))
        {
            ConnectionStates::Xb360State *curState = ConnectionStates::Xb360State::Cast(GetFSM()->GetCurrentState());
            switch (notifyID)
            {
                case XN_SYS_SIGNINCHANGED:
                {

                    int activeUserIndex = GetActiveUserIndex();
                    XUSER_SIGNIN_STATE currentState = XUserGetSigninState(activeUserIndex);
                    if (GetStatus() >= CONNECTION_CONNECTING)
                    {
                        if (currentState != eXUserSigninState_SignedInToLive)
                        {
                            GetFSM()->ReportError(ConnError_ConnLost, CONN_ERR_XBL_NOT_AVAILABLE, 0);
                        }
                    }

                    if (curState != NULL)
                    {

                        curState->OnXNotifySysSignInChanged(notifyParam);
                    }

                    // Signed in or out (not only between local and LIVE sign-in): the subsystems follow.
                    bool lastStateLoggedIn = mLastSignInState != eXUserSigninState_NotSignedIn;
                    bool thisStateLoggedIn = currentState != eXUserSigninState_NotSignedIn;
                    if (lastStateLoggedIn != thisStateLoggedIn)
                    {
                        GetSubSystemDispatcher()->Dispatch(&ConnSubSystemListener::OnSubSystemXb360SigninChanged);
                    }
                    mLastSignInState = currentState;
                    break;
                }

                case XN_SYS_UI:
                    if (curState != NULL)
                        curState->OnXNotifySysUI(notifyParam == TRUE);
            }


        }
    }
}
// 0x832A4FB8
void Xb360ConnectionImpl::SwitchActiveUserIndex(int index)
{
    ConnectionImpl::SwitchActiveUserIndex(index);

    mLastSignInState = XUserGetSigninState(GetActiveUserIndex());
}

/// Passes an accepted game invite to the connection listeners, with the inviter's XUID.
// 0x832A5010
void Xb360ConnectionImpl::DispatchGameInvite(int userIndex, _XINVITE_INFO *inviteInfo)
{
    unsigned __int64 *joinSession = &inviteInfo->xuidInviter;


    GetDispatcher()->Dispatch(&ConnectionListener::OnXb360ConnectionGameInviteAccepted, userIndex, (const unsigned __int64 *)joinSession);
}

} // namespace Fesl
