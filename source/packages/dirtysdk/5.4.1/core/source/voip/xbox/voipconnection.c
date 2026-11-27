// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock VoIP connection manager (Xbox 360): virtual voice connections to the peers over one shared
/// VDP socket. Connection setup with conn packets (users and session id), pings, disconnects, sending the
/// bundled local voice data (high or low quality) to the peers in the send mask, and passing received
/// voice to the voice callback; remote users are registered and unregistered through a callback.

#include "voipconnection.h"
#include "dirtydefs.h"
#include "dirtymem.h"
#include "dirtynet.h"
#include "voip.h"
#include "voippriv.h"
#include "platform/platform.h"

#include <string.h>
#include <winsockx.h>

/*** Defines **********************************************************************************/

#define VOIP_MEMID              ('voip')        //!< memory id of the connection array
#define VOIP_PACKET_VERSION     ('c')           //!< current packet version
#define VOIP_PING_RATE          (500)           //!< send ping packets twice a second
#define VOIP_TIMEOUT            (15*1000)       //!< default voip data timeout
#define VOIP_CONNTIMEOUT        (10*1000)       //!< connection timeout
#define VOIP_FORCESENDTIME      (100)           //!< ms since the last voice data to force send of an incomplete bundle

#define VOIP_DATABUNDLECNT      (5)             //!< voice data bundles per packet
#define VOIP_HIGHQUALSIZE       (47)            //!< size of a high quality voice data bundle
#define VOIP_LOWQUALSIZE        (10)            //!< size of a low quality voice data bundle

#define VOIP_CONNID_ALL         (-2)            //!< VoipConnectionStop: all connections

/*** Macros ***********************************************************************************/

//! compare packet types
#define VOIP_SamePacketType(_packet, _packetHead) \
    (!memcmp((_packet)->Head.aType, (_packetHead)->aType, sizeof((_packet)->Head.aType)))

//! get connection ID
#define VOIP_ConnID(_pConnectionlist, _pConnection) ((_pConnection)-(_pConnectionlist)->pConnections)

// C gives the enumerators of the VoipConnectionT state enum file scope; C++ scopes them inside it.
#ifdef __cplusplus
#define ST_DISC VoipConnectionT::ST_DISC
#define ST_CONN VoipConnectionT::ST_CONN
#define ST_ACTV VoipConnectionT::ST_ACTV
#endif

/*** Type Definitions *************************************************************************/

/// Connection packet (96 bytes): header, the receiver's client id and the session id, both sides' user
/// lists, the primary users and whether the sender has received data from the receiver.
typedef struct VoipConnPacketT
{
    VoipPacketHeadT Head;
    unsigned char aRemoteClientId[4];
    unsigned char aSessionId[4];
    unsigned __int64 LocalUsers[4];
    unsigned __int64 RemoteUsers[4];
    char iPrimaryLocalUser;
    char iPrimaryRemoteUser;
    unsigned char bConnected;
} VoipConnPacketT;

/// Disconnect packet (18 bytes): header, the receiver's client id and the session id.
typedef struct VoipDiscPacketT
{
    VoipPacketHeadT Head;
    unsigned char aRemoteClientId[4];
    unsigned char aSessionId[4];
} VoipDiscPacketT;

/// Ping packet (14 bytes): header and the receiver's client id.
typedef struct VoipPingPacketT
{
    VoipPacketHeadT Head;
    unsigned char aRemoteClientId[4];
} VoipPingPacketT;

/*** Variables ********************************************************************************/

// Packet headers: the first field is the VDP encrypted data size (the packet minus the VDP length field;
// voice packets encrypt only their header).

//! VoIP conn packet header
static VoipPacketHeadT _Voip_ConnPacket = { sizeof(VoipConnPacketT)-2, { 'C', 'O', VOIP_PACKET_VERSION }, 0, { 0 } };

//! VoIP disc packet header
static VoipPacketHeadT _Voip_DiscPacket = { sizeof(VoipPacketHeadT)-2, { 'D', 'S', 'C' }, 0, { 0 } };

//! VoIP ping packet header
static VoipPacketHeadT _Voip_PingPacket = { sizeof(VoipPacketHeadT)-2, { 'P', 'N', 'G' }, 0, { 0 } };

//! VoIP mic data packet header
static VoipPacketHeadT _Voip_MicrPacket = { sizeof(VoipPacketHeadT)-2, { 'M', 'I', 'C' }, 0, { 0 } };

/*** Private Functions ************************************************************************/

/**
  \brief Get the high 32 bits of a XUID.
  \param pXuid  XUID.
  \return       High half.
*/
// 0x83A79B18
static unsigned int _VoipGetXuidHi(unsigned __int64 *pXuid)
{
    return((unsigned int)(*pXuid >> 32));
}

/**
  \brief Get the low 32 bits of a XUID.
  \param pXuid  XUID.
  \return       Low half.
*/
// 0x83A79B50
static unsigned int _VoipGetXuidLo(unsigned __int64 *pXuid)
{
    return((unsigned int)(*pXuid & 0xffffffff));
}

/**
  \brief Get the user flags of a XUID (none on this platform).
  \param pXuid  XUID.
  \return       Zero.
*/
// 0x83A7A450
static unsigned int _VoipGetXuidFlags(unsigned __int64 *pXuid)
{
    return(0);
}

/**
  \brief Decode a uint32 stored in network order.
  \param pValue  Encoded value.
  \return        Decoded value.
*/
// 0x83A79E28
static unsigned int _VoipDecodeU32(const unsigned char *pValue)
{
    unsigned int uValue = pValue[0] << 24;
    uValue |= pValue[1] << 16;
    uValue |= pValue[2] << 8;
    uValue |= pValue[3];
    return(uValue);
}

/**
  \brief Encode a uint32 in network order.
  \param pValue  Receives the encoded value.
  \param uValue  Value.
*/
// 0x83A7AC98
static void _VoipEncodeU32(unsigned char *pValue, unsigned int uValue)
{
    pValue[0] = (unsigned char)(uValue >> 24);
    pValue[1] = (unsigned char)(uValue >> 16);
    pValue[2] = (unsigned char)(uValue >> 8);
    pValue[3] = (unsigned char)uValue;
}

