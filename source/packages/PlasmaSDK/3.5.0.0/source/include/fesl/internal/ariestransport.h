// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AriesTransport: the transport of Aries packets (the Fesl/Theater wire messages), its listener and
/// the packet.

#ifndef FESL_INTERNAL_ARIESTRANSPORT_H
#define FESL_INTERNAL_ARIESTRANSPORT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/address.h"

namespace Fesl {

class AriesTransportListener;

/// One Aries packet: the kind and code of its header, the body text and its size, and for UDP the peer
/// address (TransactorImpl::PacketArrived copies them into a Transaction).
class AriesPacket
{
public:
    int mKind;
    int mCode;
    char *mBody;
    unsigned int mSize;
    bool mMode;
    InternetAddress mAddress;

    // 0x83257E80
    AriesPacket()
        : mKind(0),
          mCode(0),
          mBody(NULL),
          mSize(0),
          mMode(false),
          mAddress()
    {
    }
};

/// A connection that sends and receives Aries packets (FeslAriesConnImpl over TCP, AriesUdpImpl over UDP):
/// Idle polls it and passes connection events and received packets to the listener.
class AriesTransport
{
public:
    virtual ~AriesTransport();

    virtual void SetListener(AriesTransportListener *facl) = 0;

    virtual int Idle(unsigned long curMillis) = 0;

    virtual int SendPacket(AriesPacket *fap) = 0;
};

/// Receiver of an AriesTransport's connection events and packets.
class AriesTransportListener
{
public:
    // 0x83277848
    virtual ~AriesTransportListener()
    {
    }

    virtual void ConnMade() = 0;

    virtual void ConnBroken() = 0;

    virtual void ConnError(int err) = 0;

    virtual void PacketArrived(AriesPacket &fap) = 0;
};

} // namespace Fesl

#endif // FESL_INTERNAL_ARIESTRANSPORT_H
