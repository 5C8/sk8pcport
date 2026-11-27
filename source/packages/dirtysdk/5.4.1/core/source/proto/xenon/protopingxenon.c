// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock ProtoPing for Xenon: pings through XNet QoS probes. A client ping looks up the peer's
/// session (by the session id in its address) and probes its host; a server ping probes an Xbox Live
/// service or a secure (XLSP) server. Requests are queued and completed by ProtoPingResponse.

#include "dirtydefs.h"
#include "dirtymem.h"
#include "dirtynet.h"
#include "netconn.h"
#include "protoping.h"
#include "platform/platform.h"

#include <string.h>
#include <xonline.h>

/*** Defines **********************************************************************************/

#define PROTOPING_MEMID     ('ppng')    //!< memory id of the module state, the requests and the session search results

/*** Type Definitions *************************************************************************/

typedef struct ProtoPingRequestT ProtoPingRequestT;

/// Ping module state (32 bytes; opaque to callers).
struct ProtoPingRefT
{
    ProtoPingRequestT *pQueue;      //!< request queue
    unsigned int uSeqn;             //!< sequence number of the last request
    unsigned int uUserIdx;          //!< user whose session searches client pings use ('uidx')
    XNKID ListenSession;            //!< session that QoS probes are answered for ('sess')
    unsigned int uListenSessionSet; //!< nonzero while listening on ListenSession
    unsigned int uNumProbes;        //!< QoS probes per ping ('nprb'; default 1)
    int iMemGroup;                  //!< module memory group
};

/// Queued ping request (384 bytes): the result, the QoS lookup and its progress, the target (a server's
/// service id, or a client's session and its search results) and the caller's user data.
struct ProtoPingRequestT
{
    ProtoPingRequestT *pNext;       //!< next request in the queue
    int iPing;                      //!< ping in ms (0 if none)
    unsigned int uSeqn;             //!< sequence number
    unsigned int uNumRetries;       //!< QoS probes sent but not answered
    XNQOS *pXnQos;                  //!< QoS lookup results
    enum
    {
        ST_INIT = 0,                //!< not started
        ST_SESS = 1,                //!< client ping: session search in progress
        ST_PING = 2,                //!< QoS lookup in progress
        ST_DONE = 3,                //!< ping complete
        ST_FAIL = 4,                //!< request failed
    } eRequestState;
    enum
    {
        TP_CLIENT = 0,              //!< client ping (through the peer's session)
        TP_SERVER = 1,              //!< server ping
    } eRequestType;
    unsigned int uServiceId;        //!< server ping: Xbox Live service id or secure server address (0: login server)
    XSESSION_INFO SessionInfo;      //!< client ping: the peer's session (host address and key exchange key)
    XSESSION_SEARCHRESULT_HEADER *pSessionLookupResults;   //!< client ping: session search results
    XOVERLAPPED SessionLookupMonitor;   //!< client ping: session search operation
    int iDataLen;                   //!< length of the user data
    char aData[256];                //!< user data (PROTOPING_MAXUSERDATA bytes at most)
};

// C gives the enumerators of the ProtoPingRequestT enums file scope; C++ scopes them inside it.
#ifdef __cplusplus
#define ST_INIT     ProtoPingRequestT::ST_INIT
#define ST_SESS     ProtoPingRequestT::ST_SESS
#define ST_PING     ProtoPingRequestT::ST_PING
#define ST_DONE     ProtoPingRequestT::ST_DONE
#define ST_FAIL     ProtoPingRequestT::ST_FAIL
#define TP_CLIENT   ProtoPingRequestT::TP_CLIENT
#define TP_SERVER   ProtoPingRequestT::TP_SERVER
#endif

/*** Macros ***********************************************************************************/

