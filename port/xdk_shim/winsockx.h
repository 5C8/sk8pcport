// <winsockx.h> for the PC build (owner: network lane).
//
// The XDK's Winsock header is Winsock 2 plus XNet, the console's secure-networking layer: the
// address / key types (XNADDR, XNKID, XNKEY), XNetStartup, title address and link status,
// DNS, QoS probes and the VDP datagram protocol.  Here Winsock 2 is the real Windows one and the
// XNet part is declared with the XDK's names, layouts and values; port/platform/xnet.cpp
// implements it on plain Winsock:
//
//   * no security layer: an XNADDR's `ina` is the peer's real IPv4 address, XNKID / XNKEY are
//     random bytes, key registration always succeeds, XNetXnAddrToInAddr returns `ina`;
//   * IPPROTO_VDP sockets are UDP sockets (see SK8_VDP_SOCKET_PROTOCOL below);
//   * XNetDnsLookup is a real (synchronous) getaddrinfo lookup;
//   * the network is reported *absent* unless the environment variable SK8_NETWORK=1 is set:
//     XNetGetEthernetLinkStatus() returns 0 and XNetGetTitleXnAddr() XNET_GET_XNADDR_NONE, so
//     the game takes its "no network cable" paths.  Loopback sockets work either way (dev
//     tooling: Juice, GameTalk, the remote: file device).
//
// Keep signatures identical to the XDK's so the calling code stays untouched.
#ifndef SK8_XDK_SHIM_WINSOCKX_H
#define SK8_XDK_SHIM_WINSOCKX_H

// Not <xtl.h>: it includes this header and <xonline.h>, which needs the XNet types below, so the
// Win32 / Winsock headers are included directly (the order <xtl.h> uses).
#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>
#else
    #include "sk8pc/win32_types.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

// ------------------------------------------------------------------------------------------
// VDP: the console's "voice and data protocol" (UDP with a 2-byte length header and an
// unencrypted voice tail).  Callers only pass the constant to socket() and compare it; the
// PC socket layer opens IPPROTO_VDP sockets as UDP (SK8_VDP_SOCKET_PROTOCOL).
// ------------------------------------------------------------------------------------------
#define IPPROTO_VDP                 254
#define SK8_VDP_SOCKET_PROTOCOL     IPPROTO_UDP

// ------------------------------------------------------------------------------------------
// XNet types
// ------------------------------------------------------------------------------------------
typedef struct
{
    IN_ADDR     ina;                    // IP address (zero if not static/DHCP)
    IN_ADDR     inaOnline;              // online IP address (zero if not online)
    WORD        wPortOnline;            // online port
    BYTE        abEnet[6];              // Ethernet MAC address
    BYTE        abOnline[20];           // online identification
} XNADDR;

typedef struct
{
    BYTE        ab[8];                  // xbox to xbox key identifier
} XNKID;

typedef XNADDR TSADDR;

typedef struct
{
    BYTE        ab[16];                 // xbox to xbox key exchange key
} XNKEY;

#define XNET_XNKID_MASK                 0xF0
#define XNET_XNKID_SYSTEM_LINK          0x00
#define XNET_XNKID_SYSTEM_LINK_XPLAT    0x40
#define XNET_XNKID_ONLINE_PEER          0x80
#define XNET_XNKID_ONLINE_SERVER        0xC0
#define XNET_XNKID_ONLINE_TITLESERVER   0xE0
#define XNetXnKidFlag(pxnkid)           ((pxnkid)->ab[0] & 0xE0)
#define XNetXnKidIsSystemLinkXbox(pxnkid)  (((pxnkid)->ab[0] & 0xE0) == XNET_XNKID_SYSTEM_LINK)
#define XNetXnKidIsSystemLinkXPlat(pxnkid) (((pxnkid)->ab[0] & 0xE0) == XNET_XNKID_SYSTEM_LINK_XPLAT)
#define XNetXnKidIsSystemLink(pxnkid)   (XNetXnKidIsSystemLinkXbox(pxnkid) || XNetXnKidIsSystemLinkXPlat(pxnkid))
#define XNetXnKidIsOnlinePeer(pxnkid)   (((pxnkid)->ab[0] & 0xE0) == XNET_XNKID_ONLINE_PEER)
#define XNetXnKidIsOnlineServer(pxnkid) (((pxnkid)->ab[0] & 0xE0) == XNET_XNKID_ONLINE_SERVER)
#define XNetXnKidIsOnlineTitleServer(pxnkid) (((pxnkid)->ab[0] & 0xE0) == XNET_XNKID_ONLINE_TITLESERVER)

typedef struct
{
    INT         iStatus;                // WSAEINPROGRESS while pending; 0 = success
    UINT        cina;                   // count of IP addresses for the given host
    IN_ADDR     aina[8];                // vector of IP addresses for the given host
} XNDNS;

