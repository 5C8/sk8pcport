// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock ProtoAries: packet transport for the Aries lobby protocol over ProtoSSL (TCP, optionally
/// SSL). Each packet is a 12-byte big-endian header (kind, code, total size) followed by the body;
/// with a CryptStp1 wallet the packets are also ARC4-encrypted and carry an 8-byte MD5 hash.

#include "cryptstp1.h"
#include "dirtydefs.h"
#include "dirtymem.h"
#include "dirtynet.h"
#include "protoaries.h"
#include "protossl.h"
#include "platform/platform.h"

#include <string.h>
#include <winsockx.h>

/*** Defines **********************************************************************************/

#define PROTOARIES_MEMID        ('pari')        //!< memory id of the module state
#define PROTOARIES_TIMEOUT      (30*1000)       //!< ms before a connect attempt is retried

/*** Type Definitions *************************************************************************/

/// Connection state of a ProtoAries module: idle after ProtoAriesCreate, listening (ProtoAriesListen),
/// connecting (ProtoAriesConnect, or a send while disconnected), online, disconnected
/// (ProtoAriesUnconnect, ProtoAriesUnlisten, lost connection). ProtoAriesStatus returns it for 'stat'.
typedef enum ProtoAriesStateE
{
    PROTOARIES_STATE_IDLE = 0,
    PROTOARIES_STATE_LIST = 1,
    PROTOARIES_STATE_CONN = 2,
    PROTOARIES_STATE_ONLN = 3,
    PROTOARIES_STATE_DISC = 4
} ProtoAriesStateE;

/// Packet header (12 bytes): packet kind, code and total packet size, each a big-endian 32-bit value.
typedef struct ProtoAriesMsgHdrT
{
    unsigned char kind[4];
    unsigned char code[4];
    unsigned char size[4];
} ProtoAriesMsgHdrT;

/// ProtoAries module state (764 bytes), allocated by ProtoAriesCreate together with the two packet
/// buffers of iBufSize bytes that start at aBufferData (input first, then output); protoaries.h declares
/// it opaque.
struct ProtoAriesRefT
{
    ProtoSSLRefT *pProtoSsl;
    int iMemGroup;
    struct sockaddr_in DestAddr;
    unsigned int uLocalAddr;
    unsigned int uLocalPort;
    char strServerName[64];
    ProtoAriesStateE eState;
    unsigned int uTimeout;
    int iBufSize;
    int iOutSize;
    int iOutProg;
    int iOutMaxm;
    unsigned char *pOutData;
    int iInpSize;
    int iInpProg;
    unsigned char *pInpData;
    unsigned char aInpHead[12];
    short bUseSSL;
    short bHaveWallet;
    CryptStp1WalletT Wallet;
    CryptStp1StreamT Stream;
    char aBufferData[1];
};

/*** Private Functions ************************************************************************/

/**
  \brief Make room in the output buffer: drop the packets that were sent completely and move the
         rest to the start of the buffer.
  \param pProtoAries  Module state.
  \param iSize        Size of the packet that is to be added.
  \return             Free space in the output buffer, or -1 if a packet of iSize does not fit.
*/
// 0x83A623C8
static int _ProtoAriesBuff(ProtoAriesRefT *pProtoAries, int iSize)
{
    ProtoAriesMsgHdrT *pHdr;
    int iDone;
    int iStep;

    // empty buffer: nothing to move
    if (pProtoAries->iOutSize == 0)
    {
        pProtoAries->iOutProg = 0;
        return(pProtoAries->iOutMaxm - pProtoAries->iOutSize);
    }

    // walk the packets up to the send progress
    for (iDone = iStep = 0; iDone < pProtoAries->iOutProg; iDone += iStep)
    {
        pHdr = (ProtoAriesMsgHdrT *)(pProtoAries->pOutData + iDone);
        iStep = (pHdr->size[0] << 24) | (pHdr->size[1] << 16) | (pHdr->size[2] << 8) | pHdr->size[3];
    }
    // a partly sent packet stays in the buffer
    if (iDone > pProtoAries->iOutProg)
    {
        iDone -= iStep;
    }

    // remove the sent packets
    if (iDone > 0)
    {
        memcpy(pProtoAries->pOutData, pProtoAries->pOutData + iDone, pProtoAries->iOutSize - iDone);
        pProtoAries->iOutSize -= iDone;
        pProtoAries->iOutProg -= iDone;
    }

    // make sure the new packet fits
    if (iSize > pProtoAries->iOutMaxm - pProtoAries->iOutSize)
    {
        NetPrintfCode("protoaries: output buffer overflow\n");
        return(-1);
    }
    return(pProtoAries->iOutMaxm - pProtoAries->iOutSize);
}

