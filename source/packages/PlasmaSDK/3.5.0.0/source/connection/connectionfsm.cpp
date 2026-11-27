// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ConnectionFSM: the connection's state machine (start and stop, state changes with their log, the errors
/// reported to the listeners, disconnecting) and its handling of the FESL connection's state changes.

#include "fesl/debug.h"
#include "fesl/error.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/accountserviceinternal.h"
#include "fesl/internal/communicator/plasmausermanagerimpl.h"
#include "fesl/internal/connection/connectiondata.h"
#include "fesl/internal/connection/connectionimpl.h"
#include "fesl/internal/connection/connectionstates.h"
#include "fesl/internal/connection/connectionstatetypes.h"
#include "fesl/internal/connectservice.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/telemetrymanager.h"

#include <exception>
#include <stdio.h>
#include <string.h>

namespace Fesl {

// The FESL connection's states (kFeslConnDisconnected, kFeslConnReady) are in fesl/internal/transactorimpl.h.




/// Creates the state machine: no states, no dispatcher (msNullDispatcher stands in), empty connection data.
// 0x8329E140
ConnectionFSM::ConnectionFSM(ServiceHubImpl *impl, unsigned int initFlags) : mDispatcher(NULL), mConnStatus(CONNECTION_NONE), mLANConnStatus(LAN_CONNECTION_NONE), mHubImpl(impl), mBlockDisconnectStateCount(0), mDisconnecting(false), mConnectListeners(false), mAuthenticateCalled(false), mConnInitFlags(initFlags), mActiveUserIndex(0)
{
    // The state names start empty (AddStateName).
    mLKey[0] = '\0';
    mStateData = new ConnectionData;
    mMasterAccountLkey[0] = '\0';
}
/// Deletes the states and the connection data.
// 0x8329E2C0
ConnectionFSM::~ConnectionFSM()
{
    // The states (the platform's SetupStates added them) belong to the machine.
    FSM::States *states = GetStatesContainer();
    for (FSM::States::iterator it = states->begin(); it != states->end(); ++it)
    {
        delete it->second;
    }

    delete mStateData;
}
// 0x8329E450
void ConnectionFSM::SetMasterAccountData(AccountLoginResult &res)
{
    Utilities::StringCopy(mMasterAccountLkey, sizeof(mMasterAccountLkey), res.GetLkey());
}





/// Runs the init allocations, initializes the subsystems and enters Init; ERR_OK or the failed subsystem's error.
// 0x8329E490
int ConnectionFSM::Start()
{
    // The services' allocations for the connection.
    static_cast<ServiceRegistrarImpl *>(ServiceHubImpl::Instance()->GetTitleParameters()->GetServiceRegistrar())->ExecuteInitAllocations();

    // Initialize the subsystems; a failed one fails the start.
    Dispatcher<ConnSubSystemListener,8> *dispatcher = ConnectionImpl::Instance()->GetSubSystemDispatcher();
    dispatcher->Dispatch(&ConnSubSystemListener::OnSubSystemInit);


    for (unsigned int counter = 0; counter < dispatcher->GetListenerCount(); ++counter)
    {
        ConnSubSystemListener *listener = dispatcher->GetListenerAtIndex(counter);
        ConnSubSystemState state = listener->GetSubSystemState();

        if (state == SUBSYSTEM_STATE_ERROR)
        {
            // That subsystem's error is the start's error.
            return listener->GetSubSystemError();
        }
    }
    // The subsystems are up: enter the first state.

    NextState(CONNSID_Init, NULL);
    return ERR_OK;
}
/// Disconnects if connected, tells the subsystems the connection goes away and runs the init deallocations.
// 0x8329E5C0
void ConnectionFSM::Stop()
{
    // Disconnect first if there is a connection (or a LAN one).

    if (GetCurrentState() != NULL && (GetConnectionStatus() != CONNECTION_NONE || GetLANConnectionStatus() != LAN_CONNECTION_NONE))
    {
        Disconnect(ERR_OK, ConnError_None, GOODBYE_CLIENT_NORMAL, "");

        // Let the disconnect state run now.
        Update();
    }
    // The subsystems go away with the connection.

    Dispatcher<ConnSubSystemListener,8> *dispatcher = ConnectionImpl::Instance()->GetSubSystemDispatcher();
    dispatcher->Dispatch(&ConnSubSystemListener::OnSubSystemDestroy);
    // Undo Start's init allocations.

    static_cast<ServiceRegistrarImpl *>(ServiceHubImpl::Instance()->GetTitleParameters()->GetServiceRegistrar())->ExecuteInitDeallocations();

}

/// Keeps the login key of the logged-in account and creates the local Plasma user.
// 0x8329E688
void ConnectionFSM::LoginPlasmaUser(const char *lkey, const char *userName, __int64 userId)
{
    // The key the services log in with.
    Utilities::StringCopy(mLKey, sizeof(mLKey), lkey);

    static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->CreateUser(PLASMA_USER_SOURCE_LOCAL, userName, userId);
}

// 0x8329E720
Dispatcher<ConnectionListener,8> *ConnectionFSM::GetDispatcher()
{
    return mDispatcher != NULL ? mDispatcher : &msNullDispatcher;
}
// 0x8329E788
void ConnectionFSM::NextState(int stateId, const FSM::StateParameters *params)
{
    // Log the change first ("ConnMgr: Switch from <state> to <state>"), by
    // name (AddStateName) or by id.
    ConnectionStates::ConnState *state = GetCurrentState();
    char buf[128];
    strcpy(buf, "ConnMgr: Switch ");
    if (state != NULL)
    {
        strcat(buf, "from ");

        StateNames::iterator it = mStateNames.find(state->GetId());
        if (it == mStateNames.end())
        {
            char numbuf[16];
            sprintf(numbuf, "%x", state->GetId());
            strcat(buf, numbuf);
        }
        else
        {
            strcat(buf, it->second.c_str());
        }
        strcat(buf, " ");
    }

    strcat(buf, "to ");

    StateNames::iterator it = mStateNames.find(stateId);
    if (it == mStateNames.end())
    {
        char numbuf[16];
        sprintf(numbuf, "%x", stateId);
        strcat(buf, numbuf);
    }
    else
    {
        strcat(buf, it->second.c_str());
    }
    strcat(buf, "\n");
    Debug::Instance()->Log(buf);
    // Only then the state changes.

    FSM::NextState(stateId, params);

}


// 0x8329E988
void ConnectionFSM::AddState(ConnStateId stateId, ConnectionStates::ConnState *state)
{
    FSM::AddState(stateId, state);
}
/// Names a state for the state change log.
// 0x8329E9C0
void ConnectionFSM::AddStateName(ConnStateId stateId, const char *name)
{
    mStateNames[stateId] = name;
    Debug::Instance()->Logf(128, "ConnMgr: State %s\n", name);
}


// 0x8329EA58
ConnectionStates::ConnState *ConnectionFSM::GetCurrentState()
{
    return static_cast<ConnectionStates::ConnState *>(FSM::GetCurrentState());
}
/**
  \brief A state's error: a failed or lost connection disconnects, the others go to the listeners (miscCode unused).
*/
// 0x8329EA88
void ConnectionFSM::ReportError(ConnErrorType errType, int errCode, int miscCode)
{
    if (errType == ConnError_ConnLost || errType == ConnError_ConnFail || errType == ConnError_LANConnFail)
    {
        Disconnect(errCode, errType, GOODBYE_CLIENT_NORMAL, "");
    }
    else
    {
        // The connection survives these; only the listeners hear of them.
        DispatchError(errType, errCode);
    }
}
/// Goes on unauthenticated (the NonAuthIdle state) after a login error.
// 0x8329EB08
void ConnectionFSM::NonAuthIdle(int errCode)
{
    ConnectionStates::NonAuthIdleParams params(errCode);
    NextState(CONNSID_NonAuthIdle, &params);
}
/**
  \brief Leaves the login and account creation prompts: back to unauthenticated idle after a silent login that
         already authenticated, or a disconnect when the login was required.
*/
// 0x8329EB88
void ConnectionFSM::CancelLoginToEA()
{
    // The states the cancel is allowed in.
    ConnStateId supportedStates[] = {
        CONNSID_PromptLogin,
        CONNSID_PromptCreateUser,
        CONNSID_PromptSuggestedAccountNames,
        CONNSID_PromptLoginSubAccount,
        CONNSID_PromptSuggestedSubAccountNames,
        CONNSID_ConnectToSubsystems,
        // End of the list.
        CONNSID_Null
    };


    for (int i = 0; supportedStates[i] != CONNSID_Null; ++i)
    {
        if (GetCurrentState()->GetId() == supportedStates[i])
        {
            const ConnectionParameters *params = GetData()->GetConnectionParameters();
            if (params->IsLoginMode(ConnectionParameters::SILENT_LOGIN_NO_DISCONNECT) && WasAuthenticateCalled())
            {
                // Already authenticated: carry on without the account.
                NextState(CONNSID_NonAuthIdle, NULL);
            }
            else if (params->IsLoginMode(ConnectionParameters::REQUIRES_LOGIN))
            {
                NextState(CONNSID_DisconnectFromFesl, NULL);
            }
            return;
        }
    }
    // Not in a state the cancel is allowed in.

    FESL_VERIFY(0 && "CancelLoginToEA not supported in current state.");
}

/// Tells the connection listeners about an error, by its type (ConnError_Custom errors are not dispatched).
// 0x8329ED48
void ConnectionFSM::DispatchError(ConnErrorType errType, int errCode)
{
    // Account creation errors worth counting.


    if (errCode == ACCOUNT_ERR_NAME_ALREADY_IN_USE || errCode == ACCOUNT_ERR_TOO_MANY_SUBACCOUNTS)
    {
        // Telemetry module 'ACCT', group 'ERRR', the error code as the
        // event.

        TelemetryHelperLogIntEvent('ACCT', 'ERRR', errCode);
    }

    if (errType == ConnError_ConnFail)
    {
        GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionFail, errCode);
    }
    else if (errType == ConnError_LANConnFail)
    {
        GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionLANFail, errCode);
    }
    else if (errType == ConnError_ConnLost)
    {
        GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionLost, errCode);
    }
    else if (errType == ConnError_PrepareForCreateAccount)
    {
        GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionPrepareForCreateAccountError, errCode);
    }
    else if (errType == ConnError_CreateAccount)
    {
        GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionCreateAccountError, errCode, 0, (const NameValuePair<int> *)NULL);
    }
    else if (errType == ConnError_LoginAccount)
    {
        GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionLoginAccountError, errCode, 0, (const NameValuePair<int> *)NULL);
    }
    else if (errType == ConnError_CreateSubAccount)
    {
        GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionCreateSubAccountError, errCode);
    }
    else if (errType == ConnError_LoginSubAccount)
    {
        GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionLoginSubAccountError, errCode);
    }
    else if (errType == ConnError_DisableSubAccount)
    {
        GetDispatcher()->Dispatch(&ConnectionListener::OnConnectionDisableSubAccountError, errCode);
    }
    else if (errType != ConnError_Custom)
    {
        FESL_VERIFY(false && "ConnMgr: Illegal Error Type");
    }
}


