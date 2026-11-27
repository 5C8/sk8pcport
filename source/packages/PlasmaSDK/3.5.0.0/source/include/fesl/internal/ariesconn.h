// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AriesConn: Aries transport that runs over a socket.

#ifndef FESL_INTERNAL_ARIESCONN_H
#define FESL_INTERNAL_ARIESCONN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ariestransport.h"

namespace Fesl {

class InternetAddress;

/// Aries transport over a socket (4 bytes, vtable only): connect to an InternetAddress, with or without SSL,
/// disconnect, activity timeout and a debug switch that forces the connection closed. Create makes the
/// FeslAriesConnImpl.
class AriesConn : public AriesTransport
{
public:
    static AriesConn *Create(unsigned int fragmentationSize);

    virtual ~AriesConn();

    virtual int ConnectSocket(InternetAddress *, bool) = 0;

    virtual int DisconnectSocket() = 0;

    virtual void UseActivityTimeout(unsigned long) = 0;

    virtual void DebugForceConnectionClosed() = 0;
};

} // namespace Fesl

#endif // FESL_INTERNAL_ARIESCONN_H