/*** Public Functions *************************************************************************/

/**
  \brief Allocate a ProtoAries module (in the current memory group).
  \param iMaxBuf  Size of the input buffer and of the output buffer (largest packet).
  \return         Module state, or NULL if the allocation failed.
*/
// 0x83A60FC8
ProtoAriesRefT *ProtoAriesCreate(int iMaxBuf)
{
    ProtoAriesRefT *pProtoAries;
    int iMemGroup;

    // query the current memory group
    iMemGroup = DirtyMemGroupQuery();

    // allocate the state with the input and output buffers behind it
    pProtoAries = (ProtoAriesRefT *)DirtyMemAlloc(2*iMaxBuf + sizeof(*pProtoAries), PROTOARIES_MEMID, iMemGroup);
    if (pProtoAries == NULL)
    {
        NetPrintfCode("protoaries: could not allocate module state\n");
        return(NULL);
    }
    memset(pProtoAries, 0, sizeof(*pProtoAries));
    pProtoAries->iMemGroup = iMemGroup;

    // set up the buffers
    pProtoAries->iBufSize = iMaxBuf;
    pProtoAries->pInpData = (unsigned char *)pProtoAries->aBufferData;
    pProtoAries->pOutData = (unsigned char *)pProtoAries->aBufferData + iMaxBuf;
    pProtoAries->iOutMaxm = iMaxBuf;

    pProtoAries->pProtoSsl = NULL;
    pProtoAries->eState = PROTOARIES_STATE_IDLE;
    pProtoAries->bHaveWallet = FALSE;
    return(pProtoAries);
}

/**
  \brief Destroy a ProtoAries module and its connection.
  \param pProtoAries  Module state.
*/
// 0x83A610D0
void ProtoAriesDestroy(ProtoAriesRefT *pProtoAries)
{
    if (pProtoAries->pProtoSsl != NULL)
    {
        ProtoSSLDestroy(pProtoAries->pProtoSsl);
    }
    DirtyMemFree(pProtoAries, PROTOARIES_MEMID, pProtoAries->iMemGroup);
}

/**
  \brief Return module status: 'addr' remote address, 'cryp' encryption on, 'ibuf' input bytes
         pending, 'ladr'/'lprt' local address/port, 'obuf' output bytes pending, 'port' remote port,
         'secu' SSL on, 'stat' connection state (ProtoAriesStateE); anything else goes to ProtoSSLStat.
  \param pProtoAries  Module state.
  \param iSelect      Status selector.
  \param pBuf         Output buffer (ProtoSSLStat selectors only).
  \param iBufLen      Size of pBuf.
  \return             Selector value, or -1 for an unknown selector without a connection.
*/
// 0x83A61128
int ProtoAriesStatus(ProtoAriesRefT *pProtoAries, int iSelect, void *pBuf, int iBufLen)
{
    if (iSelect == 'addr')
    {
        return(SocketNtohl(pProtoAries->DestAddr.sin_addr.s_addr));
    }
    if (iSelect == 'cryp')
    {
        return(pProtoAries->Stream.bEncrypt);
    }
    if (iSelect == 'ibuf')
    {
        return(pProtoAries->pInpData != NULL ? pProtoAries->iInpSize - pProtoAries->iInpProg : 0);
    }
    if (iSelect == 'ladr')
    {
        return(pProtoAries->uLocalAddr);
    }
    if (iSelect == 'lprt')
    {
        return(pProtoAries->uLocalPort);
    }
    if (iSelect == 'obuf')
    {
        return(pProtoAries->iOutSize - pProtoAries->iOutProg);
    }
    if (iSelect == 'port')
    {
        return(SocketNtohs(pProtoAries->DestAddr.sin_port));
    }
    if (iSelect == 'secu')
    {
        return(pProtoAries->bUseSSL);
    }
    if (iSelect == 'stat')
    {
        return(pProtoAries->eState);
    }

    // pass anything else to ProtoSSL
    return(pProtoAries->pProtoSsl != NULL ? ProtoSSLStat(pProtoAries->pProtoSsl, iSelect, pBuf, iBufLen) : -1);
}