// 0x8329EFD8
void ConnectionFSM::Update()
{
    ConnectionStates::ConnState *state = GetCurrentState();
    if (state != NULL)
    {
        state->Update();
    }
}

// 0x8329F038
void ConnectionFSM::FinishDisconnect()
{
    mDisconnecting = false;
}
/// Says goodbye to FESL and goes to DisconnectFromFesl, resetting the login; ignored while disconnecting.
// 0x8329F068
void ConnectionFSM::Disconnect(int errCode, ConnErrorType errType, GoodbyeReason reason, const char *message)
{
    // Once only: the disconnect state and the listeners may ask again.


    if (mDisconnecting)
        return;

    mDisconnecting = true;

    // Say goodbye to the server first, if there is a connect service.
    ConnectService *cs = ServiceHubImpl::Instance()->GetConnectService();
    if (cs != NULL)
    {
        char buffer[256] = "";
        Transaction ft1(buffer, sizeof(buffer));

        if (message[0] == '\0')
        {
            // No message: send the error instead.
            char defaultMsg[128] = "";
            sprintf(defaultMsg, "ErrType=%d ErrCode=%d", errType, errCode);
            cs->Goodbye(&ft1, reason, defaultMsg);
        }
        else
        {
            cs->Goodbye(&ft1, reason, message);
        }
        // Nobody waits for the answer.
        cs->GetTransactor()->Nonblock(&ft1);
    }

    mLKey[0] = '\0';

    ConnectionStates::DisconnectFromFeslParams params(errType, errCode, ConnectionStates::DisconnectFromFeslParams::ReconnectNone, false);
    NextState(CONNSID_DisconnectFromFesl, &params);

    GetData()->Clear();

    mAuthenticateCalled = false;

    // The machine is ready for the next connect.
    Debug::Instance()->Log("ConnMgr: Resetting\n");

}
/**
  \brief Follows the FESL connection: when ready, the current state is told; when broken, the connection disconnects.
*/
// 0x8329F2B8
void ConnectionFSM::OnStateChange(int state, void *listenerInfo, void *eventInfo)
{
    ErrorEvent *ee = static_cast<ErrorEvent *>(eventInfo);

    switch (state)
    {
        case kFeslConnReady:
            // The FESL connection is up (only the FESL connection itself
            // counts, not the theater or messenger connections).

            if (listenerInfo == GetServiceHubImpl()->GetFeslConnTransactorImpl())
            {
                mConnectListeners = true;
                GetCurrentState()->OnActionConnectReady();
            }

            break;

        case kFeslConnDisconnected:
            // A connection broke; ignored when a disconnect of our own is
            // already under way.


            if (!mDisconnecting)
            {
                if (ee != NULL)
                {
                    if (ee->GetCode() != CONN_ERR_DISCONNECTED)
                    {
                        // A connect that never succeeded fails the connection; anything else loses it.
                        ConnErrorType errtype = ConnError_ConnLost;
                        int errCode = ee->GetCode();

                        // The connect itself failed: the socket, the name lookup or
                        // the connect.
                        if (errCode == CONN_ERR_CONNECT_FAILED || errCode == CONN_ERR_NAME_LOOKUP_FAILED || errCode == CONN_ERR_SOCKET_CREATE_FAILED)
                        {
                            errtype = ConnError_ConnFail;
                        }

                        // Which connection broke, for the log.
                        if (listenerInfo == GetServiceHubImpl()->GetFeslConnTransactorImpl())
                        {
                            Debug::Instance()->Log("FeslConn broken\n");
                        }
                        else if (listenerInfo == GetServiceHubImpl()->GetTheaterConnTransactorImpl())
                        {
                            Debug::Instance()->Log("TheaterConn broken\n");
                        }
                        else if (listenerInfo == GetServiceHubImpl()->GetMessengerConnTransactorImpl())
                        {
                            Debug::Instance()->Log("MessageConn broken\n");
                        }
                        // Disconnect with the connection's error.


                        Disconnect(errCode, errtype, GOODBYE_CLIENT_NORMAL, "");
                    }
                }
                else
                {
                    Disconnect(CONN_ERR_DISCONNECTED, ConnError_ConnLost, GOODBYE_CLIENT_NORMAL, "");
                }
            }
            break;
    }
}

} // namespace Fesl
