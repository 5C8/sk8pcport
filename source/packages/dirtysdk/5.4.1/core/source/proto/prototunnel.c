// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock ProtoTunnel: Virtual DirtySock Tunnel (VDST). Hooks the DirtySock UDP send path and bundles
/// the data sent to the ports of one remote host into a single packet on the tunnel socket (optionally
/// ARC4-encrypted per port), and on receive splits the bundles up again and pushes each subpacket into
/// the socket bound to its port. Packet format: two-byte header (stream offset, or the Xbox 360 VDP
/// encrypted size), one two-byte header per subpacket (12-bit size, 4-bit port index), then the encrypted
/// subpackets followed by the plain ones.

#include "cryptarc4.h"
#include "dirtydefs.h"
#include "dirtylib.h"
#include "dirtymem.h"
#include "dirtynet.h"
#include "prototunnel.h"
#include "platform/platform.h"

#include <string.h>
#include <winsockx.h>

/*** Defines **********************************************************************************/

#define PROTOTUNNEL_MEMID           ('ptun')    //!< memory id of the module state
#define PROTOTUNNEL_PKTHDRSIZE      (2)         //!< size of a subpacket header
#define PROTOTUNNEL_MAXPACKETS      (8)         //!< most subpackets in a packet
#define PROTOTUNNEL_MAXHDRSIZE      (PROTOTUNNEL_PKTHDRSIZE * PROTOTUNNEL_MAXPACKETS)
#define PROTOTUNNEL_PACKETBUFFER    (1264)      //!< SOCKET_MAXUDPRECV: largest tunnel packet
#define PROTOTUNNEL_MAXPACKET       (PROTOTUNNEL_PACKETBUFFER - PROTOTUNNEL_PKTHDRSIZE - 2)

#define PROTOTUNNEL_CRYPTBITS       (2)         //!< number of bits added to extend window
#define PROTOTUNNEL_CRYPTALGN       (1 << PROTOTUNNEL_CRYPTBITS)
#define PROTOTUNNEL_CRYPTMASK       (PROTOTUNNEL_CRYPTALGN-1)

#define PROTOTUNNEL_RECVDISCARD     (65536/4)   //!< window back from present to detect and discard out of order packets

#define PROTOTUNNEL_CONTROL_PORTIDX (PROTOTUNNEL_MAXPORTS-1)    //!< port index of the tunnel control packets

#define PROTOTUNNEL_BASEADDRESS     (0x01000000)    //!< base address in virtual address space

#define PROTOTUNNEL_MAXKEYS         (PROTOTUNNEL_MAXPORTS)

/*** Type Definitions *************************************************************************/

/// Tunnel control packet types.
typedef enum ProtoTunnelControlE
{
    PROTOTUNNEL_CTRL_INIT = 0
} ProtoTunnelControlE;

/// Tunnel control packet (6 bytes, sent encrypted on port index 7 until the peer reports the tunnel
/// active): type, source client id (big-endian) and whether the sender has received data on the tunnel.
typedef struct ProtoTunnelControlT
{
    unsigned char uPacketType;
    unsigned char aClientId[4];
    unsigned char uActive;
} ProtoTunnelControlT;

/// ProtoTunnel operating mode: generic (ARC4 stream encryption, stream offset header) or the Xbox
/// platforms (VDP sockets: the header carries the encrypted size, the system encrypts).
typedef enum ProtoTunnelModeE
{
    PROTOTUNNEL_MODE_GENERIC = 0,
    PROTOTUNNEL_MODE_XBOX = 1,
    PROTOTUNNEL_MODE_XENON = 2
} ProtoTunnelModeE;

/// One tunnel (2940 bytes; prototunnel.h declares it opaque): mapping info, virtual address, the packet
/// being collected (data size including the header area, subpacket count, critical section), the crypt
/// stream states and offsets, statistics, up to 8 keys and their selection, and the packet buffer.
struct ProtoTunnelT
{
    ProtoTunnelInfoT Info;
    unsigned int uVirtualAddr;
    short iDataSize;
    char iNumPackets;
    NetCritT PacketCrit;
    unsigned short uSendOffset;
    unsigned short uRecvOffset;
    CryptArc4T CryptSendState;
    CryptArc4T CryptRecvState;
    unsigned int uLastStatUpdate;
    ProtoTunnelStatT LastSendStat;
    ProtoTunnelStatT SendStat;
    ProtoTunnelStatT RecvStat;
    char aKeyList[8][128];
    unsigned char uActive;
    unsigned char uRefCount;
    unsigned char uSendKey;
    unsigned char uRecvKey;
    unsigned char bSendCtrlInfo;
    unsigned char aPacketData[1264];
};

/// ProtoTunnel module state (3068 bytes with the first tunnel; prototunnel.h declares it opaque): the
/// tunnel socket and port, local client id, tunnel counts, mode, next virtual address, flush timing,
/// debug packet drop, event callback, the send/receive critical sections and the tunnel array.
struct ProtoTunnelRefT
{
    int iMemGroup;
    SocketT *pSocket;
    unsigned int uTunnelPort;
    unsigned int uLocalClientId;
    char iNumTunnels;
    char iMaxTunnels;
    char iVerbosity;
    ProtoTunnelModeE eMode;
    unsigned int uVirtualAddr;
    unsigned int uFlushRate;
    unsigned int uLastFlush;
    int iPacketDrop;
    void (*pCallback)(ProtoTunnelRefT *, ProtoTunnelEventE, const char *, int, struct sockaddr *, void *);
    void *pUserData;
    NetCritT TunnelsCritS;
    NetCritT TunnelsCritR;
    ProtoTunnelT Tunnels[1];
};

/*** Private Functions ************************************************************************/

/**
  \brief Advance a crypt stream offset by a number of bytes: the offset counts 4-byte units, so the
         cipher is advanced to the next unit boundary.
  \param pCryptState  Cipher state.
  \param pOffset      Stream offset (in units) to advance.
  \param uOffset      Number of bytes processed.
*/
// 0x83A70BC0
static void _ProtoTunnelStreamAdvance(CryptArc4T *pCryptState, unsigned short *pOffset, unsigned int uOffset)
{
    unsigned int uCryptAlign;

    // convert from number of bytes to number of crypt data units
    *pOffset += (unsigned short)(uOffset>>PROTOTUNNEL_CRYPTBITS);

    // if we have 'left-over' bytes, advance the crypt state and add a data unit
    if ((uCryptAlign = (uOffset & PROTOTUNNEL_CRYPTMASK)) != 0)
    {
        uCryptAlign = PROTOTUNNEL_CRYPTALGN - uCryptAlign;
        CryptArc4Advance(pCryptState, uCryptAlign);
        *pOffset += 1;
    }
}

/**
  \brief Convert a virtual address into its corresponding physical address.
  \param pProtoTunnel  Module state.
  \param uVirtualAddr  Virtual address.
  \param pBuf          Receives the physical address as a sockaddr (optional).
  \param iBufSize      Size of pBuf.
  \return              Physical address, or zero if no tunnel has the virtual address.
*/
// 0x83A72DB0
static int _ProtoTunnelVirtualToPhysical(ProtoTunnelRefT *pProtoTunnel, unsigned int uVirtualAddr, char *pBuf, int iBufSize)
{
    ProtoTunnelT *pTunnel;
    unsigned int uRemoteAddr;
    int iTunnel;

    // acquire exclusive access to tunnel list
    NetCritEnter(&pProtoTunnel->TunnelsCritS);
    NetCritEnter(&pProtoTunnel->TunnelsCritR);

    // find tunnel virtual address is bound to
    for (iTunnel = 0, uRemoteAddr = 0; iTunnel < pProtoTunnel->iNumTunnels; iTunnel++)
    {
        pTunnel = &pProtoTunnel->Tunnels[iTunnel];
        if (pTunnel->uVirtualAddr == uVirtualAddr)
        {
            struct sockaddr SockAddr;
            if ((pBuf != NULL) && (iBufSize >= (signed)sizeof(SockAddr)))
            {
                SockaddrInit(&SockAddr, AF_INET);
                SockaddrInSetAddr(&SockAddr, pTunnel->Info.uRemoteAddr);
                SockaddrInSetPort(&SockAddr, pTunnel->Info.uRemotePort);
                memcpy(pBuf, &SockAddr, sizeof(SockAddr));
            }
            uRemoteAddr = pTunnel->Info.uRemoteAddr;
        }
    }

    // release exclusive access to tunnel list
    NetCritLeave(&pProtoTunnel->TunnelsCritR);
    NetCritLeave(&pProtoTunnel->TunnelsCritS);

    // return addr to caller
    return(uRemoteAddr);
}