/**
  \brief Start connecting to a server (the connection is made by ProtoAriesUpdate). With a wallet
         set (ProtoAriesSetKey), a '?tic' packet with its ticket is queued first and the stream is
         switched to the wallet's session keys.
  \param pProtoAries  Module state.
  \param pServer      Server name (SSL certificate check), or NULL.
  \param uAddr        Server address (host order; 0 to resolve pServer).
  \param iPort        Server port.
  \return             0, or -1 if a connection already exists.
*/
// 0x83A61318
int ProtoAriesConnect(ProtoAriesRefT *pProtoAries, const char *pServer, unsigned int uAddr, int iPort)
{
    // must not be connected or listening
    if (pProtoAries->pProtoSsl != NULL)
    {
        return(-1);
    }

    // reset the input
    pProtoAries->iInpSize = 0;
    pProtoAries->iInpProg = 0;

    // set up the destination address
    memset(&pProtoAries->DestAddr, 0, sizeof(pProtoAries->DestAddr));
    pProtoAries->DestAddr.sin_family = AF_INET;
    pProtoAries->DestAddr.sin_addr.s_addr = SocketHtonl(uAddr);
    pProtoAries->DestAddr.sin_port = SocketHtons((unsigned short)iPort);
    if (pServer != NULL)
    {
        ds_strnzcpy(pProtoAries->strServerName, pServer, sizeof(pProtoAries->strServerName));
    }
    else
    {
        memset(pProtoAries->strServerName, 0, sizeof(pProtoAries->strServerName));
    }

    // start connecting at the next update
    pProtoAries->eState = PROTOARIES_STATE_CONN;
    pProtoAries->uTimeout = 0;
    pProtoAries->bUseSSL = FALSE;

    // send the ticket and use the session keys from the wallet
    if (pProtoAries->bHaveWallet)
    {
        CryptStp1SecretT Secret;
        CryptStp1TicketT Ticket;

        if (CryptStp1OpenWallet(&pProtoAries->Wallet, &Secret, &Ticket) > 0)
        {
            ProtoAriesSend(pProtoAries, '?tic', 0, (const char *)&Ticket, sizeof(Ticket));
            CryptStp1UseSecret(&pProtoAries->Stream, &Secret);
        }
        else
        {
            pProtoAries->bHaveWallet = FALSE;
        }
    }
    return(0);
}

/**
  \brief Close the connection and drop the queued output.
  \param pProtoAries  Module state.
  \return             0.
*/
// 0x83A614C0
int ProtoAriesUnconnect(ProtoAriesRefT *pProtoAries)
{
    if (pProtoAries->pProtoSsl != NULL)
    {
        ProtoSSLDestroy(pProtoAries->pProtoSsl);
        pProtoAries->pProtoSsl = NULL;
    }
    pProtoAries->iOutSize = 0;
    pProtoAries->iOutProg = 0;
    pProtoAries->eState = PROTOARIES_STATE_DISC;
    return(0);
}