// Stores an int in a member of an anonymous enum type: C converts implicitly, C++ needs a cast to the
// member's type, which only a template can name.
#ifdef __cplusplus
template <typename T> static inline void _ProtoPingSetEnum(T &rMember, int iValue) { rMember = (T)iValue; }
#define PROTOPING_SETENUM(_member, _value)  _ProtoPingSetEnum(_member, _value)
#else
#define PROTOPING_SETENUM(_member, _value)  ((_member) = (_value))
#endif

/*** Private Functions ************************************************************************/

/**
  \brief Allocate a request with the next sequence number and the user data, and append it to the
         queue.
  \param pRef          Module state.
  \param eRequestType  TP_CLIENT or TP_SERVER.
  \param pData         User data.
  \param iDataLen      Length of the user data (negative: pData is a string, copied with its
                       terminator); longer data is clamped to PROTOPING_MAXUSERDATA bytes.
  \return              The new request, or NULL if it could not be allocated.
*/
// 0x83A6D288
static ProtoPingRequestT *_ProtoPingCreateRequest(ProtoPingRefT *pRef, int eRequestType, const unsigned char *pData, int iDataLen)
{
    ProtoPingRequestT *pRequest, **ppRequest;

    // allocate and clear the request
    if ((pRequest = (ProtoPingRequestT *)DirtyMemAlloc(sizeof(*pRequest), PROTOPING_MEMID, pRef->iMemGroup)) == NULL)
    {
        NetPrintfCode("protopingxenon: error allocating request\n");
        return(NULL);
    }
    memset(pRequest, 0, sizeof(*pRequest));
    PROTOPING_SETENUM(pRequest->eRequestType, eRequestType);
    pRequest->uSeqn = ++pRef->uSeqn;

    // copy the user data
    if (iDataLen < 0)
    {
        iDataLen = strlen((const char *)pData)+1;
    }
    if ((unsigned int)iDataLen > sizeof(pRequest->aData))
    {
        NetPrintfCode("protopingxenon: clamping data (length=%d) to %d bytes\n", iDataLen, sizeof(pRequest->aData));
        iDataLen = sizeof(pRequest->aData);
    }
    if (iDataLen != 0)
    {
        memcpy(pRequest->aData, pData, iDataLen);
    }
    pRequest->iDataLen = iDataLen;

    // append to the queue
    for (ppRequest = &pRef->pQueue; *ppRequest != NULL; ppRequest = &(*ppRequest)->pNext)
        ;
    *ppRequest = pRequest;
    return(pRequest);
}

/**
  \brief Remove a request from the queue and free it, with its QoS lookup and any pending session
         search.
  \param pRef      Module state.
  \param pDestroy  Request to destroy.
*/
// 0x83A6CF90
static void _ProtoPingDestroyRequest(ProtoPingRefT *pRef, ProtoPingRequestT *pDestroy)
{
    ProtoPingRequestT **ppRequest;

    for (ppRequest = &pRef->pQueue; *ppRequest != NULL; ppRequest = &(*ppRequest)->pNext)
    {
        if (*ppRequest == pDestroy)
        {
            // release the QoS lookup
            if ((*ppRequest)->pXnQos != NULL)
            {
                XNetQosRelease((*ppRequest)->pXnQos);
            }
            // cancel a pending session search and free its result buffer
            if ((*ppRequest)->eRequestState == ST_SESS)
            {
                XCancelOverlapped(&(*ppRequest)->SessionLookupMonitor);
                if ((*ppRequest)->pSessionLookupResults != NULL)
                {
                    DirtyMemFree((*ppRequest)->pSessionLookupResults, PROTOPING_MEMID, pRef->iMemGroup);
                }
            }
            // dequeue and free the request
            *ppRequest = (*ppRequest)->pNext;
            DirtyMemFree(pDestroy, PROTOPING_MEMID, pRef->iMemGroup);
            break;
        }
    }
}

