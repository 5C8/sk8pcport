// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock LSP lookup (Xbox 360): resolves a host name to the secure address of an Xbox Live title
/// server (LSP) by enumerating the title servers of that name (XTitleServerCreateEnumerator/XEnumerate),
/// picking one at random and converting it with XNetServerToInAddr.

#include "dirtyerr.h"
#include "dirtymem.h"
#include "dirtynet.h"
#include "netconn.h"
#include "core/source/dirtysock/xbox/dirtylsp.h"
#include "platform/platform.h"

#include <string.h>
#include <winsockx.h>
#include <xbox.h>
#include <xtl.h>

/*** Defines **********************************************************************************/

#define DIRTYLSP_MEMID          ('dlsp')        //!< memory id of the module state and query records
#define DIRTYLSP_MAXSERVERS     (8)             //!< most title servers enumerated per query

/*** Type Definitions *************************************************************************/

/// One title server query (allocated with room for the enumeration results): the enumerator handle,
/// the overlapped state of XEnumerate and the server info array it fills.
typedef struct DirtyLSPQueryRecT
{
    void *hEnumerator;
    XOVERLAPPED XOverlapped;
    XTITLE_SERVER_INFO aServerInfo[1];
} DirtyLSPQueryRecT;

/// A cached name query: the name and its physical and secure addresses.
typedef struct DirtyLSPQueryT
{
    char strName[64];
    int iPhysicalAddr;
    int iSecureAddr;
} DirtyLSPQueryT;

/// LSP lookup module state (5444 bytes; dirtylsp.h declares it opaque): memory group, a query result
/// buffer and the query cache.
struct DirtyLSPRefT
{
    int iMemGroup;
    unsigned char aQueryResults[4864];
    DirtyLSPQueryT QueryCache[8];
};

/*** Public Functions *************************************************************************/

/**
  \brief Create the LSP lookup module (in the current memory group).
  \return  Module state, or NULL if the allocation failed.
*/
// 0x8320F3E8
DirtyLSPRefT *DirtyLSPCreate(void)
{
    DirtyLSPRefT *pDirtyLSP;
    int iMemGroup;

    // query current mem group
    iMemGroup = DirtyMemGroupQuery();

    // allocate and init module state
    if ((pDirtyLSP = (DirtyLSPRefT *)DirtyMemAlloc(sizeof(*pDirtyLSP), DIRTYLSP_MEMID, iMemGroup)) == NULL)
    {
        NetPrintfCode("dirtylspxenon: could not allocate module state\n");
        return(NULL);
    }
    memset(pDirtyLSP, 0, sizeof(*pDirtyLSP));
    pDirtyLSP->iMemGroup = iMemGroup;
    return(pDirtyLSP);
}

/**
  \brief Destroy the LSP lookup module.
  \param pDirtyLSP  Module state.
*/
// 0x8320F480
void DirtyLSPDestroy(DirtyLSPRefT *pDirtyLSP)
{
    DirtyMemFree(pDirtyLSP, DIRTYLSP_MEMID, pDirtyLSP->iMemGroup);
}

/**
  \brief Start a title server lookup of pHost->name: create the enumerator and start the asynchronous
         enumeration; the query record is kept in pHost->thread.
  \param pDirtyLSP  Module state.
  \param pHost      Lookup record.
  \return           Zero when started, -1 if the enumerator could not be created, -2 if the
                    enumeration could not be started.
*/
// 0x8320F4B8
int DirtyLSPQueryStart(DirtyLSPRefT *pDirtyLSP, HostentT *pHost)
{
    DirtyLSPQueryRecT *pQueryRec;
    unsigned long dwBufferSize;
    unsigned long dwResult;
    void *hEnumerator;

    // create the title server enumerator
    if ((dwResult = XTitleServerCreateEnumerator(pHost->name, DIRTYLSP_MAXSERVERS, &dwBufferSize, &hEnumerator)) != ERROR_SUCCESS)
    {
        NetPrintfCode("dirtylspxenon: could not create LSP enumerator (err=%s)\n", DirtyErrGetName(dwResult));
        return(-1);
    }

    // allocate the query record with room for the results
    pQueryRec = (DirtyLSPQueryRecT *)DirtyMemAlloc(dwBufferSize + sizeof(*pQueryRec), DIRTYLSP_MEMID, pDirtyLSP->iMemGroup);
    memset(pQueryRec, 0, dwBufferSize + sizeof(*pQueryRec));
    pQueryRec->hEnumerator = hEnumerator;

    // start the enumeration
    if ((dwResult = XEnumerate(pQueryRec->hEnumerator, pQueryRec->aServerInfo, dwBufferSize, NULL, &pQueryRec->XOverlapped)) != ERROR_IO_PENDING)
    {
        NetPrintfCode("dirtylspxenon: could not enumerate LSP servers (err=%s)\n", DirtyErrGetName(dwResult));
        DirtyLSPQueryFree(pDirtyLSP, pHost);
        return(-2);
    }

    // remember the query in the lookup record
    pHost->thread = (int)pQueryRec;
    return(0);
}