/**
  \brief Copy the buffered subpackets whose encryption matches the given flag (and their headers)
         into an outgoing packet.
  \param pTunnel      Tunnel.
  \param iHeadSize    Size of the header area of the outgoing packet.
  \param pPacketData  Outgoing packet.
  \param ppHeaderDst  Next subpacket header position, advanced.
  \param ppPacketDst  Next subpacket data position, advanced.
  \param uPortFlag    PROTOTUNNEL_PORTFLAG_ENCRYPTED to collect the encrypted subpackets, else zero.
  \return             Size of the subpacket data added.
*/
// 0x83A70C68
static int _ProtoTunnelBufferCollect(ProtoTunnelT *pTunnel, int iHeadSize, unsigned char *pPacketData, unsigned char **ppHeaderDst, unsigned char **ppPacketDst, unsigned int uPortFlag)
{
    int iDataSize;
    int iPacket;
    int iPacketSize;
    unsigned char *pHeaderSrc;
    unsigned char *pPacketSrc;

    // point to packet headers and data
    pHeaderSrc = pTunnel->aPacketData + 2;
    pPacketSrc = pTunnel->aPacketData + PROTOTUNNEL_MAXHDRSIZE + 2;
    iDataSize = 0;

    // collect packets
    for (iPacket = 0; iPacket < pTunnel->iNumPackets; iPacket++)
    {
        // get packet size
        iPacketSize = (pHeaderSrc[0] << 4) | (pHeaderSrc[1] >> 4);

        // if packet encryption matches that specified by the caller, copy it and its header
        if ((pTunnel->Info.aPortFlags[pHeaderSrc[1] & 0xf] & PROTOTUNNEL_PORTFLAG_ENCRYPTED) == uPortFlag)
        {
            memcpy(*ppPacketDst, pPacketSrc, iPacketSize);
            (*ppHeaderDst)[0] = pHeaderSrc[0];
            (*ppHeaderDst)[1] = pHeaderSrc[1];
            iDataSize += iPacketSize;
            *ppPacketDst += iPacketSize;
            *ppHeaderDst += PROTOTUNNEL_PKTHDRSIZE;
        }

        // increment to next packet header and packet data
        pHeaderSrc += PROTOTUNNEL_PKTHDRSIZE;
        pPacketSrc += iPacketSize;
    }

    // return size to caller
    return(iDataSize);
}

/**
  \brief Send the subpackets buffered on a tunnel as one packet: control packet (while needed),
         encrypted subpackets, plain subpackets; encrypt (generic mode) or set the VDP header.
  \param pProtoTunnel  Module state.
  \param pTunnel       Tunnel to flush.
*/
// 0x83A704C8
static void _ProtoTunnelBufferSend(ProtoTunnelRefT *pProtoTunnel, ProtoTunnelT *pTunnel)
{
    unsigned char aPacketData[PROTOTUNNEL_PACKETBUFFER];
    int iCryptSize;
    int iDataSize;
    int iHeadSize;
    int iResult;
    unsigned char *pHeaderDst;
    unsigned char *pPacketDst;
    struct sockaddr SendAddr;
    int iNumPackets;

    // get sole access to packet buffer
    NetCritEnter(&pTunnel->PacketCrit);

    // no data to send or socket to send it on?
    if ((pProtoTunnel->pSocket == NULL) || (pTunnel->iDataSize <= 0))
    {
        NetCritLeave(&pTunnel->PacketCrit);
        return;
    }

    // create send addr
    SockaddrInit(&SendAddr, AF_INET);
    SockaddrInSetAddr(&SendAddr, pTunnel->Info.uRemoteAddr);
    SockaddrInSetPort(&SendAddr, pTunnel->Info.uRemotePort);

    // format packet in local buffer
    memset(aPacketData, 0, sizeof(aPacketData));

    // set up for copy
    iHeadSize = ((pTunnel->iNumPackets + pTunnel->bSendCtrlInfo) * PROTOTUNNEL_PKTHDRSIZE) + 2;
    pHeaderDst = aPacketData + 2;
    pPacketDst = aPacketData + iHeadSize;

    // add init control packet, if desired
    if (pTunnel->bSendCtrlInfo)
    {
        ProtoTunnelControlT ControlPacket;

        // format control packet
        memset(&ControlPacket, 0, sizeof(ControlPacket));
        ControlPacket.uPacketType = PROTOTUNNEL_CTRL_INIT;
        ControlPacket.aClientId[0] = (unsigned char)(pProtoTunnel->uLocalClientId >> 24);
        ControlPacket.aClientId[1] = (unsigned char)(pProtoTunnel->uLocalClientId >> 16);
        ControlPacket.aClientId[2] = (unsigned char)(pProtoTunnel->uLocalClientId >> 8);
        ControlPacket.aClientId[3] = (unsigned char)(pProtoTunnel->uLocalClientId);
        ControlPacket.uActive = pTunnel->uActive;

        // copy it into the collect buffer
        memcpy(pPacketDst, &ControlPacket, sizeof(ControlPacket));

        // set the header
        pHeaderDst[0] = sizeof(ControlPacket)>>4;
        pHeaderDst[1] = sizeof(ControlPacket)<<4 | PROTOTUNNEL_CONTROL_PORTIDX;

        // adjust pointers & offsets
        pHeaderDst += 2;
        pPacketDst += sizeof(ControlPacket);
        iCryptSize = sizeof(ControlPacket);
    }
    else
    {
        iCryptSize = 0;
    }

    // collect encrypted packets
    iCryptSize += _ProtoTunnelBufferCollect(pTunnel, iHeadSize, aPacketData, &pHeaderDst, &pPacketDst, PROTOTUNNEL_PORTFLAG_ENCRYPTED);
    // collect unencrypted packets
    iDataSize = _ProtoTunnelBufferCollect(pTunnel, iHeadSize, aPacketData, &pHeaderDst, &pPacketDst, 0) + iCryptSize;

    // calculate total encrypted size (encrypted headers + encrypted data, but skip the first two bytes)
    iCryptSize += iHeadSize - 2;
    // total size of packet
    iDataSize += iHeadSize;

    if (pProtoTunnel->iVerbosity > 2)
    {
        NetPrintMemCode(aPacketData, (iDataSize < 64) ? iDataSize : 64, "prototunnel-send-nocrypt");
    }

    // encrypt headers + encrypted data (if any)
    if (pProtoTunnel->eMode == PROTOTUNNEL_MODE_GENERIC)
    {
        aPacketData[0] = (unsigned char)(pTunnel->uSendOffset >> 8);
        aPacketData[1] = (unsigned char)(pTunnel->uSendOffset >> 0);
        CryptArc4Apply(&pTunnel->CryptSendState, aPacketData + 2, iCryptSize);
        _ProtoTunnelStreamAdvance(&pTunnel->CryptSendState, &pTunnel->uSendOffset, iCryptSize);
    }
    else
    {
        // VDP header: size of the data the system encrypts
        iCryptSize = SocketHtons(iCryptSize);
        aPacketData[0] = (unsigned char)(iCryptSize >> 8);
        aPacketData[1] = (unsigned char)(iCryptSize >> 0);
    }

    // accumulate stats
    pTunnel->SendStat.uNumBytes += iDataSize;
    pTunnel->SendStat.uNumSubpacketBytes += iDataSize - iHeadSize;
    pTunnel->SendStat.uNumPackets += 1;
    pTunnel->SendStat.uNumSubpackets += pTunnel->iNumPackets + pTunnel->bSendCtrlInfo;
    iNumPackets = pTunnel->iNumPackets + pTunnel->bSendCtrlInfo;

    // mark data as sent
    pTunnel->iDataSize = 0;
    pTunnel->iNumPackets = 0;

    // release packet buffer critical section
    NetCritLeave(&pTunnel->PacketCrit);

    // show the send efficiency every five seconds
    if ((int)(NetTick() - pTunnel->uLastStatUpdate) > 5000)
    {
        ProtoTunnelStatT DiffStat;
        DiffStat.uNumBytes = pTunnel->SendStat.uNumBytes - pTunnel->LastSendStat.uNumBytes;
        DiffStat.uNumSubpacketBytes = pTunnel->SendStat.uNumSubpacketBytes - pTunnel->LastSendStat.uNumSubpacketBytes;
        DiffStat.uNumPackets = pTunnel->SendStat.uNumPackets - pTunnel->LastSendStat.uNumPackets;
        DiffStat.uNumSubpackets = pTunnel->SendStat.uNumSubpackets - pTunnel->LastSendStat.uNumSubpackets;
        memcpy(&pTunnel->LastSendStat, &pTunnel->SendStat, sizeof(pTunnel->LastSendStat));
        NetPrintfVerboseCode(pProtoTunnel->iVerbosity, 1, "prototunnel: pkts: %d eff: %.2f sent: %d eff: %.2f\n",
            DiffStat.uNumPackets, (float)DiffStat.uNumSubpackets / (float)DiffStat.uNumPackets,
            DiffStat.uNumBytes, (float)DiffStat.uNumSubpacketBytes / (float)DiffStat.uNumBytes);
        pTunnel->uLastStatUpdate = NetTick();
    }

    if (pProtoTunnel->iVerbosity > 2)
    {
        NetPrintMemCode(aPacketData, (iDataSize < 64) ? iDataSize : 64, "prototunnel-send");
    }

    // send the data
    if ((iResult = SocketSendto(pProtoTunnel->pSocket, (const char *)aPacketData, iDataSize, 0, &SendAddr, sizeof(SendAddr))) < 0)
    {
        NetPrintfCode("prototunnel: [send] error %d sending buffered packet to %s:%d\n", iResult,
            SocketInAddrGetText(SockaddrInGetAddr(&SendAddr)), SockaddrInGetPort(&SendAddr));
    }
    else
    {
        NetPrintfVerboseCode(pProtoTunnel->iVerbosity, 1, "prototunnel: [send] sent %d bytes [%d packets] to %s:%d\n", iDataSize, iNumPackets,
            SocketInAddrGetText(SockaddrInGetAddr(&SendAddr)), SockaddrInGetPort(&SendAddr));
    }
}