/**
  \brief Advance a client ping: search for the peer's session by its id, then start a QoS lookup of the
         session host. A failed buffer allocation leaves the request to try again on the next update.
  \param pRef      Module state.
  \param pRequest  Client ping request (ST_INIT or ST_SESS).
*/
// 0x83A6D838
static void _ProtoPingUpdateClientPing(ProtoPingRefT *pRef, ProtoPingRequestT *pRequest)
{
    // start the session search
    if (pRequest->eRequestState == ST_INIT)
    {
        DWORD dwBufSize = 0;
        DWORD dwStatus;

        // get the size of the search result buffer
        dwStatus = XSessionSearchByID(pRequest->SessionInfo.sessionID, pRef->uUserIdx, &dwBufSize, NULL, NULL);
        if (dwStatus == ERROR_INSUFFICIENT_BUFFER)
        {
            if ((pRequest->pSessionLookupResults = (XSESSION_SEARCHRESULT_HEADER *)DirtyMemAlloc(dwBufSize, PROTOPING_MEMID, pRef->iMemGroup)) == NULL)
            {
                NetPrintfCode("protopingxenon: error allocating session result buffer\n");
                return;
            }
            // start the search
            dwStatus = XSessionSearchByID(pRequest->SessionInfo.sessionID, pRef->uUserIdx, &dwBufSize, pRequest->pSessionLookupResults, &pRequest->SessionLookupMonitor);
            if (dwStatus == ERROR_IO_PENDING)
            {
                pRequest->eRequestState = ST_SESS;
            }
            else
            {
                NetPrintfCode("protopingxenon: error identifying session\n");
                pRequest->eRequestState = ST_FAIL;
                return;
            }
        }
        else
        {
            NetPrintfCode("protopingxenon: error identifying session\n");
            pRequest->eRequestState = ST_FAIL;
            return;
        }
    }

    // wait for the session search
    if (pRequest->eRequestState == ST_SESS)
    {
        DWORD dwResult = XGetOverlappedResult(&pRequest->SessionLookupMonitor, NULL, FALSE);
        if (dwResult == ERROR_SUCCESS)
        {
            if (pRequest->pSessionLookupResults->dwSearchResults == 1)
            {
                const XNADDR *pXnAddr = &pRequest->SessionInfo.hostAddress;
                const XNKID *pXnKid = &pRequest->SessionInfo.sessionID;
                const XNKEY *pXnKey = &pRequest->SessionInfo.keyExchangeKey;
                int iResult;

                // take the session info from the result, and probe the session host
                memcpy(&pRequest->SessionInfo, &pRequest->pSessionLookupResults->pResults->info, sizeof(pRequest->SessionInfo));
                iResult = XNetQosLookup(1, &pXnAddr, &pXnKid, &pXnKey, 0, NULL, NULL, pRef->uNumProbes, 0, 0, NULL, &pRequest->pXnQos);
                pRequest->eRequestState = (iResult == 0) ? ST_PING : ST_FAIL;
            }
            else
            {
                pRequest->eRequestState = ST_FAIL;
            }
        }
        else if (dwResult != ERROR_IO_INCOMPLETE)
        {
            NetPrintfCode("protopingxenon: error %d getting user session, aborting\n", dwResult);
            pRequest->iPing = 0;
            pRequest->eRequestState = ST_FAIL;
        }

        // the search is over: free its result buffer
        if (pRequest->eRequestState != ST_SESS)
        {
            DirtyMemFree(pRequest->pSessionLookupResults, PROTOPING_MEMID, pRef->iMemGroup);
        }
    }
}