/**
  \brief Free the query record of a lookup (and close its enumerator).
  \param pDirtyLSP  Module state.
  \param pHost      Lookup record.
*/
// 0x8320F610
void DirtyLSPQueryFree(DirtyLSPRefT *pDirtyLSP, HostentT *pHost)
{
    if (pHost->thread != 0)
    {
        DirtyLSPQueryRecT *pQueryRec = (DirtyLSPQueryRecT *)pHost->thread;
        if (pQueryRec->hEnumerator != NULL)
        {
            CloseHandle(pQueryRec->hEnumerator);
        }
        DirtyMemFree(pQueryRec, DIRTYLSP_MEMID, pDirtyLSP->iMemGroup);
        pHost->thread = 0;
    }
}

/**
  \brief Poll a lookup: once the enumeration is complete, pick one of the title servers found at
         random and get its secure address into pHost->addr.
  \param pDirtyLSP  Module state.
  \param pHost      Lookup record.
  \return           Zero while pending, 1 resolved, -1 failed (pHost->done).
*/
// 0x8320F6A0
int DirtyLSPQueryDone(DirtyLSPRefT *pDirtyLSP, HostentT *pHost)
{
    DirtyLSPQueryRecT *pQueryRec;
    unsigned long dwNumResults;
    unsigned long dwResult;
    unsigned long dwServer;

    // already done?
    if (pHost->done != 0)
    {
        return(pHost->done);
    }

    // see if the enumeration completed
    pQueryRec = (DirtyLSPQueryRecT *)pHost->thread;
    if (XHasOverlappedIoCompleted(&pQueryRec->XOverlapped) == FALSE)
    {
        return(0);
    }

    // assume failure
    pHost->addr = 0;
    pHost->done = -1;

    // get the enumeration result
    if ((dwResult = XGetOverlappedResult(&pQueryRec->XOverlapped, &dwNumResults, TRUE)) != ERROR_SUCCESS)
    {
        NetPrintfCode("dirtylspxenon: XGetOverlappedResult failed (err=%s)\n", DirtyErrGetName(XGetOverlappedExtendedError(&pQueryRec->XOverlapped)));
        return(pHost->done);
    }

    if (dwNumResults > 0)
    {
        struct in_addr InAddr;

        // list the servers found
        NetPrintfCode("dirtylspxenon: got %d title service results\n", dwNumResults);
        for (dwResult = 0; dwResult < dwNumResults; dwResult++)
        {
            NetPrintfCode("dirtylspxenon: [%d] %s\n", dwResult, SocketInAddrGetText(pQueryRec->aServerInfo[dwResult].inaServer.s_addr));
        }

        // pick one at random
        if (dwNumResults > 1)
        {
            XNetRandom((unsigned char *)&dwServer, sizeof(dwServer));
            dwServer %= dwNumResults;
            NetPrintfCode("dirtylspxenon: choosing server %d\n", dwServer);
        }
        else
        {
            dwServer = 0;
        }

        // get its secure address
        if ((dwResult = XNetServerToInAddr(pQueryRec->aServerInfo[dwServer].inaServer, NetConnStatus('tsrv', 0, NULL, 0), &InAddr)) == 0)
        {
            pHost->addr = SocketNtohl(InAddr.s_addr);
            pHost->done = 1;
            NetPrintfCode("dirtylspxenon: resolved secure address %s for name %s\n", SocketInAddrGetText(pHost->addr), pHost->name);
        }
        else
        {
            NetPrintfCode("dirtylspxenon: XNetServerToInAddr failed (err=%s)\n", DirtyErrGetName(dwResult));
        }
    }
    else
    {
        NetPrintfCode("dirtylspxenon: title server address query returned no results\n");
    }
    return(pHost->done);
}