/**
  \brief Remove a connection's bit from a connection mask, moving the bits of the connections after it
         down by one (the connection array was compacted).
  \param uSrcMask  Mask.
  \param uConnId   Removed connection.
  \return          Updated mask.
*/
// 0x83A7B4D0
static unsigned int _VoipConnectionRemoveConnFromMask(unsigned int uSrcMask, unsigned int uConnId)
{
    unsigned int uHi;
    unsigned int uLo;
    unsigned int uMask;

    uMask = (1 << uConnId) - 1;
    uLo = uSrcMask & uMask;
    uHi = (uSrcMask >> 1) & ~uMask;
    return(uHi | uLo);
}

/**
  \brief Send a packet on the voip socket, with the local client id in its header.
  \param pSocket    Voip socket (nothing is sent if NULL).
  \param uClientId  Local client id.
  \param pBuf       Packet.
  \param iLen       Packet size.
  \param iFlags     Send flags.
  \param pTo        Destination address.
  \param iToLen     Size of the address.
  \return           SocketSendto result, or zero without a socket.
*/
// 0x83A7AD08
static int _VoipSocketSendto(SocketT *pSocket, unsigned int uClientId, VoipPacketHeadT *pBuf, int iLen, int iFlags, struct sockaddr *pTo, int iToLen)
{
    // make sure socket exists
    if (pSocket == NULL)
    {
        return(0);
    }

    // set connection identifier (goes in all packets)
    _VoipEncodeU32(pBuf->aClientId, uClientId);

    // send the packet
    return(SocketSendto(pSocket, (const char *)pBuf, iLen, iFlags, pTo, iToLen));
}

/**
  \brief Send a connection packet to a peer (once its address is known).
  \param pConnectionlist  Connection list.
  \param pConnection      Connection.
  \param uTick            Current tick.
*/
// 0x83A7AAF0
static void _VoipConnectionConn(VoipConnectionlistT *pConnectionlist, VoipConnectionT *pConnection, unsigned int uTick)
{
    VoipConnPacketT ConnPacket;

    // need the peer address first
    if (pConnection->RemoteAddr.sin_addr.s_addr == 0)
    {
        return;
    }

    NetPrintfCode("voipconnection: [%d] sending connect packet to %s:%d\n", VOIP_ConnID(pConnectionlist, pConnection),
        SocketInAddrGetText(SocketNtohl(pConnection->RemoteAddr.sin_addr.s_addr)), SocketNtohs(pConnection->RemoteAddr.sin_port));

    // send a connection packet
    memcpy(&ConnPacket.Head, &_Voip_ConnPacket, sizeof(ConnPacket.Head));
    _VoipEncodeU32(ConnPacket.aRemoteClientId, pConnection->uClientId);
    _VoipEncodeU32(ConnPacket.aSessionId, pConnection->uSessionId);
    memcpy(ConnPacket.LocalUsers, pConnectionlist->LocalUsers, sizeof(ConnPacket.LocalUsers));
    memcpy(ConnPacket.RemoteUsers, pConnection->RemoteUsers, sizeof(ConnPacket.RemoteUsers));
    ConnPacket.iPrimaryLocalUser = pConnectionlist->iPrimaryLocalUser;
    ConnPacket.iPrimaryRemoteUser = pConnection->iPrimaryRemoteUser;
    ConnPacket.bConnected = (pConnection->iRecvPackets > 0);
    pConnection->iSendResult = _VoipSocketSendto(pConnectionlist->pSocket, pConnectionlist->uClientId, &ConnPacket.Head, sizeof(ConnPacket), 0, (struct sockaddr *)&pConnection->RemoteAddr, sizeof(pConnection->RemoteAddr));

    // update timestamp
    pConnection->uLastSend = uTick;
}

/**
  \brief Send a disconnect packet to a peer.
  \param uClientId        Local client id.
  \param uRemoteClientId  Peer client id.
  \param uSessionId       Session id.
  \param pRemoteAddr      Peer address.
  \param pSocket          Voip socket.
*/
// 0x83A7B280
static void _VoipConnectionDisc(unsigned int uClientId, unsigned int uRemoteClientId, unsigned int uSessionId, struct sockaddr_in *pRemoteAddr, SocketT *pSocket)
{
    VoipDiscPacketT DiscPacket;

    // send a disconnect packet
    NetPrintfCode("voipconnection: sending disconnect packet to %s:%d\n", SocketInAddrGetText(SocketNtohl(pRemoteAddr->sin_addr.s_addr)), SocketNtohs(pRemoteAddr->sin_port));

    // set up disc packet
    memcpy(&DiscPacket.Head, &_Voip_DiscPacket, sizeof(DiscPacket.Head));
    _VoipEncodeU32(DiscPacket.aRemoteClientId, uRemoteClientId);
    _VoipEncodeU32(DiscPacket.aSessionId, uSessionId);

    // send disc packet
    _VoipSocketSendto(pSocket, uClientId, &DiscPacket.Head, sizeof(DiscPacket), 0, (struct sockaddr *)pRemoteAddr, sizeof(*pRemoteAddr));
}

/**
  \brief Transition a connection from connecting to connected and register the remote user.
  \param pConnectionlist  Connection list.
  \param pConnection      Connection.
*/
// 0x83A7A308
static void _VoipConnectionInit(VoipConnectionlistT *pConnectionlist, VoipConnectionT *pConnection)
{
    NetPrintfCode("voipconnection: [%d] connection established\n", VOIP_ConnID(pConnectionlist, pConnection));

    // update state and connection flags
    pConnection->eState = ST_ACTV;
    pConnection->bIsPacketHighQual = FALSE;
    pConnection->uRemoteStatus = VOIP_REMOTE_CONNECTED;
    pConnectionlist->uLastVoiceData = NetTick();

    // register the remote user
    NetPrintfCode("voipconnection: [%d] talking to user qwUserID=0x%08x%08x dwUserFlags=0x%08x\n", VOIP_ConnID(pConnectionlist, pConnection),
        _VoipGetXuidHi(&pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser]),
        _VoipGetXuidLo(&pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser]),
        _VoipGetXuidFlags(&pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser]));
    pConnectionlist->pRegUserCb(&pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser], pConnectionlist->pCbUserData, TRUE);
}