/**
  \brief Start a server ping: a QoS lookup of the login server (service id 0), of an Xbox Live
         service (an id with 'EA' in its high half), or of a secure server address mapped to its
         XLSP address and service.
  \param pRef      Module state.
  \param pRequest  Server ping request (ST_INIT).
*/
// 0x83A6DB00
static void _ProtoPingUpdateServerPing(ProtoPingRefT *pRef, ProtoPingRequestT *pRequest)
{
    if (pRequest->eRequestState == ST_INIT)
    {
        IN_ADDR InAddr;
        DWORD uServiceID;
        int iResult;

        if (pRequest->uServiceId == 0)
        {
            // the login server
            InAddr.s_addr = NetConnStatus('host', 0, NULL, 0);
            uServiceID = NetConnStatus('serv', 0, NULL, 0);
        }
        else if ((pRequest->uServiceId >> 16) == 'EA')
        {
            // an Xbox Live service: look up its address
            XONLINE_SERVICE_INFO ServiceInfo;
            if (NetConnStatus('serv', pRequest->uServiceId, &ServiceInfo, sizeof(ServiceInfo)) < 0)
            {
                NetPrintfCode("protopingxenon: failed to lookup service 0x%08x\n", pRequest->uServiceId);
                pRequest->eRequestState = ST_FAIL;
                return;
            }
            InAddr.s_addr = SocketNtohl(ServiceInfo.serviceIP.s_addr);
            uServiceID = ServiceInfo.dwServiceID;
        }
        else
        {
            // a secure server address: map it, and find the service it belongs to
            struct sockaddr SockaddrTo, SockaddrFm;
            SockaddrInit(&SockaddrTo, AF_INET);
            SockaddrInSetAddr(&SockaddrTo, pRequest->uServiceId);
            if (NetConnControl('madr', 0, 0, &SockaddrTo, &SockaddrFm) == 0)
            {
                InAddr.s_addr = SockaddrInGetAddr(&SockaddrFm);
                if ((uServiceID = NetConnStatus('sadr', InAddr.s_addr, NULL, 0)) == 0)
                {
                    // not a known service address: use the default XLSP service
                    uServiceID = NetConnStatus('xlsp', 0, NULL, 0);
                }
            }
            else
            {
                NetPrintfCode("protopingxenon: failed to resolve secure address 0x%08x\n", pRequest->uServiceId);
                pRequest->eRequestState = ST_FAIL;
                return;
            }
        }

        // start the QoS lookup
        iResult = XNetQosLookup(0, NULL, NULL, NULL, 1, &InAddr, &uServiceID, pRef->uNumProbes, 0, 0, NULL, &pRequest->pXnQos);
        if (iResult != 0)
        {
            NetPrintfCode("protopingxenon: [%d] QoS returned error 0x%08x\n", pRequest->uSeqn, iResult);
        }
        pRequest->eRequestState = (iResult == 0) ? ST_PING : ST_FAIL;
    }
}

/**
  \brief Advance the queued requests (all fail while not online) and pick up completed QoS lookups.
  \param pRef  Module state.
  \return      The first completed or failed request, or NULL if there is none.
*/
// 0x83A6D638
static ProtoPingRequestT *_ProtoPingUpdate(ProtoPingRefT *pRef)
{
    ProtoPingRequestT *pRequest;

    for (pRequest = pRef->pQueue; pRequest != NULL; pRequest = pRequest->pNext)
    {
        if (NetConnStatus('onln', 0, NULL, 0) != TRUE)
        {
            NetPrintfCode("protopingxenon: warning, attempting to ping while not online\n");
            pRequest->eRequestState = ST_FAIL;
        }

        // start the request
        if (pRequest->eRequestState < ST_PING)
        {
            if (pRequest->eRequestType == TP_CLIENT)
            {
                _ProtoPingUpdateClientPing(pRef, pRequest);
            }
            if (pRequest->eRequestType == TP_SERVER)
            {
                _ProtoPingUpdateServerPing(pRef, pRequest);
            }
        }

        // see if the QoS lookup is complete
        if ((pRequest->eRequestState == ST_PING) && (pRequest->pXnQos->axnqosinfo[0].bFlags & XNET_XNQOSINFO_COMPLETE))
        {
            pRequest->iPing = pRequest->pXnQos->axnqosinfo[0].wRttMedInMsecs;
            if (pRequest->iPing == 0)
            {
                // a zero ping would read as no ping
                pRequest->iPing = 1;
            }
            else if (pRequest->iPing == 0xffff)
            {
                // no response
                pRequest->iPing = 0;
            }
            pRequest->eRequestState = ST_DONE;
            NetPrintfCode("protopingxenon: [%d] ping=%d tick=%d\n", pRequest->uSeqn, pRequest->iPing, NetTick());
            pRequest->uNumRetries = pRequest->pXnQos->axnqosinfo[0].cProbesXmit-pRequest->pXnQos->axnqosinfo[0].cProbesRecv;
        }

        // return the first finished request
        if ((pRequest->eRequestState == ST_DONE) || (pRequest->eRequestState == ST_FAIL))
        {
            if (pRequest->eRequestState == ST_FAIL)
            {
                NetPrintfCode("protopingxenon: request %d failed\n", pRequest->uSeqn);
            }
            return(pRequest);
        }
    }
    return(NULL);
}

