// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xenon host data of the trap2 socket layer: the winsock state each rw::Socket wraps (SocketData).
///
/// The trap2 library shipped without debug info, so this header was rebuilt from the binary (layout from
/// the Skate 2 PDB, which the Skate 1 code matches; which declarations this header held is a
/// reconstruction).

#ifndef TRAPCOMM_XENON_PRIVATE_HOSTSOCKETS_H
#define TRAPCOMM_XENON_PRIVATE_HOSTSOCKETS_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>

namespace rw {

/// The winsock socket handle with its overlapped send/receive state (events, byte counts, the
/// scatter buffers of SendScattered); copied into each rw::Socket.
struct SocketData
{
    enum
    {
        MAX_BUFFERS = 8
    };

    unsigned int sock;
    bool sendInProgress;
    bool receiveInProgress;
    int bytesSent;
    int bytesReceived;
    _OVERLAPPED sendOverlapped;
    _OVERLAPPED receiveOverlapped;
    _WSABUF sendBuffers[8];

    // 0x831BDC98
    SocketData()
    : sock(INVALID_SOCKET)
    , sendInProgress(false)
    , receiveInProgress(false)
    , bytesSent(0)
    , bytesReceived(0)
    {
    }
};

} // namespace rw

#endif // TRAPCOMM_XENON_PRIVATE_HOSTSOCKETS_H