/**
  \brief Buffer a subpacket on a tunnel (flushing the tunnel first if it would not fit).
  \param pProtoTunnel  Module state.
  \param pTunnel       Tunnel.
  \param pData         Subpacket data.
  \param uSize         Subpacket size.
  \param uPortIdx      Index of the destination port in the tunnel port list.
  \return              Amount of data buffered (zero if the size cannot be tunneled).
*/
// 0x83A70308
static int _ProtoTunnelBufferData(ProtoTunnelRefT *pProtoTunnel, ProtoTunnelT *pTunnel, const unsigned char *pData, unsigned int uSize, unsigned int uPortIdx)
{
    unsigned char *pBuffer;

    // make sure data is within size limits
    if ((uSize == 0) || (uSize >= PROTOTUNNEL_MAXPACKET))
    {
        NetPrintfCode("prototunnel: packet of size %d will not be tunneled\n", uSize);
        return(0);
    }

    // acquire packet buffer critical section
    NetCritEnter(&pTunnel->PacketCrit);

    // if buffer is full, or we've already buffered max packets, flush buffer
    if (((pTunnel->iDataSize + uSize) > PROTOTUNNEL_PACKETBUFFER) || (pTunnel->iNumPackets == PROTOTUNNEL_MAXPACKETS))
    {
        _ProtoTunnelBufferSend(pProtoTunnel, pTunnel);
    }

    // if buffer is empty, reserve space for encryption header and max packet headers
    if (pTunnel->iDataSize == 0)
    {
        pTunnel->iDataSize = 2 + PROTOTUNNEL_MAXHDRSIZE;
        memset(pTunnel->aPacketData, 0, pTunnel->iDataSize);
    }

    // store packet header
    pBuffer = pTunnel->aPacketData + (pTunnel->iNumPackets * PROTOTUNNEL_PKTHDRSIZE) + 2;
    pBuffer[0] = (unsigned char)(uSize >> 4);
    pBuffer[1] = (unsigned char)((uSize << 4) | uPortIdx);

    // store packet data
    pBuffer = pTunnel->aPacketData + pTunnel->iDataSize;
    memcpy(pBuffer, pData, uSize);
    pTunnel->iDataSize += uSize;

    // update overall count
    pTunnel->iNumPackets += 1;

    // release packet buffer critical section
    NetCritLeave(&pTunnel->PacketCrit);

    // return buffered size to caller
    return(uSize);
}

/**
  \brief Global DirtySock send hook: datagrams sent to the virtual address of a tunnel on one of its
         ports are buffered on the tunnel instead.
  \param pSocket    Sending socket.
  \param iType      Socket type.
  \param pData      Data to send.
  \param iDataSize  Size of the data.
  \param pTo        Destination address.
  \param pCallref   Module state.
  \return           Zero if the send was not handled, else the amount buffered.
*/
// 0x83A70080
static int _ProtoTunnelSendCallback(SocketT *pSocket, int iType, const unsigned char *pData, int iDataSize, const struct sockaddr *pTo, void *pCallref)
{
    ProtoTunnelRefT *pProtoTunnel = (ProtoTunnelRefT *)pCallref;
    ProtoTunnelT *pTunnel = NULL;
    unsigned int uAddr;
    unsigned int uPort;
    int iPort = 0;
    int iResult = 0;
    int iTunnel;
    unsigned int bFound;

    // only handle dgram sockets, and don't handle our own socket
    if ((iType != SOCK_DGRAM) || (pProtoTunnel->pSocket == pSocket))
    {
        return(0);
    }

    // skip xbox encryption header
    if (SocketInfo(pSocket, 'prot', 0, NULL, 0) == IPPROTO_VDP)
    {
        pData += 2;
        iDataSize -= 2;
    }

    // get destination address and port
    uAddr = SockaddrInGetAddr(pTo);
    uPort = SockaddrInGetPort(pTo);

    // get exclusive access to tunnel list
    NetCritEnter(&pProtoTunnel->TunnelsCritS);

    // see if we have a match
    for (iTunnel = 0, bFound = FALSE; (iTunnel < pProtoTunnel->iNumTunnels) && (bFound == FALSE); iTunnel++)
    {
        pTunnel = &pProtoTunnel->Tunnels[iTunnel];

        // does virtual address match?
        if (pTunnel->uVirtualAddr != uAddr)
        {
            continue;
        }

        // see if we have a port match
        for (iPort = 0; iPort < PROTOTUNNEL_MAXPORTS; iPort++)
        {
            unsigned int uPort2 = pTunnel->Info.aRemotePortList[iPort];
            if (uPort2 == uPort)
            {
                bFound = TRUE;
                break;
            }
        }
    }

    // if we have a match, queue data
    if (bFound == TRUE)
    {
        iResult = _ProtoTunnelBufferData(pProtoTunnel, pTunnel, pData, iDataSize, iPort);
    }
    else
    {
        NetPrintfVerboseCode(pProtoTunnel->iVerbosity, 1, "prototunnel: [send] no match for data sent to %s:%d\n", SocketInAddrGetText(uAddr), uPort);
    }

    // release exclusive access to tunnel list and return result
    NetCritLeave(&pProtoTunnel->TunnelsCritS);
    return(iResult);
}

/**
  \brief Decrypt a received tunnel packet (generic mode): resync the cipher to the packet's stream
         offset, decrypt the subpacket headers and the encrypted data, and check the sizes.
  \param pTunnel      Tunnel.
  \param pPacketData  Received packet (decrypted in place).
  \param iRecvLen     Size of the packet.
  \return             Number of subpackets, zero for an out of order packet, -1 if the sizes do not
                      match (the headers are restored).
*/
// 0x83A71920
static int _ProtoTunnelDecryptAndValidatePacket(ProtoTunnelT *pTunnel, unsigned char *pPacketData, int iRecvLen)
{
    int iEncryptedSize;
    int iNumPackets;
    int iPacketOffset;
    int iPacketSize;
    unsigned short aPacketHeader[PROTOTUNNEL_MAXHDRSIZE+2];
    unsigned char *pPacketStart = pPacketData;
    unsigned int uRecvOffset;
    CryptArc4T CryptRecvState;

    // make a copy of packet header before doing anything else, in case we need to restore it after a decrypt failure
    memcpy(aPacketHeader, pPacketData, sizeof(aPacketHeader));

    // get stream offset from packet header - this tells us where we need to be to be able to decrypt the packet
    uRecvOffset = (pPacketData[0] << 8) | pPacketData[1];

    // make a copy of the crypt state, in case we need to throw this packet out
    memcpy(&CryptRecvState, &pTunnel->CryptRecvState, sizeof(CryptRecvState));

    // lost data?  sync the cipher
    if (uRecvOffset != pTunnel->uRecvOffset)
    {
        // calc how many data units we've missed
        int iRecvDiff = uRecvOffset - pTunnel->uRecvOffset;
        if (iRecvDiff < 0)
        {
            // a small step back is an out-of-order packet: toss it; a big one is the 16-bit offset wrapping
            if (iRecvDiff >= -PROTOTUNNEL_RECVDISCARD)
            {
                NetPrintfCode("prototunnel: received out of order packet (off=%d); discarding\n", iRecvDiff);
                return(0);
            }
            else
            {
                NetPrintfCode("prototunnel: stream window wrap in sync\n");
                iRecvDiff += 65536;
            }
        }

        // advance the cipher to resync
        NetPrintfCode("prototunnel: stream skip %d bytes\n", iRecvDiff<<PROTOTUNNEL_CRYPTBITS);
        CryptArc4Advance(&CryptRecvState, iRecvDiff<<PROTOTUNNEL_CRYPTBITS);
        pTunnel->uRecvOffset += (unsigned short)iRecvDiff;
    }

    // reset offset to count bytes added from this packet
    uRecvOffset = 0;

    // skip stream offset
    pPacketData += 2;
    iPacketOffset = 2;

    // iterate through packet headers
    for (iNumPackets = 0, iEncryptedSize = 0; iPacketOffset < iRecvLen; iNumPackets++)
    {
        // decrypt the packet header
        CryptArc4Apply(&CryptRecvState, pPacketData, PROTOTUNNEL_PKTHDRSIZE);
        uRecvOffset += PROTOTUNNEL_PKTHDRSIZE;

        // extract size and port info
        iPacketSize = (pPacketData[0] << 4) | (pPacketData[1] >> 4);
        iPacketOffset += iPacketSize + PROTOTUNNEL_PKTHDRSIZE;
        if (pTunnel->Info.aPortFlags[pPacketData[1] & 0xf] & PROTOTUNNEL_PORTFLAG_ENCRYPTED)
        {
            iEncryptedSize += iPacketSize;
        }

        // increment to next packet header
        pPacketData += PROTOTUNNEL_PKTHDRSIZE;
    }

    // make sure size matches
    if (iPacketOffset != iRecvLen)
    {
        NetPrintfCode("prototunnel: [recv] mismatched size in received packet (%d received, %d decoded)\n", iRecvLen, iPacketOffset);
        // restore original packet header
        memcpy(pPacketStart, aPacketHeader, sizeof(aPacketHeader));
        return(-1);
    }

    // decrypt encrypted packet data
    if (iEncryptedSize > 0)
    {
        CryptArc4Apply(&CryptRecvState, pPacketData, iEncryptedSize);
        uRecvOffset += iEncryptedSize;
    }

    // update crypt state
    memcpy(&pTunnel->CryptRecvState, &CryptRecvState, sizeof(pTunnel->CryptRecvState));
    _ProtoTunnelStreamAdvance(&pTunnel->CryptRecvState, &pTunnel->uRecvOffset, uRecvOffset);

    // return number of packets decoded
    return(iNumPackets);
}