/*** Public Functions *************************************************************************/

/**
  \brief Create the ping module.
  \param iMaxPings  Maximum number of queued pings (unused).
  \return           The module state, or NULL if it could not be allocated.
*/
// 0x83A6CE50
ProtoPingRefT *ProtoPingCreate(int iMaxPings)
{
    ProtoPingRefT *pRef = NULL;
    int iMemGroup = DirtyMemGroupQuery();

    // allocate and init module state
    if ((pRef = (ProtoPingRefT *)DirtyMemAlloc(sizeof(*pRef), PROTOPING_MEMID, iMemGroup)) == NULL)
    {
        return(NULL);
    }
    memset(pRef, 0, sizeof(*pRef));
    pRef->iMemGroup = iMemGroup;
    pRef->uNumProbes = 1;
    return(pRef);
}

/**
  \brief Destroy the ping module, its requests and its QoS listen session.
  \param pRef  Module state.
*/
// 0x83A6CEF0
void ProtoPingDestroy(ProtoPingRefT *pRef)
{
    if (pRef == NULL)
    {
        NetPrintfCode("protopingxenon: trying to destroy a NULL ref\n");
    }
    while (pRef->pQueue != NULL)
    {
        _ProtoPingDestroyRequest(pRef, pRef->pQueue);
    }
    if (pRef->uListenSessionSet)
    {
        XNetQosListen(&pRef->ListenSession, NULL, 0, 0, XNET_QOS_LISTEN_RELEASE);
    }
    DirtyMemFree(pRef, PROTOPING_MEMID, pRef->iMemGroup);
}

/**
  \brief Ping module control function.
  \param pProtoPing  Module state.
  \param iControl    Control selector: 'nprb' sets the QoS probes per ping (iValue), 'sess' answers QoS
                     probes for the session pValue points at (an XNKID; NULL stops), 'uidx' sets the
                     user whose session searches client pings use (iValue).
  \param iValue      Selector-specific value.
  \param pValue      Selector-specific pointer.
  \return            0, or -1 for an unknown selector.
*/
// 0x83A6D0B0
int ProtoPingControl(ProtoPingRefT *pProtoPing, int iControl, int iValue, void *pValue)
{
    if (iControl == 'nprb')
    {
        pProtoPing->uNumProbes = iValue;
        return(0);
    }
    if (iControl == 'sess')
    {
        // stop listening on the previous session
        if (pProtoPing->uListenSessionSet)
        {
            XNetQosListen(&pProtoPing->ListenSession, NULL, 0, 0, XNET_QOS_LISTEN_RELEASE);
            memset(&pProtoPing->ListenSession, 0, sizeof(pProtoPing->ListenSession));
            pProtoPing->uListenSessionSet = FALSE;
        }
        // listen on the new one
        if (pValue != NULL)
        {
            XNKID *sessionId = (XNKID *)pValue;
            XNetQosListen(sessionId, NULL, 0, 0, XNET_QOS_LISTEN_ENABLE);
            memcpy(&pProtoPing->ListenSession, sessionId, sizeof(pProtoPing->ListenSession));
            pProtoPing->uListenSessionSet = TRUE;
        }
        return(0);
    }
    if (iControl == 'uidx')
    {
        pProtoPing->uUserIdx = iValue;
        return(0);
    }
    return(-1);
}

