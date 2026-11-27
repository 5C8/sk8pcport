// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock ProtoTunnel (C linkage): Virtual DirtySock Tunnel (VDST) connections. A tunnel bundles
/// the UDP data sent from several local ports to one remote host into a single send and optionally
/// encrypts parts of each packet.

#ifndef PROTOTUNNEL_H
#define PROTOTUNNEL_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>
#include <winsockx.h>

/*** Defines **********************************************************************************/

//! maximum number of ports that can be mapped to a tunnel
#define PROTOTUNNEL_MAXPORTS            (8)

//! port flag indicating data is encrypted
#define PROTOTUNNEL_PORTFLAG_ENCRYPTED  (1)

//! max key length
#define PROTOTUNNEL_MAXKEYLEN           (128)

/*** Type Definitions *************************************************************************/

/// Tunnel event types, passed to the ProtoTunnelCallbackT.
typedef enum ProtoTunnelEventE
{
    PROTOTUNNEL_EVENT_RECVNOMATCH = 0,  //!< data received from source with no tunnel mapping
    PROTOTUNNEL_NUMEVENTS = 1           //!< total number of events
} ProtoTunnelEventE;

/// Tunnel map description (36 bytes): the remote client and tunnel address and the ports it maps.
typedef struct ProtoTunnelInfoT
{
    unsigned int uRemoteClientId;                           //!< unique client ID of remote client
    unsigned int uRemoteAddr;                               //!< remote tunnel address
    unsigned short uRemotePort;                             //!< remote tunnel port (if zero, use local port)
    unsigned short _pad;
    unsigned short aRemotePortList[PROTOTUNNEL_MAXPORTS];   //!< port(s) to map
    unsigned char aPortFlags[PROTOTUNNEL_MAXPORTS];         //!< port flags (PROTOTUNNEL_PORTFLAG_*)
} ProtoTunnelInfoT;

/// Tunnel statistics (12 bytes): byte and packet counts.
typedef struct ProtoTunnelStatT
{
    unsigned int uNumBytes;             //!< total number of bytes
    unsigned int uNumSubpacketBytes;    //!< total number of subpacket bytes (user data)
    unsigned short uNumPackets;         //!< total number of packets
    unsigned short uNumSubpackets;      //!< total number of subpackets
} ProtoTunnelStatT;

/// Opaque module state (private to prototunnel.c).
typedef struct ProtoTunnelRefT ProtoTunnelRefT;

/// Opaque tunnel (private to prototunnel.c).
typedef struct ProtoTunnelT ProtoTunnelT;

/// ProtoTunnel event callback.
typedef void (ProtoTunnelCallbackT)(ProtoTunnelRefT *pProtoTunnel, ProtoTunnelEventE eEvent, const char *pData, int iDataSize, struct sockaddr *pRecvAddr, void *pUserData);

/*** Functions ********************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

ProtoTunnelRefT *ProtoTunnelCreate(int iMaxTunnels, int iTunnelPort);

void ProtoTunnelDestroy(ProtoTunnelRefT *pProtoTunnel);

void ProtoTunnelCallback(ProtoTunnelRefT *pProtoTunnel, ProtoTunnelCallbackT *pCallback, void *pUserData);

int ProtoTunnelAlloc(ProtoTunnelRefT *pProtoTunnel, ProtoTunnelInfoT *pInfo, const char *pKey);

void ProtoTunnelFree(ProtoTunnelRefT *pProtoTunnel, unsigned int uTunnelId, const char *pKey);

int ProtoTunnelValidatePacket(ProtoTunnelRefT *pProtoTunnel, ProtoTunnelT *pTunnel, unsigned char *pOutputData, const unsigned char *pPacketData, int iPacketSize, const char *pKey);

int ProtoTunnelStatus(ProtoTunnelRefT *pProtoTunnel, int iSelect, int iValue, void *pBuf, int iBufSize);

int ProtoTunnelControl(ProtoTunnelRefT *pProtoTunnel, int iControl, int iValue, int iValue2, const void *pValue);

void ProtoTunnelUpdate(ProtoTunnelRefT *pProtoTunnel);

#ifdef __cplusplus
}
#endif

#endif // PROTOTUNNEL_H
