// xnet.cpp - XNet (the Xbox 360 secure network layer of <winsockx.h>) on plain Winsock.
// Owner: network lane.  Declared in port/xdk_shim/winsockx.h.
//
// REAL, without the security layer:
//   * XNetStartup / XNetCleanup start and stop Winsock 2.2 (reference counted);
//   * an XNADDR's `ina` is the host's real IPv4 address, XNetXnAddrToInAddr / XNetInAddrToXnAddr
//     map 1:1, keys are random bytes and every key registration succeeds, connections are
//     always "connected" (there is no key exchange);
//   * XNetDnsLookup resolves with getaddrinfo (synchronously; the event is signalled at once);
//   * XNetRandom uses the CRT's rand_s (RtlGenRandom).
// OFFLINE BY DEFAULT: unless the environment variable SK8_NETWORK=1 is set, the network is
// reported absent: XNetGetEthernetLinkStatus() = 0, XNetGetTitleXnAddr() = XNET_GET_XNADDR_NONE
// with ina 127.0.0.1, and DNS only answers numeric addresses and "localhost".  Sockets work
// either way (loopback dev tooling).
// STUBS (logged once): QoS probes (XNetQos*): lookups complete at once with no target contacted.
#define _CRT_RAND_S
#include <stdlib.h>

#include <winsockx.h>
#include <string.h>
#include <stdio.h>

#include "sk8pc/stub.h"
#if defined(SK8_ONLINE)
#include "hub/hub.h"
#endif

#if defined(_MSC_VER) || defined(__clang__)
    #pragma comment(lib, "ws2_32.lib")
#endif

namespace {

volatile LONG gStartCount = 0;
int gNetworkEnabled = -1;           // -1: environment not read yet
WORD gSystemLinkPort = 3074;

int ReadNetworkEnabled()
{
    if (gNetworkEnabled < 0)
    {
        char value[8] = { 0 };
        DWORD n = GetEnvironmentVariableA("SK8_NETWORK", value, sizeof(value));
        gNetworkEnabled = (n > 0 && n < sizeof(value) && value[0] != '0') ? 1 : 0;
    }
    return gNetworkEnabled;
}

// The host's primary IPv4 address: the local end of a UDP socket "connected" to a public
// address (no packet is sent).  0 when there is none.
ULONG PrimaryAddress()
{
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET)
        return 0;
    sockaddr_in to;
    memset(&to, 0, sizeof(to));
    to.sin_family = AF_INET;
    to.sin_port = htons(53);
    to.sin_addr.s_addr = htonl(0x08080808);
    ULONG result = 0;
    if (connect(s, (const sockaddr*)&to, sizeof(to)) == 0)
    {
        sockaddr_in local;
        int len = sizeof(local);
        if (getsockname(s, (sockaddr*)&local, &len) == 0)
            result = local.sin_addr.s_addr;
    }
    closesocket(s);
    return result;
}

// A stable, locally administered pseudo MAC address from the computer name (the XNADDR's abEnet
// is only used as an identity: machine id, telemetry).
void PseudoMac(BYTE mac[6])
{
    char name[MAX_COMPUTERNAME_LENGTH + 1] = "sk8pc";
    DWORD len = sizeof(name);
    GetComputerNameA(name, &len);
    unsigned long long h = 1469598103934665603ull;
    for (const char* p = name; *p; ++p)
        h = (h ^ (unsigned char)*p) * 1099511628211ull;
    for (int i = 0; i < 6; ++i)
        mac[i] = (BYTE)(h >> (8 * i));
    mac[0] = (BYTE)((mac[0] & 0xFC) | 0x02);   // locally administered, unicast
}

} // namespace