/**
  \brief Listen for an incoming connection (accepted by ProtoAriesUpdate).
  \param pProtoAries  Module state.
  \param uAddr        Local address to bind (host order).
  \param iPort        Local port to bind.
  \return             0, or -1 if a connection already exists or the socket could not be set up.
*/
// 0x83A61538
int ProtoAriesListen(ProtoAriesRefT *pProtoAries, unsigned int uAddr, int iPort)
{
    // must not be connected or listening
    if (pProtoAries->pProtoSsl != NULL)
    {
        return(-1);
    }

    // reset the input
    pProtoAries->iInpSize = 0;
    pProtoAries->iInpProg = 0;

    // set up the bind address
    memset(&pProtoAries->DestAddr, 0, sizeof(pProtoAries->DestAddr));
    pProtoAries->DestAddr.sin_family = AF_INET;
    pProtoAries->DestAddr.sin_addr.s_addr = SocketHtonl(uAddr);
    pProtoAries->DestAddr.sin_port = SocketHtons((unsigned short)iPort);

    // create the listen socket in the module's memory group
    DirtyMemGroupEnter(pProtoAries->iMemGroup);
    pProtoAries->pProtoSsl = ProtoSSLCreate();
    DirtyMemGroupLeave();
    if (pProtoAries->pProtoSsl == NULL)
    {
        return(-1);
    }
    if (ProtoSSLBind(pProtoAries->pProtoSsl, (struct sockaddr *)&pProtoAries->DestAddr, sizeof(pProtoAries->DestAddr)) < 0)
    {
        return(-1);
    }
    if (ProtoSSLListen(pProtoAries->pProtoSsl, 2) < 0)
    {
        return(-1);
    }

    pProtoAries->eState = PROTOARIES_STATE_LIST;
    pProtoAries->uTimeout = 0;
    pProtoAries->bHaveWallet = FALSE;
    return(0);
}

/**
  \brief Stop listening (or close the accepted connection) and drop the queued output.
  \param pProtoAries  Module state.
  \return             0.
*/
// 0x83A61680
int ProtoAriesUnlisten(ProtoAriesRefT *pProtoAries)
{
    if (pProtoAries->pProtoSsl != NULL)
    {
        ProtoSSLDestroy(pProtoAries->pProtoSsl);
        pProtoAries->pProtoSsl = NULL;
    }
    pProtoAries->iOutSize = 0;
    pProtoAries->iOutProg = 0;
    pProtoAries->eState = PROTOARIES_STATE_DISC;
    return(0);
}

/**
  \brief Choose the connection security; only PROTOARIES_SECURE_SSL turns SSL on (ProtoAriesConnect
         turns it off again, so call this after it).
  \param pProtoAries  Module state.
  \param eSecure      Security mode.
*/
// 0x83A616F8
void ProtoAriesSecure(ProtoAriesRefT *pProtoAries, ProtoAriesSecureE eSecure)
{
    pProtoAries->bUseSSL = (eSecure == PROTOARIES_SECURE_SSL);
}

/**
  \brief Set the CryptStp1 wallet used by the next ProtoAriesConnect, or clear it (and turn the
         stream encryption off).
  \param pProtoAries  Module state.
  \param pKey         Wallet (CryptStp1WalletT), or NULL to clear.
  \param uKeySize     Size of pKey; anything but sizeof(CryptStp1WalletT) clears.
*/
// 0x83A61738
void ProtoAriesSetKey(ProtoAriesRefT *pProtoAries, const void *pKey, unsigned int uKeySize)
{
    const CryptStp1WalletT *pWallet = (const CryptStp1WalletT *)pKey;

    if ((pKey == NULL) || (uKeySize == 0) || (uKeySize != sizeof(*pWallet)))
    {
        pProtoAries->bHaveWallet = FALSE;
        CryptStp1UseSecret(&pProtoAries->Stream, NULL);
    }
    else
    {
        pProtoAries->bHaveWallet = TRUE;
        memcpy(&pProtoAries->Wallet, pWallet, sizeof(pProtoAries->Wallet));
    }
}