/**
  \brief Ping a connected peer.
  \param pConnectionlist  Connection list.
  \param pConnection      Connection.
  \param uTick            Current tick.
*/
// 0x83A7AD88
static void _VoipConnectionPing(VoipConnectionlistT *pConnectionlist, VoipConnectionT *pConnection, unsigned int uTick)
{
    VoipPingPacketT PingPacket;

    // set up ping packet
    memcpy(&PingPacket.Head, &_Voip_PingPacket, sizeof(PingPacket.Head));
    _VoipEncodeU32(PingPacket.aRemoteClientId, pConnection->uClientId);

    // send a 'ping' packet
    pConnection->iSendResult = _VoipSocketSendto(pConnectionlist->pSocket, pConnectionlist->uClientId, &PingPacket.Head, sizeof(PingPacket), 0, (struct sockaddr *)&pConnection->RemoteAddr, sizeof(pConnection->RemoteAddr));

    // update send timestamp and local status flag
    pConnection->uLastSend = uTick;
    pConnectionlist->uLocalStatus &= ~VOIP_LOCAL_SENDVOICE;
}

/**
  \brief Send the voice packet buffered for a connection when it is full, flushed, or no new voice data
         arrived for a while (high quality packets as buffered, low quality ones in their shorter layout).
  \param pConnectionlist  Connection list.
  \param pConnection      Connection.
  \param uTick            Current tick.
  \param bFlush           TRUE to send even an incomplete packet.
*/
// 0x83A7AE58
static void _VoipConnectionSendSingle(VoipConnectionlistT *pConnectionlist, VoipConnectionT *pConnection, unsigned int uTick, unsigned int bFlush)
{
    // ref current buffered packet
    VoipPacketT *pPacket = &pConnection->VoipPacket;
    unsigned int bSendPacket = FALSE;

    // should we send?
    if ((pPacket->uNumPackets == VOIP_DATABUNDLECNT) || (bFlush == TRUE))
    {
        bSendPacket = TRUE;
    }
    else if ((pPacket->uNumPackets > 0) && ((int)(uTick - pConnectionlist->uLastVoiceData) >= VOIP_FORCESENDTIME))
    {
        // force send if we are not getting new voice data
        bSendPacket = TRUE;
    }

    // send packet?
    if (bSendPacket == TRUE)
    {
        int iPacketSize;

        // set packet sequence and send mask
        pConnection->VoipPacket.Head.uSeqn = pConnection->uSendSeqn++;
        _VoipEncodeU32(pConnection->VoipPacket.aSendMask, pConnectionlist->uSendMask);

        // send voice packet, leaving out the unused bundles
        if (pConnection->bIsPacketHighQual == FALSE)
        {
            // low quality bundles go in the shorter packet layout
            VoipLowQualityPacketT LowQualPacket;
            memcpy(&LowQualPacket, pPacket, sizeof(LowQualPacket));
            LowQualPacket.uNumPackets = pPacket->uNumPackets;
            iPacketSize = sizeof(LowQualPacket) - ((VOIP_DATABUNDLECNT - pPacket->uNumPackets) * VOIP_LOWQUALSIZE);
            pConnection->iSendResult = _VoipSocketSendto(pConnectionlist->pSocket, pConnectionlist->uClientId, &LowQualPacket.Head, iPacketSize, 0, (struct sockaddr *)&pConnection->RemoteAddr, sizeof(pConnection->RemoteAddr));
        }
        else
        {
            iPacketSize = sizeof(pConnection->VoipPacket) - ((VOIP_DATABUNDLECNT - pPacket->uNumPackets) * VOIP_HIGHQUALSIZE);
            pConnection->iSendResult = _VoipSocketSendto(pConnectionlist->pSocket, pConnectionlist->uClientId, &pConnection->VoipPacket.Head, iPacketSize, 0, (struct sockaddr *)&pConnection->RemoteAddr, sizeof(pConnection->RemoteAddr));
        }

        // update send info -- don't update uLastSend in server mode, to force pinging even when voice is being sent
        if (pConnectionlist->bServer == FALSE)
        {
            pConnection->uLastSend = uTick;
        }
        pConnection->uLastVoiceSend = uTick;
        pConnectionlist->uLocalStatus |= VOIP_LOCAL_SENDVOICE;

        // reset packet info
        pPacket->uNumPackets = 0;
    }
}

