// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Fesl::Address implementations: internet address pairs, service id, XLSP, Xbox 360 session, XNADDR
/// and XUID addresses (each allocated through HeapStore and encodable to and from buffers).

#ifndef FESL_INTERNAL_ADDRESSIMPL_H
#define FESL_INTERNAL_ADDRESSIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "heapstore.h"
#include "fesl/address.h"

#include <winsockx.h>

namespace Fesl {

class DecodingBuffer;
class EncodingBuffer;

/// An address made of two internet addresses of a host: the internal (LAN) and the external (public) one.
class InternetAddressPair : public Address, public HeapStore
{
protected:
    InternetAddress mInternalAddress;
    InternetAddress mExternalAddress;

public:
    InternetAddressPair();

    virtual ~InternetAddressPair();

    // 0x83256E30
    InternetAddress *GetInternalAddress()
    {
        return &mInternalAddress;
    }

    // 0x83256E60
    InternetAddress *GetExternalAddress()
    {
        return &mExternalAddress;
    }

    // 0x83335B20
    void SetInternalAddress(const InternetAddress *address)
    {
        if (address != NULL)
            mInternalAddress = *address;
    }

    // 0x83339268
    void SetExternalAddress(const InternetAddress *address)
    {
        if (address != NULL)
            mExternalAddress = *address;
    }

    virtual Address *Clone() const;

    virtual int ToBuffer(EncodingBuffer &buf) const;

    virtual int FromBuffer(const DecodingBuffer &buf);
};

/// An address given as a service id and service port.
class SIDAddress : public Address, public HeapStore
{
protected:
    unsigned int mServiceId;
    unsigned short mServicePort;

public:
    // 0x832CA1A8
    unsigned int GetServiceId() const
    {
        return mServiceId;
    }

    // 0x83339F90
    unsigned short GetServicePort() const
    {
        return mServicePort;
    }

    void SetServiceIdAndPort(unsigned int serviceId, unsigned short port);

    void SetServiceIdAndPort(const char *serviceId, unsigned short port);

    virtual Address *Clone() const;

    virtual int ToBuffer(EncodingBuffer &buf) const;

    virtual int FromBuffer(const DecodingBuffer &buf);

protected:
    // the factories make the address with its protected constructor
    friend Address *CreateSIDAddress(const char *serviceId, unsigned short port, AllocationArena *arena);
    friend Address *CreateSIDAddress(unsigned int serviceId, unsigned short port, AllocationArena *arena);

    SIDAddress();

    virtual ~SIDAddress();
};

/// The address of an Xbox LIVE Server Platform (XLSP) service: its name and service port.
class XLSPAddress : public Address, public HeapStore
{
protected:
    char mName[64];
    unsigned short mServicePort;

public:
    // 0x83339FC0
    const char *GetName() const
    {
        return mName;
    }

    // 0x83339FF0
    unsigned short GetServicePort() const
    {
        return mServicePort;
    }

    void SetNameAndPort(const char *xlspName, unsigned short port);

    virtual Address *Clone() const;

    virtual int ToBuffer(EncodingBuffer &buf) const;

    virtual int FromBuffer(const DecodingBuffer &buf);

protected:
    // the factory makes the address with its protected constructor
    friend Address *CreateXLSPAddress(const char *xlspName, unsigned short port, AllocationArena *arena);

    XLSPAddress();

    virtual ~XLSPAddress();
};

/// The address of an Xbox 360 session: its session id (XNKID) and port.
class Xb360SessionAddress : public Address, public HeapStore
{
protected:
    XNKID mSessionId;
    unsigned short mXPort;

public:
    void SetSessionIdAndPort(const XNKID *sessionId, unsigned short port);

    // 0x83277D60
    XNKID GetSessionId() const
    {
        return mSessionId;
    }

    // 0x8333A050
    unsigned short GetXPort() const
    {
        return mXPort;
    }

    virtual Address *Clone() const;

    virtual int ToBuffer(EncodingBuffer &buf) const;

    virtual int FromBuffer(const DecodingBuffer &buf);

protected:
    // the factory makes the address with its protected constructor
    friend Address *CreateXb360SessionAddress(const XNKID *sessionId, unsigned short port, AllocationArena *arena);

    Xb360SessionAddress();

    virtual ~Xb360SessionAddress();
};

/// An Xbox 360 network address (XNADDR) and port.
class XnaddrAddress : public Address, public HeapStore
{
protected:
    XNADDR mXnaddr;
    unsigned short mXPort;

public:
    XnaddrAddress();

    virtual ~XnaddrAddress();

    // 0x83335BC0
    const XNADDR *GetXnaddr() const
    {
        return &mXnaddr;
    }

    // 0x8333A020
    unsigned short GetXPort() const
    {
        return mXPort;
    }

    void SetXPort(unsigned short);

    void SetXnaddrAndPort(const XNADDR *xnaddr, unsigned short port);

    virtual Address *Clone() const;

    virtual int ToBuffer(EncodingBuffer &buf) const;

    virtual int FromBuffer(const DecodingBuffer &buf);
};

/// An address given as an Xbox user id (XUID) and port.
class XuidAddress : public Address, public HeapStore
{
protected:
    unsigned __int64 mXuid;
    unsigned short mXPort;

public:
    void SetXuidAndPort(const unsigned __int64 *xuid, unsigned short port);

    void SetXuidAndPort(const char *xuid, unsigned short port);

    // 0x83277D30
    unsigned __int64 GetXuid() const
    {
        return mXuid;
    }

    unsigned short GetXPort() const;

    virtual Address *Clone() const;

    virtual int ToBuffer(EncodingBuffer &buf) const;

    virtual int FromBuffer(const DecodingBuffer &buf);

protected:
    // the factories make the address with its protected constructor
    friend Address *CreateXuidAddress(const char *xuid, unsigned short port, AllocationArena *arena);
    friend Address *CreateXuidAddress(const unsigned __int64 *xuid, unsigned short port, AllocationArena *arena);

    XuidAddress();

    virtual ~XuidAddress();
};

} // namespace Fesl

#endif // FESL_INTERNAL_ADDRESSIMPL_H