/**
  \brief Give the module time: accept or (re)connect, send queued output and receive the next
         packet. A completed connection queues a status packet with kind 0xffffffff and code
         0xffffffff, a lost one a status packet with code 0xfefefefe.
  \param pProtoAries  Module state.
*/
// 0x83A617D8
void ProtoAriesUpdate(ProtoAriesRefT *pProtoAries)
{
    ProtoAriesMsgHdrT *pHdr;
    struct sockaddr SockAddr;
    int iLen;

    // connection lost: queue a disconnect status packet
    if ((pProtoAries->eState == PROTOARIES_STATE_ONLN) && (pProtoAries->pProtoSsl == NULL))
    {
        pProtoAries->iInpSize = sizeof(*pHdr);
        pProtoAries->iInpProg = sizeof(*pHdr);
        pHdr = (ProtoAriesMsgHdrT *)pProtoAries->pInpData;
        pHdr->kind[0] = pHdr->kind[1] = pHdr->kind[2] = pHdr->kind[3] = 0xff;
        pHdr->code[0] = pHdr->code[1] = pHdr->code[2] = pHdr->code[3] = 0xfe;
        pHdr->size[0] = pHdr->size[1] = pHdr->size[2] = 0;
        pHdr->size[3] = sizeof(*pHdr);
        pProtoAries->eState = PROTOARIES_STATE_DISC;
    }

    // output queued while disconnected: reconnect
    if ((pProtoAries->eState == PROTOARIES_STATE_DISC) && (pProtoAries->iOutSize > 0))
    {
        pProtoAries->eState = PROTOARIES_STATE_CONN;
        pProtoAries->uTimeout = 0;
    }

    // listening: accept an incoming connection
    if (pProtoAries->eState == PROTOARIES_STATE_LIST)
    {
        ProtoSSLRefT *pSsl;

        iLen = sizeof(SockAddr);
        pSsl = ProtoSSLAccept(pProtoAries->pProtoSsl, 0, &SockAddr, &iLen);
        if (pSsl == NULL)
        {
            return;
        }

        // the accepted connection replaces the listen socket
        ProtoSSLDestroy(pProtoAries->pProtoSsl);
        pProtoAries->pProtoSsl = pSsl;
        pProtoAries->eState = PROTOARIES_STATE_ONLN;
        pProtoAries->iOutProg = 0;

        // queue a connect status packet
        pProtoAries->iInpSize = sizeof(*pHdr);
        pProtoAries->iInpProg = sizeof(*pHdr);
        pHdr = (ProtoAriesMsgHdrT *)pProtoAries->pInpData;
        pHdr->kind[0] = pHdr->kind[1] = pHdr->kind[2] = pHdr->kind[3] = 0xff;
        pHdr->code[0] = pHdr->code[1] = pHdr->code[2] = pHdr->code[3] = 0xff;
        pHdr->size[0] = pHdr->size[1] = pHdr->size[2] = 0;
        pHdr->size[3] = sizeof(*pHdr);
    }

    // connecting
    if (pProtoAries->eState == PROTOARIES_STATE_CONN)
    {
        int iStat;

        // (re)start the connect after the timeout
        if (NetTick() > pProtoAries->uTimeout)
        {
            if (pProtoAries->pProtoSsl != NULL)
            {
                ProtoSSLDestroy(pProtoAries->pProtoSsl);
            }
            DirtyMemGroupEnter(pProtoAries->iMemGroup);
            pProtoAries->pProtoSsl = ProtoSSLCreate();
            DirtyMemGroupLeave();
            if (pProtoAries->pProtoSsl == NULL)
            {
                return;
            }
            if (ProtoSSLConnect(pProtoAries->pProtoSsl, (pProtoAries->bUseSSL != 0), pProtoAries->strServerName,
                SocketNtohl(pProtoAries->DestAddr.sin_addr.s_addr), SocketNtohs(pProtoAries->DestAddr.sin_port)) < 0)
            {
                return;
            }
            pProtoAries->uTimeout = NetTick() + PROTOARIES_TIMEOUT;

            // a new connection starts unencrypted
            CryptStp1UseSecret(&pProtoAries->Stream, NULL);
        }
        if (pProtoAries->pProtoSsl == NULL)
        {
            return;
        }

        // check the connect progress
        ProtoSSLUpdate(pProtoAries->pProtoSsl);
        iStat = ProtoSSLStat(pProtoAries->pProtoSsl, 'stat', NULL, 0);
        if (iStat < 0)
        {
            NetPrintfCode("protoaries: socket disconnection during connect\n");
            ProtoAriesUnconnect(pProtoAries);
            return;
        }
        else if (iStat == 0)
        {
            return;
        }

        // connected: get the resolved peer address and the local address
        if (pProtoAries->DestAddr.sin_addr.s_addr == 0)
        {
            ProtoSSLStat(pProtoAries->pProtoSsl, 'peer', &pProtoAries->DestAddr, sizeof(pProtoAries->DestAddr));
        }
        if (ProtoSSLStat(pProtoAries->pProtoSsl, 'bind', &SockAddr, sizeof(SockAddr)) == 0)
        {
            pProtoAries->uLocalAddr = SocketNtohl(((struct sockaddr_in *)&SockAddr)->sin_addr.s_addr);
            pProtoAries->uLocalPort = SocketNtohs(((struct sockaddr_in *)&SockAddr)->sin_port);
        }
        pProtoAries->eState = PROTOARIES_STATE_ONLN;
        pProtoAries->iOutProg = 0;

        // queue a connect status packet
        pProtoAries->iInpSize = sizeof(*pHdr);
        pProtoAries->iInpProg = sizeof(*pHdr);
        pHdr = (ProtoAriesMsgHdrT *)pProtoAries->pInpData;
        pHdr->kind[0] = pHdr->kind[1] = pHdr->kind[2] = pHdr->kind[3] = 0xff;
        pHdr->code[0] = pHdr->code[1] = pHdr->code[2] = pHdr->code[3] = 0xff;
        pHdr->size[0] = pHdr->size[1] = pHdr->size[2] = 0;
        pHdr->size[3] = sizeof(*pHdr);
    }

    // nothing more to do without a connection
    if (pProtoAries->pProtoSsl == NULL)
    {
        return;
    }
    ProtoSSLUpdate(pProtoAries->pProtoSsl);

    // send queued output
    if ((pProtoAries->iOutSize > 0) && (pProtoAries->iOutProg != pProtoAries->iOutSize))
    {
        iLen = ProtoSSLSend(pProtoAries->pProtoSsl, (const char *)pProtoAries->pOutData + pProtoAries->iOutProg,
            pProtoAries->iOutSize - pProtoAries->iOutProg);
        if (iLen < 0)
        {
            ProtoSSLDestroy(pProtoAries->pProtoSsl);
            pProtoAries->pProtoSsl = NULL;
            return;
        }
        if (iLen > 0)
        {
            pProtoAries->iOutProg += iLen;
        }
        if (pProtoAries->iOutProg == pProtoAries->iOutSize)
        {
            pProtoAries->iOutSize = 0;
            pProtoAries->iOutProg = 0;
        }
    }

    // receive the header of the next packet
    if (pProtoAries->iInpSize == 0)
    {
        iLen = ProtoSSLRecv(pProtoAries->pProtoSsl, (char *)pProtoAries->aInpHead + pProtoAries->iInpProg,
            sizeof(pProtoAries->aInpHead) - pProtoAries->iInpProg);
        if (iLen < 0)
        {
            ProtoSSLDestroy(pProtoAries->pProtoSsl);
            pProtoAries->pProtoSsl = NULL;
            return;
        }
        if (iLen > 0)
        {
            pProtoAries->iInpProg += iLen;
        }
        if (pProtoAries->iInpProg == sizeof(pProtoAries->aInpHead))
        {
            // decrypt the header and get the packet size
            pHdr = (ProtoAriesMsgHdrT *)pProtoAries->aInpHead;
            CryptStp1DecryptData(&pProtoAries->Stream, (char *)pHdr, sizeof(*pHdr));
            pProtoAries->iInpSize = (pHdr->size[0] << 24) | (pHdr->size[1] << 16) | (pHdr->size[2] << 8) | pHdr->size[3];
            if ((pProtoAries->iInpSize < (int)sizeof(*pHdr)) || (pProtoAries->iInpSize > pProtoAries->iBufSize))
            {
                NetPrintfCode("protoaries: recv error -- invalid header\n");
                ProtoSSLDestroy(pProtoAries->pProtoSsl);
                pProtoAries->pProtoSsl = NULL;
                return;
            }

            // the header starts the input packet
            memcpy(pProtoAries->pInpData, pProtoAries->aInpHead, pProtoAries->iInpProg);

            // a header-only packet is complete: the output is done when it is all sent
            if ((pProtoAries->iInpProg == pProtoAries->iInpSize) && (pProtoAries->iOutSize > 0) && (pProtoAries->iOutProg == pProtoAries->iOutSize))
            {
                pProtoAries->iOutProg = 0;
                pProtoAries->iOutSize = 0;
            }
        }
    }

    // receive the packet body
    if ((pProtoAries->iInpSize > 0) && (pProtoAries->iInpProg < pProtoAries->iInpSize))
    {
        iLen = ProtoSSLRecv(pProtoAries->pProtoSsl, (char *)pProtoAries->pInpData + pProtoAries->iInpProg,
            pProtoAries->iInpSize - pProtoAries->iInpProg);
        if (iLen < 0)
        {
            ProtoSSLDestroy(pProtoAries->pProtoSsl);
            pProtoAries->pProtoSsl = NULL;
            return;
        }
        if (iLen > 0)
        {
            pProtoAries->iInpProg += iLen;
        }
        if (pProtoAries->iInpProg == pProtoAries->iInpSize)
        {
            // decrypt the body (the header was decrypted on its own) and check the hash
            CryptStp1DecryptData(&pProtoAries->Stream, (char *)pProtoAries->pInpData + sizeof(*pHdr), pProtoAries->iInpProg - sizeof(*pHdr));
            if (CryptStp1DecryptHash(&pProtoAries->Stream, (char *)pProtoAries->pInpData, pProtoAries->iInpSize) < 0)
            {
                ProtoSSLDestroy(pProtoAries->pProtoSsl);
                pProtoAries->pProtoSsl = NULL;
                return;
            }
            // the packet size without the hash
            pProtoAries->iInpSize = pProtoAries->iInpProg = CryptStp1DecryptSize(&pProtoAries->Stream, pProtoAries->iInpSize);
        }

        // packet complete: the output is done when it is all sent
        if ((pProtoAries->iInpProg == pProtoAries->iInpSize) && (pProtoAries->iOutSize > 0) && (pProtoAries->iOutProg == pProtoAries->iOutSize))
        {
            pProtoAries->iOutProg = 0;
            pProtoAries->iOutSize = 0;
        }
    }
}