/**
  \brief Handle a packet received on a connection: conn (remote users, established once the peer has
         heard from us), ping, voice (passed to the voice callback unless muted) or disc.
  \param pConnectionlist  Connection list.
  \param pConnection      Connection.
  \param pRemoteAddr      Source address.
  \param pPacket          Received packet.
  \param iSize            Size of the packet.
*/
// 0x83A79EB8
static void _VoipConnectionRecvSingle(VoipConnectionlistT *pConnectionlist, VoipConnectionT *pConnection, struct sockaddr_in *pRemoteAddr, VoipPacketT *pPacket, int iSize)
{
    int iConnID = VOIP_ConnID(pConnectionlist, pConnection);
    unsigned int uClientId = _VoipDecodeU32(pPacket->Head.aClientId);
    unsigned int uTick;

    // note time of arrival
    uTick = NetTick();

    // count the packet
    pConnection->iRecvPackets += 1;
    pConnection->iRecvData += iSize;

    // did port change?
    if (pConnection->RemoteAddr.sin_port != pRemoteAddr->sin_port)
    {
        NetPrintfCode("voipsocket: [%d] port remap #%d: %d bytes from %d instead of %d\n", iConnID,
            pConnection->iChangePort++, iSize, pRemoteAddr->sin_port, pConnection->RemoteAddr.sin_port);
        // send future to remapped port
        pConnection->RemoteAddr.sin_port = pRemoteAddr->sin_port;
        // reset counter of packets received
        pConnection->iRecvPackets = 0;
    }

    // take the address if we did not have one
    if (pConnection->RemoteAddr.sin_addr.s_addr == 0)
    {
        pConnection->RemoteAddr.sin_addr = pRemoteAddr->sin_addr;
    }

    // handle incoming packet
    if (VOIP_SamePacketType(pPacket, &_Voip_ConnPacket))
    {
        VoipConnPacketT *pConnPacket = (VoipConnPacketT *)&pPacket->Head;
        unsigned int uSessionId = _VoipDecodeU32(pConnPacket->aSessionId);

        // got a connection packet
        NetPrintfCode("voipconnection: [%d] received conn packet bConnected=%d eState=%d uClientId=0x%08x, uSessionId=0x%08x\n",
            iConnID, pConnPacket->bConnected, pConnection->eState, uClientId, uSessionId);

        if (uSessionId == pConnection->uSessionId)
        {
            // copy remote user's info
            memcpy(pConnection->RemoteUsers, pConnPacket->LocalUsers, sizeof(pConnection->RemoteUsers));
            pConnection->iPrimaryRemoteUser = pConnPacket->iPrimaryLocalUser;

            // if they've received data from us, consider the connection established
            if ((pConnPacket->bConnected) && (pConnection->eState == ST_CONN))
            {
                _VoipConnectionInit(pConnectionlist, pConnection);
            }

            // update last received time
            pConnection->uLastRecv = uTick;
        }
        else
        {
            NetPrintfCode("voipconnection: [%d] ignoring conn packet with sessionId=0x%08x (expecting sessionId=0x%08x)\n",
                iConnID, uSessionId, pConnection->uSessionId);
        }
    }
    else if (VOIP_SamePacketType(pPacket, &_Voip_PingPacket))
    {
        // if we receive a ping in connection state, that means we're connected
        if (pConnection->eState == ST_CONN)
        {
            _VoipConnectionInit(pConnectionlist, pConnection);
        }

        // update connection status flags
        pConnection->uRemoteStatus &= ~VOIP_REMOTE_RECVVOICE;
        pConnection->uRemoteStatus |= VOIP_REMOTE_BROADCONN;
        pConnection->uLastRecv = uTick;
    }
    else if (VOIP_SamePacketType(pPacket, &_Voip_MicrPacket))
    {
        // if we receive voice data in connection state, that means we're connected
        if (pConnection->eState == ST_CONN)
        {
            _VoipConnectionInit(pConnectionlist, pConnection);
        }

        // update connection status flags
        pConnection->uRemoteStatus |= (VOIP_REMOTE_ACTIVE|VOIP_REMOTE_BROADCONN|VOIP_REMOTE_RECVVOICE);
        pConnection->uLastRecv = uTick;

        // if we don't have them muted, forward voice data to registered callback
        if (pConnectionlist->uRecvMask & (1 << iConnID))
        {
            pConnectionlist->pVoiceCb(&pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser], pPacket, pConnectionlist->pCbUserData);
        }
    }
    else if (VOIP_SamePacketType(pPacket, &_Voip_DiscPacket))
    {
        VoipDiscPacketT *pDiscPacket = (VoipDiscPacketT *)&pPacket->Head;
        unsigned int uSessionId = _VoipDecodeU32(pDiscPacket->aSessionId);
        if (uSessionId == pConnection->uSessionId)
        {
            NetPrintfCode("voipconnection: [%d] remote peer 0x%08x has disconnected\n", iConnID, uClientId);
            VoipConnectionStop(pConnectionlist, iConnID);
        }
        else
        {
            NetPrintfCode("voipconnection: [%d] ignoring disc packet with sessionId=0x%08x (expecting sessionId=0x%08x)\n",
                iConnID, uSessionId, pConnection->uSessionId);
        }
    }
    else
    {
        NetPrintfCode("voipconnection: [%d] received unknown packet type 0x%02x%02x%02x\n", iConnID,
            pPacket->Head.aType[0], pPacket->Head.aType[1], pPacket->Head.aType[2]);
    }
}

/**
  \brief Update a connection: connect or ping retries, voice send, inactivity and send error timeouts.
  \param pConnectionlist  Connection list.
  \param pConnection      Connection.
  \param iConnId          Connection index.
  \param uTick            Current tick.
  \return                 The connection's bit if voice is being received from it, else zero.
*/
// 0x83A7A960
static unsigned int _VoipConnectionUpdateSingle(VoipConnectionlistT *pConnectionlist, VoipConnectionT *pConnection, int iConnId, unsigned int uTick)
{
    int iTimeout;

    // if not connected, nothing to do
    if (pConnection->eState == ST_DISC)
    {
        return(0);
    }

    // see if we need to resend connection or ping packet
    if ((uTick - pConnection->uLastSend) > VOIP_PING_RATE)
    {
        if (pConnection->eState == ST_CONN)
        {
            _VoipConnectionConn(pConnectionlist, pConnection, uTick);
        }
        else
        {
            _VoipConnectionPing(pConnectionlist, pConnection, uTick);
        }
    }

    // send any queued voice data
    _VoipConnectionSendSingle(pConnectionlist, pConnection, uTick, FALSE);

    // check for timeout
    iTimeout = (pConnection->eState == ST_ACTV) ? pConnectionlist->iDataTimeout : VOIP_CONNTIMEOUT;
    if ((int)(uTick - pConnection->uLastRecv) > iTimeout)
    {
        NetPrintfCode("voipconnection: [%d] timing out connection due to inactivity\n", iConnId);
        VoipConnectionStop(pConnectionlist, iConnId);
    }

    // check for unreachable peer
    if (pConnection->iSendResult == SOCKERR_UNREACH)
    {
        NetPrintfCode("voipconnection: [%d] closing connection due to error %d\n", iConnId, pConnection->iSendResult);
        VoipConnectionStop(pConnectionlist, iConnId);
    }

    // return if we're receiving voice on this connection or not
    return((pConnection->uRemoteStatus & VOIP_REMOTE_RECVVOICE) ? (1 << iConnId) : 0);
}