#define XNET_XNQOSINFO_COMPLETE             0x01
#define XNET_XNQOSINFO_TARGET_CONTACTED     0x02
#define XNET_XNQOSINFO_TARGET_DISABLED      0x04
#define XNET_XNQOSINFO_DATA_RECEIVED        0x08
#define XNET_XNQOSINFO_PARTIAL_COMPLETE     0x10

typedef struct
{
    BYTE        bFlags;                 // XNET_XNQOSINFO_*
    BYTE        bReserved;
    WORD        cProbesXmit;
    WORD        cProbesRecv;
    WORD        cbData;
    BYTE *      pbData;
    WORD        wRttMinInMsecs;
    WORD        wRttMedInMsecs;
    DWORD       dwUpBitsPerSec;
    DWORD       dwDnBitsPerSec;
} XNQOSINFO;

typedef struct
{
    UINT        cxnqos;
    UINT        cxnqosPending;
    XNQOSINFO   axnqosinfo[1];
} XNQOS;

typedef struct
{
    DWORD       dwSizeOfStruct;
    DWORD       dwNumDataRequestsReceived;
    DWORD       dwNumProbesReceived;
    DWORD       dwNumSlotsFullDiscards;
    DWORD       dwNumDataRepliesSent;
    DWORD       dwNumDataReplyBytesSent;
    DWORD       dwNumProbeRepliesSent;
} XNQOSLISTENSTATS;

#define XNET_QOS_LISTEN_ENABLE              0x00000001
#define XNET_QOS_LISTEN_DISABLE             0x00000002
#define XNET_QOS_LISTEN_SET_DATA            0x00000004
#define XNET_QOS_LISTEN_SET_BITSPERSEC      0x00000008
#define XNET_QOS_LISTEN_RELEASE             0x00000010

#define XNET_QOS_LOOKUP_RESERVED            0x00000000
#define XNET_QOS_SERVICE_LOOKUP_RESERVED    0x00000000

// ------------------------------------------------------------------------------------------
// Startup
// ------------------------------------------------------------------------------------------
typedef struct
{
    BYTE        cfgSizeOfStruct;
    BYTE        cfgFlags;               // XNET_STARTUP_*
    BYTE        cfgSockMaxDgramSockets;
    BYTE        cfgSockMaxStreamSockets;
    BYTE        cfgSockDefaultRecvBufsizeInK;
    BYTE        cfgSockDefaultSendBufsizeInK;
    BYTE        cfgKeyRegMax;
    BYTE        cfgSecRegMax;
    BYTE        cfgQosDataLimitDiv4;
    BYTE        cfgQosProbeTimeoutInSeconds;
    BYTE        cfgQosProbeRetries;
    BYTE        cfgQosSrvMaxSimultaneousResponses;
    BYTE        cfgQosPairWaitTimeInSeconds;
} XNetStartupParams;

#define XNET_STARTUP_BYPASS_SECURITY                0x01
#define XNET_STARTUP_ALLOCATE_MAX_DGRAM_SOCKETS     0x02
#define XNET_STARTUP_ALLOCATE_MAX_STREAM_SOCKETS    0x04
#define XNET_STARTUP_DISABLE_PEER_ENCRYPTION        0x08

// XNetGetTitleXnAddr result bits
#define XNET_GET_XNADDR_PENDING         0x00000000
#define XNET_GET_XNADDR_NONE            0x00000001
#define XNET_GET_XNADDR_ETHERNET        0x00000002
#define XNET_GET_XNADDR_STATIC          0x00000004
#define XNET_GET_XNADDR_DHCP            0x00000008
#define XNET_GET_XNADDR_PPPOE           0x00000010
#define XNET_GET_XNADDR_GATEWAY         0x00000020
#define XNET_GET_XNADDR_DNS             0x00000040
#define XNET_GET_XNADDR_ONLINE          0x00000080
#define XNET_GET_XNADDR_TROUBLESHOOT    0x00008000

// XNetGetEthernetLinkStatus result bits
#define XNET_ETHERNET_LINK_ACTIVE       0x00000001
#define XNET_ETHERNET_LINK_100MBPS      0x00000002
#define XNET_ETHERNET_LINK_10MBPS       0x00000004
#define XNET_ETHERNET_LINK_FULL_DUPLEX  0x00000008
#define XNET_ETHERNET_LINK_HALF_DUPLEX  0x00000010
#define XNET_ETHERNET_LINK_WIRELESS     0x00000020

// XNetGetConnectStatus results
#define XNET_CONNECT_STATUS_IDLE        0x00000000
#define XNET_CONNECT_STATUS_PENDING     0x00000001
#define XNET_CONNECT_STATUS_CONNECTED   0x00000002
#define XNET_CONNECT_STATUS_LOST        0x00000003

// XNetGetBroadcastVersionStatus results
#define XNET_BROADCAST_VERSION_OLDER    0x00000001
#define XNET_BROADCAST_VERSION_NEWER    0x00000002