/**
  \brief Queue a packet for sending (encrypted when a wallet's keys are in use) and update the
         connection. Sending an '@tic' packet discards the wallet.
  \param pProtoAries  Module state.
  \param iKind        Packet kind.
  \param iCode        Packet code.
  \param pBody        Packet body.
  \param iBodyLen     Size of pBody, or a negative value to send pBody as a string with its terminator.
  \return             0, or -1 if the packet does not fit in the output buffer.
*/
// 0x83A62180
int ProtoAriesSend(ProtoAriesRefT *pProtoAries, int iKind, int iCode, const char *pBody, int iBodyLen)
{
    ProtoAriesMsgHdrT *pHdr;
    unsigned char *pStart;
    int iSize;

    // flush what was sent, so there is room
    ProtoAriesUpdate(pProtoAries);

    // a string body includes its terminator
    if (iBodyLen < 0)
    {
        iBodyLen = (int)strlen(pBody) + 1;
    }

    // make room for the packet (header, body and encryption hash)
    iSize = CryptStp1EncryptSize(&pProtoAries->Stream, iBodyLen + sizeof(*pHdr));
    if (_ProtoAriesBuff(pProtoAries, iSize) < iSize)
    {
        NetPrintfCode("protoaries: send buffer overflow\n");
        return(-1);
    }

    // append the packet
    pStart = pProtoAries->pOutData + pProtoAries->iOutSize;
    pHdr = (ProtoAriesMsgHdrT *)pStart;
    if (iBodyLen > 0)
    {
        memcpy(pStart + sizeof(*pHdr), pBody, iBodyLen);
    }
    pProtoAries->iOutSize += iSize;

    // big-endian header
    pHdr->size[0] = (unsigned char)(iSize >> 24);
    pHdr->size[1] = (unsigned char)(iSize >> 16);
    pHdr->size[2] = (unsigned char)(iSize >> 8);
    pHdr->size[3] = (unsigned char)(iSize >> 0);
    pHdr->kind[0] = (unsigned char)(iKind >> 24);
    pHdr->kind[1] = (unsigned char)(iKind >> 16);
    pHdr->kind[2] = (unsigned char)(iKind >> 8);
    pHdr->kind[3] = (unsigned char)(iKind >> 0);
    pHdr->code[0] = (unsigned char)(iCode >> 24);
    pHdr->code[1] = (unsigned char)(iCode >> 16);
    pHdr->code[2] = (unsigned char)(iCode >> 8);
    pHdr->code[3] = (unsigned char)(iCode >> 0);

    // hash and encrypt the packet in place
    CryptStp1EncryptHash(&pProtoAries->Stream, (char *)pStart, iSize);
    CryptStp1EncryptData(&pProtoAries->Stream, (char *)pStart, iSize);

    // the wallet's ticket is used once
    if (iKind == '@tic')
    {
        pProtoAries->bHaveWallet = FALSE;
    }

    // start sending
    ProtoAriesUpdate(pProtoAries);
    return(0);
}