/**
  \brief Validate a received tunnel packet (VDP mode, no decryption): check that the subpacket sizes
         add up to the packet size.
  \param pPacketData  Received packet.
  \param iRecvLen     Size of the packet.
  \return             Number of subpackets, or -1 if the sizes do not match.
*/
// 0x83A71C08
static int _ProtoTunnelValidatePacket(const unsigned char *pPacketData, int iRecvLen)
{
    int iPacketSize;
    int iNumPackets;

    // skip vdp packet header
    pPacketData += 2;
    iRecvLen -= 2;

    // iterate through packet headers
    for (iNumPackets = 0, iPacketSize = 0; iPacketSize < iRecvLen; iNumPackets++)
    {
        // extract size info
        iPacketSize += ((pPacketData[0] << 4) | (pPacketData[1] >> 4)) + PROTOTUNNEL_PKTHDRSIZE;
        // increment to next packet header
        pPacketData += PROTOTUNNEL_PKTHDRSIZE;
    }

    // make sure size matches
    if (iPacketSize != iRecvLen)
    {
        NetPrintfCode("prototunnel: [recv] mismatched size in received packet (%d received, %d decoded)\n", iRecvLen, iPacketSize);
        iNumPackets = -1;
    }

    // return number of packets decoded
    return(iNumPackets);
}

/**
  \brief Find the control packet among the subpackets of a decoded tunnel packet.
  \param pPacketData  Decoded packet.
  \param iPacketSize  Size of the packet.
  \param iNumPackets  Number of subpackets.
  \return             Control packet, or NULL if there is none.
*/
// 0x83A71CF8
static const ProtoTunnelControlT *_ProtoTunnelGetControlPacket(const unsigned char *pPacketData, int iPacketSize, int iNumPackets)
{
    unsigned int uPktHead;
    unsigned int uPktSize;
    unsigned int uPortIdx;
    int iPacket;
    int iPacketOffset;
    const unsigned char *pPacketHead;

    // search through packets for a control packet (note - this code assumes only one control packet is included!)
    for (iPacket = 0, iPacketOffset = (iNumPackets*2)+2, pPacketHead = pPacketData + 2; iPacket < iNumPackets; iPacket++)
    {
        // extract size and port info
        uPktHead = (pPacketHead[0] << 8) | pPacketHead[1];
        uPktSize = uPktHead >> 4;
        uPortIdx = uPktHead & 0xf;

        // if it is a control packet, decode it
        if (uPortIdx == PROTOTUNNEL_CONTROL_PORTIDX)
        {
            return((const ProtoTunnelControlT *)(pPacketData+iPacketOffset));
        }

        // iterate to next packet
        pPacketHead += PROTOTUNNEL_PKTHDRSIZE;
        iPacketOffset += (signed)uPktSize;
    }
    return(NULL);
}

/**
  \brief Try to decode a received packet with each key of a tunnel; an inactive tunnel also needs a
         control packet with the remote client id. The matching key becomes the receive key.
  \param pProtoTunnel  Module state.
  \param pTunnel       Tunnel.
  \param pPacketData   Received packet.
  \param iPacketSize   Size of the packet.
  \return              Zero if no match, else nonzero.
*/
// 0x83A71E00
static int _ProtoTunnelMatchTunnel(ProtoTunnelRefT *pProtoTunnel, ProtoTunnelT *pTunnel, const unsigned char *pPacketData, int iPacketSize)
{
    unsigned char aPacketData[PROTOTUNNEL_PACKETBUFFER];
    const ProtoTunnelControlT *pControl;
    int iNumPackets = 0;
    int iRecvKey;

    // try any non-empty keys in this tunnel
    for (iRecvKey = 0; iRecvKey < PROTOTUNNEL_MAXKEYS; iRecvKey++)
    {
        // skip empty keys
        if (pTunnel->aKeyList[iRecvKey][0] == '\0')
        {
            continue;
        }

        // try and validate packet against this key
        if ((iNumPackets = ProtoTunnelValidatePacket(pProtoTunnel, pTunnel, aPacketData, pPacketData, iPacketSize, pTunnel->aKeyList[iRecvKey])) > 0)
        {
            break;
        }
    }

    // did we successfully decode the packet?
    if (iNumPackets <= 0)
    {
        return(0);
    }

    // if we're rematching an active tunnel, we're done
    if (pTunnel->uActive != 0)
    {
        NetPrintfCode("prototunnel: successful rematch to key %d (%s)\n", iRecvKey, pTunnel->aKeyList[iRecvKey]);
        CryptArc4Init(&pTunnel->CryptRecvState, (const unsigned char *)pTunnel->aKeyList[iRecvKey], strlen(pTunnel->aKeyList[iRecvKey]), 1);
        pTunnel->uRecvKey = (unsigned char)iRecvKey;
        pTunnel->uRecvOffset = 0;
        return(iNumPackets);
    }

    // try and find a control packet
    if ((pControl = _ProtoTunnelGetControlPacket(aPacketData, iPacketSize, iNumPackets)) != NULL)
    {
        unsigned int uClientId;

        // extract the client identifier
        uClientId = pControl->aClientId[0] << 24;
        uClientId |= pControl->aClientId[1] << 16;
        uClientId |= pControl->aClientId[2] << 8;
        uClientId |= pControl->aClientId[3];

        // if we found the matching tunnel, we're done
        if (uClientId == pTunnel->Info.uRemoteClientId)
        {
            if (iRecvKey != 0)
            {
                NetPrintfCode("prototunnel: matched key with index=%d\n", iRecvKey);
            }
            CryptArc4Init(&pTunnel->CryptRecvState, (const unsigned char *)pTunnel->aKeyList[iRecvKey], strlen(pTunnel->aKeyList[iRecvKey]), 1);
            pTunnel->uRecvKey = (unsigned char)iRecvKey;
            pTunnel->uRecvOffset = 0;
            return(1);
        }
        else
        {
            NetPrintfCode("prototunnel: packet clientId 0x%08x does not match tunnel clientId 0x%08x\n", uClientId, pTunnel->Info.uRemoteClientId);
            if (pProtoTunnel->iVerbosity > 2)
            {
                NetPrintMemCode(aPacketData, (iPacketSize < 64) ? iPacketSize : 64, "prototunnel-recv-decrypt");
            }
        }
    }
    else
    {
        NetPrintfCode("prototunnel: no control data included in packet on inactive tunnel\n");
    }

    // no match
    return(0);
}

