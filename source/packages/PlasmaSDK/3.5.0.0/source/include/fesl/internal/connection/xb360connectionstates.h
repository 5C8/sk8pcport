// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ConnectionStates: Xb360State, the base of the Xbox 360 states of the FESL connection state machine, and
/// those states (DirtySock connect, sign-in UI, login, idle, account creation).

#ifndef FESL_INTERNAL_CONNECTION_XB360CONNECTIONSTATES_H
#define FESL_INTERNAL_CONNECTION_XB360CONNECTIONSTATES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "connectionstates.h"

#include <xbox.h>
#include <xonline.h>

namespace Fesl {

class ConnectionFSM;
class Transaction;

namespace ConnectionStates {

/// ConnState platform of the Xbox 360 states (the states every platform shares have 0).
enum { kConnStatePlatformXb360 = 1 };

/// Base of the Xbox 360 connection states: Xb360ConnectionImpl::InternalIdle passes the XNotify system
/// notifications (sign-in changes, system UI shown or hidden) to the current state, if it is one of these (Cast).
class Xb360State : public ConnState
{
public:
    // 0x832A9948
    Xb360State(Fesl::ConnectionFSM *fsm)
    : ConnState(fsm, kConnStatePlatformXb360)
    {
    }

    /**
      \brief The state as an Xbox 360 state.
      \param state  A connection state, or NULL.
      \return       state as an Xb360State when it is one (its platform is kConnStatePlatformXb360), else NULL.
    */
    // 0x832A9F90
    static Xb360State *Cast(ConnState *state)
    {
        return (state != NULL && state->GetPlatform() == kConnStatePlatformXb360) ? static_cast<Xb360State *>(state)
                                                                                    : NULL;
    }

    // 0x832A9998
    virtual void OnXNotifySysSignInChanged(unsigned long dwUserMask)
    {
    }

    // 0x832A99C0
    virtual void OnXNotifySysUI(bool isShow)
    {
    }
};

/// State that brings up the DirtySock network connection on Xbox Live (CONNSID_DirtyConnect); mConnecting is set
/// while the connect is under way.
class Xb360DirtyConnect : public Xb360State
{
    bool mConnecting;

public:
    // 0x832A98F0
    Xb360DirtyConnect(Fesl::ConnectionFSM *fsm)
    : Xb360State(fsm)
    , mConnecting(false)
    {
    }

    virtual void OnEntry(const Fesl::FSM::StateParameters *params);

    virtual void Update();
};

/// State that brings up the DirtySock network connection for a LAN game (CONNSID_DirtyConnectLAN).
class Xb360DirtyConnectLAN : public Xb360State
{
public:
    // 0x832A9AE8
    Xb360DirtyConnectLAN(Fesl::ConnectionFSM *fsm)
    : Xb360State(fsm)
    {
    }

    virtual void OnEntry(const Fesl::FSM::StateParameters *formal);

    virtual void Update();
};

/// State that shows the Xbox 360 sign-in UI and waits until it is gone and the sign-in has settled: mUIgone and
/// mSigninChange come from the XNotify notifications, mXUserState and mCurrentSignInId are the active user's sign-in
/// state and XUID.
class Xb360ShowSigninUI : public Xb360State
{
    bool mSigninChange;
    bool mUIgone;
    _XUSER_SIGNIN_STATE mXUserState;
    unsigned __int64 mCurrentSignInId;

public:
    // 0x832A9BB8
    Xb360ShowSigninUI(Fesl::ConnectionFSM *fsm)
    : Xb360State(fsm)
    , mSigninChange(false)
    , mUIgone(false)
    , mCurrentSignInId(0)
    {
    }

    virtual void OnEntry(const Fesl::FSM::StateParameters *formal);

    virtual void Update();

    virtual void OnXNotifySysUI(bool isShow);

    virtual void OnXNotifySysSignInChanged(unsigned long dwUserMask);

    virtual void OnActionProfileSelectedHandlingFinished();
};

/// State that logs the signed-in Xbox 360 user in to FESL (OnLoginCb receives the result).
class Xb360Login : public Xb360State
{
public:
    // 0x832A9CA8
    Xb360Login(Fesl::ConnectionFSM *fsm)
    : Xb360State(fsm)
    {
    }

    virtual void OnEntry(const Fesl::FSM::StateParameters *params);

    virtual void OnActionReprompt();

private:
    void OnLoginCb(Fesl::Transaction *res, void *formal);
};

/// The connected state on Xbox 360: keeps the account up to date from the Xbox Live user info (mXGetInfoResponse,
/// UpdateAccount) and can switch to a LAN connection.
class Xb360Idle : public Xb360State
{
    _GET_USER_INFO_RESPONSE *mXGetInfoResponse;

public:
    // 0x832A9D78
    Xb360Idle(Fesl::ConnectionFSM *fsm)
    : Xb360State(fsm)
    , mXGetInfoResponse(NULL)
    {
    }

    // 0x832A9DD0
    virtual void OnEntry(const Fesl::FSM::StateParameters *params)
    {
        mXGetInfoResponse = NULL;
    }

    virtual void Update();

    virtual void OnActionLANConnect();

private:
    void UpdateAccount(_GET_USER_INFO_RESPONSE *userInfo);
};

/// State that creates a FESL account for the Xbox 360 user: reads the Xbox Live user info (mXGetInfoRequest,
/// mXGetInfoResponse), creates the account with mCreateParams (mCreateUserTxnId is the transaction) and handles the
/// terms of service.
class Xb360PromptCreateUser : public Xb360State
{
    int mCreateUserTxnId;
    Fesl::CreateAccountParameters mCreateParams;
    _XOVERLAPPED *mXGetInfoRequest;
    _GET_USER_INFO_RESPONSE *mXGetInfoResponse;

public:
    // 0x832A9E80
    Xb360PromptCreateUser(Fesl::ConnectionFSM *fsm)
    : Xb360State(fsm)
    , mCreateUserTxnId(0)
    , mCreateParams()
    , mXGetInfoRequest(NULL)
    , mXGetInfoResponse(NULL)
    {
    }

    virtual void OnEntry(const Fesl::FSM::StateParameters *formal);

    virtual void OnExit(int nextStateId);

    virtual void Update();

    virtual void OnActionCreateUser(const Fesl::CreateAccountParameters *acctParams);

    virtual void OnActionReprompt();

    virtual void OnActionNavigateBack();

private:
    int CreateUser(const Fesl::CreateAccountParameters *params, _GET_USER_INFO_RESPONSE *userInfo);

    void OnCreateUserCb(Fesl::Transaction *res, void *formal);

    void OnTOSCb(Fesl::Transaction *res, void *formal);
};

} // namespace ConnectionStates
} // namespace Fesl

#endif // FESL_INTERNAL_CONNECTION_XB360CONNECTIONSTATES_H