/**
  \brief Get the received packet without consuming it. The body is NUL-terminated in place.
  \param pProtoAries  Module state.
  \param pKind        Receives the packet kind (or NULL).
  \param pCode        Receives the packet code (or NULL).
  \param ppBody       Receives a pointer to the body (or NULL).
  \return             Body size, or -1 if no packet is complete (with all outputs NULL the module is
                      not updated).
*/
// 0x83A625A0
int ProtoAriesPeek(ProtoAriesRefT *pProtoAries, int *pKind, int *pCode, char **ppBody)
{
    ProtoAriesMsgHdrT *pHdr;
    char *pData;
    int iLen;

    // update to see if a packet arrived
    if ((pProtoAries->iInpSize == 0) || (pProtoAries->iInpProg != pProtoAries->iInpSize))
    {
        if ((pKind == NULL) && (pCode == NULL) && (ppBody == NULL))
        {
            return(-1);
        }
        ProtoAriesUpdate(pProtoAries);
        if ((pProtoAries->iInpSize == 0) || (pProtoAries->iInpProg != pProtoAries->iInpSize))
        {
            return(-1);
        }
    }

    // locate the body and terminate it
    pHdr = (ProtoAriesMsgHdrT *)pProtoAries->pInpData;
    iLen = pProtoAries->iInpSize - sizeof(*pHdr);
    pData = (char *)pProtoAries->pInpData + sizeof(*pHdr);
    if (iLen < 1)
    {
        pData = "";
    }
    else
    {
        pData[iLen] = '\0';
    }

    // return the header fields and the body
    if (pKind != NULL)
    {
        *pKind = (pHdr->kind[0] << 24) | (pHdr->kind[1] << 16) | (pHdr->kind[2] << 8) | pHdr->kind[3];
    }
    if (pCode != NULL)
    {
        *pCode = (pHdr->code[0] << 24) | (pHdr->code[1] << 16) | (pHdr->code[2] << 8) | pHdr->code[3];
    }
    if (ppBody != NULL)
    {
        *ppBody = pData;
    }
    return(iLen);
}

