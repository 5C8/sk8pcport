// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Windows connection states: DirtySock connects to the network (NetConnConnect) before the FESL connection
/// starts; the LAN variant only connects when the network is not up yet.

#include "fesl/internal/connection/winconnectionstates.h"

#include "fesl/error.h"
#include "fesl/internal/connection/connectionfsm.h"

#include "netconn.h"

namespace Fesl {
namespace ConnectionStates {









// The constructors are not in the Xbox 360 binary (nothing created these states there); the PC build's
// WinConnectionImpl does. Platform 0: they are not Xb360States.
WinDirtyConnect::WinDirtyConnect(Fesl::ConnectionFSM *fsm) : ConnState(fsm, 0), mIsConnecting(false)
{
}

WinDirtyConnectLAN::WinDirtyConnectLAN(Fesl::ConnectionFSM *fsm) : ConnState(fsm, 0), mIsConnecting(false)
{
}

/// Starts the DirtySock network connection; a failure to start is reported as ConnError_ConnFail.
// 0x832A4178
void WinDirtyConnect::OnEntry(const Fesl::FSM::StateParameters *)
{
    GetFSM()->SetConnectionStatus(CONNECTION_STARTED);
    mIsConnecting = NetConnConnect(NULL, NULL) >= 0;
    if (!mIsConnecting)
    {
        // NetConnConnect failed at once.
        mIsConnecting = false;
        GetFSM()->ReportError(ConnError_ConnFail, CONN_ERR_CONNECT_FAILED, 0);
    }
}
/// Waits for DirtySock: online starts the FESL connection, a failure is reported.
// 0x832A4208
void WinDirtyConnect::Update()
{
    if (mIsConnecting)
    {
        int status = NetConnStatus('conn', 0, NULL, 0);
        if (status == '+onl')
        {
            GetFSM()->NextState(CONNSID_ConnectToFesl, NULL);
        }
        else if ((status >> 24) == '-')
        {
            GetFSM()->ReportError(ConnError_ConnFail, CONN_ERR_CONNECT_FAILED, 0);
            mIsConnecting = false;
        }
    }
}
// 0x832A42E0
void WinDirtyConnectLAN::OnEntry(const Fesl::FSM::StateParameters *)
{
    // The network may be connected already.
    if (GetFSM()->GetConnectionStatus() != CONNECTION_READY)
    {
        NetConnConnect(NULL, NULL);
    }

    GetFSM()->NextState(CONNSID_ConnectToLAN, NULL);
}

} // namespace ConnectionStates
} // namespace Fesl
