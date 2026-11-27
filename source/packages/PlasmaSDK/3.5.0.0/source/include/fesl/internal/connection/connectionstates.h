// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ConnectionStates: ConnState, the base of the states of the FESL connection state machine, and the
/// states that every platform shares (connect, login, account and sub account creation, idle, disconnect).

#ifndef FESL_INTERNAL_CONNECTION_CONNECTIONSTATES_H
#define FESL_INTERNAL_CONNECTION_CONNECTIONSTATES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/connection.h"
#include "fesl/debug.h"
#include "fesl/internal/connection/connectionfsm.h"
#include "fesl/internal/connection/connectionstatetypes.h"

namespace Fesl {

class PlasmaUser;
class Transaction;

namespace ConnectionStates {

/// Base of the states of the connection state machine (ConnectionFSM): an OnActionXxx request that the current
/// state does not handle asserts; navigating back or cancelling cancels the login to EA.
class ConnState : public FSM::State
{
public:
    ConnState(ConnectionFSM *fsm, int platform) : FSM::State(fsm), mPlatform(platform) {}  // 0x832A7A90

    // The state's id (ConnStateId) and platform: 0 for the states that every platform shares, 1 for the Xbox 360
    // states (Xb360State::Cast tells them apart by it).
    ConnStateId GetId() const { return static_cast<ConnStateId>(FSM::State::GetId()); }  // 0x832A7740
    int GetPlatform() const { return mPlatform; }  // 0x832A9FF8

    // Entering and leaving a state do nothing unless the state overrides them.

    virtual void OnEntry(const FSM::StateParameters *params) {}  // 0x832A7BD0
    virtual void OnExit(int nextStateId) {}  // 0x832A7BF8

    // Update runs while the state is the current one. ConnectionFSM passes each request (OnActionXxx) on to the
    // current state; a state that does not expect the request asserts.
    virtual void Update() {}  // 0x832A7C20

    virtual void OnActionBeginCreateUser() {  // 0x832A7C40
        FESL_ASSERT(0 && "Illegal Action requested on current state.");
    }
    virtual void OnActionConnect() {  // 0x832A7CB8
        FESL_ASSERT(0 && "Illegal Action requested on current state.");
    }
    virtual void OnActionLANConnect() {  // 0x832A7D30
        FESL_ASSERT(0 && "Illegal Action requested on current state.");
    }
    virtual void OnActionAuthenticate() {  // 0x832A7DA8
        FESL_ASSERT(0 && "Illegal Action requested on current state.");
    }
    virtual void OnActionConnectReady() {  // 0x832A7E20
        FESL_ASSERT(0 && "Illegal Action requested on current state.");
    }
    virtual void OnActionProfileSelectedHandlingFinished() {  // 0x832A7E98
        FESL_ASSERT(0 && "Illegal Action requested on current state.");
    }
    virtual void OnActionCreateUser(const CreateAccountParameters *params) {  // 0x832A7F10
        FESL_ASSERT(0 && "Illegal Action requested on current state.");
    }

    virtual void OnActionLogin(const char *name, const char *password, const char *encryptedInfo,
                               bool returnEncryptedInfo) {  // 0x832A7F90
        FESL_ASSERT(0 && "Illegal Action requested on current state.");
    }
    virtual void OnActionLoginSubAccount(const char *name) {  // 0x832A8018
        FESL_ASSERT(0 && "Illegal Action requested on current state.");
    }
    virtual void OnActionCreateSubAccount(const CreateSubAccountParameters *params) {  // 0x832A8098
        FESL_ASSERT(0 && "Illegal Action requested on current state.");
    }
    virtual void OnActionDisableSubAccount(const char *name) {  // 0x832A8118
        FESL_ASSERT(0 && "Illegal Action requested on current state.");
    }
    virtual void OnActionReprompt() {  // 0x832A8198
        FESL_ASSERT(0 && "Illegal Action requested on current state.");
    }