/**
  \brief Receive (consume) the next packet.
  \param pProtoAries  Module state.
  \param pKind        Receives the packet kind (or NULL).
  \param pCode        Receives the packet code (or NULL).
  \param pBody        Buffer for the body (or NULL).
  \param iSize        Size of pBody; a longer body is truncated.
  \return             Body size, or -1 if no packet is complete.
*/
// 0x83A62780
int ProtoAriesRecv(ProtoAriesRefT *pProtoAries, int *pKind, int *pCode, char *pBody, int iSize)
{
    int iLen;

    iLen = ProtoAriesPeek(pProtoAries, pKind, pCode, NULL);
    if (iLen >= 0)
    {
        // copy as much of the body as fits
        if (iSize > iLen)
        {
            iSize = iLen;
        }
        if (pBody != NULL)
        {
            memcpy(pBody, pProtoAries->pInpData + sizeof(ProtoAriesMsgHdrT), iSize);
        }

        // the packet is consumed
        pProtoAries->iInpSize = 0;
        pProtoAries->iInpProg = 0;
    }
    return(iLen);
}

/**
  \brief Return the current tick (NetTick).
  \param pProtoAries  Module state (unused).
  \return             Milliseconds tick.
*/
// 0x83A62840
unsigned int ProtoAriesTick(ProtoAriesRefT *pProtoAries)
{
    return(NetTick());
}
