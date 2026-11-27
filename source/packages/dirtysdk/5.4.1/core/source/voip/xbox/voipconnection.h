// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock VoIP connection manager (C linkage, Xbox): the list of peer voice connections that
/// share one UDP socket; connection setup and timeout, sending the local voice data to the peers in
/// the send mask and passing received voice data and remote user registrations to callbacks.

#ifndef CORE_SOURCE_VOIP_XBOX_VOIPCONNECTION_H
#define CORE_SOURCE_VOIP_XBOX_VOIPCONNECTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "dirtydefs.h"

/*** Type Definitions *************************************************************************/

/// Packet header (10 bytes) of every voice packet: game data length, packet type, sequence number
/// and the sender's client id.
typedef struct VoipPacketHeadT
{
    unsigned short iGameLen;
    unsigned char aType[3];
    unsigned char uSeqn;
    unsigned char aClientId[4];
} VoipPacketHeadT;

/// Voice data packet (252 bytes): header, send mask, data map and the bundled voice data.
typedef struct VoipPacketT
{
    VoipPacketHeadT Head;
    unsigned char aSendMask[4];
    unsigned char aDataMap[2];
    unsigned char uNumPackets;
    unsigned char Data[235];
} VoipPacketT;

/// Low quality voice packet (68 bytes): the voice packet layout with room for 5 bundles of 10 bytes.
typedef struct VoipLowQualityPacketT
{
    VoipPacketHeadT Head;
    unsigned char aSendMask[4];
    unsigned char aDataMap[2];
    unsigned char uNumPackets;
    unsigned char Data[50];
} VoipLowQualityPacketT;

/// Callback receiving the voice data of a remote user.
typedef void (VoipConnectRecvVoiceCbT)(unsigned __int64 *pRemoteUser, VoipPacketT *pVoicePacket, void *pUserData);

/// Callback registering (bRegister nonzero) or unregistering a remote user.
typedef void (VoipConnectRegUserCbT)(unsigned __int64 *pRemoteUser, void *pUserData, unsigned int bRegister);

/// One peer connection (368 bytes): remote address and users, connection state and statistics, and
/// the voice packet being built for it.
typedef struct VoipConnectionT
{
    struct sockaddr_in RemoteAddr;
    unsigned __int64 RemoteUsers[4];
    int iPrimaryRemoteUser;
    unsigned int uClientId;
    unsigned int uSessionId;
    unsigned int uRemoteStatus;
    enum
    {
        ST_DISC = 0,
        ST_CONN = 1,
        ST_ACTV = 2
    } eState;
    VoipPacketT VoipPacket;
    int bIsPacketHighQual;
    unsigned int uLastVoiceSend;
    unsigned int uLastSend;
    unsigned int uLastRecv;
    unsigned int uSendSeqn;
    int iChangePort;
    int iChangeAddr;
    int iRecvPackets;
    int iRecvData;
    int iSendResult;
    int bMuted;
} VoipConnectionT;

/// Connection list (144 bytes): the shared socket and its critical section, the callbacks, the
/// connection array, the send/receive masks and the local users.
typedef struct VoipConnectionlistT
{
    SocketT *pSocket;
    NetCritT NetCrit;
    VoipConnectRecvVoiceCbT *pVoiceCb;
    VoipConnectRegUserCbT *pRegUserCb;
    void *pCbUserData;
    int iMaxConnections;
    VoipConnectionT *pConnections;
    unsigned int uSendMask;
    unsigned int uRecvMask;
    unsigned int uRecvVoice;
    unsigned int uLocalStatus;
    unsigned int uLastVoiceData;
    unsigned __int64 LocalUsers[4];
    int iPrimaryLocalUser;
    unsigned int uClientId;
    unsigned int uBindPort;
    int iDataTimeout;
    unsigned char bServer;
    unsigned char bSentVoiceData;
} VoipConnectionlistT;

/*** Functions ********************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

int VoipConnectionStartup(VoipConnectionlistT *pConnectionlist, unsigned __int64 *pLocalUser, int iMaxPeers);

void VoipConnectionSetCallbacks(VoipConnectionlistT *pConnectionlist, VoipConnectRecvVoiceCbT *pVoiceCb, VoipConnectRegUserCbT *pRegUserCb, void *pUserData);

void VoipConnectionShutdown(VoipConnectionlistT *pConnectionlist);

int VoipConnectionAllocate(VoipConnectionlistT *pConnectionlist);

int VoipConnectionStart(VoipConnectionlistT *pConnectionlist, int iConnID, unsigned __int64 *pRemoteUser, unsigned int uAddr, unsigned int uConnPort, unsigned int uBindPort, unsigned int uClientId, unsigned int uSessionId);

void VoipConnectionUpdate(VoipConnectionlistT *pConnectionlist);

void VoipConnectionStop(VoipConnectionlistT *pConnectionlist, int iConnID);

void VoipConnectionRemove(VoipConnectionlistT *pConnectionlist, int iConnID);

void VoipConnectionSend(VoipConnectionlistT *pConnectionlist, const unsigned char *pVoiceData, unsigned long dwSize);

int VoipConnectionFlush(VoipConnectionlistT *pConnectionlist, int iConnID);

void VoipConnectionSetSendMask(VoipConnectionlistT *pConnectionlist, unsigned int uSendMask);

void VoipConnectionSetRecvMask(VoipConnectionlistT *pConnectionlist, unsigned int uRecvMask);

#ifdef __cplusplus
}
#endif

#endif // CORE_SOURCE_VOIP_XBOX_VOIPCONNECTION_H