/**
  \brief Match a conn packet from an unknown source to the connection waiting for its user and session,
         take its address and client id and process the packet on it.
  \param pConnectionlist  Connection list.
  \param pRecvPacket      Received conn packet.
  \param pRecvAddr        Source address.
  \param iRecvSize        Size of the packet.
*/
// 0x83A7A480
static void _VoipConnectionMatch(VoipConnectionlistT *pConnectionlist, VoipPacketT *pRecvPacket, struct sockaddr_in *pRecvAddr, int iRecvSize)
{
    VoipConnPacketT *pConnPacket = (VoipConnPacketT *)pRecvPacket;
    VoipConnectionT *pConnection;
    unsigned int uSessionId;
    int iConnID;

    // find the connection to the sender's primary user with the same session
    for (iConnID = 0; iConnID < pConnectionlist->iMaxConnections; iConnID++)
    {
        pConnection = &pConnectionlist->pConnections[iConnID];
        uSessionId = _VoipDecodeU32(pConnPacket->aSessionId);
        if (!memcmp(&pConnPacket->LocalUsers[pConnPacket->iPrimaryLocalUser], pConnection->RemoteUsers, sizeof(pConnection->RemoteUsers[0])) && (uSessionId == pConnection->uSessionId))
        {
            break;
        }
    }

    if (iConnID < pConnectionlist->iMaxConnections)
    {
        // bind the connection to the sender
        memcpy(&pConnection->RemoteAddr, pRecvAddr, sizeof(pConnection->RemoteAddr));
        pConnection->uClientId = _VoipDecodeU32(pRecvPacket->Head.aClientId);
        NetPrintfCode("voipconnection: [%d] setting up connection to user 0x%08x%08x (addr=%s:%d, clientId=0x%08x)\n", iConnID,
            _VoipGetXuidHi(&pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser]), _VoipGetXuidLo(&pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser]),
            SocketInAddrGetText(SocketNtohl(pConnection->RemoteAddr.sin_addr.s_addr)), SocketNtohs(pConnection->RemoteAddr.sin_port), pConnection->uClientId);

        // process the conn packet
        _VoipConnectionRecvSingle(pConnectionlist, pConnection, pRecvAddr, pRecvPacket, iRecvSize);
    }
    else
    {
        NetPrintfCode("voipconnection: received conn packet from unconnected user 0x%08x%08x\n",
            _VoipGetXuidHi(&pConnPacket->LocalUsers[pConnPacket->iPrimaryLocalUser]), _VoipGetXuidLo(&pConnPacket->LocalUsers[pConnPacket->iPrimaryLocalUser]));
    }
}

/**
  \brief Receive one packet and pass it to its connection (by client id, or by address without client
         ids); conn packets from unknown sources are matched to a waiting connection.
  \param pConnectionlist  Connection list.
  \return                 Size of the packet received, or zero/negative if none.
*/
// 0x83A79C08
static int _VoipConnectionRecv(VoipConnectionlistT *pConnectionlist)
{
    struct sockaddr_in RemoteAddr;
    VoipPacketT RecvPacket;
    int iAddrLen;
    int iRecvSize;

    // make sure socket exists
    if (pConnectionlist->pSocket == NULL)
    {
        return(0);
    }

    // try and receive a packet
    iAddrLen = sizeof(RemoteAddr);
    if ((iRecvSize = SocketRecvfrom(pConnectionlist->pSocket, (char *)&RecvPacket, sizeof(RecvPacket), 0, (struct sockaddr *)&RemoteAddr, &iAddrLen)) > 0)
    {
        VoipConnectionT *pConnection;
        int iConnID;
        unsigned int uClientId = _VoipDecodeU32(RecvPacket.Head.aClientId);

        // find the connection the packet is for
        for (iConnID = 0, pConnection = NULL; iConnID < pConnectionlist->iMaxConnections; iConnID++)
        {
            pConnection = &pConnectionlist->pConnections[iConnID];
            if (pConnectionlist->uClientId != 0)
            {
                if (uClientId == pConnection->uClientId)
                {
                    break;
                }
            }
            else if (SockaddrCompare((struct sockaddr *)&RemoteAddr, (struct sockaddr *)&pConnection->RemoteAddr) == 0)
            {
                break;
            }
        }

        if (iConnID < pConnectionlist->iMaxConnections)
        {
            _VoipConnectionRecvSingle(pConnectionlist, pConnection, &RemoteAddr, &RecvPacket, iRecvSize);
        }
        else if (VOIP_SamePacketType(&RecvPacket, &_Voip_ConnPacket))
        {
            _VoipConnectionMatch(pConnectionlist, &RecvPacket, &RemoteAddr, iRecvSize);
        }
        else if (!VOIP_SamePacketType(&RecvPacket, &_Voip_ConnPacket) && !VOIP_SamePacketType(&RecvPacket, &_Voip_DiscPacket))
        {
            NetPrintfCode("voipconnection: ignoring %c%c%c packet from clientId=0x%08x\n", RecvPacket.Head.aType[0], RecvPacket.Head.aType[1], RecvPacket.Head.aType[2], uClientId);
        }
    }
    return(iRecvSize);
}

/**
  \brief Voip socket receive callback: receive a packet if the connection list is not in use.
  \param pSocket  Voip socket.
  \param iFlags   Event flags.
  \param pRef     Connection list.
  \return         Zero.
*/
// 0x83A79B88
static int _VoipConnectionRecvCallback(SocketT *pSocket, int iFlags, void *pRef)
{
    VoipConnectionlistT *pConnectionlist = (VoipConnectionlistT *)pRef;

    // get exclusive access to the connection list
    if (NetCritTry(&pConnectionlist->NetCrit))
    {
        _VoipConnectionRecv(pConnectionlist);
        NetCritLeave(&pConnectionlist->NetCrit);
    }
    else
    {
        NetPrintfCode("voipconnection: could not acquire connectionlist critical section\n");
    }
    return(0);
}

