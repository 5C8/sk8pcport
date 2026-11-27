// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ConnectionFSM: the state machine of a Plasma connection (connect, login, account creation, disconnect),
/// which runs the ConnectionStates and reports to the connection listeners.

#ifndef FESL_INTERNAL_CONNECTION_CONNECTIONFSM_H
#define FESL_INTERNAL_CONNECTION_CONNECTIONFSM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/fixed_hash_map.h"
#include "eastl/fixed_string.h"
#include "fesl/connection.h"
#include "fesl/internal/dispatcher.h"
#include "fesl/internal/fsm.h"
#include "fesl/internal/statemachine.h"
#include "fesl/internal/theaterservice.h"

namespace Fesl {

class AccountLoginResult;
class ConnectionData;
namespace ConnectionStates {

class ConnState;

} // namespace ConnectionStates

class ServiceHubImpl;

/// The state machine of the Plasma connection (6972 bytes): an FSM of ConnectionStates::ConnState states (AddState,
/// NextState) driven by the user actions (Action) and by the FESL connection's state machine (OnStateChange); it
/// keeps the connection status, the login keys and the state names, and dispatches to the ConnectionListeners.
class ConnectionFSM : public FSM, public StateMachineListener
{
public:
    /// The user actions passed on to the current state (Action).
    enum ActionCode
    {
        Action_Connect = 0,
        Action_BeginCreateUser = 1,
        Action_CreateUser = 2,
        Action_ConnectReady = 3,
        Action_XboxLogon = 4,
        Action_Login = 5,
        Action_LoginSubAccount = 6,
        Action_CreateSubAccount = 7,
        Action_DisableSubAccount = 8,
        Action_NavigateBack = 9,
        Action_Reprompt = 10,
    };

    typedef plasma_eastl::fixed_hash_map<int,plasma_eastl::fixed_string<char,64,1>,64,65,1,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,0> StateNames;
private:
    Dispatcher<ConnectionListener,8> msNullDispatcher;
    Dispatcher<ConnectionListener,8> *mDispatcher;
    ConnectionStatus mConnStatus;
    LANConnectionStatus mLANConnStatus;
    ConnectionData *mStateData;
    ServiceHubImpl *mHubImpl;
    char mLKey[128];
    int mBlockDisconnectStateCount;
    bool mDisconnecting;
    bool mConnectListeners;
    bool mAuthenticateCalled;
    unsigned int mConnInitFlags;
    int mActiveUserIndex;
    char mMasterAccountLkey[128];
    plasma_eastl::fixed_hash_map<int,plasma_eastl::fixed_string<char,64,1>,64,65,1,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,0> mStateNames;

public:
    ConnectionFSM(ServiceHubImpl *impl, unsigned int initFlags);

    virtual ~ConnectionFSM();

    int Start();

    void Stop();

    void Update();

    void Action(ConnectionFSM::ActionCode);

    void ReportError(ConnErrorType errType, int errCode, int miscCode);

    void DispatchError(ConnErrorType errType, int errCode);

    void NonAuthIdle(int errCode);

    void CancelLoginToEA();

    void Disconnect(int errCode, ConnErrorType errType, GoodbyeReason reason, const char *message);

    void BlockDisconnectState();

    // 0x832A94F8
    bool IsDisconnectStateBlocked() const
    {
        return mBlockDisconnectStateCount > 0;
    }

    void ResumeDisconnectState();

    void FinishDisconnect();

    // 0x832A6A60
    void SetDispatcher(Dispatcher<ConnectionListener,8> *dispatcher)
    {
        mDispatcher = dispatcher;
    }

    Dispatcher<ConnectionListener,8> *GetDispatcher();

    // 0x832A7908
    ServiceHubImpl *GetServiceHubImpl()
    {
        return mHubImpl;
    }

    // 0x832A6E60
    const char *GetLoginKey() const
    {
        return mLKey;
    }

    // 0x832A6C38
    void SetActiveUserIndex(int index)
    {
        mActiveUserIndex = index;
    }

    // 0x832A6C68
    int GetActiveUserIndex() const
    {
        return mActiveUserIndex;
    }

    // 0x832A8370
    void SetConnectionStatus(ConnectionStatus status)
    {
        mConnStatus = status;
    }

    // 0x832A6C98
    ConnectionStatus GetConnectionStatus() const
    {
        return mConnStatus;
    }

    // 0x832A7A60
    void SetLANConnectionStatus(LANConnectionStatus status)
    {
        mLANConnStatus = status;
    }

    // 0x832A6DF8
    LANConnectionStatus GetLANConnectionStatus() const
    {
        return mLANConnStatus;
    }

    // 0x832A9400
    void SetAuthenticateCalled(bool authFlag)
    {
        mAuthenticateCalled = authFlag;
    }

    // 0x832A7830
    bool WasAuthenticateCalled() const
    {
        return mAuthenticateCalled;
    }

    // 0x832A6C08
    unsigned int GetConnInitFlags() const
    {
        return mConnInitFlags;
    }

    void LoginPlasmaUser(const char *lkey, const char *userName, __int64);

    void AddStateName(ConnStateId stateId, const char *name);

    void AddState(ConnStateId stateId, ConnectionStates::ConnState *state);

    ConnectionStates::ConnState *GetCurrentState();

    virtual void NextState(int stateId, const FSM::StateParameters *params);

    // 0x832A6BD8
    ConnectionData *GetData() const
    {
        return mStateData;
    }

    // 0x832A6EC0
    const char *GetMasterAccountLkey() const
    {
        return mMasterAccountLkey;
    }

    void SetMasterAccountData(AccountLoginResult &res);

protected:
    virtual void OnStateChange(int state, void *listenerInfo, void *eventInfo);
};

} // namespace Fesl

#endif // FESL_INTERNAL_CONNECTION_CONNECTIONFSM_H