/**
  \brief Queue a client ping.
  \param pRef      Module state.
  \param pAddr     Peer address: its first 8 bytes are the peer's session id (XNKID).
  \param pData     User data, returned with the response.
  \param iDataLen  Length of the user data (negative: pData is a string).
  \param iTimeout  Timeout (unused).
  \param iTtl      Time to live (unused).
  \return          Sequence number of the request, or 0 if it could not be created.
*/
// 0x83A6D1F8
int ProtoPingRequest(ProtoPingRefT *pRef, DirtyAddrT *pAddr, const unsigned char *pData, int iDataLen, int iTimeout, int iTtl)
{
    ProtoPingRequestT *pRequest;

    if ((pRequest = _ProtoPingCreateRequest(pRef, TP_CLIENT, pData, iDataLen)) == NULL)
    {
        return(0);
    }
    memcpy(&pRequest->SessionInfo.sessionID, pAddr, sizeof(pRequest->SessionInfo.sessionID));
    return(pRequest->uSeqn);
}

/**
  \brief Queue a server ping (only when connected through the secure gateway).
  \param pRef            Module state.
  \param uServerAddress  Xbox Live service id or secure server address (0: the login server).
  \param pData           User data, returned with the response.
  \param iDataLen        Length of the user data (negative: pData is a string).
  \param iTimeout        Timeout (unused).
  \param iTtl            Time to live (unused).
  \return                Sequence number of the request, or 0 if it could not be created.
*/
// 0x83A6D3F8
int ProtoPingRequestServer(ProtoPingRefT *pRef, unsigned int uServerAddress, const unsigned char *pData, int iDataLen, int iTimeout, int iTtl)
{
    ProtoPingRequestT *pRequest;

    if (NetConnStatus('secu', 0, NULL, 0) == FALSE)
    {
        return(0);
    }
    if ((pRequest = _ProtoPingCreateRequest(pRef, TP_SERVER, pData, iDataLen)) == NULL)
    {
        return(0);
    }
    pRequest->uServiceId = uServerAddress;
    return(pRequest->uSeqn);
}

/**
  \brief Update the requests and return the first finished one, which is destroyed.
  \param pRef       Module state.
  \param pBuffer    Storage for the request's user data.
  \param pBufLen    In: size of pBuffer; out: length of the user data copied (NULL: none copied).
  \param pResponse  Optional storage for the response record (the address holds the session id of
                    a client ping).
  \return           Ping in ms (0 if there was no response), or 0 if no request finished.
*/
// 0x83A6D4A8
int ProtoPingResponse(ProtoPingRefT *pRef, unsigned char *pBuffer, int *pBufLen, ProtoPingResponseT *pResponse)
{
    ProtoPingRequestT *pRequest;
    int iPing;

    if ((pRequest = _ProtoPingUpdate(pRef)) == NULL)
    {
        return(0);
    }

    // fill in the response record
    if (pResponse != NULL)
    {
        memset(pResponse, 0, sizeof(*pResponse));
        pResponse->iPing = (pRequest->iPing > 0) ? pRequest->iPing : -1;
        pResponse->uSeqn = pRequest->uSeqn;
        pResponse->bServer = (pRequest->eRequestType == TP_SERVER);
        pResponse->uNumRetries = pRequest->uNumRetries;
        memcpy(&pResponse->Addr, &pRequest->SessionInfo.sessionID, sizeof(pRequest->SessionInfo.sessionID));
    }

    // copy the user data
    if (pBufLen != NULL)
    {
        if (*pBufLen > pRequest->iDataLen)
        {
            *pBufLen = pRequest->iDataLen;
        }
        if (*pBufLen != 0)
        {
            memcpy(pBuffer, pRequest->aData, *pBufLen);
        }
    }

    iPing = pRequest->iPing;
    _ProtoPingDestroyRequest(pRef, pRequest);
    return(iPing);
}
