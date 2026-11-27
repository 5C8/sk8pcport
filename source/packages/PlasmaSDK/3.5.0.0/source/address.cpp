// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::InternetAddress, Fesl::Address and the concrete addresses (internet address pair, service id, XLSP,
/// XUID, Xbox 360 session, XNADDR): the Create* factories, cloning and encoding to and from buffers.

#include "fesl/address.h"
#include "fesl/debug.h"
#include "fesl/gamemanager/encodable.h"
#include "fesl/internal/addressimpl.h"
#include "fesl/internal/util.h"


#include <stdio.h>
#include <string.h>
#include <winsockx.h>

namespace Fesl {
/**
  \brief Creates an internet address pair from two internet addresses.
  \param ia     The internal (LAN) address to copy, or NULL.
  \param ea     The external (public) address to copy, or NULL.
  \param arena  The arena to allocate the address from, or NULL for the Fesl heap.
  \return       The new address.
*/
// 0x8321C528
Address *CreateInternetAddressPair(const InternetAddress *ia, const InternetAddress *ea, AllocationArena *arena)
{
    InternetAddressPair *addr = NULL;
    if (arena != NULL)
    {
        addr = (InternetAddressPair *)arena->Alloc(sizeof(InternetAddressPair), true);
        addr = new (addr) InternetAddressPair();
    }
    else
    {
        addr = new InternetAddressPair();
    }

    if (ia != NULL)
    {
        addr->GetInternalAddress()->SetAddress(ia->GetAddress());
        addr->GetInternalAddress()->SetPort(ia->GetPort());
    }

    if (ea != NULL)
    {
        addr->GetExternalAddress()->SetAddress(ea->GetAddress());
        addr->GetExternalAddress()->SetPort(ea->GetPort());
    }

    return addr;
}
// 0x8321C6A8
Address *CreateInternetAddressPair(const char *ip, unsigned short port, AllocationArena *arena)
{
    InternetAddressPair *addr = NULL;
    if (arena != NULL)
    {
        addr = (InternetAddressPair *)arena->Alloc(sizeof(InternetAddressPair), true);
        addr = new (addr) InternetAddressPair();
    }
    else
    {
        addr = new InternetAddressPair();
    }

    addr->GetInternalAddress()->SetIpAndPort(ip, port);
    return addr;
}


// 0x8321C7A8
Address *CreateInternetAddressPair(const char *internalIp, unsigned short internalPort, const char *externalIp, unsigned short externalPort, AllocationArena *arena)
{
    InternetAddressPair *addr = NULL;
    if (arena != NULL)
    {
        addr = (InternetAddressPair *)arena->Alloc(sizeof(InternetAddressPair), true);
        addr = new (addr) InternetAddressPair();
    }
    else
    {
        addr = new InternetAddressPair();
    }

    if (internalIp != NULL) addr->GetInternalAddress()->SetIpAndPort(internalIp, internalPort);
    if (externalIp != NULL) addr->GetExternalAddress()->SetIpAndPort(externalIp, externalPort);
    return addr;
}
// 0x8321C8E0
Address *CreateInternetAddressPair(const DecodingBuffer &buf)
{
    Address *addr = new InternetAddressPair();
    addr->FromBuffer(buf);
    return addr;
}
// 0x8321C978
Address *CreateXuidAddress(const char *xuid, unsigned short port, AllocationArena *arena)
{
    XuidAddress *addr = NULL;
    if (arena != NULL)
    {
        addr = (XuidAddress *)arena->Alloc(sizeof(XuidAddress), true);
        addr = new (addr) XuidAddress();
    }
    else
    {
        addr = new XuidAddress();
    }

    addr->SetXuidAndPort(xuid, port);

    return addr;
}
// 0x8321CA78
Address *CreateXuidAddress(const unsigned __int64 *xuid, unsigned short port, AllocationArena *arena)
{
    XuidAddress *addr = NULL;
    if (arena != NULL)
    {
        addr = (XuidAddress *)arena->Alloc(sizeof(XuidAddress), true);
        addr = new (addr) XuidAddress();
    }
    else
    {
        addr = new XuidAddress();
    }

    addr->SetXuidAndPort(xuid, port);

    return addr;
}

// 0x8321CB78
Address *CreateXb360SessionAddress(const XNKID *sessionId, unsigned short port, AllocationArena *arena)
{
    Xb360SessionAddress *addr = NULL;
    if (arena != NULL)
    {
        addr = (Xb360SessionAddress *)arena->Alloc(sizeof(Xb360SessionAddress), true);
        addr = new (addr) Xb360SessionAddress();
    }
    else
    {
        addr = new Xb360SessionAddress();
    }

    addr->SetSessionIdAndPort(sessionId, port);

    return addr;
}

// 0x8321CC78
Address *CreateSIDAddress(const char *serviceId, unsigned short port, AllocationArena *arena)
{
    SIDAddress *addr = NULL;
    if (arena != NULL)
    {
        addr = (SIDAddress *)arena->Alloc(sizeof(SIDAddress), true);
        addr = new (addr) SIDAddress();
    }
    else
    {
        addr = new SIDAddress();
    }

    addr->SetServiceIdAndPort(serviceId, port);

    return addr;
}
// 0x8321CD78
Address *CreateSIDAddress(unsigned int serviceId, unsigned short port, AllocationArena *arena)
{
    SIDAddress *addr = NULL;
    if (arena != NULL)
    {
        addr = (SIDAddress *)arena->Alloc(sizeof(SIDAddress), true);
        addr = new (addr) SIDAddress();
    }
    else
    {
        addr = new SIDAddress();
    }

    addr->SetServiceIdAndPort(serviceId, port);

    return addr;
}
// 0x8321CE78
Address *CreateXLSPAddress(const char *xlspName, unsigned short port, AllocationArena *arena)
{
    XLSPAddress *addr = NULL;
    if (arena != NULL)
    {
        addr = (XLSPAddress *)arena->Alloc(sizeof(XLSPAddress), true);
        addr = new (addr) XLSPAddress();
    }
    else
    {
        addr = new XLSPAddress();
    }

    addr->SetNameAndPort(xlspName, port);

    return addr;
}
// 0x8321CF78
Address *CreateXnaddrAddress(const XNADDR *xnaddr, unsigned short port, AllocationArena *arena)
{
    XnaddrAddress *addr = NULL;
    if (arena != NULL)
    {
        addr = (XnaddrAddress *)arena->Alloc(sizeof(XnaddrAddress), true);
        addr = new (addr) XnaddrAddress();
    }
    else
    {
        addr = new XnaddrAddress();
    }

    addr->SetXnaddrAndPort(xnaddr, port);

    return addr;
}
// 0x8321D078
Address *CreateXnaddrAddress(const DecodingBuffer &buf)
{
    Address *addr = new XnaddrAddress();
    addr->FromBuffer(buf);
    return addr;
}








// 0x8321D110
InternetAddress::InternetAddress() : mAddr(0), mPort(0)
{
}


// 0x8321D170
InternetAddress::InternetAddress(unsigned int addr, unsigned short port) : mAddr(addr), mPort(port)
{
}
// 0x8321D1D8
InternetAddress::~InternetAddress()
{
}
// 0x8321D210
void InternetAddress::SetIpAndPort(const char *ip, unsigned short port)
{
    int a0 = 0, a1 = 0, a2 = 0, a3 = 0;
    sscanf(ip, "%d.%d.%d.%d", &a0, &a1, &a2, &a3);
    mAddr = (a0 << 24) + (a1 << 16) + (a2 << 8) + a3;
    mPort = port;
}
// 0x8321D2E0
void InternetAddress::IpToString(char *buf, unsigned int len) const
{
    FESL_ASSERT(len >= 16);




    sprintf(buf, "%hu.%hu.%hu.%hu", (unsigned char)(mAddr >> 24), (unsigned char)(mAddr >> 16), (unsigned char)(mAddr >> 8), (unsigned char)mAddr);
}

// 0x8321D3C8
int InternetAddress::ToBuffer(EncodingBuffer &buf) const
{
    buf.EncodeUint32(mAddr);
    buf.EncodeUint16(mPort);

    return buf.GetErrorCode();
}
// 0x8321D420
int InternetAddress::FromBuffer(const DecodingBuffer &buf)
{
    buf.DecodeUint32(mAddr);
    buf.DecodeUint16(mPort);

    return buf.GetErrorCode();
}








// 0x8321D478
Address::Address() : mType(AddressInternetPair), mDemangledAddr(0, 0)
{
}
// 0x8321D4E0
Address::~Address()
{
}
// 0x8321D528
void Address::SetDemangledAddress(const InternetAddress *addr)
{
    if (addr != NULL)
    {
        mDemangledAddr = *addr;
    }
}







// 0x8321D568
InternetAddressPair::InternetAddressPair()
{
    mType = AddressInternetPair;
}
// 0x8321D5D0
InternetAddressPair::~InternetAddressPair()
{
}
// 0x8321D620
Address *InternetAddressPair::Clone() const
{
    Address *addr = CreateInternetAddressPair(&mInternalAddress, &mExternalAddress, NULL);
    addr->SetDemangledAddress(GetDemangledAddress());
    return addr;
}
// 0x8321D698
int InternetAddressPair::ToBuffer(EncodingBuffer &buf) const
{
    buf.EncodeObject(mInternalAddress);
    buf.EncodeObject(mExternalAddress);

    return buf.GetErrorCode();
}
// 0x8321D6F0
int InternetAddressPair::FromBuffer(const DecodingBuffer &buf)
{
    buf.DecodeObject(mInternalAddress);
    buf.DecodeObject(mExternalAddress);

    return buf.GetErrorCode();
}








// 0x8321D748
SIDAddress::SIDAddress() : mServiceId(0), mServicePort(0)
{
    mType = AddressSID;
}
// 0x8321D7B0
SIDAddress::~SIDAddress()
{ }
// 0x8321D7E8
void SIDAddress::SetServiceIdAndPort(const char *serviceId, unsigned short port)
{
    sscanf(serviceId, "%x", &mServiceId);
    mServicePort = port;
}
// 0x8321D838
void SIDAddress::SetServiceIdAndPort(unsigned int serviceId, unsigned short port)
{
    mServiceId = serviceId;
    mServicePort = port;
}
// 0x8321D878
Address *SIDAddress::Clone() const
{
    Address *addr = CreateSIDAddress(mServiceId, mServicePort, NULL);
    addr->SetDemangledAddress(GetDemangledAddress());
    return addr;
}
// 0x8321D8F0
int SIDAddress::ToBuffer(EncodingBuffer &buf) const
{
    buf.EncodeUint32(mServiceId);
    buf.EncodeUint16(mServicePort);

    return buf.GetErrorCode();
}
// 0x8321D948
int SIDAddress::FromBuffer(const DecodingBuffer &buf)
{
    buf.DecodeUint32(mServiceId);
    buf.DecodeUint16(mServicePort);

    return buf.GetErrorCode();
}








// 0x8321D9A0
XLSPAddress::XLSPAddress() : mServicePort(0)
{
    mName[0] = '\0';
    mType = AddressXLSP;
}
// 0x8321DA08
XLSPAddress::~XLSPAddress()
{ }
// 0x8321DA40
void XLSPAddress::SetNameAndPort(const char *xlspName, unsigned short port)
{
    Utilities::StringCopy(mName, sizeof(mName), xlspName);
    mServicePort = port;
}
// 0x8321DA88
Address *XLSPAddress::Clone() const
{
    Address *addr = CreateXLSPAddress(mName, mServicePort, NULL);
    addr->SetDemangledAddress(GetDemangledAddress());
    return addr;
}
// 0x8321DB00
int XLSPAddress::ToBuffer(EncodingBuffer &buf) const
{
    buf.EncodeString(mName, sizeof(mName));
    buf.EncodeUint16(mServicePort);

    return buf.GetErrorCode();
}
// 0x8321DB58
int XLSPAddress::FromBuffer(const DecodingBuffer &buf)
{
    buf.DecodeString(mName, sizeof(mName));
    buf.DecodeUint16(mServicePort);

    return buf.GetErrorCode();
}









// 0x8321DBB0
XuidAddress::XuidAddress() : mXPort(0)
{
    mType = AddressXuid;
    mXuid = 0;
}
// 0x8321DC18
XuidAddress::~XuidAddress()
{
}
// 0x8321DC50
void XuidAddress::SetXuidAndPort(const char *xuid, unsigned short port)
{



    unsigned __int64 qwUserID = 0;
    unsigned char cNum;
    for (int i = 0; xuid[i] != '\0'; ++i)
    {

        qwUserID <<= 4;

        // anything that is not a decimal digit is taken as a lower-case hex digit
        cNum = xuid[i];
        cNum -= (cNum >= '0' && cNum < '0' + 10) ? '0' : 'a' - 10;
        qwUserID |= cNum;
    }

    mXuid = qwUserID;









    mXPort = port;
}
// 0x8321DD58
void XuidAddress::SetXuidAndPort(const unsigned __int64 *xuid, unsigned short port)
{
    memcpy(&mXuid, xuid, sizeof(mXuid));
    mXPort = port;
}
// 0x8321DDA0
Address *XuidAddress::Clone() const
{
    Address *addr = CreateXuidAddress(&mXuid, mXPort, NULL);
    addr->SetDemangledAddress(GetDemangledAddress());
    return addr;
}
// 0x8321DE18
int XuidAddress::ToBuffer(EncodingBuffer &buf) const
{
    buf.EncodeUint64(mXuid);
    buf.EncodeUint16(mXPort);

    return buf.GetErrorCode();
}
// 0x8321DE70
int XuidAddress::FromBuffer(const DecodingBuffer &buf)
{
    buf.DecodeUint64(mXuid);
    buf.DecodeUint16(mXPort);

    return buf.GetErrorCode();
}










// 0x8321DEC8
Xb360SessionAddress::Xb360SessionAddress() : mXPort(0)
{
    mType = AddressXb360Session;
    memset(&mSessionId, 0, sizeof(mSessionId));
}
// 0x8321DF38
Xb360SessionAddress::~Xb360SessionAddress()
{
}
// 0x8321DF70
void Xb360SessionAddress::SetSessionIdAndPort(const XNKID *sessionId, unsigned short port)
{
    memcpy(&mSessionId, sessionId, sizeof(mSessionId));
    mXPort = port;
}
// 0x8321DFB8
Address *Xb360SessionAddress::Clone() const
{
    Address *addr = CreateXb360SessionAddress(&mSessionId, mXPort, NULL);
    addr->SetDemangledAddress(GetDemangledAddress());
    return addr;
}
// 0x8321E030
int Xb360SessionAddress::ToBuffer(EncodingBuffer &buf) const
{
    buf.EncodeBinary((const char *)&mSessionId, sizeof(mSessionId));
    buf.EncodeUint16(mXPort);

    return buf.GetErrorCode();
}
// 0x8321E088
int Xb360SessionAddress::FromBuffer(const DecodingBuffer &buf)
{
    buf.DecodeBinary((char *)&mSessionId, sizeof(mSessionId));
    buf.DecodeUint16(mXPort);

    return buf.GetErrorCode();
}


/**
  \brief Sets the XNADDR (when one is given) and the port.
  \param xnaddr  The Xbox 360 network address, or NULL to keep the current one.
  \param port    The port.
*/
// 0x8321E0E0
void XnaddrAddress::SetXnaddrAndPort(const XNADDR *xnaddr, unsigned short port)
{
    if (xnaddr != NULL)
    {
        memcpy(&mXnaddr, xnaddr, sizeof(mXnaddr));
    }
    mXPort = port;
}
// 0x8321E138
Address *XnaddrAddress::Clone() const
{
    Address *addr = CreateXnaddrAddress(&mXnaddr, mXPort, NULL);
    addr->SetDemangledAddress(GetDemangledAddress());
    return addr;
}

// 0x8321E1B0
XnaddrAddress::XnaddrAddress() : mXPort(0)
{
    mType = AddressXnaddr;
    memset(&mXnaddr, 0, sizeof(mXnaddr));
}
// 0x8321E220
XnaddrAddress::~XnaddrAddress()
{
}
// 0x8321E258
int XnaddrAddress::ToBuffer(EncodingBuffer &buf) const
{


    buf.EncodeBinary((const char *)&mXnaddr, sizeof(mXnaddr));
    buf.EncodeUint16(mXPort);

    return buf.GetErrorCode();
}
// 0x8321E2B0
int XnaddrAddress::FromBuffer(const DecodingBuffer &buf)
{
    buf.DecodeBinary((char *)&mXnaddr, sizeof(mXnaddr));
    buf.DecodeUint16(mXPort);

    return buf.GetErrorCode();
}

} // namespace Fesl