/**
  \brief Match received data with a tunnel (by remote address and port, or by decoding it against the
         inactive tunnels), activate and bind the tunnel, decode the subpackets and rewrite the source
         address to the tunnel's virtual address.
  \param pProtoTunnel     Module state.
  \param pRemotePortList  Receives the tunnel's port list.
  \param iPortListSize    Size of pRemotePortList.
  \param pPacketData      Received packet (decoded in place).
  \param iRecvLen         Size of the packet.
  \param pRecvAddr        Source address (rewritten).
  \return                 Number of subpackets, -1 decode error, -2 no tunnel match.
*/
// 0x83A71450
static int _ProtoTunnelRecvData(ProtoTunnelRefT *pProtoTunnel, unsigned short *pRemotePortList, int iPortListSize, unsigned char *pPacketData, int iRecvLen, struct sockaddr *pRecvAddr)
{
    unsigned int uRecvAddr;
    unsigned int uRecvPort;
    int iNumPackets;
    int iTunnel;
    ProtoTunnelT *pTunnel;

    // get exclusive access to tunnel list
    NetCritEnter(&pProtoTunnel->TunnelsCritR);

    // find tunnel with matching remote address and port
    for (iTunnel = 0, uRecvAddr = SockaddrInGetAddr(pRecvAddr), uRecvPort = SockaddrInGetPort(pRecvAddr); iTunnel < pProtoTunnel->iNumTunnels; iTunnel++)
    {
        pTunnel = &pProtoTunnel->Tunnels[iTunnel];
        if ((pTunnel->Info.uRemoteAddr == uRecvAddr) && (pTunnel->Info.uRemotePort == uRecvPort))
        {
            if (pTunnel->uActive == 0)
            {
                // decrypt packet and verify clientId matches
                if (_ProtoTunnelMatchTunnel(pProtoTunnel, pTunnel, pPacketData, iRecvLen) != 0)
                {
                    // found tunnel to match incoming data with
                    break;
                }
            }
            else
            {
                break;
            }
        }
    }

    // if we didn't find a tunnel try and find a matching unallocated tunnel
    if (iTunnel == pProtoTunnel->iNumTunnels)
    {
        for (iTunnel = 0; iTunnel < pProtoTunnel->iNumTunnels; iTunnel++)
        {
            pTunnel = &pProtoTunnel->Tunnels[iTunnel];
            // only consider inactive tunnels for matching
            if (pTunnel->uActive == 0)
            {
                // decrypt packet and verify clientId matches
                if (_ProtoTunnelMatchTunnel(pProtoTunnel, pTunnel, pPacketData, iRecvLen) != 0)
                {
                    // found tunnel to match incoming data with
                    break;
                }
            }
        }
    }

    // did we find a tunnel?
    if (iTunnel < pProtoTunnel->iNumTunnels)
    {
        pTunnel = &pProtoTunnel->Tunnels[iTunnel];

        // if the tunnel isn't active yet, bind to it and mark it as active
        if (pTunnel->uActive == 0)
        {
            // bind tunnel to addr/port combo
            pTunnel->Info.uRemoteAddr = uRecvAddr;
            pTunnel->Info.uRemotePort = uRecvPort;
            // mark that we're now active
            pTunnel->uActive = 1;
            NetPrintfCode("prototunnel: matched incoming data from %s:%d to tunnelId 0x%08x / clientId 0x%08x\n", SocketInAddrGetText(uRecvAddr), uRecvPort,
                pTunnel->uVirtualAddr, pTunnel->Info.uRemoteClientId);
        }

        // make a copy of port list for later use
        memcpy(pRemotePortList, pTunnel->Info.aRemotePortList, iPortListSize);

        // display recv info
        NetPrintfVerboseCode(pProtoTunnel->iVerbosity, 1, "prototunnel: [recv] received %d bytes on tunnel 0x%08x from %s:%d\n",
            iRecvLen, pTunnel->uVirtualAddr, SocketInAddrGetText(uRecvAddr), uRecvPort);

        // decode the packet to local buffer
        if (pProtoTunnel->eMode == PROTOTUNNEL_MODE_GENERIC)
        {
            iNumPackets = _ProtoTunnelDecryptAndValidatePacket(pTunnel, pPacketData, iRecvLen);
        }
        else
        {
            iNumPackets = _ProtoTunnelValidatePacket(pPacketData, iRecvLen);
        }

        if (iNumPackets > 0)
        {
            const ProtoTunnelControlT *pControl;

            // accumulate receive stats
            pTunnel->RecvStat.uNumBytes += iRecvLen;
            pTunnel->RecvStat.uNumSubpacketBytes += iRecvLen - (iNumPackets * PROTOTUNNEL_PKTHDRSIZE) - 2;
            pTunnel->RecvStat.uNumPackets += 1;
            pTunnel->RecvStat.uNumSubpackets += iNumPackets;

            // the peer's control packet (or any data on an active tunnel) says it has the tunnel: stop sending control packets
            if ((pControl = _ProtoTunnelGetControlPacket(pPacketData, iRecvLen, iNumPackets)) != NULL)
            {
                if (pControl->uActive == 1)
                {
                    NetPrintfCode("prototunnel: connection is active; disabling control packets\n");
                    pTunnel->bSendCtrlInfo = FALSE;
                }
            }
            else if ((pTunnel->bSendCtrlInfo) && (pTunnel->uActive == 1))
            {
                NetPrintfCode("prototunnel: connection is active; disabling control packets\n");
                pTunnel->bSendCtrlInfo = FALSE;
            }

            // rewrite address to virtual address
            SockaddrInSetAddr(pRecvAddr, pTunnel->uVirtualAddr);
        }
        else
        {
            // error decoding, so try to match a different key on this tunnel
            NetPrintfCode("prototunnel: attempting to rematch tunnel key\n");
            _ProtoTunnelMatchTunnel(pProtoTunnel, pTunnel, pPacketData, iRecvLen);
        }
    }
    else
    {
        iNumPackets = -2;
    }

    // release exclusive access
    NetCritLeave(&pProtoTunnel->TunnelsCritR);

    // return number of packets decoded
    return(iNumPackets);
}

/**
  \brief Tunnel socket receive callback: receive a packet, match and decode it, and push each subpacket
         into the socket bound to its port (with the source rewritten to the virtual address and port).
  \param pSocket  Tunnel socket.
  \param iFlags   Event flags.
  \param _pRef    Module state.
  \return         Zero.
*/
// 0x83A70FE8
static int _ProtoTunnelRecvCallback(SocketT *pSocket, int iFlags, void *_pRef)
{
    ProtoTunnelRefT *pProtoTunnel = (ProtoTunnelRefT *)_pRef;
    struct sockaddr RecvAddr;
    int iPacket;
    int iNumPackets;
    int iRecvAddrLen = sizeof(RecvAddr);
    int iRecvLen;
    unsigned char *pPacketHead;
    unsigned char *pPacketData;
    unsigned char aPacketData[PROTOTUNNEL_PACKETBUFFER];
    unsigned short aRemotePortList[PROTOTUNNEL_MAXPORTS];

    // got any input?
    if ((iRecvLen = SocketRecvfrom(pSocket, (char *)aPacketData, sizeof(aPacketData), 0, &RecvAddr, &iRecvAddrLen)) <= 0)
    {
        return(0);
    }

    // drop packet for easy testing of lost packet recovery
    if (pProtoTunnel->iPacketDrop > 0)
    {
        pProtoTunnel->iPacketDrop -= 1;
        NetPrintfCode("prototunnel: dropping received packet\n");
        return(0);
    }

    // find matching tunnel and decode packets
    if ((iNumPackets = _ProtoTunnelRecvData(pProtoTunnel, aRemotePortList, sizeof(aRemotePortList), aPacketData, iRecvLen, &RecvAddr)) == -1)
    {
        // try again - this will try and match a new crypto key in the case of a decryption error
        iNumPackets = _ProtoTunnelRecvData(pProtoTunnel, aRemotePortList, sizeof(aRemotePortList), aPacketData, iRecvLen, &RecvAddr);
    }

    // no matching tunnel?
    if (iNumPackets == -2)
    {
        NetPrintfCode("prototunnel: [recv] received %d byte packet on tunnel socket from unmapped source %s:%d\n", iRecvLen,
            SocketInAddrGetText(SockaddrInGetAddr(&RecvAddr)), SockaddrInGetPort(&RecvAddr));
        // if event callback is set, call it
        if (pProtoTunnel->pCallback != NULL)
        {
            pProtoTunnel->pCallback(pProtoTunnel, PROTOTUNNEL_EVENT_RECVNOMATCH, (const char *)aPacketData, iRecvLen, &RecvAddr, pProtoTunnel->pUserData);
        }
    }

    // if no packets
    if (iNumPackets <= 0)
    {
        NetPrintfCode("prototunnel: [recv] received unhandled %d bytes from %s:%d\n", iRecvLen,
            SocketInAddrGetText(SockaddrInGetAddr(&RecvAddr)), SockaddrInGetPort(&RecvAddr));
        // display recv info
        if (pProtoTunnel->iVerbosity > 2)
        {
            NetPrintMemCode(aPacketData, (iRecvLen < 64) ? iRecvLen : 64, "prototunnel-recv-nomatch");
        }
        return(0);
    }

    // display decrypted packet data
    if (pProtoTunnel->iVerbosity > 2)
    {
        NetPrintMemCode(aPacketData, (iRecvLen < 64) ? iRecvLen : 64, "prototunnel-recv");
    }

    // demultiplex aggregate packet data and push into the appropriate sockets
    for (iPacket = 0, pPacketHead = aPacketData + 2, pPacketData = pPacketHead + (iNumPackets * PROTOTUNNEL_PKTHDRSIZE); iPacket < iNumPackets; iPacket++)
    {
        // extract size and port info
        unsigned int uPktHead = (pPacketHead[0] << 8) | pPacketHead[1];
        unsigned int uPktSize = uPktHead >> 4;
        unsigned int uPortIdx = uPktHead & 0xf;
        unsigned int uPort = aRemotePortList[uPortIdx];

        // if it is a control packet, skip it
        if (uPortIdx != PROTOTUNNEL_CONTROL_PORTIDX)
        {
            // find SOCK_DGRAM socket bound to this port
            if (SocketInfo(NULL, 'bind', uPort, &pSocket, sizeof(pSocket)) == 0)
            {
                // rewrite port to match what socket will be expecting
                SockaddrInSetPort(&RecvAddr, uPort);
                // display tunneled receive
                NetPrintfVerboseCode(pProtoTunnel->iVerbosity, 1, "prototunnel: [recv] %db->%d\n", uPktSize, uPort);
                // a VDP socket expects the two-byte VDP header in front of the data (its content is not used)
                if (SocketInfo(pSocket, 'prot', 0, NULL, 0) == IPPROTO_VDP)
                {
                    pPacketData -= 2;
                    uPktSize += 2;
                }
                // forward data on to caller
                SocketControl(pSocket, 'push', uPktSize, pPacketData, &RecvAddr);
            }
            else
            {
                NetPrintfCode("prototunnel: [recv] warning, got data for port %d with no socket bound to that port\n", uPort);
            }
        }
        else
        {
            NetPrintfCode("prototunnel: [recv] received control packet\n");
        }

        // skip to next packet
        pPacketHead += PROTOTUNNEL_PKTHDRSIZE;
        pPacketData += uPktSize;
    }
    return(0);
}

