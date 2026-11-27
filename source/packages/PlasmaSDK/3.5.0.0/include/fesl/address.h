// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::InternetAddress (an IP address and port) and Fesl::Address, the game addresses of the
/// game manager (IP pairs, XUIDs, XNADDRs, ...), with the functions that create them.

#ifndef FESL_ADDRESS_H
#define FESL_ADDRESS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "encodableinterface.h"

#include <xtl.h>
#include <winsockx.h>

namespace Fesl {

class AllocationArena;
class DecodingBuffer;
class EncodingBuffer;

/// Kinds of game address (IP/port pair, XUID, XNADDR, session id, Xbox 360 session, XLSP).
enum AddressType
{
    AddressInternetPair = 0,
    AddressXuid = 1,
    AddressXnaddr = 2,
    AddressSID = 3,
    AddressXb360Session = 4,
    AddressXLSP = 5,
    AddressTypeCount = 6,
};

/// An IPv4 address and port (12 bytes with the Encodable vtable), encodable into transactions.
class InternetAddress : public Encodable
{
    unsigned int mAddr;
    unsigned short mPort;

public:
    void SetIpAndPort(const char *ip, unsigned short port);

    void IpToString(char *buf, unsigned int len) const;

    virtual int ToBuffer(EncodingBuffer &buf) const;

    virtual int FromBuffer(const DecodingBuffer &buf);

    // 0x83256D70
    unsigned int GetAddress() const
    {
        return mAddr;
    }

    // 0x83256DA0
    void SetAddress(unsigned int addr)
    {
        mAddr = addr;
    }

    // 0x82CBD550
    unsigned short GetPort() const
    {
        return mPort;
    }

    // 0x83256DD0
    void SetPort(unsigned short port)
    {
        mPort = port;
    }

    // 0x832A6968
    bool IsValid() const
    {
        return mAddr != 0;
    }

    // 0x83257090
    InternetAddress &operator=(const InternetAddress &other)
    {
        mAddr = other.mAddr;
        mPort = other.mPort;
        return *this;
    }

    // 0x83339158
    bool operator==(const InternetAddress &other)
    {
        return mAddr == other.mAddr && mPort == other.mPort;
    }

    // 0x833391E0
    bool operator!=(const InternetAddress &other)
    {
        return mAddr != other.mAddr || mPort != other.mPort;
    }

    InternetAddress(unsigned int addr, unsigned short port);

    InternetAddress();

    virtual ~InternetAddress();
};

/// A game address (abstract): its type and the demangled internet address it resolved to; the
/// Create* functions below make the concrete kinds.
class Address : public Encodable
{
protected:
    AddressType mType;
    InternetAddress mDemangledAddr;

public:
    virtual ~Address();

    AddressType GetType() const;

    // 0x83257138
    const InternetAddress *GetDemangledAddress() const
    {
        return &mDemangledAddr;
    }

    virtual void SetDemangledAddress(const InternetAddress *addr);

    virtual Address *Clone() const = 0;

    virtual int ToBuffer(EncodingBuffer &) const = 0;

    virtual int FromBuffer(const DecodingBuffer &) = 0;

protected:
    Address();
};

Address *CreateInternetAddressPair(const InternetAddress *ia, const InternetAddress *ea, AllocationArena *arena);

Address *CreateInternetAddressPair(const char *ip, unsigned short port, AllocationArena *arena);

Address *CreateInternetAddressPair(const char *internalIp, unsigned short internalPort, const char *externalIp, unsigned short externalPort, AllocationArena *arena);

Address *CreateInternetAddressPair(const DecodingBuffer &buf);

Address *CreateXuidAddress(const char *xuid, unsigned short port, AllocationArena *arena);

Address *CreateXuidAddress(const unsigned __int64 *xuid, unsigned short port, AllocationArena *arena);

Address *CreateXb360SessionAddress(const XNKID *sessionId, unsigned short port, AllocationArena *arena);

Address *CreateSIDAddress(const char *serviceId, unsigned short port, AllocationArena *arena);

Address *CreateSIDAddress(unsigned int serviceId, unsigned short port, AllocationArena *arena);

Address *CreateXLSPAddress(const char *xlspName, unsigned short port, AllocationArena *arena);

Address *CreateXnaddrAddress(const XNADDR *xnaddr, unsigned short port, AllocationArena *arena);

Address *CreateXnaddrAddress(const DecodingBuffer &buf);

// 0x83277D00
inline AddressType Address::GetType() const
{
    return mType;
}

} // namespace Fesl

#endif // FESL_ADDRESS_H
