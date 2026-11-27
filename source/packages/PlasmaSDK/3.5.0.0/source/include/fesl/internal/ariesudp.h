// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AriesUdp: the interface of the UDP transport of the Aries protocol.

#ifndef FESL_INTERNAL_ARIESUDP_H
#define FESL_INTERNAL_ARIESUDP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ariestransport.h"

namespace Fesl {

class InternetAddress;

/// Receiver of incoming UDP datagrams (the Aries UDP transport implements it; the game manager's raw
/// socket hands every datagram it reads to one): Received handles a datagram from an address,
/// IsIncomingRaw tells whether one is raw traffic (AriesUdpImpl: whether it comes from the raw send
/// address).
class PacketReceiver
{
public:
    virtual ~PacketReceiver();

    virtual bool IsIncomingRaw(const InternetAddress *, const void *, int) = 0;

    virtual bool Received(const InternetAddress *, const void *, int) = 0;
};

/// Interface that sends a raw datagram to an address (4 bytes, vtable only; the game manager's
/// connection factory implements it over its socket).
class PacketSender
{
public:
    virtual ~PacketSender();

    virtual void Send(const InternetAddress *to, const void *buffer, int length) = 0;
};

/// UDP transport of Aries packets (4 bytes, vtable only): Create makes the AriesUdpImpl, SetListener sets the listener of
/// a packet type, SetSender the object that sends the datagrams and GetReceiver gives the object that takes them in.
class AriesUdp : public AriesTransport
{
public:
    static AriesUdp *Create();

    virtual ~AriesUdp();

    virtual void SetListener(AriesTransportListener *) = 0;

    virtual void SetListener(AriesTransportListener *, int) = 0;

    virtual void SetSender(PacketSender *) = 0;

    virtual PacketReceiver *GetReceiver() = 0;
};

} // namespace Fesl

#endif // FESL_INTERNAL_ARIESUDP_H