/**
  \brief Open the tunnel (VDP) socket, bound to the given port or else any port, and set up its
         receive callback.
  \param pProtoTunnel  Module state.
  \param iPort         Port to bind to.
  \return              Zero, or -1 on error.
*/
// 0x83A70DF8
static int _ProtoTunnelSocketOpen(ProtoTunnelRefT *pProtoTunnel, int iPort)
{
    struct sockaddr BindAddr;
    int iResult;

    // open the socket
    if ((pProtoTunnel->pSocket = SocketOpen(AF_INET, SOCK_DGRAM, IPPROTO_VDP)) == NULL)
    {
        NetPrintfCode("prototunnel: unable to open socket\n");
        return(-1);
    }

    // bind socket to specified port
    SockaddrInit(&BindAddr, AF_INET);
    SockaddrInSetPort(&BindAddr, iPort);
    if ((iResult = SocketBind(pProtoTunnel->pSocket, &BindAddr, sizeof(BindAddr))) != 0)
    {
        NetPrintfCode("prototunnel: error %d binding to port %d, trying random\n", iResult, iPort);
        SockaddrInSetPort(&BindAddr, 0);
        if ((iResult = SocketBind(pProtoTunnel->pSocket, &BindAddr, sizeof(BindAddr))) != 0)
        {
            NetPrintfCode("prototunnel: error %d binding to port\n", iResult);
            SocketClose(pProtoTunnel->pSocket);
            pProtoTunnel->pSocket = NULL;
            return(-1);
        }
    }

    // retrieve bound port
    SocketInfo(pProtoTunnel->pSocket, 'bind', 0, &BindAddr, sizeof(BindAddr));
    iPort = SockaddrInGetPort(&BindAddr);
    NetPrintfCode("prototunnel: bound socket to port %d\n", iPort);

    // save local port
    pProtoTunnel->uTunnelPort = iPort;

    // set up for socket callback events
    SocketCallback(pProtoTunnel->pSocket, CALLB_RECV, 100, pProtoTunnel, _ProtoTunnelRecvCallback);
    return(0);
}

/*** Public Functions *************************************************************************/

/**
  \brief Create the ProtoTunnel module (in the current memory group): open the tunnel socket and hook
         the DirtySock send path.
  \param iMaxTunnels  Maximum number of tunnels.
  \param iTunnelPort  Port of the tunnel socket.
  \return             Module state, or NULL on error.
*/
// 0x83A6FF10
ProtoTunnelRefT *ProtoTunnelCreate(int iMaxTunnels, int iTunnelPort)
{
    ProtoTunnelRefT *pProtoTunnel;
    int iMemGroup = DirtyMemGroupQuery();
    int iRefSize = sizeof(*pProtoTunnel) + ((iMaxTunnels-1) * sizeof(ProtoTunnelT));

    // allocate and init module state
    if ((pProtoTunnel = (ProtoTunnelRefT *)DirtyMemAlloc(iRefSize, PROTOTUNNEL_MEMID, iMemGroup)) == NULL)
    {
        NetPrintfCode("prototunnel: could not allocate module state\n");
        return(NULL);
    }
    memset(pProtoTunnel, 0, iRefSize);
    pProtoTunnel->iMemGroup = iMemGroup;
    pProtoTunnel->iMaxTunnels = iMaxTunnels;
    pProtoTunnel->uTunnelPort = iTunnelPort;
    pProtoTunnel->uVirtualAddr = PROTOTUNNEL_BASEADDRESS;
    pProtoTunnel->eMode = PROTOTUNNEL_MODE_XENON;

    // create the tunnel socket
    if (_ProtoTunnelSocketOpen(pProtoTunnel, iTunnelPort) < 0)
    {
        DirtyMemFree(pProtoTunnel, PROTOTUNNEL_MEMID, pProtoTunnel->iMemGroup);
        return(NULL);
    }

    // initialize critical sections
    NetCritInit(&pProtoTunnel->TunnelsCritS, "prototunnel-global-send");
    NetCritInit(&pProtoTunnel->TunnelsCritR, "prototunnel-global-recv");

    // hook into global socket send hook
    SocketControl(NULL, 'sdcb', 0, (void *)_ProtoTunnelSendCallback, pProtoTunnel);

    // initialize timers
    pProtoTunnel->uLastFlush = NetTick();

    // return ref to caller
    return(pProtoTunnel);
}

/**
  \brief Destroy the ProtoTunnel module.
  \param pProtoTunnel  Module state.
*/
// 0x83A72128
void ProtoTunnelDestroy(ProtoTunnelRefT *pProtoTunnel)
{
    // clear global socket send hook
    SocketControl(NULL, 'sdcb', 0, NULL, NULL);

    // close tunnel socket
    SocketClose(pProtoTunnel->pSocket);

    // dispose of critical sections
    NetCritKill(&pProtoTunnel->TunnelsCritR);
    NetCritKill(&pProtoTunnel->TunnelsCritS);

    // dispose of module memory
    DirtyMemFree(pProtoTunnel, PROTOTUNNEL_MEMID, pProtoTunnel->iMemGroup);
}

/**
  \brief Set the event callback.
  \param pProtoTunnel  Module state.
  \param pCallback     Event callback (may be NULL).
  \param pUserData     User data passed to the callback.
*/
// 0x83A721A0
void ProtoTunnelCallback(ProtoTunnelRefT *pProtoTunnel, ProtoTunnelCallbackT *pCallback, void *pUserData)
{
    pProtoTunnel->pCallback = pCallback;
    pProtoTunnel->pUserData = pUserData;
}

