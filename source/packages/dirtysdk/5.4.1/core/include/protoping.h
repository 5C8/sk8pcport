// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock ProtoPing (C linkage): ping requests to clients and servers and their responses (on
/// Xenon through XNet QoS probes, defined in protopingxenon.c), with the response record.

#ifndef PROTOPING_H
#define PROTOPING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "dirtyaddr.h"

/*** Defines **********************************************************************************/

#define PROTOPING_MAXUSERDATA   (256)   //!< maximum user data size (longer request data is clamped)

/*** Type Definitions *************************************************************************/

/// Ping module state (opaque; defined in protopingxenon.c).
typedef struct ProtoPingRefT ProtoPingRefT;

/// Ping response record (76 bytes), filled in by ProtoPingResponse.
typedef struct ProtoPingResponseT
{
    DirtyAddrT Addr;                //!< address of host that replied (opaque form)
    unsigned int uAddr;             //!< address of host that replied (old form)
    short iPing;                    //!< ping response time, or -1 for timeout
    unsigned short uSeqn;           //!< sequence number
    unsigned short uNumRetries;     //!< number of retries before success
    unsigned char uType;            //!< ICMP type of response
    unsigned char bServer;          //!< TRUE if this was a server ping, else FALSE
} ProtoPingResponseT;

/*** Functions ********************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

ProtoPingRefT *ProtoPingCreate(int iMaxPings);

void ProtoPingDestroy(ProtoPingRefT *pRef);

int ProtoPingControl(ProtoPingRefT *pProtoPing, int iControl, int iValue, void *pValue);

int ProtoPingRequest(ProtoPingRefT *pRef, DirtyAddrT *pAddr, const unsigned char *pData, int iDataLen, int iTimeout, int iTtl);

int ProtoPingRequestServer(ProtoPingRefT *pRef, unsigned int uServerAddress, const unsigned char *pData, int iDataLen, int iTimeout, int iTtl);

int ProtoPingResponse(ProtoPingRefT *pRef, unsigned char *pBuffer, int *pBufLen, ProtoPingResponseT *pResponse);

#ifdef __cplusplus
}
#endif

#endif // PROTOPING_H