/**
  \brief Stop a connection: send a disconnect packet, unregister the remote user and clear it.
  \param pConnectionlist  Connection list.
  \param pConnection      Connection.
  \param iConnID          Connection index.
*/
// 0x83A7B148
static void _VoipConnectionStop(VoipConnectionlistT *pConnectionlist, VoipConnectionT *pConnection, int iConnID)
{
    NetCritEnter(&pConnectionlist->NetCrit);

    // nothing to do if not connected
    if (pConnection->eState == ST_DISC)
    {
        NetCritLeave(&pConnectionlist->NetCrit);
        return;
    }

    NetPrintfCode("voipconnection: [%d] disconnecting from %s:%d\n", iConnID, SocketInAddrGetText(SocketNtohl(pConnection->RemoteAddr.sin_addr.s_addr)), SocketNtohs(pConnection->RemoteAddr.sin_port));

    // send a disconnect packet
    _VoipConnectionDisc(pConnectionlist->uClientId, pConnection->uClientId, pConnection->uSessionId, &pConnection->RemoteAddr, pConnectionlist->pSocket);

    // set to disconnected and unregister the remote user
    pConnection->eState = ST_DISC;
    pConnectionlist->pRegUserCb(&pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser], pConnectionlist->pCbUserData, FALSE);

    // clear the connection
    memset(pConnection, 0, sizeof(*pConnection));
    pConnection->uRemoteStatus = VOIP_REMOTE_DISCONNECTED;
    pConnectionlist->uLocalStatus &= ~VOIP_LOCAL_SENDVOICE;

    NetCritLeave(&pConnectionlist->NetCrit);
}

/*** Public Functions *************************************************************************/

/**
  \brief Start up the connection list: allocate the connections (voip memory group) and set defaults.
  \param pConnectionlist  Connection list.
  \param pLocalUser       Local user.
  \param iMaxPeers        Number of connections.
  \return                 Zero, or -1 if the allocation failed.
*/
// 0x83A794E8
int VoipConnectionStartup(VoipConnectionlistT *pConnectionlist, unsigned __int64 *pLocalUser, int iMaxPeers)
{
    // allocate connection array
    if ((pConnectionlist->pConnections = (VoipConnectionT *)DirtyMemAlloc(sizeof(VoipConnectionT) * iMaxPeers, VOIP_MEMID, VoipMemGroupQuery())) == NULL)
    {
        NetPrintfCode("voipconnection: error, unable to allocate connectionlist\n");
        return(-1);
    }
    memset(pConnectionlist->pConnections, 0, sizeof(VoipConnectionT) * iMaxPeers);

    // set the local user
    memcpy(pConnectionlist->LocalUsers, pLocalUser, sizeof(*pLocalUser));

    // initialize the critical section
    NetCritInit(&pConnectionlist->NetCrit, "voipconnection");

    // set defaults
    pConnectionlist->iDataTimeout = VOIP_TIMEOUT;
    pConnectionlist->iMaxConnections = iMaxPeers;
    pConnectionlist->uRecvMask = (1 << iMaxPeers) - 1;
    pConnectionlist->uSendMask = pConnectionlist->uRecvMask;
    return(0);
}

/**
  \brief Set the voice and user registration callbacks.
  \param pConnectionlist  Connection list.
  \param pVoiceCb         Called with received voice data.
  \param pRegUserCb       Called to register/unregister remote users.
  \param pUserData        User data passed to the callbacks.
*/
// 0x83A795E8
void VoipConnectionSetCallbacks(VoipConnectionlistT *pConnectionlist, VoipConnectRecvVoiceCbT *pVoiceCb, VoipConnectRegUserCbT *pRegUserCb, void *pUserData)
{
    pConnectionlist->pRegUserCb = pRegUserCb;
    pConnectionlist->pVoiceCb = pVoiceCb;
    pConnectionlist->pCbUserData = pUserData;
}

/**
  \brief Shut down the connection list: free the connections, close the socket and clear the list.
  \param pConnectionlist  Connection list.
*/
// 0x83A79638
void VoipConnectionShutdown(VoipConnectionlistT *pConnectionlist)
{
    // free connection array
    DirtyMemFree(pConnectionlist->pConnections, VOIP_MEMID, VoipMemGroupQuery());

    // close the socket
    if (pConnectionlist->pSocket != NULL)
    {
        SocketClose(pConnectionlist->pSocket);
    }

    // kill the critical section and clear the list
    NetCritKill(&pConnectionlist->NetCrit);
    memset(pConnectionlist, 0, sizeof(*pConnectionlist));
}

/**
  \brief Find a free connection.
  \param pConnectionlist  Connection list.
  \return                 Connection index, or -1 if all are in use.
*/
// 0x83A796B0
int VoipConnectionAllocate(VoipConnectionlistT *pConnectionlist)
{
    int iConnID;

    for (iConnID = 0; iConnID < pConnectionlist->iMaxConnections; iConnID++)
    {
        if (pConnectionlist->pConnections[iConnID].eState == ST_DISC)
        {
            return(iConnID);
        }
    }

    NetPrintfCode("voipconnection: error, could not allocate a connection\n");
    return(-1);
}