/**
  \brief Allocate a tunnel, or add a key to the tunnel to the same remote client (refcounted).
  \param pProtoTunnel  Module state.
  \param pInfo         Tunnel mapping (remote client id, address, port and the ports to map).
  \param pKey          Encryption key.
  \return              Tunnel id (its virtual address), or -1 on error.
*/
// 0x83A721E0
int ProtoTunnelAlloc(ProtoTunnelRefT *pProtoTunnel, ProtoTunnelInfoT *pInfo, const char *pKey)
{
    ProtoTunnelT *pTunnel;
    int iTunnel;

    // get exclusive access to tunnel list
    NetCritEnter(&pProtoTunnel->TunnelsCritS);
    NetCritEnter(&pProtoTunnel->TunnelsCritR);

    // see if we already have a tunnel with this clientId
    for (iTunnel = 0; iTunnel < pProtoTunnel->iNumTunnels; iTunnel++)
    {
        pTunnel = &pProtoTunnel->Tunnels[iTunnel];
        if (pTunnel->Info.uRemoteClientId == pInfo->uRemoteClientId)
        {
            int iKey;
            int iKeySlot;
            int iResult = (signed)pTunnel->uVirtualAddr;

            // refcount the tunnel
            NetPrintfCode("prototunnel: refcounting tunnel with id=0x%08x key=%s clientId=0x%08x\n", pTunnel->uVirtualAddr, pKey, pInfo->uRemoteClientId);
            pTunnel->uRefCount += 1;

            // append key to key list
            for (iKey = 0, iKeySlot = -1; iKey < PROTOTUNNEL_MAXKEYS; iKey++)
            {
                if (!strcmp(pKey, pTunnel->aKeyList[iKey]))
                {
                    NetPrintfCode("prototunnel: warning - duplicate key %s on alloc\n", pKey);
                }
                if ((iKeySlot == -1) && (pTunnel->aKeyList[iKey][0] == '\0'))
                {
                    iKeySlot = iKey;
                }
            }
            if (iKeySlot != -1)
            {
                ds_strnzcpy(pTunnel->aKeyList[iKeySlot], pKey, sizeof(pTunnel->aKeyList[iKeySlot]));
            }
            else
            {
                NetPrintfCode("prototunnel: error - key overflow on alloc\n");
                iResult = -1;
            }

            NetCritLeave(&pProtoTunnel->TunnelsCritR);
            NetCritLeave(&pProtoTunnel->TunnelsCritS);
            return(iResult);
        }
    }

    // make sure we have room
    if (pProtoTunnel->iNumTunnels == pProtoTunnel->iMaxTunnels)
    {
        NetPrintfCode("prototunnel: could not allocate a new tunnel\n");
        NetCritLeave(&pProtoTunnel->TunnelsCritR);
        NetCritLeave(&pProtoTunnel->TunnelsCritS);
        return(-1);
    }

    // allocate from next open slot
    pTunnel = &pProtoTunnel->Tunnels[pProtoTunnel->iNumTunnels++];
    memset(pTunnel, 0, sizeof(*pTunnel));
    memcpy(&pTunnel->Info, pInfo, sizeof(pTunnel->Info));
    NetCritInit(&pTunnel->PacketCrit, "prototunnel-tunnel");
    CryptArc4Init(&pTunnel->CryptSendState, (const unsigned char *)pKey, strlen(pKey), 1);
    ds_strnzcpy(pTunnel->aKeyList[0], pKey, sizeof(pTunnel->aKeyList[0]));
    pTunnel->uRefCount = 1;

    // port index seven is reserved by ProtoTunnel and always encrypted
    pTunnel->Info.aPortFlags[PROTOTUNNEL_CONTROL_PORTIDX] = PROTOTUNNEL_PORTFLAG_ENCRYPTED;

    // initialize to send connect info
    pTunnel->bSendCtrlInfo = TRUE;

    // assign a virtual address/id
    pTunnel->uVirtualAddr = pProtoTunnel->uVirtualAddr++;

    // if unspecified, set remote port
    if (pTunnel->Info.uRemotePort == 0)
    {
        pTunnel->Info.uRemotePort = pProtoTunnel->uTunnelPort;
    }
    pTunnel->uLastStatUpdate = NetTick();

    // release exclusive access to tunnel list
    NetCritLeave(&pProtoTunnel->TunnelsCritR);
    NetCritLeave(&pProtoTunnel->TunnelsCritS);

    // debug spam
    {
        int iPort;
        NetPrintfCode("prototunnel: creating map to remote client %s:%d (id=0x%08x)\n", SocketInAddrGetText(pTunnel->Info.uRemoteAddr), pTunnel->Info.uRemotePort, pTunnel->Info.uRemoteClientId);
        for (iPort = 0; (iPort < PROTOTUNNEL_MAXPORTS) && (pTunnel->Info.aRemotePortList[iPort] != 0); iPort++)
        {
            NetPrintfCode("prototunnel: [%d] %d\n", iPort, pTunnel->Info.aRemotePortList[iPort]);
        }
    }

    // return addr/id to caller
    NetPrintfCode("prototunnel: allocated tunnel with id 0x%08x key=%s\n", pTunnel->uVirtualAddr, pTunnel->aKeyList[0]);
    return(pTunnel->uVirtualAddr);
}

/**
  \brief Free a tunnel, or drop one reference (and its key) of a refcounted tunnel.
  \param pProtoTunnel  Module state.
  \param uTunnelId     Tunnel id.
  \param pKey          Key of the reference to drop (only needed with refcounting).
*/
// 0x83A72610
void ProtoTunnelFree(ProtoTunnelRefT *pProtoTunnel, unsigned int uTunnelId, const char *pKey)
{
    ProtoTunnelT *pTunnel;
    int iTunnel;
    unsigned int bFound = FALSE;

    // get exclusive access to tunnel list
    NetCritEnter(&pProtoTunnel->TunnelsCritS);
    NetCritEnter(&pProtoTunnel->TunnelsCritR);

    // find tunnel id
    for (iTunnel = 0, pTunnel = &pProtoTunnel->Tunnels[0]; iTunnel < pProtoTunnel->iNumTunnels; iTunnel++, pTunnel++)
    {
        // found it?
        if (pTunnel->uVirtualAddr == uTunnelId)
        {
            bFound = TRUE;

            // deallocate the tunnel
            if (pTunnel->uRefCount == 1)
            {
                NetPrintfCode("prototunnel: freeing tunnel 0x%08x\n", uTunnelId);

                // flush buffer before destroy
                _ProtoTunnelBufferSend(pProtoTunnel, pTunnel);

                // dispose of critical section
                NetCritKill(&pTunnel->PacketCrit);

                // compact array
                if (iTunnel != (pProtoTunnel->iNumTunnels-1))
                {
                    int iNumMoveTunnels = (pProtoTunnel->iNumTunnels - 1) - iTunnel;
                    memmove(pTunnel, pTunnel + 1, iNumMoveTunnels * sizeof(ProtoTunnelT));
                }
                pProtoTunnel->iNumTunnels -= 1;
            }
            else
            {
                int iKey;

                NetPrintfCode("prototunnel: decrementing refcount of tunnel 0x%08x (clientId=0x%08x)\n", uTunnelId, pTunnel->Info.uRemoteClientId);

                // remove key from key list
                for (iKey = 0; iKey < PROTOTUNNEL_MAXKEYS; iKey++)
                {
                    if (!strcmp(pKey, pTunnel->aKeyList[iKey]))
                    {
                        memset(pTunnel->aKeyList[iKey], 0, sizeof(pTunnel->aKeyList[iKey]));
                        break;
                    }
                }

                // did we blow away our send key?
                if (pTunnel->uSendKey == (unsigned char)iKey)
                {
                    NetPrintfCode("prototunnel: free of current send key; picking another\n");
                    for (iKey = 0; iKey < PROTOTUNNEL_MAXKEYS; iKey++)
                    {
                        if (pTunnel->aKeyList[iKey][0] != '\0')
                        {
                            NetPrintfCode("prototunnel: picking key %d (%s) offset=%d\n", iKey, pTunnel->aKeyList[iKey], pTunnel->uSendOffset);
                            CryptArc4Init(&pTunnel->CryptSendState, (const unsigned char *)pTunnel->aKeyList[iKey], strlen(pTunnel->aKeyList[iKey]), 1);
                            CryptArc4Advance(&pTunnel->CryptSendState, pTunnel->uSendOffset<<PROTOTUNNEL_CRYPTBITS);
                            pTunnel->uSendKey = (unsigned char)iKey;
                            break;
                        }
                    }
                }
                else if (iKey == PROTOTUNNEL_MAXKEYS)
                {
                    NetPrintfCode("prototunnel: could not find key %s in key list on free\n", pKey);
                }
                pTunnel->uRefCount -= 1;
            }

            // done
            break;
        }
    }

    if ((pProtoTunnel->iNumTunnels > 0) && (bFound == FALSE))
    {
        NetPrintfCode("prototunnel: could not find tunnel with id 0x%08x to free\n", uTunnelId);
    }

    // release exclusive access to tunnel list
    NetCritLeave(&pProtoTunnel->TunnelsCritR);
    NetCritLeave(&pProtoTunnel->TunnelsCritS);
}

