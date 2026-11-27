// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Xb360ConnectionImpl, the Xbox 360 implementation of the Plasma connection.

#ifndef FESL_INTERNAL_CONNECTION_XB360CONNECTIONIMPL_H
#define FESL_INTERNAL_CONNECTION_XB360CONNECTIONIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "connectionimpl.h"

#include <xbox.h>
#include <xonline.h>

namespace Fesl {

/// The Xbox 360 connection (176 bytes): a ConnectionImpl with the Xbox 360 connection states (SetupStates), XNet
/// startup and shutdown, and an XNotify listener whose system notifications (sign-in changes, system UI)
/// InternalIdle forwards to the current Xb360State; DispatchGameInvite passes a game invite (the inviter's XUID)
/// to the connection listeners. msInstance is the one instance (Instance).
class Xb360ConnectionImpl : public ConnectionImpl
{
    static Xb360ConnectionImpl *msInstance;
    void *mXNotifyListener;
    _XUSER_SIGNIN_STATE mLastSignInState;

public:
    // 0x83277F90
    static Xb360ConnectionImpl *Instance()
    {
        return Xb360ConnectionImpl::msInstance;
    }

    Xb360ConnectionImpl(ConnectionFSM *fsm);

    virtual void SwitchActiveUserIndex(int index);

    virtual void SetupStates();

    virtual int NetStartup();

    virtual void NetShutdown();

    void DispatchGameInvite(int userIndex, _XINVITE_INFO *inviteInfo);

protected:
    virtual ~Xb360ConnectionImpl();

    virtual void InternalIdle();
};

} // namespace Fesl

#endif // FESL_INTERNAL_CONNECTION_XB360CONNECTIONIMPL_H
