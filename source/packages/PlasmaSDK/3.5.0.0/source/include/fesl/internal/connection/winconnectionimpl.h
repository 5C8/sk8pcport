// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::WinConnectionImpl, the Windows implementation of the Plasma connection (PC twin of
/// xb360connectionimpl.h).

#ifndef FESL_INTERNAL_CONNECTION_WINCONNECTIONIMPL_H
#define FESL_INTERNAL_CONNECTION_WINCONNECTIONIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "connectionimpl.h"

namespace Fesl {

/// The Windows connection: a ConnectionImpl with the states every platform shares plus the Windows DirtySock connect
/// states (WinDirtyConnect, WinDirtyConnectLAN), and DirtySock startup / shutdown. There is no Xbox LIVE sign-in:
/// the login is the FESL account login (PromptLogin / PromptCreateUser), and DirtySock's NetConn decides whether a
/// network is there at all (NetConnConnect fails when the PC build reports no network).
class WinConnectionImpl : public ConnectionImpl
{
    static WinConnectionImpl *msInstance;

public:
    static WinConnectionImpl *Instance()
    {
        return WinConnectionImpl::msInstance;
    }

    WinConnectionImpl(ConnectionFSM *fsm);

    virtual void SetupStates();

    virtual int NetStartup();

    virtual void NetShutdown();

protected:
    virtual ~WinConnectionImpl();
};

} // namespace Fesl

#endif // FESL_INTERNAL_CONNECTION_WINCONNECTIONIMPL_H