    virtual void OnActionNavigateBack() {  // 0x832A8210
        GetFSM()->CancelLoginToEA();
    }
    virtual void OnActionCancelLoginToEA() {  // 0x832A8240
        GetFSM()->CancelLoginToEA();
    }

protected:
    ConnectionFSM *GetFSM() { return static_cast<ConnectionFSM *>(FSM::State::GetFSM()); }  // 0x832A79C8
    ServiceHubImpl *GetServiceHubImpl() { return GetFSM()->GetServiceHubImpl(); }  // 0x832A7A28
    PlasmaUser *GetLocalPlasmaUser();
    bool SilentLoginFailed(int err);

private:
    int mPlatform;
};

/// Most name keywords that CreateAccountParameters and CreateSubAccountParameters take for suggested names
/// (SetSuggestNameKeywords, SetNameKeywords assert it).
enum { MAX_SUGGESTED_NAMES = 4 };

/// The states that start a connection. Init waits for OnActionConnect, which goes on to Preconnect (online), or
/// for OnActionLANConnect, which goes on to PreconnectLAN. Preconnect and PreconnectLAN run the connect
/// allocations of the title's service registrar, then go on to the platform's DirtySock connect state
/// (CONNSID_DirtyConnect, passing their parameters on, or CONNSID_DirtyConnectLAN).
class Init : public ConnState
{
public:
    Init(ConnectionFSM *fsm) : ConnState(fsm, 0) {}  // 0x832A95B0
    virtual void OnEntry(const FSM::StateParameters *params);
    virtual void OnActionConnect();
    virtual void OnActionLANConnect();
};

class Preconnect : public ConnState
{
public:
    Preconnect(ConnectionFSM *fsm) : ConnState(fsm, 0) {}  // 0x832A9680
    virtual void OnEntry(const FSM::StateParameters *params);
};

class PreconnectLAN : public ConnState
{
public:
    PreconnectLAN(ConnectionFSM *fsm) : ConnState(fsm, 0) {}  // 0x832A9750
    virtual void OnEntry(const FSM::StateParameters *params);
};

// The DirtySock connect states (CONNSID_DirtyConnect, CONNSID_DirtyConnectLAN) and the other platform states are
// declared per platform: Xb360State and its states in xb360connectionstates.h, the Windows ones in
// winconnectionstates.h.

/// State that connects to a LAN instead of FESL: asks the connection subsystems for their LAN connections and,
/// once all are ready, reports LAN_CONNECTION_READY and goes on to Idle (an error state reports
/// ConnError_LANConnFail).
class ConnectToLAN : public ConnState
{
public:
    ConnectToLAN(ConnectionFSM *fsm) : ConnState(fsm, 0) {}  // 0x832A9820
    virtual void OnEntry(const FSM::StateParameters *formal);
};

/// State that connects to FESL and waits until the connection is ready.
class ConnectToFesl : public ConnState
{
public:
    ConnectToFesl(ConnectionFSM *fsm);

    virtual void OnEntry(const FSM::StateParameters *formal);
    virtual void OnActionConnectReady();
};

/// State that prompts for the login and authenticates the user, or starts the account creation.
class PromptLogin : public ConnState
{
public:
    PromptLogin(ConnectionFSM *fsm);

    virtual void OnEntry(const FSM::StateParameters *params);
    virtual void OnActionLogin(const char *name, const char *password, const char *encryptedInfo, bool returnEncryptedInfo);
    virtual void OnActionBeginCreateUser();
    virtual void OnActionReprompt();

private:
    void Login(const char *name, const char *password, const char *encryptedInfo, bool returnEncryptedInfo);
    void OnLoginCb(Transaction *res, void *formal);

    int mLoginTxnRequest;
    bool mSilentLoginWithELI;
    char mLoginName[32];
};

/// State that gets the terms of service and the country list before an account is created.
class PrepareForCreate : public ConnState
{
public:
    PrepareForCreate(ConnectionFSM *fsm, bool getCountryList, bool disconnectOnBack);
    virtual ~PrepareForCreate();

    virtual void OnEntry(const FSM::StateParameters *params);
    virtual void OnExit(int nextStateId);
    virtual void OnActionNavigateBack();
    virtual void OnActionReprompt();

private:
    void GetTOS();
    void OnTOSCb(Transaction *res, void *autoCreate);
    void GetCountryList();
    void OnCountryListCb(Transaction *res, void *autoCreate);

    bool mGetCountryList;
    bool mDisconnectOnBack;
};

/// State that prompts for and creates a new user account (CreateAccountParameters).
class PromptCreateUser : public ConnState
{
public:
    PromptCreateUser(ConnectionFSM *fsm);
    virtual ~PromptCreateUser();

    virtual void OnEntry(const FSM::StateParameters *params);
    virtual void OnExit(int nextStateId);
    virtual void OnActionCreateUser(const CreateAccountParameters *params);
    virtual void OnActionNavigateBack();
    virtual void OnActionReprompt();

private:
    void CreateUser(const CreateAccountParameters *acctParams);
    void OnCreateUserCb(Transaction *res, void *formal);

    CreateAccountParameters mStoredParams;
    int mCreateUserTxnId;
    char mLoginName[32];
    char mPassword[32];
};

/// State that offers suggested account names for an account that is being created.
class PromptSuggestedAccountNames : public ConnState
{
public:
    PromptSuggestedAccountNames(ConnectionFSM *fsm);
    virtual ~PromptSuggestedAccountNames();