// XNetGetOpt / XNetSetOpt
#define XNET_OPTID_STARTUP_PARAMS           1
#define XNET_OPTID_NIC_XMIT_BYTES           2
#define XNET_OPTID_NIC_XMIT_FRAMES          3
#define XNET_OPTID_NIC_RECV_BYTES           4
#define XNET_OPTID_NIC_RECV_FRAMES          5
#define XNET_OPTID_CALLER_XMIT_BYTES        6
#define XNET_OPTID_CALLER_XMIT_FRAMES       7
#define XNET_OPTID_CALLER_RECV_BYTES        8
#define XNET_OPTID_CALLER_RECV_FRAMES       9

// ------------------------------------------------------------------------------------------
// XNet functions (port/platform/xnet.cpp)
// ------------------------------------------------------------------------------------------
INT   WINAPI XNetStartup(const XNetStartupParams* pxnsp);
INT   WINAPI XNetCleanup(void);

INT   WINAPI XNetRandom(BYTE* pb, UINT cb);

INT   WINAPI XNetCreateKey(XNKID* pxnkid, XNKEY* pxnkey);
INT   WINAPI XNetRegisterKey(const XNKID* pxnkid, const XNKEY* pxnkey);
INT   WINAPI XNetUnregisterKey(const XNKID* pxnkid);

INT   WINAPI XNetXnAddrToInAddr(const XNADDR* pxna, const XNKID* pxnkid, IN_ADDR* pina);
INT   WINAPI XNetServerToInAddr(const IN_ADDR ina, DWORD dwServiceId, IN_ADDR* pina);
INT   WINAPI XNetReplaceKey(const XNKID* pxnkidUnregister, const XNKID* pxnkidReplace);
INT   WINAPI XNetTsAddrToInAddr(const TSADDR* ptsa, DWORD dwServiceId, const XNKID* pxnkid,
                                IN_ADDR* pina);
INT   WINAPI XNetInAddrToXnAddr(const IN_ADDR ina, XNADDR* pxna, XNKID* pxnkid);
INT   WINAPI XNetInAddrToServer(const IN_ADDR ina, IN_ADDR* pinaServer);
INT   WINAPI XNetInAddrToString(const IN_ADDR ina, char* pchBuf, INT cchBuf);
INT   WINAPI XNetUnregisterInAddr(const IN_ADDR ina);
INT   WINAPI XNetXnAddrToMachineId(const XNADDR* pxnaddr, ULONGLONG* pqwMachineId);

#define XNET_XNADDR_PLATFORM_XBOX1          0x00000000
#define XNET_XNADDR_PLATFORM_XBOX360        0x00000001
#define XNET_XNADDR_PLATFORM_WINPC          0x00000002
INT   WINAPI XNetGetXnAddrPlatform(const XNADDR* pxnaddr, DWORD* pdwPlatform);
INT   WINAPI XNetConnect(const IN_ADDR ina);
DWORD WINAPI XNetGetConnectStatus(const IN_ADDR ina);

INT   WINAPI XNetDnsLookup(const char* pszHost, WSAEVENT hEvent, XNDNS** ppxndns);
INT   WINAPI XNetDnsRelease(XNDNS* pxndns);

INT   WINAPI XNetQosListen(const XNKID* pxnkid, const BYTE* pb, UINT cb, DWORD dwBitsPerSec,
                           DWORD dwFlags);
INT   WINAPI XNetQosLookup(UINT cxna, const XNADDR* apxna[], const XNKID* apxnkid[],
                           const XNKEY* apxnkey[], UINT cina, const IN_ADDR aina[],
                           const DWORD adwServiceId[], UINT cProbes, DWORD dwBitsPerSec,
                           DWORD dwFlags, WSAEVENT hEvent, XNQOS** ppxnqos);
INT   WINAPI XNetQosServiceLookup(DWORD dwFlags, WSAEVENT hEvent, XNQOS** ppxnqos);
INT   WINAPI XNetQosRelease(XNQOS* pxnqos);
INT   WINAPI XNetQosGetListenStats(const XNKID* pxnkid, XNQOSLISTENSTATS* pQosListenStats);

DWORD WINAPI XNetGetTitleXnAddr(XNADDR* pxna);
DWORD WINAPI XNetGetDebugXnAddr(XNADDR* pxna);
DWORD WINAPI XNetGetEthernetLinkStatus(void);
DWORD WINAPI XNetGetBroadcastVersionStatus(BOOL fReset);

INT   WINAPI XNetGetOpt(DWORD dwOptId, BYTE* pbValue, DWORD* pdwValueSize);
INT   WINAPI XNetSetOpt(DWORD dwOptId, const BYTE* pbValue, DWORD dwValueSize);

INT   WINAPI XNetGetSystemLinkPort(WORD* pwSystemLinkPort);
INT   WINAPI XNetSetSystemLinkPort(WORD wSystemLinkPort);

// PC-only: nonzero when the PC build reports a network (environment variable SK8_NETWORK=1).
int Sk8NetworkEnabled(void);

#ifdef __cplusplus
}
#endif

#endif // SK8_XDK_SHIM_WINSOCKX_H