/**
  \brief Start connecting to a peer: open the voip (VDP) socket on the first connection, set up the
         connection and add it to the send and receive masks.
  \param pConnectionlist  Connection list.
  \param iConnID          Connection index.
  \param pRemoteUser      Remote user (optional).
  \param uAddr            Peer address.
  \param uConnPort        Peer port.
  \param uBindPort        Local port (the same for all connections).
  \param uClientId        Peer client id.
  \param uSessionId       Session id.
  \return                 Zero, -1 socket error, -2 bind port differs from the socket's.
*/
// 0x83A79750
int VoipConnectionStart(VoipConnectionlistT *pConnectionlist, int iConnID, unsigned __int64 *pRemoteUser, unsigned int uAddr, unsigned int uConnPort, unsigned int uBindPort, unsigned int uClientId, unsigned int uSessionId)
{
    VoipConnectionT *pConnection = &pConnectionlist->pConnections[iConnID];
    struct sockaddr BindAddr;

    // create the socket on the first connection
    if (pConnectionlist->pSocket == NULL)
    {
        int iResult;

        if ((pConnectionlist->pSocket = SocketOpen(AF_INET, SOCK_DGRAM, IPPROTO_VDP)) == NULL)
        {
            NetPrintfCode("voipconnection: error creating socket\n");
            return(-1);
        }

        // bind socket to specified port, else any port
        SockaddrInit(&BindAddr, AF_INET);
        SockaddrInSetPort(&BindAddr, uBindPort);
        if ((iResult = SocketBind(pConnectionlist->pSocket, &BindAddr, sizeof(BindAddr))) != 0)
        {
            NetPrintfCode("voipconnection: error %d binding socket to port %d, trying random\n", iResult, uBindPort);
            SockaddrInSetPort(&BindAddr, 0);
            if ((iResult = SocketBind(pConnectionlist->pSocket, &BindAddr, sizeof(BindAddr))) != 0)
            {
                NetPrintfCode("voipconnection: error %d binding socket\n", iResult);
                SocketClose(pConnectionlist->pSocket);
                pConnectionlist->pSocket = NULL;
                return(-1);
            }
        }

        // retrieve bound port
        SocketInfo(pConnectionlist->pSocket, 'bind', 0, &BindAddr, sizeof(BindAddr));
        uBindPort = SockaddrInGetPort(&BindAddr);
        NetPrintfCode("voipconnection: bound socket to port %d\n", uBindPort);
        pConnectionlist->uBindPort = uBindPort;

        // set up for socket callback events
        SocketCallback(pConnectionlist->pSocket, CALLB_RECV, 5000, pConnectionlist, _VoipConnectionRecvCallback);
    }

    // all connections share the socket
    if (uBindPort != pConnectionlist->uBindPort)
    {
        NetPrintfCode("voipconnection: error, only one global bind port is currently supported\n");
        return(-2);
    }

    // set up the connection
    memset(pConnection, 0, sizeof(*pConnection));
    pConnection->RemoteAddr.sin_family = AF_INET;
    pConnection->RemoteAddr.sin_addr.s_addr = SocketHtonl(uAddr);
    pConnection->RemoteAddr.sin_port = SocketHtons((unsigned short)uConnPort);
    pConnection->uClientId = uClientId;
    pConnection->uSessionId = uSessionId;
    pConnection->uRemoteStatus = 0;
    pConnection->eState = ST_CONN;
    pConnection->uLastRecv = NetTick();
    if (pRemoteUser != NULL)
    {
        memcpy(pConnection->RemoteUsers, pRemoteUser, sizeof(*pRemoteUser));
    }
    memcpy(&pConnection->VoipPacket.Head, &_Voip_MicrPacket, sizeof(pConnection->VoipPacket.Head));

    // add to the send and receive masks
    pConnectionlist->uSendMask |= 1 << iConnID;
    pConnectionlist->uRecvMask |= 1 << iConnID;

    NetPrintfCode("voipconnection: [%d] connecting to user=0x%08x%08x %s:%d clientId=0x%08x\n", iConnID,
        _VoipGetXuidHi(&pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser]), _VoipGetXuidLo(&pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser]),
        SocketInAddrGetText(SocketNtohl(pConnection->RemoteAddr.sin_addr.s_addr)), SocketNtohs(pConnection->RemoteAddr.sin_port), pConnection->uClientId);
    return(0);
}

/**
  \brief Update the connections: receive pending packets, close the socket when no connection is left,
         update each connection and collect the receive-voice mask.
  \param pConnectionlist  Connection list.
*/
// 0x83A7A7D8
void VoipConnectionUpdate(VoipConnectionlistT *pConnectionlist)
{
    int iConnId;
    int iNumConnections;
    unsigned int uTick;

    // receive pending packets
    NetCritEnter(&pConnectionlist->NetCrit);
    while (_VoipConnectionRecv(pConnectionlist) > 0)
    {
    }

    // count active connections
    for (iConnId = 0, iNumConnections = 0; iConnId < pConnectionlist->iMaxConnections; iConnId++)
    {
        if (pConnectionlist->pConnections[iConnId].eState != ST_DISC)
        {
            iNumConnections += 1;
        }
    }

    // if no connections are left, close the socket
    if ((iNumConnections == 0) && (pConnectionlist->pSocket != NULL))
    {
        NetPrintfCode("voipconnection: stopped last connection, destroying socket\n");
        SocketClose(pConnectionlist->pSocket);
        pConnectionlist->pSocket = NULL;
    }
    NetCritLeave(&pConnectionlist->NetCrit);

    // update connections
    pConnectionlist->uRecvVoice = 0;
    for (iConnId = 0, uTick = NetTick(); iConnId < pConnectionlist->iMaxConnections; iConnId++)
    {
        pConnectionlist->uRecvVoice |= _VoipConnectionUpdateSingle(pConnectionlist, &pConnectionlist->pConnections[iConnId], iConnId, uTick);
    }
}

/**
  \brief Stop a connection, or all of them (VOIP_CONNID_ALL).
  \param pConnectionlist  Connection list.
  \param iConnID          Connection index, or VOIP_CONNID_ALL.
*/
// 0x83A7B070
void VoipConnectionStop(VoipConnectionlistT *pConnectionlist, int iConnID)
{
    if (iConnID == VOIP_CONNID_ALL)
    {
        for (iConnID = 0; iConnID < pConnectionlist->iMaxConnections; iConnID++)
        {
            _VoipConnectionStop(pConnectionlist, &pConnectionlist->pConnections[iConnID], iConnID);
        }
    }
    else if ((iConnID >= 0) && (iConnID < pConnectionlist->iMaxConnections))
    {
        _VoipConnectionStop(pConnectionlist, &pConnectionlist->pConnections[iConnID], iConnID);
    }
    else
    {
        NetPrintfCode("voipconnection: disconnect with iConnID=%d is invalid\n", iConnID);
    }
}