/**
  \brief Decode a tunnel packet with the given key (a fresh cipher resynced to the packet's stream
         offset) without changing the tunnel's state.
  \param pProtoTunnel  Module state.
  \param pTunnel       Tunnel (for the port flags).
  \param pOutputData   Receives the decoded packet (optional).
  \param pPacketData   Received packet.
  \param iPacketSize   Size of the packet.
  \param pKey          Key to try.
  \return              Number of subpackets, or -1 if the sizes do not match.
*/
// 0x83A72998
int ProtoTunnelValidatePacket(ProtoTunnelRefT *pProtoTunnel, ProtoTunnelT *pTunnel, unsigned char *pOutputData, const unsigned char *pPacketData, int iPacketSize, const char *pKey)
{
    unsigned char aPacketData[PROTOTUNNEL_PACKETBUFFER];
    unsigned char *_pPacketData;
    int iEncryptedSize;
    int iNumPackets;
    int iPacketOffset;
    int iSubPacketSize;
    CryptArc4T CryptRecvState;
    unsigned int uRecvOffset;

    // if not generic mode, no decrypt required
    if (pProtoTunnel->eMode != PROTOTUNNEL_MODE_GENERIC)
    {
        // copy to output buffer?
        if (pOutputData != NULL)
        {
            memcpy(pOutputData, pPacketData, iPacketSize);
        }
        // validate packet
        return(_ProtoTunnelValidatePacket(pPacketData, iPacketSize));
    }

    // copy packet data to temp buffer
    memcpy(aPacketData, pPacketData, iPacketSize);
    _pPacketData = aPacketData;

    // get stream offset from packet header - this tells us where we need to be to be able to decrypt the packet
    uRecvOffset = (_pPacketData[0] << 8) | _pPacketData[1];

    // initialize the crypt receive state
    CryptArc4Init(&CryptRecvState, (const unsigned char *)pKey, strlen(pKey), 1);

    // lost data?  sync the cipher
    if (uRecvOffset != 0)
    {
        // calc how many data units we've missed
        int iRecvDiff = (signed)(uRecvOffset - 0);
        // advance the cipher to resync
        NetPrintfCode("prototunnel: stream skip %d bytes\n", iRecvDiff<<PROTOTUNNEL_CRYPTBITS);
        CryptArc4Advance(&CryptRecvState, iRecvDiff<<PROTOTUNNEL_CRYPTBITS);
    }

    // reset offset to count bytes added from this packet
    uRecvOffset = 0;

    // skip stream offset
    _pPacketData += 2;
    iPacketOffset = 2;

    // iterate through packet headers
    for (iNumPackets = 0, iEncryptedSize = 0; iPacketOffset < iPacketSize; iNumPackets++)
    {
        // decrypt the packet header
        CryptArc4Apply(&CryptRecvState, _pPacketData, PROTOTUNNEL_PKTHDRSIZE);
        uRecvOffset += PROTOTUNNEL_PKTHDRSIZE;

        // extract size and port info
        iSubPacketSize = (_pPacketData[0] << 4) | (_pPacketData[1] >> 4);
        iPacketOffset += iSubPacketSize + PROTOTUNNEL_PKTHDRSIZE;
        if (pTunnel->Info.aPortFlags[_pPacketData[1] & 0xf] & PROTOTUNNEL_PORTFLAG_ENCRYPTED)
        {
            iEncryptedSize += iSubPacketSize;
        }

        // increment to next packet header
        _pPacketData += PROTOTUNNEL_PKTHDRSIZE;
    }

    // make sure size matches
    if (iPacketOffset != iPacketSize)
    {
        NetPrintfCode("prototunnel: [recv] mismatched size in received packet (%d received, %d decoded)\n", iPacketSize, iPacketOffset);
        return(-1);
    }

    // copy to output buffer?
    if (pOutputData != NULL)
    {
        // decrypt encrypted packet data
        if (iEncryptedSize > 0)
        {
            CryptArc4Apply(&CryptRecvState, _pPacketData, iEncryptedSize);
        }
        memcpy(pOutputData, aPacketData, iPacketSize);
    }

    // return number of packets decoded
    return(iNumPackets);
}

/**
  \brief Get module status: 'lprt' local tunnel port, 'rcvs'/'snds' receive/send statistics of tunnel
         iValue (copied to pBuf), 'sock' tunnel socket (copied to pBuf), 'vtop' physical address of virtual
         address iValue (sockaddr to pBuf, optional).
  \param pProtoTunnel  Module state.
  \param iSelect       Status selector.
  \param iValue        Selector input.
  \param pBuf          Output buffer.
  \param iBufSize      Size of pBuf.
  \return              Selector result, or -1.
*/
// 0x83A72C18
int ProtoTunnelStatus(ProtoTunnelRefT *pProtoTunnel, int iSelect, int iValue, void *pBuf, int iBufSize)
{
    if (iSelect == 'lprt')
    {
        return(pProtoTunnel->uTunnelPort);
    }
    if (iSelect == 'rcvs')
    {
        if ((pBuf != NULL) && (iBufSize == sizeof(ProtoTunnelStatT)) && (iValue < pProtoTunnel->iNumTunnels))
        {
            memcpy(pBuf, &pProtoTunnel->Tunnels[iValue].RecvStat, sizeof(ProtoTunnelStatT));
            return(0);
        }
    }
    if (iSelect == 'snds')
    {
        if ((pBuf != NULL) && (iBufSize == sizeof(ProtoTunnelStatT)) && (iValue < pProtoTunnel->iNumTunnels))
        {
            memcpy(pBuf, &pProtoTunnel->Tunnels[iValue].SendStat, sizeof(ProtoTunnelStatT));
            return(0);
        }
    }
    if (iSelect == 'sock')
    {
        memcpy(pBuf, &pProtoTunnel->pSocket, iBufSize);
        return(0);
    }
    if (iSelect == 'vtop')
    {
        return(_ProtoTunnelVirtualToPhysical(pProtoTunnel, iValue, (char *)pBuf, iBufSize));
    }
    // selector not supported
    return(-1);
}

/**
  \brief Control the module: 'clid' local client id, 'drop' drop the next iValue received packets
         (debug), 'flsh' flush tunnel iValue, 'mode' PROTOTUNNEL_MODE_*, 'rate' flush rate in ms, 'spam'
         verbosity; other selectors go to SocketControl.
  \param pProtoTunnel  Module state.
  \param iControl      Control selector.
  \param iValue        Selector value.
  \param iValue2       Unused.
  \param pValue        Unused.
  \return              Selector result.
*/
// 0x83A72F98
int ProtoTunnelControl(ProtoTunnelRefT *pProtoTunnel, int iControl, int iValue, int iValue2, const void *pValue)
{
    if (iControl == 'clid')
    {
        NetPrintfCode("prototunnel: setting local clientId=0x%08x\n", iValue);
        pProtoTunnel->uLocalClientId = iValue;
        return(0);
    }
    if (iControl == 'drop')
    {
        pProtoTunnel->iPacketDrop = iValue;
        return(0);
    }
    if (iControl == 'flsh')
    {
        ProtoTunnelT *pTunnel;
        int iTunnel;

        // acquire exclusive access to tunnel list
        NetCritEnter(&pProtoTunnel->TunnelsCritS);
        NetCritEnter(&pProtoTunnel->TunnelsCritR);

        // flush specified tunnel
        for (iTunnel = 0; iTunnel < pProtoTunnel->iNumTunnels; iTunnel++)
        {
            pTunnel = &pProtoTunnel->Tunnels[iTunnel];
            if (pTunnel->uVirtualAddr == (unsigned)iValue)
            {
                NetPrintfCode("prototunnel: explicitly flushing tunnel 0x%08x\n", pTunnel->uVirtualAddr);
                _ProtoTunnelBufferSend(pProtoTunnel, pTunnel);
                break;
            }
        }

        // release exclusive access to tunnel list
        NetCritLeave(&pProtoTunnel->TunnelsCritR);
        NetCritLeave(&pProtoTunnel->TunnelsCritS);
        return(0);
    }
    if (iControl == 'mode')
    {
        pProtoTunnel->eMode = (ProtoTunnelModeE)iValue;
        return(0);
    }
    if (iControl == 'rate')
    {
        pProtoTunnel->uFlushRate = iValue;
        return(0);
    }
    if (iControl == 'spam')
    {
        pProtoTunnel->iVerbosity = iValue;
        return(0);
    }
    // pass-through to SocketControl()
    return(SocketControl(NULL, iControl, iValue, NULL, NULL));
}

/**
  \brief Update the module: flush all tunnels when the flush interval has passed.
  \param pProtoTunnel  Module state.
*/
// 0x83A731A8
void ProtoTunnelUpdate(ProtoTunnelRefT *pProtoTunnel)
{
    unsigned int uTick = NetTick();

    // time to flush?
    if ((int)(uTick - pProtoTunnel->uLastFlush) >= (signed)pProtoTunnel->uFlushRate)
    {
        int iTunnel;

        // acquire exclusive access to tunnel list
        NetCritEnter(&pProtoTunnel->TunnelsCritS);
        NetCritEnter(&pProtoTunnel->TunnelsCritR);

        // flush all tunnels
        for (iTunnel = 0; iTunnel < pProtoTunnel->iNumTunnels; iTunnel++)
        {
            _ProtoTunnelBufferSend(pProtoTunnel, &pProtoTunnel->Tunnels[iTunnel]);
        }

        // release exclusive access to tunnel list
        NetCritLeave(&pProtoTunnel->TunnelsCritR);
        NetCritLeave(&pProtoTunnel->TunnelsCritS);

        // update last flush
        pProtoTunnel->uLastFlush = uTick;
    }
}