    virtual void OnEntry(const FSM::StateParameters *params);
    virtual void OnExit(int nextStateId);
    virtual void OnActionCreateUser(const CreateAccountParameters *params);
    virtual void OnActionNavigateBack();
    virtual void OnActionReprompt();

private:
    void OnNameQueryCb(Transaction *res, void *formal);

    CreateAccountParameters *mStoredParams;
    int mSuggestNamesTxnId;
};

/// State that logs in, creates or disables a sub account of the user.
class PromptLoginSubAccount : public ConnState
{
public:
    PromptLoginSubAccount(ConnectionFSM *fsm);
    virtual ~PromptLoginSubAccount();

    virtual void OnEntry(const FSM::StateParameters *params);
    virtual void OnExit(int nextStateId);
    virtual void OnActionLoginSubAccount(const char *name);
    virtual void OnActionCreateSubAccount(const CreateSubAccountParameters *params);
    virtual void OnActionDisableSubAccount(const char *name);
    virtual void OnActionNavigateBack();
    virtual void OnActionReprompt();

private:
    void CreateSubAccount(const CreateSubAccountParameters *params);
    void LoginSubAccount(const char *name);
    void OnSubAccountLoginCb(Transaction *res, void *formal);
    void OnSubAccountDisableCb(Transaction *res, void *formal);
    void OnSubAccountCreateCb(Transaction *res, void *formal);
    void OnSubAccountEnumCb(Transaction *res, void *formal);

    CreateSubAccountParameters *mStoredParams;
    int mLoginTxnId;
    int mCreateTxnId;
    int mDisableTxnId;
    char mLoginName[32];
};

/// State that offers suggested sub account names for a sub account that is being created.
class PromptSuggestedSubAccountNames : public ConnState
{
public:
    PromptSuggestedSubAccountNames(ConnectionFSM *fsm);
    virtual ~PromptSuggestedSubAccountNames();

    virtual void OnEntry(const FSM::StateParameters *params);
    virtual void OnExit(int nextStateId);
    virtual void OnActionCreateSubAccount(const CreateSubAccountParameters *params);
    virtual void OnActionNavigateBack();
    virtual void OnActionReprompt();

private:
    void OnNameQueryCb(Transaction *res, void *formal);

    CreateSubAccountParameters *mStoredParams;
    int mSuggestNamesTxnId;
};

/// State that makes the auxiliary (Theater and Messenger) connections and watches both state machines.
class MakeAuxiliaryConnections : public ConnState, public StateMachineListener
{
public:
    MakeAuxiliaryConnections(ConnectionFSM *fsm);

    virtual void OnEntry(const FSM::StateParameters *formal);
    virtual void Update();
    virtual void OnStateChange(int state, void *listenerInfo, void *eventInfo);

private:
    bool mTheaterConnected;
    bool mMessengerConnected;
};

/// State that connects the connection subsystems after the login: OnEntry asks them to connect, Update idles them
/// until all are connected (CONNECTION_READY, go on to Idle) or one fails (ConnError_ConnFail).
class ConnectToSubsystems : public ConnState
{
public:
    ConnectToSubsystems(ConnectionFSM *fsm);

    virtual void OnEntry(const FSM::StateParameters *formal);
    virtual void OnExit(int nextStateId) {}  // 0x832A91F8
    virtual void Update();
};

/// State of an established connection that waits for the next request.
class Idle : public ConnState
{
public:
    Idle(ConnectionFSM *fsm);

    virtual void OnEntry(const FSM::StateParameters *formal);
    virtual void OnActionLANConnect();
    virtual void OnActionNavigateBack();
};

/// State of a connection that is not authenticated yet; leaves on OnActionAuthenticate.
class NonAuthIdle : public ConnState
{
public:
    NonAuthIdle(ConnectionFSM *fsm);

    virtual void OnEntry(const FSM::StateParameters *fsm);
    virtual void Update();
    virtual void OnActionAuthenticate();

private:
    int mErrCode;
    bool mDispatchReady;
};

/// State that disconnects from FESL (DisconnectFromFeslParams, optionally on the next update).
class DisconnectFromFesl : public ConnState
{
public:
    DisconnectFromFesl(ConnectionFSM *fsm);

    virtual void OnEntry(const FSM::StateParameters *p);
    virtual void Update();
    virtual void OnActionConnect();
    virtual void OnActionLANConnect();

private:
    DisconnectFromFeslParams mDisconnectParams;
    bool mDisconnectOnUpdate;
};

} // namespace ConnectionStates
} // namespace Fesl

#endif // FESL_INTERNAL_CONNECTION_CONNECTIONSTATES_H