/**
  \brief Remove a connection from the list (the ones after it move down, and so do their mask bits).
  \param pConnectionlist  Connection list.
  \param iConnID          Connection index.
*/
// 0x83A7B368
void VoipConnectionRemove(VoipConnectionlistT *pConnectionlist, int iConnID)
{
    if ((iConnID >= 0) && (iConnID < pConnectionlist->iMaxConnections))
    {
        // the last connection needs no compaction
        if (iConnID != (pConnectionlist->iMaxConnections - 1))
        {
            VoipConnectionT *pConnection = &pConnectionlist->pConnections[iConnID];
            int iNumMoveConns = (pConnectionlist->iMaxConnections - 1) - iConnID;

            // compact the connection array
            NetPrintfCode("voipconnection: removing connId %d from list\n", iConnID);
            memmove(pConnection, pConnection + 1, iNumMoveConns * sizeof(VoipConnectionT));

            // remove the connection from the masks
            NetPrintfCode("voipconnection: flags pre-update:  send=0x%08x recv=0x%08x, rvoice=0x%08x\n", pConnectionlist->uSendMask, pConnectionlist->uRecvMask, pConnectionlist->uRecvVoice);
            pConnectionlist->uSendMask = _VoipConnectionRemoveConnFromMask(pConnectionlist->uSendMask, iConnID);
            pConnectionlist->uRecvMask = _VoipConnectionRemoveConnFromMask(pConnectionlist->uRecvMask, iConnID);
            pConnectionlist->uRecvVoice = _VoipConnectionRemoveConnFromMask(pConnectionlist->uRecvVoice, iConnID);
            NetPrintfCode("voipconnection: flags post-update: send=0x%08x recv=0x%08x, rvoice=0x%08x\n", pConnectionlist->uSendMask, pConnectionlist->uRecvMask, pConnectionlist->uRecvVoice);
        }
    }
    else
    {
        NetPrintfCode("voipconnection: removal with iConnID=%d is invalid\n", iConnID);
    }
}

/**
  \brief Queue a voice data bundle on the active connections in the send mask (only the first one for
         a server), sending each packet that is full.
  \param pConnectionlist  Connection list.
  \param pVoiceData       Voice data bundle.
  \param dwSize           Size of the bundle (47 bytes for high quality).
*/
// 0x83A7B558
void VoipConnectionSend(VoipConnectionlistT *pConnectionlist, const unsigned char *pVoiceData, unsigned long dwSize)
{
    unsigned int uCurTick = NetTick();
    int iConnId;

    for (iConnId = 0; iConnId < pConnectionlist->iMaxConnections; iConnId++)
    {
        VoipConnectionT *pConnection = &pConnectionlist->pConnections[iConnId];
        VoipPacketT *pPacket;

        // send to active connections in the send mask
        if ((pConnection->eState == ST_ACTV) && (pConnectionlist->uSendMask & (1 << iConnId)))
        {
            // the bundle size selects the packet quality
            pConnection->bIsPacketHighQual = (dwSize == VOIP_HIGHQUALSIZE);
            pPacket = &pConnection->VoipPacket;

            // add the bundle
            if (pPacket->uNumPackets < VOIP_DATABUNDLECNT)
            {
                memcpy(pPacket->Data + (pPacket->uNumPackets * dwSize), pVoiceData, dwSize);
                pPacket->uNumPackets++;
                pConnectionlist->uLastVoiceData = uCurTick;
            }

            // send a full packet
            if (pPacket->uNumPackets == VOIP_DATABUNDLECNT)
            {
                _VoipConnectionSendSingle(pConnectionlist, pConnection, uCurTick, FALSE);
            }

            // a server sends to one connection only
            if (pConnectionlist->bServer == TRUE)
            {
                break;
            }
        }
    }
}

/**
  \brief Send the voice data buffered for a connection now.
  \param pConnectionlist  Connection list.
  \param iConnID          Connection index.
  \return                 Number of voice bundles sent.
*/
// 0x83A7B6D0
int VoipConnectionFlush(VoipConnectionlistT *pConnectionlist, int iConnID)
{
    VoipConnectionT *pConnection = &pConnectionlist->pConnections[iConnID];
    int iNumPackets = pConnection->VoipPacket.uNumPackets;

    // flush if active, in the send mask and with data
    if ((pConnection->eState == ST_ACTV) && (pConnectionlist->uSendMask & (1 << iConnID)) && (iNumPackets > 0))
    {
        _VoipConnectionSendSingle(pConnectionlist, pConnection, NetTick(), TRUE);
    }
    else
    {
        iNumPackets = 0;
    }
    return(iNumPackets);
}

/**
  \brief Set the send mask (connections voice is sent to).
  \param pConnectionlist  Connection list.
  \param uSendMask        Send mask.
*/
// 0x83A7B798
void VoipConnectionSetSendMask(VoipConnectionlistT *pConnectionlist, unsigned int uSendMask)
{
    if (pConnectionlist->uSendMask != uSendMask)
    {
        NetPrintfCode("voipconnection: updating send mask to 0x%08x\n", uSendMask);
        pConnectionlist->uSendMask = uSendMask;
    }
}

/**
  \brief Set the receive mask (connections voice is received from), registering or unregistering the
         remote users whose bit changes (not while connecting; a closed connection's bit is not set).
  \param pConnectionlist  Connection list.
  \param uRecvMask        Receive mask.
*/
// 0x83A7B7F0
void VoipConnectionSetRecvMask(VoipConnectionlistT *pConnectionlist, unsigned int uRecvMask)
{
    if (pConnectionlist->uRecvMask != uRecvMask)
    {
        unsigned int uConnMask;
        unsigned char bRegister;
        int iConnID;

        for (iConnID = 0; iConnID < pConnectionlist->iMaxConnections; iConnID++)
        {
            uConnMask = 1 << iConnID;
            if (uConnMask & (pConnectionlist->uRecvMask ^ uRecvMask))
            {
                VoipConnectionT *pConnection = &pConnectionlist->pConnections[iConnID];
                bRegister = (uConnMask & uRecvMask) != 0;
                if ((pConnection->eState == ST_CONN) && (bRegister == TRUE))
                {
                    NetPrintfCode("voipconnection: [%d] setrecvmask skip register during connect\n", VOIP_ConnID(pConnectionlist, pConnection));
                }
                else if ((pConnection->eState != ST_DISC) || (bRegister == FALSE))
                {
                    pConnectionlist->pRegUserCb(&pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser], pConnectionlist->pCbUserData, bRegister);
                }
                else
                {
                    // a closed connection cannot be registered: keep its bit clear
                    uRecvMask &= ~(1 << iConnID);
                }
            }
        }

        NetPrintfCode("voipconnection: updating recv mask to 0x%08x\n", uRecvMask);
        pConnectionlist->uRecvMask = uRecvMask;
    }
}