extern "C" {

int Sk8NetworkEnabled(void)
{
    return ReadNetworkEnabled();
}

INT WINAPI XNetStartup(const XNetStartupParams* /*pxnsp*/)
{
    if (InterlockedIncrement(&gStartCount) == 1)
    {
        WSADATA data;
        int err = WSAStartup(MAKEWORD(2, 2), &data);
        if (err != 0)
        {
            InterlockedDecrement(&gStartCount);
            return err;
        }
    }
    ReadNetworkEnabled();
    return 0;
}

INT WINAPI XNetCleanup(void)
{
    if (gStartCount > 0 && InterlockedDecrement(&gStartCount) == 0)
        WSACleanup();
    return 0;
}

INT WINAPI XNetRandom(BYTE* pb, UINT cb)
{
    while (cb > 0)
    {
        unsigned int r = 0;
        if (rand_s(&r) != 0)
            r = (unsigned int)GetTickCount() * 2654435761u;
        for (int i = 0; i < 4 && cb > 0; ++i, --cb)
            *pb++ = (BYTE)(r >> (8 * i));
    }
    return 0;
}

INT WINAPI XNetCreateKey(XNKID* pxnkid, XNKEY* pxnkey)
{
    if (pxnkid)
    {
        XNetRandom(pxnkid->ab, sizeof(pxnkid->ab));
        pxnkid->ab[0] = (BYTE)((pxnkid->ab[0] & ~XNET_XNKID_MASK) | XNET_XNKID_SYSTEM_LINK);
    }
    if (pxnkey)
        XNetRandom(pxnkey->ab, sizeof(pxnkey->ab));
    return 0;
}

INT WINAPI XNetRegisterKey(const XNKID*, const XNKEY*) { return 0; }
INT WINAPI XNetUnregisterKey(const XNKID*) { return 0; }
INT WINAPI XNetReplaceKey(const XNKID*, const XNKID*) { return 0; }

INT WINAPI XNetXnAddrToInAddr(const XNADDR* pxna, const XNKID* /*pxnkid*/, IN_ADDR* pina)
{
    if (!pxna || !pina)
        return WSAEINVAL;
    *pina = pxna->ina;
    return pxna->ina.s_addr != 0 ? 0 : WSAEINVAL;
}

INT WINAPI XNetServerToInAddr(const IN_ADDR ina, DWORD /*dwServiceId*/, IN_ADDR* pina)
{
    if (!pina)
        return WSAEINVAL;
    *pina = ina;            // no security gateway: the server is reached directly
    return 0;
}

INT WINAPI XNetTsAddrToInAddr(const TSADDR* ptsa, DWORD /*dwServiceId*/, const XNKID* /*pxnkid*/,
                              IN_ADDR* pina)
{
    if (!ptsa || !pina)
        return WSAEINVAL;
    *pina = ptsa->ina;
    return 0;
}

INT WINAPI XNetInAddrToXnAddr(const IN_ADDR ina, XNADDR* pxna, XNKID* pxnkid)
{
    if (pxna)
    {
        memset(pxna, 0, sizeof(*pxna));
        pxna->ina = ina;
    }
    if (pxnkid)
        memset(pxnkid, 0, sizeof(*pxnkid));
    return 0;
}

INT WINAPI XNetInAddrToServer(const IN_ADDR ina, IN_ADDR* pinaServer)
{
    if (!pinaServer)
        return WSAEINVAL;
    *pinaServer = ina;
    return 0;
}

INT WINAPI XNetInAddrToString(const IN_ADDR ina, char* pchBuf, INT cchBuf)
{
    if (!pchBuf || cchBuf < 16)
        return WSAEINVAL;
    const BYTE* b = (const BYTE*)&ina;
    _snprintf(pchBuf, cchBuf, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
    pchBuf[cchBuf - 1] = '\0';
    return 0;
}

INT WINAPI XNetUnregisterInAddr(const IN_ADDR) { return 0; }

INT WINAPI XNetXnAddrToMachineId(const XNADDR* pxnaddr, ULONGLONG* pqwMachineId)
{
    if (!pxnaddr || !pqwMachineId)
        return WSAEINVAL;
    ULONGLONG id = 0xFA00000000000000ull;
    for (int i = 0; i < 6; ++i)
        id |= (ULONGLONG)pxnaddr->abEnet[i] << (8 * (5 - i));
    *pqwMachineId = id;
    return 0;
}

INT WINAPI XNetGetXnAddrPlatform(const XNADDR* pxnaddr, DWORD* pdwPlatform)
{
    if (!pxnaddr || !pdwPlatform)
        return WSAEINVAL;
    *pdwPlatform = XNET_XNADDR_PLATFORM_WINPC;
    return 0;
}

INT WINAPI XNetConnect(const IN_ADDR) { return 0; }
DWORD WINAPI XNetGetConnectStatus(const IN_ADDR) { return XNET_CONNECT_STATUS_CONNECTED; }

INT WINAPI XNetDnsLookup(const char* pszHost, WSAEVENT hEvent, XNDNS** ppxndns)
{
    if (!pszHost || !ppxndns)
        return WSAEINVAL;
    XNDNS* dns = (XNDNS*)calloc(1, sizeof(XNDNS));
    if (!dns)
        return WSAENOBUFS;

    IN_ADDR numeric;
    if (inet_pton(AF_INET, pszHost, &numeric) == 1)
    {
        dns->aina[0] = numeric;
        dns->cina = 1;
    }
    else if (ReadNetworkEnabled() || _stricmp(pszHost, "localhost") == 0)
    {
        addrinfo hints;
        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET;
        addrinfo* result = NULL;
        if (getaddrinfo(pszHost, NULL, &hints, &result) == 0)
        {
            for (addrinfo* ai = result; ai && dns->cina < 8; ai = ai->ai_next)
                dns->aina[dns->cina++] = ((const sockaddr_in*)ai->ai_addr)->sin_addr;
            freeaddrinfo(result);
        }
    }
    dns->iStatus = dns->cina > 0 ? 0 : WSAHOST_NOT_FOUND;
    *ppxndns = dns;
    if (hEvent && hEvent != WSA_INVALID_EVENT)
        WSASetEvent(hEvent);
    return 0;
}

INT WINAPI XNetDnsRelease(XNDNS* pxndns)
{
    free(pxndns);
    return 0;
}

INT WINAPI XNetQosListen(const XNKID*, const BYTE*, UINT, DWORD, DWORD)
{
    SK8_STUB_MSG("no QoS listener on PC");
    return 0;
}

static XNQOS* AllocCompletedQos(UINT count)
{
    if (count == 0)
        count = 1;
    size_t size = sizeof(XNQOS) + (count - 1) * sizeof(XNQOSINFO);
    XNQOS* qos = (XNQOS*)calloc(1, size);
    if (!qos)
        return NULL;
    qos->cxnqos = count;
    qos->cxnqosPending = 0;
    for (UINT i = 0; i < count; ++i)
        qos->axnqosinfo[i].bFlags = XNET_XNQOSINFO_COMPLETE;   // target not contacted
    return qos;
}

INT WINAPI XNetQosLookup(UINT cxna, const XNADDR* [], const XNKID* [], const XNKEY* [], UINT cina,
                         const IN_ADDR [], const DWORD [], UINT, DWORD, DWORD, WSAEVENT hEvent,
                         XNQOS** ppxnqos)
{
    SK8_STUB_MSG("no QoS probes on PC: every target reported as not contacted");
    if (!ppxnqos)
        return WSAEINVAL;
    *ppxnqos = AllocCompletedQos(cxna + cina);
    if (hEvent && hEvent != WSA_INVALID_EVENT)
        WSASetEvent(hEvent);
    return *ppxnqos ? 0 : WSAENOBUFS;
}

INT WINAPI XNetQosServiceLookup(DWORD, WSAEVENT hEvent, XNQOS** ppxnqos)
{
    SK8_STUB_MSG("no QoS service on PC");
    if (!ppxnqos)
        return WSAEINVAL;
    *ppxnqos = AllocCompletedQos(1);
    if (hEvent && hEvent != WSA_INVALID_EVENT)
        WSASetEvent(hEvent);
    return *ppxnqos ? 0 : WSAENOBUFS;
}

INT WINAPI XNetQosRelease(XNQOS* pxnqos)
{
    free(pxnqos);
    return 0;
}

INT WINAPI XNetQosGetListenStats(const XNKID*, XNQOSLISTENSTATS* pQosListenStats)
{
    if (pQosListenStats)
    {
        DWORD size = pQosListenStats->dwSizeOfStruct;
        memset(pQosListenStats, 0, sizeof(*pQosListenStats));
        pQosListenStats->dwSizeOfStruct = size;
    }
    return 0;
}

DWORD WINAPI XNetGetTitleXnAddr(XNADDR* pxna)
{
    if (pxna)
        memset(pxna, 0, sizeof(*pxna));
    if (!ReadNetworkEnabled())
    {
        if (pxna)
            pxna->ina.s_addr = htonl(INADDR_LOOPBACK);
        return XNET_GET_XNADDR_NONE;
    }
    ULONG address = PrimaryAddress();
    if (pxna)
    {
        pxna->ina.s_addr = address;
        PseudoMac(pxna->abEnet);
    }
    if (address == 0)
        return XNET_GET_XNADDR_ETHERNET;
    return XNET_GET_XNADDR_ETHERNET | XNET_GET_XNADDR_DHCP | XNET_GET_XNADDR_GATEWAY |
           XNET_GET_XNADDR_DNS;
}

DWORD WINAPI XNetGetDebugXnAddr(XNADDR* pxna)
{
    return XNetGetTitleXnAddr(pxna);
}

DWORD WINAPI XNetGetEthernetLinkStatus(void)
{
#if defined(SK8_ONLINE)
    // Online play (port/online) signs in on the PC's own connection: the cable is in.
    if (Sk8Online::Enabled())
        return XNET_ETHERNET_LINK_ACTIVE | XNET_ETHERNET_LINK_100MBPS | XNET_ETHERNET_LINK_FULL_DUPLEX;
#endif
    if (!ReadNetworkEnabled())
        return 0;
    return XNET_ETHERNET_LINK_ACTIVE | XNET_ETHERNET_LINK_100MBPS | XNET_ETHERNET_LINK_FULL_DUPLEX;
}

DWORD WINAPI XNetGetBroadcastVersionStatus(BOOL) { return 0; }

INT WINAPI XNetGetOpt(DWORD /*dwOptId*/, BYTE* /*pbValue*/, DWORD* pdwValueSize)
{
    if (pdwValueSize)
        *pdwValueSize = 0;
    return WSAEINVAL;
}

INT WINAPI XNetSetOpt(DWORD, const BYTE*, DWORD) { return 0; }

INT WINAPI XNetGetSystemLinkPort(WORD* pwSystemLinkPort)
{
    if (!pwSystemLinkPort)
        return WSAEINVAL;
    *pwSystemLinkPort = htons(gSystemLinkPort);
    return 0;
}

INT WINAPI XNetSetSystemLinkPort(WORD wSystemLinkPort)
{
    gSystemLinkPort = ntohs(wSystemLinkPort);
    return 0;
}

} // extern "C"
