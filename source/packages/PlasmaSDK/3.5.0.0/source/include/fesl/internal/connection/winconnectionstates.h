// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ConnectionStates::WinDirtyConnect and WinDirtyConnectLAN: the Windows connection states of the Fesl connection state machine.

#ifndef FESL_INTERNAL_CONNECTION_WINCONNECTIONSTATES_H
#define FESL_INTERNAL_CONNECTION_WINCONNECTIONSTATES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/internal/connection/connectionstates.h"

namespace Fesl {

class ConnectionFSM;

namespace ConnectionStates {

/// Connection state of the Windows build: OnEntry starts NetConnConnect, Update waits for the DirtySock connection status
/// and then moves the state machine on, or reports ConnError_ConnFail.
class WinDirtyConnect : public ConnState
{
    bool mIsConnecting;

public:
    WinDirtyConnect(Fesl::ConnectionFSM *fsm);

    virtual void OnEntry(const Fesl::FSM::StateParameters *params);

    virtual void Update();
};

/// Connection state of the Windows build for LAN play: OnEntry starts NetConnConnect unless the connection is ready, then
/// moves the state machine on at once.
class WinDirtyConnectLAN : public ConnState
{
    bool mIsConnecting;

public:
    WinDirtyConnectLAN(Fesl::ConnectionFSM *fsm);

    virtual void OnEntry(const Fesl::FSM::StateParameters *params);
};

} // namespace ConnectionStates
} // namespace Fesl

#endif // FESL_INTERNAL_CONNECTION_WINCONNECTIONSTATES_H
