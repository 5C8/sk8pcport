// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock ProtoPing for Windows (PC twin of proto/xenon/protopingxenon.c, which measures with XNet QoS probes of
/// LIVE sessions and servers). The PC build has no QoS service: requests are queued and come back from
/// ProtoPingResponse as timed out (iPing -1), so the game browser lists the games without a ping time.
/// A later online lane can answer them with real measurements (ICMP or a UDP echo of the game server).

#include "dirtydefs.h"
#include "dirtymem.h"
#include "dirtynet.h"
#include "netconn.h"
#include "protoping.h"
#include "platform/platform.h"

#include <string.h>

#define PROTOPING_MEMID         ('ppng')
#define PROTOPING_MAXQUEUE      (32)        //!< requests held until ProtoPingResponse returns them

/// One queued request.
typedef struct ProtoPingRequestT
{
    DirtyAddrT Addr;                        //!< client ping: the peer address
    unsigned int uServerAddr;               //!< server ping: the server address
    unsigned short uSeqn;
    unsigned char bServer;
    unsigned char _pad;
    int iDataLen;
    unsigned char aData[PROTOPING_MAXUSERDATA];
} ProtoPingRequestT;

/// Module state.
struct ProtoPingRefT
{
    int iMemGroup;
    unsigned short uSeqn;                   //!< last sequence number handed out
    unsigned short _pad;
    int iNumRequests;
    ProtoPingRequestT aRequests[PROTOPING_MAXQUEUE];
};

static ProtoPingRequestT *_ProtoPingQueue(ProtoPingRefT *pRef, const unsigned char *pData, int iDataLen)
{
    ProtoPingRequestT *pRequest;

    if ((pRef == NULL) || (pRef->iNumRequests >= PROTOPING_MAXQUEUE))
    {
        return(NULL);
    }
    pRequest = &pRef->aRequests[pRef->iNumRequests++];
    memset(pRequest, 0, sizeof(*pRequest));
    if (++pRef->uSeqn == 0)
    {
        pRef->uSeqn = 1;
    }
    pRequest->uSeqn = pRef->uSeqn;
    if (pData != NULL)
    {
        if (iDataLen < 0)
        {
            iDataLen = (int)strlen((const char *)pData) + 1;
        }
        if (iDataLen > PROTOPING_MAXUSERDATA)
        {
            iDataLen = PROTOPING_MAXUSERDATA;
        }
        memcpy(pRequest->aData, pData, iDataLen);
        pRequest->iDataLen = iDataLen;
    }
    return(pRequest);
}

ProtoPingRefT *ProtoPingCreate(int iMaxPings)
{
    ProtoPingRefT *pRef;
    int iMemGroup = DirtyMemGroupQuery();

    if ((pRef = (ProtoPingRefT *)DirtyMemAlloc(sizeof(*pRef), PROTOPING_MEMID, iMemGroup)) == NULL)
    {
        return(NULL);
    }
    memset(pRef, 0, sizeof(*pRef));
    pRef->iMemGroup = iMemGroup;
    return(pRef);
}

void ProtoPingDestroy(ProtoPingRefT *pRef)
{
    if (pRef != NULL)
    {
        DirtyMemFree(pRef, PROTOPING_MEMID, pRef->iMemGroup);
    }
}

int ProtoPingControl(ProtoPingRefT *pProtoPing, int iControl, int iValue, void *pValue)
{
    // 'nprb', 'sess', 'uidx': accepted, nothing to configure
    if ((iControl == 'nprb') || (iControl == 'sess') || (iControl == 'uidx'))
    {
        return(0);
    }
    return(-1);
}

int ProtoPingRequest(ProtoPingRefT *pRef, DirtyAddrT *pAddr, const unsigned char *pData, int iDataLen, int iTimeout, int iTtl)
{
    ProtoPingRequestT *pRequest;

    if ((pRequest = _ProtoPingQueue(pRef, pData, iDataLen)) == NULL)
    {
        return(0);
    }
    if (pAddr != NULL)
    {
        memcpy(&pRequest->Addr, pAddr, sizeof(pRequest->Addr));
    }
    return(pRequest->uSeqn);
}

int ProtoPingRequestServer(ProtoPingRefT *pRef, unsigned int uServerAddress, const unsigned char *pData, int iDataLen, int iTimeout, int iTtl)
{
    ProtoPingRequestT *pRequest;

    if ((pRequest = _ProtoPingQueue(pRef, pData, iDataLen)) == NULL)
    {
        return(0);
    }
    pRequest->uServerAddr = uServerAddress;
    pRequest->bServer = TRUE;
    return(pRequest->uSeqn);
}

/**
  \brief Return the oldest request as a timed-out response.
  \return  -1 (timeout) when a response was returned, 0 when there is none.
*/
int ProtoPingResponse(ProtoPingRefT *pRef, unsigned char *pBuffer, int *pBufLen, ProtoPingResponseT *pResponse)
{
    ProtoPingRequestT Request;

    if ((pRef == NULL) || (pRef->iNumRequests == 0))
    {
        return(0);
    }
    Request = pRef->aRequests[0];
    memmove(&pRef->aRequests[0], &pRef->aRequests[1], (pRef->iNumRequests - 1) * sizeof(pRef->aRequests[0]));
    pRef->iNumRequests--;

    if (pResponse != NULL)
    {
        memset(pResponse, 0, sizeof(*pResponse));
        memcpy(&pResponse->Addr, &Request.Addr, sizeof(pResponse->Addr));
        pResponse->uAddr = Request.uServerAddr;
        pResponse->iPing = -1;
        pResponse->uSeqn = Request.uSeqn;
        pResponse->bServer = Request.bServer;
    }
    if (pBufLen != NULL)
    {
        if (*pBufLen > Request.iDataLen)
        {
            *pBufLen = Request.iDataLen;
        }
        if ((*pBufLen > 0) && (pBuffer != NULL))
        {
            memcpy(pBuffer, Request.aData, *pBufLen);
        }
    }
    return(-1);
}
