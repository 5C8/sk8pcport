// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock socket layer for Winsock (Xbox 360 build of the Windows module): the socket list, the
/// overlapped receive thread, virtual ports, the address and name remap tables, DNS and LSP host
/// lookups.

#include "dirtydefs.h"
#include "dirtylib.h"
#include "dirtymem.h"
#include "dirtynet.h"
#include "core/source/dirtysock/xbox/dirtylsp.h"
#include "platform/platform.h"

#include <string.h>
#include <winsockx.h>
#include <xtl.h>

/*** Defines **********************************************************************************/

#define DIRTYVERS               (0x05040100)    //!< DirtySock SDK version 5.4.1.0

#define SOCKET_MEMID            ('dsoc')        //!< memory module id of the socket allocations
#define SOCKET_MAXEVENTS        (64)            //!< events the receive thread can wait on
#define SOCKET_MAXUDPRECV       (1264)          //!< size of a socket's receive buffer
#define SOCKET_MAXVIRTUALPORTS  (32)            //!< size of the virtual port list

#define SOCK_RAW                (3)             //!< raw socket type (the Xbox winsockx.h has none)

/*** Type Definitions *************************************************************************/

// The SocketT member "virtual" is a C++ keyword: the C++ compile check of this C module sees it
// as virtual_.
#ifdef __cplusplus
#define virtual virtual_
#endif

/// Name remap entry (SocketControl 'xnam'): host names matching strDnsName (a leading '*' is a
/// wildcard) resolve to uRemap, or through an LSP query for strRemap while uRemap is zero.
typedef struct SocketNameMapT
{
    char strDnsName[64];                //!< name to match (empty ends the table)
    char strRemap[32];                  //!< LSP service name to query
    unsigned int uRemap;                //!< address to use (set once the LSP query has completed)
    unsigned short uSrcPort;            //!< port to match, copied into the address map
    unsigned short uDstPort;            //!< port to use, copied into the address map
} SocketNameMapT;

/// DirtySock socket: a Winsock socket plus callback state and, for datagram and raw sockets, the
/// overlapped receive the receive thread keeps posted.
struct SocketT
{
    SocketT *next;                      //!< link to next active
    SocketT *kill;                      //!< link to next killed socket

    int family;                         //!< protocol family
    int type;                           //!< protocol type
    int proto;                          //!< protocol ident

    char opened;                        //!< negative=error, zero=not open (connecting), positive=open
    unsigned char imported;             //!< whether socket was imported or not
    unsigned char virtual;              //!< if true, socket is virtual
    unsigned char shutdown;             //!< shutdown flags
    unsigned int socket;                //!< winsock socket ref

    struct sockaddr_in local;           //!< local address
    struct sockaddr_in remote;          //!< remote address

    unsigned short virtualport;         //!< virtual port, if set
    unsigned short _pad;

    int callmask;                       //!< valid callback events
    unsigned int calllast;              //!< last callback tick
    unsigned int callidle;              //!< ticks between idle calls
    void *callref;                      //!< reference calback value
    int (*callback)(SocketT *, int, void *);

    OVERLAPPED overlapped;              //!< overlapped i/o structure
    NetCritT recvcrit;                  //!< receive critical section
    int recverr;                        //!< last error that occurred
    int addrlen;                        //!< storage for async address length write by WSARecvFrom
    unsigned int recvflag;              //!< flags from recv operation
    unsigned char recvinp;              //!< if true, a receive operation is in progress

    struct sockaddr recvaddr;           //!< receive address
    int recvstat;                       //!< how many queued receive bytes
    char recvdata[SOCKET_MAXUDPRECV];   //!< receive buffer
};

/// Module state.
typedef struct SocketStateT
{
    SocketT *pSockList;                 //!< master socket list
    SocketT *pSockKill;                 //!< list of killed sockets
    SocketAddrMapT aSockAddrMap[32];    //!< address remap list
    SocketNameMapT aSockNameMap[32];    //!< name remap list
    unsigned short aVirtualPorts[SOCKET_MAXVIRTUALPORTS]; //!< virtual port list
    int iDnsRemap;                      //!< address to dns remap (or zero if no remapping)

    int iMemGroup;                      //!< module mem group id

    int iVersion;                       //!< winsock version
    unsigned int uAdapterAddress;       //!< local interface used for SocketBind() operations if non-zero

    DirtyLSPRefT *pDirtyLSP;            //!< lsp query module state
    int iFakeAddr;                      //!< next unused "fake" address

    void *volatile hRecvThread;         //!< receive thread handle
    volatile int iRecvLife;             //!< receive thread alive indicator
    void *iEvent;                       //!< event used to wake up receive thread
    NetCritT EventCrit;                 //!< event critical section (used when killing events)

    int (*pSendCallback)(SocketT *, int, const unsigned char *, int, const struct sockaddr *, void *); //!< global send callback
    void *pSendCallref;                 //!< user callback data
} SocketStateT;

/*** Variables ********************************************************************************/

//! module state ref
static SocketStateT *_Socket_pState;

/*** Private Functions ************************************************************************/

/**
  \brief Determine if the given name matches the given match string. The names are compared from
         the end; a '*' reached in the match string matches the rest of the name.
  \param pName   Given name.
  \param pMatch  Match name.
  \return        TRUE if a match, else FALSE.
*/
// 0x83208940
static unsigned int _MapNameMatch(const char *pName, const char *pMatch)
{
    const char *pNameEnd, *pTmpName, *pMatchEnd, *pTmpMatch;

    // point to last character of name and match strings
    pNameEnd = pName + strlen(pName)-1;
    pMatchEnd = pMatch + strlen(pMatch)-1;

    // scan names backwards
    for (pTmpName = pNameEnd, pTmpMatch = pMatchEnd; (pTmpName != pName) && (pTmpMatch != pMatch); pTmpName -= 1, pTmpMatch -= 1)
    {
        if (*pTmpName != *pTmpMatch)
        {
            break;
        }
    }

    // wildcard?
    if (*pTmpMatch == '*')
    {
        pTmpName += 1;
        pTmpMatch += 1;
    }

    return(!strcmp(pTmpName, pTmpMatch));
}

/**
  \brief Look up a dns name in the name remap table.
  \param pState  Module state.
  \param pName   Name to look up.
  \return        Pointer to map entry, or NULL if no mapping required.
*/
// 0x83208840
static const SocketNameMapT *_MapName(SocketStateT *pState, const char *pName)
{
    const SocketNameMapT *pMap;

    // see if its mapped
    for (pMap = pState->aSockNameMap; pMap->strDnsName[0] != '\0'; pMap++)
    {
        if (_MapNameMatch(pName, pMap->strDnsName))
        {
            NetPrintfCode("dirtynetwin: name remap %s", pName);
            NetPrintfCode(" to %s\n", (pMap->uRemap != 0) ? SocketInAddrGetText(pMap->uRemap) : pMap->strRemap);
            break;
        }
    }
    return((pMap->strDnsName[0] != '\0') ? pMap : NULL);
}

/**
  \brief Remap an outgoing IP address to a new address based on the mapping tables. A name map
         entry for the address text with a known address replaces the address before the address
         map is searched.
  \param pTemp  Temp sockaddr struct (will get populated if remap needed).
  \param pAddr  Target sockaddr for connect / data send (already filled out).
  \return       Pointer to pTemp (if mapping needed) or pAddr (if not).
*/
// 0x83208560
static const struct sockaddr *_MapAddress(struct sockaddr *pTemp, const struct sockaddr *pAddr)
{
    SocketStateT *pState = _Socket_pState;
    const SocketAddrMapT *pMap = pState->aSockAddrMap;
    unsigned int uAddr, uSrcPort, uDstPort;
    const SocketNameMapT *pNameMap;
    char strAddrText[16];

    // get the raw address
    uAddr = SockaddrInGetAddr(pAddr);
    uSrcPort = SockaddrInGetPort(pAddr);

    // see if there is a name map for this address
    SockaddrInGetAddrText((struct sockaddr *)pAddr, strAddrText, sizeof(strAddrText));
    if ((pNameMap = _MapName(pState, strAddrText)) != NULL)
    {
        if (pNameMap->uRemap != 0)
        {
            uAddr = pNameMap->uRemap;
        }
        else
        {
            NetPrintfCode("dirtynetwin: warning -- could not map address %s using name map, as remap address is not yet specified\n", strAddrText);
        }
    }

    // see if its mapped (the table ends at the first entry without a remap address)
    for ( ; pMap->uRemap != 0; pMap += 1)
    {
        // check addr match
        if (pMap->uAddr != (uAddr & pMap->uMask))
        {
            continue;
        }
        // check port match
        if ((pMap->uSrcPort != 0) && (uSrcPort != 0) && (pMap->uSrcPort != uSrcPort))
        {
            continue;
        }

        // figure out dst port
        uDstPort = (pMap->uDstPort != 0) ? pMap->uDstPort : uSrcPort;

        NetPrintfCode("dirtynetwin: addr remap %s:%d", SocketInAddrGetText(uAddr), uSrcPort);
        NetPrintfCode(" to %s:%d\n", SocketInAddrGetText(pMap->uRemap), uDstPort);

        // make copy of entry and update address to mapped
        memcpy(pTemp, pAddr, sizeof(*pTemp));
        SockaddrInSetAddr(pTemp, pMap->uRemap);
        SockaddrInSetPort(pTemp, uDstPort);
        pAddr = pTemp;
        break;
    }
    return(pAddr);
}

/**
  \brief Translate a winsock error to dirtysock.
  \param err     Return value from winsock call.
  \param wsaerr  Winsock error (from WSAGetLastError()).
  \return        Dirtysock error (err itself unless it is negative).
*/
// 0x83208328
static int _XlatError0(int err, int wsaerr)
{
    if (err < 0)
    {
        err = wsaerr;
        if ((err == WSAEWOULDBLOCK) || (err == WSAECONNRESET) || (err == WSA_IO_PENDING))
            err = SOCKERR_NONE;
        else if ((err == WSAENETUNREACH) || (err == WSAEHOSTUNREACH))
            err = SOCKERR_UNREACH;
        else if (err == WSAENOTCONN)
            err = SOCKERR_NOTCONN;
        else if (err == WSAECONNREFUSED)
            err = SOCKERR_REFUSED;
        else if (err == WSAEINVAL)
            err = SOCKERR_INVALID;
        else
            err = SOCKERR_OTHER;
    }
    return(err);
}

/**
  \brief Translate the most recent winsock error to dirtysock.
  \param err  Return value from winsock call.
  \return     Dirtysock error.
*/
// 0x832082F0
static int _XlatError(int err)
{
    return(_XlatError0(err, WSAGetLastError()));
}

/**
  \brief Allocate a SocketT. If s is INVALID_SOCKET, a winsock socket ref is created, otherwise s
         is used.
  \param s      Socket to use, or INVALID_SOCKET.
  \param af     Address family.
  \param type   Type (SOCK_DGRAM, SOCK_STREAM, ...).
  \param proto  Protocol.
  \return       Pointer to new socket, or NULL.
*/
// 0x83207A78
static SocketT *_SocketOpen(unsigned int s, int af, int type, int proto)
{
    SocketStateT *pState = _Socket_pState;
    unsigned int uTrue = 1;
    SocketT *sock;

    // open a winsock socket
    if (s == INVALID_SOCKET)
    {
#if defined(SK8_VDP_SOCKET_PROTOCOL)
        // PC (port/xdk_shim/winsockx.h): Winsock has no VDP; a VDP socket is a UDP socket that keeps
        // IPPROTO_VDP as its DirtySock protocol (prototunnel adds / strips the 2-byte VDP header itself)
        if ((s = socket(af, type, (proto == IPPROTO_VDP) ? SK8_VDP_SOCKET_PROTOCOL : proto)) == INVALID_SOCKET)
#else
        if ((s = socket(af, type, proto)) == INVALID_SOCKET)
#endif
        {
            NetPrintfCode("dirtynetwin: error %d creating socket\n", WSAGetLastError());
            return(NULL);
        }
    }

    // allocate memory
    sock = (SocketT *)DirtyMemAlloc(sizeof(*sock), SOCKET_MEMID, pState->iMemGroup);
    memset(sock, 0, sizeof(*sock));
    // save the socket
    sock->socket = s;

    // set to non blocking
    ioctlsocket(s, FIONBIO, (u_long *)&uTrue);
    // if udp, allow broadcast (not supported for VDP)
    if ((type == SOCK_DGRAM) && (proto != IPPROTO_VDP))
    {
        setsockopt(s, SOL_SOCKET, SO_BROADCAST, (char *)&uTrue, sizeof(uTrue));
    }

    // set family/proto info
    sock->family = af;
    sock->type = type;
    sock->proto = proto;

    // create overlapped i/o event object
    memset(&sock->overlapped, 0, sizeof(sock->overlapped));
    sock->overlapped.hEvent = WSACreateEvent();

    // inititalize receive critical section
    NetCritInit(&sock->recvcrit, "recvthread");

    // install into list
    NetCritEnter(NULL);
    sock->next = pState->pSockList;
    pState->pSockList = sock;
    NetCritLeave(NULL);

    // return the socket
    return(sock);
}

/**
  \brief Dispose of a SocketT: remove it from the socket list and put it on the kill list (the idle
         function frees it). The winsock socket ref is only closed if bShutdown is TRUE.
  \param sock       Socket to close.
  \param bShutdown  If TRUE, shutdown and close socket ref.
  \return           Negative=failure, zero=success.
*/
// 0x83207C80
static int _SocketClose(SocketT *sock, unsigned int bShutdown)
{
    SocketStateT *pState = _Socket_pState;
    unsigned char bSockInList = FALSE;
    SocketT **psock;

    // for access to g_socklist and g_sockkill
    NetCritEnter(NULL);

    // remove sock from linked list
    for (psock = &pState->pSockList; *psock != NULL; psock = &(*psock)->next)
    {
        if (*psock == sock)
        {
            *psock = sock->next;
            bSockInList = TRUE;
            break;
        }
    }

    // release before NetIdleDone
    NetCritLeave(NULL);

    // make sure the socket is in the socket list (and therefore valid)
    if (bSockInList == FALSE)
    {
        NetPrintfCode("dirtynetwin: warning, trying to close socket 0x%08x that is not in the socket list\n", sock);
        return(-1);
    }

    // finish any idle call
    NetIdleDone();

    // acquire global critical section
    NetCritEnter(NULL);

    // wake up out of WaitForMultipleEvents()
    WSASetEvent(pState->iEvent);

    // acquire event critical section
    NetCritEnter(&pState->EventCrit);

    // release receive critical section
    NetCritKill(&sock->recvcrit);

    // close event
    WSACloseEvent(sock->overlapped.hEvent);
    sock->overlapped.hEvent = WSA_INVALID_EVENT;

    // release event critical section
    NetCritLeave(&pState->EventCrit);

    // release global critical section
    NetCritLeave(NULL);

    // mark as closed
    if ((bShutdown == TRUE) && (sock->socket != INVALID_SOCKET))
    {
        // close winsock socket
        shutdown(sock->socket, SD_BOTH);
        closesocket(sock->socket);
    }
    sock->socket = INVALID_SOCKET;
    sock->opened = 0;

    // put into killed list
    NetCritEnter(NULL);
    sock->kill = pState->pSockKill;
    pState->pSockKill = sock;
    NetCritLeave(NULL);
    return(0);
}

/**
  \brief Idle function: issue the idle callbacks that are due and free the killed sockets.
  \param _pState  Module state.
*/
// 0x83207180
static void _SocketIdle(void *_pState)
{
    SocketStateT *pState = (SocketStateT *)_pState;
    SocketT *sock;
    unsigned int tick = NetTick();

    // for access to g_socklist and g_sockkill
    NetCritEnter(NULL);

    // walk socket list and perform any callbacks
    for (sock = pState->pSockList; sock != NULL; sock = sock->next)
    {
        // see if we should do callback
        if ((sock->callidle != 0) && (sock->callback != NULL) && (sock->calllast != (unsigned)-1) && (tick-sock->calllast > sock->callidle))
        {
            sock->calllast = (unsigned)-1;
            (sock->callback)(sock, 0, sock->callref);
            sock->calllast = tick = NetTick();
        }
    }

    // delete any killed sockets
    while ((sock = pState->pSockKill) != NULL)
    {
        pState->pSockKill = sock->kill;
        DirtyMemFree(sock, SOCKET_MEMID, pState->iMemGroup);
    }

    // for access to g_socklist and g_sockkill
    NetCritLeave(NULL);
}

/**
  \brief Called when data has been received on a socket: timestamps it and passes the socket to
         its receive callback, if there is one, so the data may be consumed.
  \param pSocket  Pointer to socket that has new data.
*/
// 0x832075F8
static void _SocketRecvData(SocketT *pSocket)
{
    // save receive timestamp
    if (pSocket->type != SOCK_STREAM)
    {
        SockaddrInSetMisc(&pSocket->recvaddr, NetTick());
    }

    // see if we should issue callback
    if ((pSocket->calllast != (unsigned)-1) && (pSocket->callback != NULL) && (pSocket->callmask & CALLB_RECV))
    {
        pSocket->calllast = (unsigned)-1;
        (pSocket->callback)(pSocket, 0, pSocket->callref);
        pSocket->calllast = NetTick();
    }
}

/**
  \brief Issue an overlapped read call on the given socket.
  \param pSocket  Pointer to socket to read from.
  \return         Number of bytes received if the read completed immediately, else zero.
*/
// 0x83207710
static int _SocketRead(SocketT *pSocket)
{
    int iResult, iRecvStat = 0;
    WSABUF recvbuf;

    // if we already have data or a read is already in progress, don't issue another
    if ((pSocket->recvstat != 0) || (pSocket->recvinp == 1) || (pSocket->virtual == TRUE))
    {
        return(0);
    }

    // set up for recv call
    recvbuf.buf = pSocket->recvdata;
    recvbuf.len = sizeof(pSocket->recvdata);
    pSocket->recvflag = 0;

    // try and receive some data
    if (pSocket->type == SOCK_DGRAM)
    {
        pSocket->addrlen = sizeof(pSocket->recvaddr);
        iResult = WSARecvFrom(pSocket->socket, &recvbuf, 1, (LPDWORD)&pSocket->recvstat, (LPDWORD)&pSocket->recvflag, &pSocket->recvaddr, &pSocket->addrlen, &pSocket->overlapped, NULL);
    }
    else // pSocket->type == SOCK_RAW
    {
        iResult = WSARecv(pSocket->socket, &recvbuf, 1, (LPDWORD)&pSocket->recvstat, (LPDWORD)&pSocket->recvflag, &pSocket->overlapped, NULL);
    }

    // error?
    if (iResult != 0)
    {
        // save error result and winsock error
        pSocket->recvstat = iResult;
        if ((pSocket->recverr = WSAGetLastError()) == WSA_IO_PENDING)
        {
            // remember a receive operation is pending
            pSocket->recvinp = 1;
        }
        else
        {
            NetPrintfCode("dirtynetwin: error %d trying to receive from socket %d\n", pSocket->recverr, pSocket->socket);
        }
    }
    else if ((iRecvStat = pSocket->recvstat) > 0)
    {
        // if the read completed immediately, forward data to socket callback
        _SocketRecvData(pSocket);
    }
    return(iRecvStat);
}

/**
  \brief Receive thread: keeps an overlapped read posted on every datagram and raw socket, waits
         for incoming data and delivers it immediately to the socket's receive callback, if any.
  \param uUnused  Unused.
*/
// 0x832072D8
static void _SocketRecvThread(unsigned int uUnused)
{
    SocketStateT *pState = _Socket_pState;
    WSAEVENT aEventList[SOCKET_MAXEVENTS];
    int iNumEvents, iResult;
    SocketT *pSocket;

    // show we are alive
    NetPrintfCode("dirtynetwin: receive thread started (thid=%d)\n", GetCurrentThreadId());
    pState->iRecvLife = 1;

    // clear event list
    memset(aEventList, 0, sizeof(aEventList));

    // loop until done
    while (pState->hRecvThread != 0)
    {
        // acquire global critical section for access to g_socklist
        NetCritEnter(NULL);

        // add global event to list
        iNumEvents = 0;
        aEventList[iNumEvents++] = pState->iEvent;

        // build local list of socket descriptors
        for (pSocket = pState->pSockList; (pSocket != NULL) && (iNumEvents < SOCKET_MAXEVENTS); pSocket = pSocket->next)
        {
            // only handle SOCK_DGRAM and SOCK_RAW
            if ((pSocket->type == SOCK_DGRAM) || (pSocket->type == SOCK_RAW))
            {
                // acquire socket critical section
                NetCritEnter(&pSocket->recvcrit);

                // if no data is queued, check for overlapped read completion
                if (pSocket->recvstat <= 0)
                {
                    // add event to event list array
                    aEventList[iNumEvents++] = pSocket->overlapped.hEvent;

                    // is a read in progress on this socket?
                    if (pSocket->recvinp == 1)
                    {
                        // check for overlapped read completion
                        if (WSAGetOverlappedResult(pSocket->socket, &pSocket->overlapped, (LPDWORD)&pSocket->recvstat, FALSE, (LPDWORD)&pSocket->recvflag) == TRUE)
                        {
                            // mark that receive operation is no longer in progress
                            pSocket->recvinp = 0;

                            // we've got data waiting on this socket
                            _SocketRecvData(pSocket);
                        }
                        else if ((iResult = WSAGetLastError()) != WSA_IO_INCOMPLETE)
                        {
                            if (iResult != WSAECONNRESET)
                            {
                                NetPrintfCode("dirtynetwin: WSAGetOverlappedResult error %d\n", iResult);
                            }

                            // since receive operation failed, mark as not in progress
                            pSocket->recvinp = 0;
                        }
                    }

                    // try and read some data
                    _SocketRead(pSocket);
                }

                // release socket critical section
                NetCritLeave(&pSocket->recvcrit);
            }
        }

        // protect against events being deleted
        NetCritEnter(&pState->EventCrit);

        // release global critical section
        NetCritLeave(NULL);

        // wait for an event to trigger
        iResult = WSAWaitForMultipleEvents(iNumEvents, aEventList, FALSE, WSA_INFINITE, FALSE) - WSA_WAIT_EVENT_0;

        // leave event protected section
        NetCritLeave(&pState->EventCrit);

        // reset the signaled event
        if ((iResult >= 0) && (iResult < iNumEvents))
        {
            unsigned int bReset;

            // acquire global critical section for access to g_socklist
            NetCritEnter(NULL);

            // see if the socket containing the event is still around
            for (pSocket = pState->pSockList, bReset = FALSE; pSocket != NULL; pSocket = pSocket->next)
            {
                if (pSocket->overlapped.hEvent == aEventList[iResult])
                {
                    bReset = TRUE;
                    break;
                }
            }

            // if this is the global event, or if it is a socket event that still exists, reset it
            if ((iResult == 0) || (bReset == TRUE))
            {
                WSAResetEvent(aEventList[iResult]);
            }

            // release global critical section
            NetCritLeave(NULL);
        }
    }

    // indicate we are done
    NetPrintfCode("dirtynetwin: receive thread exit\n");
    pState->iRecvLife = 0;
}

/*** Public Functions *************************************************************************/

/**
  \brief Create new instance of socket interface module. Initializes all global resources (the
         network library, winsock, the receive thread and the LSP query module) and makes the
         module ready for use.
  \param iThreadPrio  Thread priority to start the NetLib and receive threads with.
*/
// 0x83206F50
void SocketCreate(int iThreadPrio)
{
    SocketStateT *pState = _Socket_pState;
    int iMemGroup;
    WSADATA data;
    int iResult;
    int pid;

    // query current mem group
    iMemGroup = DirtyMemGroupQuery();

    // error if already started
    if (pState != NULL)
    {
        NetPrintfCode("dirtynetwin: SocketCreate() called while module is already active\n");
        return;
    }

    // print version info
    NetPrintfCode("dirtynetwin: DirtySock SDK v%d.%d.%d.%d\n",
        (DIRTYVERS>>24)&0xff, (DIRTYVERS>>16)&0xff,
        (DIRTYVERS>> 8)&0xff, (DIRTYVERS>> 0)&0xff);

    // alloc and init state ref
    if ((pState = (SocketStateT *)DirtyMemAlloc(sizeof(*pState), SOCKET_MEMID, iMemGroup)) == NULL)
    {
        NetPrintfCode("dirtynetpc: unable to allocate module state\n");
        return;
    }
    memset(pState, 0, sizeof(*pState));
    pState->iMemGroup = iMemGroup;

    // save global module ref
    _Socket_pState = pState;

    // startup network libs
    NetLibCreate(iThreadPrio);

    // add our idle handler
    NetIdleAdd(&_SocketIdle, pState);

    // start winsock
    memset(&data, 0, sizeof(data));
    iResult = WSAStartup(MAKEWORD(2,2), &data);

    // save the available version
    pState->iVersion = (LOBYTE(data.wVersion)<<8)|(HIBYTE(data.wVersion)<<0);

    // create a global event to notify recv thread of newly available sockets
    pState->iEvent = CreateEvent(NULL, FALSE, FALSE, NULL);

    // initialize event critical section
    NetCritInit(&pState->EventCrit, "recv-event-crit");

    // single g_recvthread is also the "quit flag", set to non-zero before create to avoid bogus exit
    pState->hRecvThread = (HANDLE)1;

    // start up socket receive thread
    if ((pState->hRecvThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)&_SocketRecvThread, NULL, 0, (LPDWORD)&pid)) != NULL)
    {
        // crank priority since we deal with real-time events
        SetThreadPriority(pState->hRecvThread, iThreadPrio);

        // we dont need thread handle any more
        CloseHandle(pState->hRecvThread);
    }
    else
    {
        NetPrintfCode("dirtynetwin: error %d creating socket receive thread\n", pState->hRecvThread);
    }

    // create LSP query module
    pState->pDirtyLSP = DirtyLSPCreate();

    // set up initial "fake" address
    pState->iFakeAddr = 0x01000000;
}

/**
  \brief Release resources and destroy module.
  \param uFlags  Shutdown flags (nonzero leaves winsock running).
*/
// 0x832078F8
void SocketDestroy(unsigned int uFlags)
{
    SocketStateT *pState = _Socket_pState;

    // error if not active
    if (pState == NULL)
    {
        NetPrintfCode("dirtynetpc: SocketDestroy() called while module is not active\n");
        return;
    }

    NetPrintfCode("dirtynetpc: shutting down\n");

    // kill idle callbacks
    NetIdleDel(&_SocketIdle, pState);

    // let any idle event finish
    NetIdleDone();

    // destroy LSP query module
    DirtyLSPDestroy(pState->pDirtyLSP);

    // tell receive thread to quit and wake it up
    pState->hRecvThread = 0;
    WSASetEvent(pState->iEvent);

    // wait for thread to terminate
    while (pState->iRecvLife > 0)
    {
        Sleep(1);
    }

    // close all sockets
    while (pState->pSockList != NULL)
    {
        SocketClose(pState->pSockList);
    }

    // clear the kill list
    _SocketIdle(pState);

    // destroy event critical section
    NetCritKill(&pState->EventCrit);

    // delete global event
    CloseHandle(pState->iEvent);

    // free the memory and clear global module ref
    DirtyMemFree(pState, SOCKET_MEMID, pState->iMemGroup);
    _Socket_pState = NULL;

    // shut down network libs
    NetLibDestroy();

    // shutdown winsock, unless told otherwise
    if (uFlags == 0)
    {
        WSACleanup();
    }
}

/**
  \brief Create a new transfer endpoint. A socket endpoint is required for any data transfer
         operation.
  \param af     Address family (AF_INET).
  \param type   Socket type (SOCK_STREAM, SOCK_DGRAM, SOCK_RAW, ...).
  \param proto  Protocol type for SOCK_RAW (unused by others).
  \return       Socket reference.
*/
// 0x83207A30
SocketT *SocketOpen(int af, int type, int proto)
{
    return(_SocketOpen(INVALID_SOCKET, af, type, proto));
}

/**
  \brief Close a socket. Performs a graceful shutdown of connection oriented protocols.
  \param sock  Socket reference.
  \return      Zero, or -1 if the socket is not in the socket list.
*/
// 0x83207C48
int SocketClose(SocketT *sock)
{
    return(_SocketClose(sock, TRUE));
}

/**
  \brief Import a socket. The given socket ref may be a SocketT, in which case a SocketT pointer
         to the ref is returned, or it can be an actual winsock socket ref, in which case a
         SocketT is created for it.
  \param uSockRef  Socket reference.
  \return          Pointer to imported socket, or NULL.
*/
// 0x83207E48
SocketT *SocketImport(int uSockRef)
{
    SocketStateT *pState = _Socket_pState;
    SocketT *pSock;
    int proto, protosize;

    // see if this socket is already in our socket list
    NetCritEnter(NULL);
    for (pSock = pState->pSockList; pSock != NULL; pSock = pSock->next)
    {
        if (pSock == (SocketT *)uSockRef)
        {
            break;
        }
    }
    NetCritLeave(NULL);

    // if socket is in socket list, just return it
    if (pSock != NULL)
    {
        return(pSock);
    }

    // get info from socket ref
    protosize = sizeof(proto);
    if (getsockopt((SOCKET)uSockRef, 0, SO_TYPE, (char *)&proto, &protosize) != SOCKET_ERROR)
    {
        // create the socket (note: winsock socket types directly map to dirtysock socket types)
        pSock = _SocketOpen(uSockRef, AF_INET, proto, 0);

        // update local and remote addresses
        SocketInfo(pSock, 'bind', 0, &pSock->local, sizeof(pSock->local));
        SocketInfo(pSock, 'peer', 0, &pSock->remote, sizeof(pSock->remote));

        // mark it as imported
        pSock->imported = 1;
    }

    return(pSock);
}

/**
  \brief Release an imported socket.
  \param pSock  Pointer to socket.
*/
// 0x83207FA8
void SocketRelease(SocketT *pSock)
{
    // if it wasn't imported, nothing to do
    if (pSock->imported == FALSE)
    {
        return;
    }

    // dispose of SocketT, but leave the sockref alone
    _SocketClose(pSock, FALSE);
}

/**
  \brief Perform partial/complete shutdown of socket indicating that either sending and/or
         receiving is complete.
  \param sock  Socket reference.
  \param how   Winsock shutdown mode (SD_RECEIVE, SD_SEND or SD_BOTH).
  \return      Zero.
*/
// 0x83207FE8
int SocketShutdown(SocketT *sock, int how)
{
    // no shutdown for an invalid socket
    if (sock->socket == INVALID_SOCKET)
    {
        return(0);
    }

    sock->shutdown |= how;
    shutdown(sock->socket, how);
    return(0);
}

/**
  \brief Bind a local address/port to a socket. If the address is zero, the local address set
         with SocketControl('ladr') is used; a datagram socket bound to a port in the virtual port
         list becomes virtual (its winsock socket is closed and data reaches it only through
         SocketControl('push')).
  \param sock     Socket reference.
  \param name     Local address/port.
  \param namelen  Length of name.
  \return         Standard network error code (SOCKERR_xxx).
*/
// 0x83208060
int SocketBind(SocketT *sock, const struct sockaddr *name, int namelen)
{
    SocketStateT *pState = _Socket_pState;
    struct sockaddr BindAddr;
    int iResult;

    // bind to specific address?
    if ((SockaddrInGetAddr(name) == 0) && (pState->uAdapterAddress != 0))
    {
        memcpy(&BindAddr, name, sizeof(BindAddr));
        SockaddrInSetAddr(&BindAddr, pState->uAdapterAddress);
        name = &BindAddr;
    }

    // is the bind port a virtual port?
    if (sock->type == SOCK_DGRAM)
    {
        int iPort;
        unsigned short uPort;

        if ((uPort = SockaddrInGetPort(name)) != 0)
        {
            // find virtual port in list
            for (iPort = 0; (iPort < SOCKET_MAXVIRTUALPORTS) && (pState->aVirtualPorts[iPort] != uPort); iPort++)
                ;
            if (iPort < SOCKET_MAXVIRTUALPORTS)
            {
                // close winsock socket
                NetPrintfCode("dirtynetwin: making socket bound to port %d virtual\n", uPort);
                if (sock->socket != INVALID_SOCKET)
                {
                    shutdown(sock->socket, SD_BOTH);
                    closesocket(sock->socket);
                    sock->socket = INVALID_SOCKET;
                }
                sock->virtualport = uPort;
                sock->virtual = TRUE;
                return(0);
            }
        }
    }

    // execute the bind
    iResult = _XlatError(bind(sock->socket, name, namelen));

    // notify read thread that socket is ready to be read from
    if ((iResult == SOCKERR_NONE) && ((sock->type == SOCK_DGRAM) || (sock->type == SOCK_RAW)))
    {
        WSASetEvent(pState->iEvent);
    }

    // return result to caller
    return(iResult);
}

/**
  \brief Initiate a connection attempt to a remote host (through the address map).
  \param sock     Socket reference.
  \param name     Pointer to name of socket to connect to.
  \param namelen  Length of name.
  \return         Standard network error code (SOCKERR_xxx).
*/
// 0x83208410
int SocketConnect(SocketT *sock, struct sockaddr *name, int namelen)
{
    SocketStateT *pState = _Socket_pState;
    struct sockaddr temp;
    int iResult;

    // mark as not open
    sock->opened = 0;

    SockaddrInit(&temp, AF_INET);

    /* execute an explicit bind - this allows us to specify a non-zero local address
       or port (see SocketBind()).  a SOCKERR_INVALID result here means the socket has
       already been bound, so we ignore that particular error */
    if (((iResult = SocketBind(sock, &temp, sizeof(temp))) < 0) && (iResult != SOCKERR_INVALID))
    {
        return(iResult);
    }

    // execute the connect
    iResult = _XlatError(connect(sock->socket, _MapAddress(&temp, name), namelen));

    // notify read thread that socket is ready to be read from
    if ((iResult == SOCKERR_NONE) && ((sock->type == SOCK_DGRAM) || (sock->type == SOCK_RAW)))
    {
        WSASetEvent(pState->iEvent);
    }

    // return result to caller
    return(iResult);
}

/**
  \brief Start listening for an incoming connection on the socket. The socket must already be
         bound and a stream oriented connection must be in use.
  \param sock     Socket reference to bound socket (see SocketBind()).
  \param backlog  Number of pending connections allowed.
  \return         Standard network error code (SOCKERR_xxx).
*/
// 0x83208A60
int SocketListen(SocketT *sock, int backlog)
{
    // do the listen
    return(_XlatError(listen(sock->socket, backlog)));
}

/**
  \brief Accept an incoming connection attempt on a socket.
  \param sock     Socket reference to socket in listening state (see SocketListen()).
  \param addr     Pointer to storage for address of the connecting entity, or NULL.
  \param addrlen  Pointer to storage for length of address (in: size of addr, out: length of the
                  address), or NULL.
  \return         The accepted socket, or NULL if not available.
*/
// 0x83208AA0
SocketT *SocketAccept(SocketT *sock, struct sockaddr *addr, int *addrlen)
{
    SocketT *open = NULL;
    unsigned int incoming;
    unsigned int nonblock = 1;

    // see if already connected
    if (sock->socket == INVALID_SOCKET)
    {
        return(NULL);
    }

    // make sure turn parm is valid
    if ((addr != NULL) && (*addrlen < sizeof(struct sockaddr)))
    {
        return(NULL);
    }

    // perform inet accept
    if (sock->family == AF_INET)
    {
        incoming = accept(sock->socket, addr, addrlen);
        if (incoming != INVALID_SOCKET)
        {
            open = _SocketOpen(incoming, sock->family, sock->type, sock->proto);
        }
    }

    // return the socket
    return(open);
}

/**
  \brief Send data to a remote host. The destination address is supplied along with the data.
         Should only be used with datagram sockets as stream sockets always send to the connected
         peer. The global send callback (SocketControl 'sdcb') gets the first refusal.
  \param pSocket  Socket reference.
  \param buf      The data to be sent.
  \param len      Size of data.
  \param flags    Unused.
  \param to       The address to send to (NULL=use connection address).
  \param tolen    Length of address.
  \return         Bytes sent, or standard network error code (SOCKERR_xxx).
*/
// 0x83208B90
int SocketSendto(SocketT *pSocket, const char *buf, int len, int flags, const struct sockaddr *to, int tolen)
{
    SocketStateT *pState = _Socket_pState;
    struct sockaddr temp;
    int retn;

    // if installed, give socket callback right of first refusal
    if (pState->pSendCallback != NULL)
    {
        if ((retn = pState->pSendCallback(pSocket, pSocket->type, (const unsigned char *)buf, len, to, pState->pSendCallref)) > 0)
        {
            return(retn);
        }
    }

    // make sure socket ref is valid
    if (pSocket->socket == INVALID_SOCKET)
    {
        return(SOCKERR_INVALID);
    }

    // raw sockets are not supported
    if (pSocket->type == SOCK_RAW)
    {
        return(0);
    }

    // use appropriate version
    if (to == NULL)
    {
        retn = send(pSocket->socket, buf, len, 0);
    }
    else
    {
        retn = sendto(pSocket->socket, buf, len, 0, _MapAddress(&temp, to), tolen);
    }

    // return bytes sent
    return(_XlatError(retn));
}

/**
  \brief Receive data from a remote host. If socket is a connected stream, then data can only come
         from that source. A datagram socket can receive from any remote host. Datagram and raw
         sockets return the packet the receive thread has queued.
  \param pSock     Socket reference.
  \param pBuf      Buffer to receive data.
  \param iLen      Length of recv buffer.
  \param iFlags    Unused.
  \param pFrom     Address data was received from (NULL=ignore).
  \param pFromLen  Length of address.
  \return          Positive=data bytes received, else standard error code.
*/
// 0x83208D08
int SocketRecvfrom(SocketT *pSock, char *pBuf, int iLen, int iFlags, struct sockaddr *pFrom, int *pFromLen)
{
    SocketStateT *pState = _Socket_pState;
    int iRecv = 0, iRecvErr;

    // if DGRAM or RAW, receive thread does the receiving
    if ((pSock->type == SOCK_DGRAM) || (pSock->type == SOCK_RAW))
    {
        // acquire socket receive critical section
        NetCritEnter(&pSock->recvcrit);

        // get the data
        if (((iRecv = pSock->recvstat) != 0) && (iLen > 0))
        {
            if (pFrom != NULL)
            {
                memcpy(pFrom, &pSock->recvaddr, sizeof(*pFrom));
                *pFromLen = sizeof(*pFrom);
            }
            if (iRecv > 0)
            {
                if (iRecv > iLen)
                {
                    iRecv = iLen;
                }
                memcpy(pBuf, pSock->recvdata, iRecv);
                pSock->recverr = 0;
            }

            // mark data as consumed
            pSock->recvstat = 0;
        }

        // wake up receive thread?
        if (pSock->recverr != WSA_IO_PENDING)
        {
            pSock->recverr = 0;
            WSASetEvent(pState->iEvent);
        }

        // get most recent socket error
        iRecvErr = pSock->recverr;

        // release socket receive critical section
        NetCritLeave(&pSock->recvcrit);
    }
    else
    {
        // make sure socket ref is valid
        if (pSock->socket == INVALID_SOCKET)
        {
            return(SOCKERR_INVALID);
        }

        // socket not handled by async recv thread, so read directly here
        if (pFrom != NULL)
        {
            if ((iRecv = recvfrom(pSock->socket, pBuf, iLen, 0, pFrom, pFromLen)) > 0)
            {
                SockaddrInSetMisc(pFrom, NetTick());
            }
        }
        else
        {
            iRecv = recv(pSock->socket, pBuf, iLen, 0);
        }

        // get most recent socket error
        iRecvErr = WSAGetLastError();
    }

    // do error conversion
    iRecv = (iRecv == 0) ? SOCKERR_CLOSED : _XlatError0(iRecv, iRecvErr);

    // return the error code
    return(iRecv);
}

/**
  \brief Return information about an existing socket, or (pSocket NULL) about the module.
  \param pSocket  Socket reference, or NULL for module-level information.
  \param iInfo    Selector for desired information: module level 'bind' (the socket bound to port
                  iData, written to pBuf), 'maxp' (max packet size), 'xmap'/'xnam' (copy the
                  address/name remap table to pBuf); socket level 'bind' (local address), 'conn'
                  and 'peer' (peer address, only valid if connected), 'prot' (protocol), 'stat'
                  (positive if connected, zero while connecting, negative on failure).
  \param iData    Selector specific.
  \param pBuf     [out] Return buffer (zeroed first).
  \param iLen     Buffer length.
  \return         Size of returned data or error code (negative value).
*/
// 0x83208FA8
int SocketInfo(SocketT *pSocket, int iInfo, int iData, void *pBuf, int iLen)
{
    SocketStateT *pState = _Socket_pState;

    // always zero results by default
    if (pBuf != NULL)
    {
        memset(pBuf, 0, iLen);
    }

    // handle global socket options
    if (pSocket == NULL)
    {
        // get socket bound to given port
        if (iInfo == 'bind')
        {
            struct sockaddr BindAddr;
            int iFound = -1;

            // for access to socket list
            NetCritEnter(NULL);

            // walk socket list and find matching socket
            for (pSocket = pState->pSockList; pSocket != NULL; pSocket = pSocket->next)
            {
                // get socket info
                SocketInfo(pSocket, 'bind', 0, &BindAddr, sizeof(BindAddr));
                if (SockaddrInGetPort(&BindAddr) == iData)
                {
                    *(SocketT **)pBuf = pSocket;
                    iFound = 0;
                }
            }

            // for access to g_socklist and g_sockkill
            NetCritLeave(NULL);
            return(iFound);
        }

        // return max packet size
        if (iInfo == 'maxp')
        {
            return(SOCKET_MAXUDPRECV);
        }

        // copy address remap table to output buffer
        if ((iInfo == 'xmap') && (pBuf != NULL) && (iLen > 0))
        {
            if (iLen > sizeof(pState->aSockAddrMap))
            {
                iLen = sizeof(pState->aSockAddrMap);
            }
            memcpy(pBuf, pState->aSockAddrMap, iLen);
            return(0);
        }

        // copy name remap table to output buffer
        if ((iInfo == 'xnam') && (pBuf != NULL) && (iLen > 0))
        {
            if (iLen > sizeof(pState->aSockNameMap))
            {
                iLen = sizeof(pState->aSockNameMap);
            }
            memcpy(pBuf, pState->aSockNameMap, iLen);
            return(0);
        }

        // not handled
        return(-1);
    }

    // return local bind data
    if (iInfo == 'bind')
    {
        if (pSocket->virtual == TRUE)
        {
            SockaddrInit((struct sockaddr *)pBuf, AF_INET);
            SockaddrInSetPort((struct sockaddr *)pBuf, pSocket->virtualport);
        }
        else
        {
            getsockname(pSocket->socket, (struct sockaddr *)pBuf, &iLen);
        }

        // getsockname() does not fill in the local address of a stream socket, so do that here
        if ((pSocket->type == SOCK_STREAM) && (SockaddrInGetPort((struct sockaddr *)pBuf) != 0))
        {
            XNADDR XnAddr;
            XNetGetTitleXnAddr(&XnAddr);
            SockaddrInSetAddr((struct sockaddr *)pBuf, SocketNtohl(XnAddr.ina.s_addr));
        }
        return(0);
    }

    // make sure we are connected
    if (pSocket->socket == INVALID_SOCKET)
    {
        return(SOCKERR_OTHER);
    }

    // return peer info (only valid if connected)
    if ((iInfo == 'conn') || (iInfo == 'peer'))
    {
        getpeername(pSocket->socket, (struct sockaddr *)pBuf, &iLen);
        return(0);
    }

    // return socket protocol
    if (iInfo == 'prot')
    {
        return(pSocket->proto);
    }

    // return socket status
    if (iInfo == 'stat')
    {
        int iErr;
        fd_set fdwrite;
        fd_set fdexcept;
        struct timeval tv;
        struct sockaddr peeraddr;

        // if not connected, use select to determine connect
        if (pSocket->opened == 0)
        {
            // setup write/exception lists so we can select against the socket
            FD_ZERO(&fdwrite);
            FD_ZERO(&fdexcept);
            FD_SET(pSocket->socket, &fdwrite);
            FD_SET(pSocket->socket, &fdexcept);
            tv.tv_sec = tv.tv_usec = 0;
            if (select(1, NULL, &fdwrite, &fdexcept, &tv) != 0)
            {
                // if we got an exception, that means connect failed
                if (fdexcept.fd_count > 0)
                {
                    NetPrintfCode("dirtynetwin: connection failed\n");
                    pSocket->opened = -1;
                }
                // if socket is writable, that means connect succeeded
                else if (fdwrite.fd_count > 0)
                {
                    NetPrintfCode("dirtynetwin: connection open\n");
                    pSocket->opened = 1;
                }
            }
        }

        // if previously connected, make sure connect still valid
        if (pSocket->opened > 0)
        {
            iLen = sizeof(peeraddr);
            iErr = _XlatError(getpeername(pSocket->socket, &peeraddr, &iLen));
            if (iErr == SOCKERR_NOTCONN)
            {
                NetPrintfCode("dirtynetwin: connection closed\n");
                pSocket->opened = -1;
            }
        }

        // return connect status
        return(pSocket->opened);
    }

    return(-1);
}

/**
  \brief Register a callback routine for notification of socket events. Also includes timeout
         support: a callback resets the idle timer, so the idle time is the maximum time between
         calls.
  \param sock  Socket reference.
  \param mask  Valid callback events (CALLB_NONE, CALLB_SEND, CALLB_RECV).
  \param idle  If nonzero, specifies the number of ticks between idle calls.
  \param ref   User data to be passed to proc.
  \param proc  User callback.
  \return      Zero.
*/
// 0x832095E8
int SocketCallback(SocketT *sock, int mask, int idle, void *ref, int (*proc)(SocketT *, int, void *))
{
    sock->callidle = idle;
    sock->callmask = mask;
    sock->callref = ref;
    sock->callback = proc;
    return(0);
}

/**
  \brief Process a control message (type specific operation).
  \param pSocket  Socket to control, or NULL for module-level option.
  \param iOption  The option: 'ladr' (local address for subsequent SocketBind() operations),
                  'madr' (remap address pData2 into pData3), 'ndly' (TCP_NODELAY state of a stream
                  socket), 'poll' (blocking wait on socket list pData2, or all sockets, for up to
                  iData1 ms), 'push' (push iData1 bytes of pData2 from address pData3 into the
                  socket), 'radr' (SO_REUSEADDR), 'sdcb' (global send callback pData2 with ref
                  pData3), 'vadd'/'vdel' (add/remove virtual port iData1), 'xdns' (dns remap
                  address), 'xmap'/'xnam' (set address/name remap table: iData1 entries at pData2).
  \param iData1   Message specific parm.
  \param pData2   Message specific parm.
  \param pData3   Message specific parm.
  \return         Message specific result (-1=unsupported message).
*/
// 0x83209658
int SocketControl(SocketT *pSocket, int iOption, int iData1, void *pData2, void *pData3)
{
    SocketStateT *pState = _Socket_pState;
    int iResult;

    // set local address? (used to select between multiple network interfaces)
    if (iOption == 'ladr')
    {
        pState->uAdapterAddress = (unsigned)iData1;
        return(0);
    }

    // perform address remap
    if (iOption == 'madr')
    {
        struct sockaddr TempAddr;
        const struct sockaddr *pAddr;

        pAddr = _MapAddress(&TempAddr, (const struct sockaddr *)pData2);
        memcpy(pData3, pAddr, sizeof(*pAddr));
        return(0);
    }

    // if a stream socket, set TCP_NODELAY state
    if ((iOption == 'ndly') && (pSocket != NULL) && (pSocket->type == SOCK_STREAM))
    {
        iResult = setsockopt(pSocket->socket, IPPROTO_TCP, TCP_NODELAY, (const char *)&iData1, sizeof(iData1));
        return(_XlatError(iResult));
    }

    // block waiting on input from socket list
    if (iOption == 'poll')
    {
        fd_set FdRead, FdExcept;
        struct timeval TimeVal;
        SocketT *pSocket, **ppSocket;
        int iSocket;

        FD_ZERO(&FdRead);
        FD_ZERO(&FdExcept);
        TimeVal.tv_sec = iData1/1000;
        TimeVal.tv_usec = iData1%1000;

        // if socket list specified, use it
        if (pData2 != NULL)
        {
            // add sockets to select list (FD_SETSIZE is 64)
            for (ppSocket = (SocketT **)pData2, iSocket = 0; (*ppSocket != NULL) && (iSocket < FD_SETSIZE); ppSocket++, iSocket++)
            {
                FD_SET((*ppSocket)->socket, &FdRead);
                FD_SET((*ppSocket)->socket, &FdExcept);
            }
        }
        else
        {
            // get exclusive access to socket list
            NetCritEnter(NULL);

            // walk socket list and add all sockets
            for (pSocket = pState->pSockList, iSocket = 0; (pSocket != NULL) && (iSocket < FD_SETSIZE); pSocket = pSocket->next, iSocket++)
            {
                FD_SET(pSocket->socket, &FdRead);
                FD_SET(pSocket->socket, &FdExcept);
            }

            // for access to g_socklist and g_sockkill
            NetCritLeave(NULL);
        }

        // wait for input on the socket list for up to iData1 milliseconds
        return(select(iSocket, &FdRead, NULL, &FdExcept, &TimeVal));
    }

    // push data into receive buffer
    if ((iOption == 'push') && (pSocket != NULL))
    {
        // acquire socket critical section
        NetCritEnter(&pSocket->recvcrit);

        // don't allow data to be pushed that is too large for the buffer
        if (iData1 > sizeof(pSocket->recvdata))
        {
            NetPrintfCode("dirtynetwin: request to push %d bytes of data discarded (max=%d)\n", iData1, sizeof(pSocket->recvdata));
            NetCritLeave(&pSocket->recvcrit);
            return(-1);
        }

        // warn if there is already data present
        if (pSocket->recvstat > 0)
        {
            NetPrintfCode("dirtynetwin: warning, overwriting packet data with SocketControl('recv')\n");
        }

        // save the size and copy the data
        pSocket->recvstat = iData1;
        memcpy(pSocket->recvdata, pData2, pSocket->recvstat);

        // save the address
        memcpy(&pSocket->recvaddr, pData3, sizeof(pSocket->recvaddr));

        // save receive timestamp
        SockaddrInSetMisc(&pSocket->recvaddr, NetTick());

        // release socket critical section
        NetCritLeave(&pSocket->recvcrit);

        // see if we should issue callback
        if ((pSocket->callback != NULL) && (pSocket->callmask & CALLB_RECV))
        {
            pSocket->callback(pSocket, 0, pSocket->callref);
        }
        return(0);
    }

    // set REUSEADDR
    if (iOption == 'radr')
    {
        iResult = setsockopt(pSocket->socket, SOL_SOCKET, SO_REUSEADDR, (const char *)&iData1, sizeof(iData1));
        return(_XlatError(iResult));
    }

    // set global send callback
    if (iOption == 'sdcb')
    {
        pState->pSendCallback = (int (*)(SocketT *, int, const unsigned char *, int, const struct sockaddr *, void *))pData2;
        pState->pSendCallref = pData3;
        return(0);
    }

    // mark a port as virtual
    if (iOption == 'vadd')
    {
        int iPort;

        // find a slot to add virtual port
        for (iPort = 0; pState->aVirtualPorts[iPort] != 0; iPort++)
            ;
        if (iPort < SOCKET_MAXVIRTUALPORTS)
        {
            pState->aVirtualPorts[iPort] = (unsigned short)iData1;
            return(0);
        }
    }

    // remove port from virtual port list
    if (iOption == 'vdel')
    {
        int iPort;

        // find virtual port in list
        for (iPort = 0; (iPort < SOCKET_MAXVIRTUALPORTS) && (pState->aVirtualPorts[iPort] != (unsigned short)iData1); iPort++)
            ;
        if (iPort < SOCKET_MAXVIRTUALPORTS)
        {
            pState->aVirtualPorts[iPort] = 0;
            return(0);
        }
    }

    // set dns override
    if (iOption == 'xdns')
    {
        pState->iDnsRemap = iData1;
        return(0);
    }

    // set an address mapping table
    if (iOption == 'xmap')
    {
        iData1 *= sizeof(pState->aSockAddrMap[0]);
        if (iData1 > sizeof(pState->aSockAddrMap))
        {
            NetPrintfCode("dirtynetwin: clamping addr map to %d entries\n", sizeof(pState->aSockAddrMap)/sizeof(pState->aSockAddrMap[0]));
            iData1 = sizeof(pState->aSockAddrMap);
        }
        memcpy(pState->aSockAddrMap, pData2, iData1);
        return(0);
    }

    // set a name mapping table
    if (iOption == 'xnam')
    {
        iData1 *= sizeof(pState->aSockNameMap[0]);
        if (iData1 > sizeof(pState->aSockNameMap))
        {
            NetPrintfCode("dirtynetwin: clamping name map to %d entries\n", sizeof(pState->aSockNameMap)/sizeof(pState->aSockNameMap[0]));
            iData1 = sizeof(pState->aSockNameMap);
        }
        memcpy(pState->aSockNameMap, pData2, iData1);
        return(0);
    }

    // unhandled
    return(-1);
}

/**
  \brief Return the local address: the one set with SocketControl('ladr'), else the address
         SocketHost reports for reaching 192.168.1.1.
  \return  Local address.
*/
// 0x83209EF0
unsigned int SocketGetLocalAddr(void)
{
    struct sockaddr inet, host;
    SocketStateT *pState = _Socket_pState;

    // use the local address set by the user, if any
    if (pState->uAdapterAddress != 0)
    {
        return(pState->uAdapterAddress);
    }

    // create a remote internet address
    memset(&inet, 0, sizeof(inet));
    inet.sa_family = AF_INET;
    SockaddrInSetPort(&inet, 79);
    SockaddrInSetAddr(&inet, 0xc0a80101);

    // ask socket to give us local address that can connect to it
    memset(&host, 0, sizeof(host));
    SocketHost(&host, sizeof(host), &inet, sizeof(inet));
    return(SockaddrInGetAddr(&host));
}

/**
  \brief Callback to determine if a DNS lookup (XNetDnsLookup) is complete.
  \param host  Pointer to host lookup record.
  \return      Zero=in progess, neg=done w/error, pos=done w/success.
*/
// 0x8320A338
static int _SocketLookupDone(HostentT *host)
{
    // check status
    XNDNS *pXndns = (XNDNS *)host->sema;
    unsigned char *pAddr;

    // if no thread, we completed immediately
    if (host->thread == 0)
    {
        return(host->done);
    }

    // wait for completion
    if (WaitForSingleObject((HANDLE)host->thread, 0) == WAIT_OBJECT_0)
    {
        if (pXndns->iStatus == 0)
        {
            host->done = TRUE;
            if (pXndns->cina > 0)
            {
                // extract ip address
                pAddr = (unsigned char *)&pXndns->aina[0].S_un.S_un_b;
                host->addr = (pAddr[0]<<24)|(pAddr[1]<<16)|(pAddr[2]<<8)|(pAddr[3]<<0);
                NetPrintfCode("socketlookupdone: success, addr=%s\n", SocketInAddrGetText(host->addr));
            }
        }
        else if (pXndns->iStatus != WSAEINPROGRESS)
        {
            NetPrintfCode("socketlookupdone: failure, err=%d\n", pXndns->iStatus);
            host->done = -1;
        }
    }

    // return current status
    return(host->done);
}

/**
  \brief Release resources used by a DNS lookup.
  \param host  Pointer to host lookup record.
*/
// 0x8320A480
static void _SocketLookupFree(HostentT *host)
{
    SocketStateT *pState = _Socket_pState;

    if (host->sema != 0)
    {
        XNetDnsRelease((XNDNS *)host->sema);
    }
    if (host->thread != 0)
    {
        WSACloseEvent((HANDLE)host->thread);
    }
    DirtyMemFree(host, SOCKET_MEMID, pState->iMemGroup);
}

/**
  \brief Callback to determine if an LSP query is complete. On completion the host gets a new
         "fake" address, and the address map gets an entry from it to the real (secure) address
         for each name map entry of the queried service.
  \param pHost  Pointer to host lookup record.
  \return       Zero=in progess, neg=done w/error, pos=done w/success.
*/
// 0x8320A510
static int _SocketLSPQueryDone(HostentT *pHost)
{
    SocketStateT *pState = _Socket_pState;
    int iAddrMap, iNameMap, iResult, iRealAddr;

    // already processed?
    if (pHost->done == 1)
    {
        return(pHost->done);
    }

    // is the query complete?
    if ((iResult = DirtyLSPQueryDone(pState->pDirtyLSP, pHost)) == TRUE)
    {
        // save real secure address
        iRealAddr = pHost->addr;

        // generate a new fake address to use to set up address remap
        pHost->addr = pState->iFakeAddr++;

        // find first empty slot in address map
        for (iAddrMap = 0; iAddrMap < sizeof(pState->aSockAddrMap)/sizeof(pState->aSockAddrMap[0]); iAddrMap += 1)
        {
            SocketAddrMapT *pAddrMap = &pState->aSockAddrMap[iAddrMap];
            if (pAddrMap->uAddr == 0)
            {
                // add entries for all unique port mappings in name map
                for (iNameMap = 0; iNameMap < sizeof(pState->aSockNameMap)/sizeof(pState->aSockNameMap[0]); iNameMap += 1)
                {
                    SocketNameMapT *pNameMap = &pState->aSockNameMap[iNameMap];
                    if (!strcmp(pHost->name, pNameMap->strRemap))
                    {
                        // make sure there is room in the address map
                        if (iAddrMap == sizeof(pState->aSockAddrMap)/sizeof(pState->aSockAddrMap[0]))
                        {
                            break;
                        }

                        // save fake address in name map
                        pNameMap->uRemap = pHost->addr;

                        // set up address remap entry
                        pAddrMap->uAddr = pHost->addr;
                        pAddrMap->uMask = 0xffffffff;
                        pAddrMap->uRemap = iRealAddr;
                        pAddrMap->uSrcPort = pNameMap->uSrcPort;
                        pAddrMap->uDstPort = pNameMap->uDstPort;
                        pAddrMap += 1;
                        iAddrMap += 1;
                    }
                }

                // done
                break;
            }
        }
        if (iAddrMap == sizeof(pState->aSockAddrMap)/sizeof(pState->aSockAddrMap[0]))
        {
            NetPrintfCode("dirtynetwin: warning -- could not add lsp query result to address map\n");
        }
    }
    return(iResult);
}

/**
  \brief Release resources used by an LSP query.
  \param pHost  Pointer to host lookup record.
*/
// 0x8320A728
static void _SocketLSPQueryFree(HostentT *pHost)
{
    SocketStateT *pState = _Socket_pState;

    DirtyLSPQueryFree(pState->pDirtyLSP, pHost);
    DirtyMemFree(pHost, SOCKET_MEMID, pState->iMemGroup);
}

/**
  \brief Lookup a host by name and return the corresponding Internet address. Uses a
         callback/polling system since the socket library does not allow blocking. With a dns
         remap address set (secure mode), names in the name map resolve through LSP queries and
         all other names to the dns remap address; otherwise XNetDnsLookup is used.
  \param text     Pointer to null terminated address string.
  \param timeout  Number of milliseconds to wait for completion.
  \return         Hostent struct that includes callback vectors, or NULL.
*/
// 0x8320A048
HostentT *SocketLookup(const char *text, int timeout)
{
    SocketStateT *pState = _Socket_pState;
    const SocketNameMapT *pSockNameMap;
    int iErr, iAddr;
    HostentT *pHost;

    // dont allow negative timeouts
    if (timeout < 0)
    {
        return(NULL);
    }

    // create new structure
    pHost = (HostentT *)DirtyMemAlloc(sizeof(*pHost), SOCKET_MEMID, pState->iMemGroup);
    memset(pHost, 0, sizeof(*pHost));

    // setup callbacks
    pHost->Done = _SocketLookupDone;
    pHost->Free = _SocketLookupFree;

    NetPrintfCode("dirtynetwin: looking up address for '%s'\n", text);

    // secure mode?
    if (pState->iDnsRemap != 0)
    {
        // try name remap
        if ((pSockNameMap = _MapName(pState, text)) != NULL)
        {
            // do we have an address?
            if (pSockNameMap->uRemap == 0)
            {
                // start LSP query
                ds_strnzcpy(pHost->name, pSockNameMap->strRemap, sizeof(pHost->name));
                if ((iErr = DirtyLSPQueryStart(pState->pDirtyLSP, pHost)) != 0)
                {
                    NetPrintfCode("dirtynetwin: error %d initiating service query\n", iErr);
                    _SocketLSPQueryFree(pHost);
                    return(NULL);
                }

                // redirect callbacks to Query versions
                pHost->Done = &_SocketLSPQueryDone;
                pHost->Free = &_SocketLSPQueryFree;
            }
            else // already have an address, so use it
            {
                pHost->addr = pSockNameMap->uRemap;
                pHost->done = 1;
            }
        }
        // check for dot notation
        else if ((iAddr = SocketInTextGetAddr(text)) != 0)
        {
            // save the data and return completed record
            pHost->addr = iAddr;
            pHost->done = 1;
            return(pHost);
        }
        else // no name remap for this name, so default to our dns remap address
        {
            NetPrintfCode("dirtynetwin: dns remap %s to %s\n", text, SocketInAddrGetText(pState->iDnsRemap));
            pHost->addr = pState->iDnsRemap;
            pHost->done = 1;
        }
    }
    else // not in secure mode, so use real DNS
    {
        // check for dot notation
        if ((iAddr = SocketInTextGetAddr(text)) != 0)
        {
            // save the data and return completed record
            pHost->addr = iAddr;
            pHost->done = 1;
            return(pHost);
        }

        // create WASEvent
        pHost->thread = (int)WSACreateEvent();

        // initiate DNS lookup
        pHost->sema = 0;
        ds_strnzcpy(pHost->name, text, sizeof(pHost->name));
        if ((iErr = XNetDnsLookup(pHost->name, (HANDLE)pHost->thread, (XNDNS **)&pHost->sema)) != 0)
        {
            NetPrintfCode("dirtynetwin: error %d initiating DNS lookup\n", iErr);
            WSACloseEvent((HANDLE)pHost->thread);
            pHost->thread = 0;
            pHost->addr = 0;
            pHost->done = -1;
        }
    }

    // return the host reference
    return(pHost);
}

/**
  \brief Return the host address that would be used in order to communicate with the given
         destination address (on Xbox 360, the title's own address from XNetGetTitleXnAddr).
  \param host     Local sockaddr struct.
  \param hostlen  Length of structure (sizeof(host)).
  \param dest     Remote sockaddr struct.
  \param destlen  Length of structure (sizeof(dest)).
  \return         Zero=success, negative=error (-2 when the title address is not yet known).
*/
// 0x8320A790
int SocketHost(struct sockaddr *host, int hostlen, const struct sockaddr *dest, int destlen)
{
    unsigned long dwResult;
    XNADDR XNAddr;
    int iAddr = 0;

    // must be same kind of addresses
    if (hostlen != destlen)
    {
        NetPrintfCode("sockethost: len mismatch\n");
        return(-1);
    }

    // do family specific lookup
    if (dest->sa_family == AF_INET)
    {
        // make them match initially
        memcpy(host, dest, hostlen);

        // zero address portion by default
        host->sa_data[2] = host->sa_data[3] = host->sa_data[4] = host->sa_data[5] = 0;

        // get address
        if ((dwResult = XNetGetTitleXnAddr(&XNAddr)) & (XNET_GET_XNADDR_GATEWAY|XNET_GET_XNADDR_DNS))
        {
            unsigned char *pAddr;

            // extract ip address
            pAddr = (unsigned char *)&XNAddr.ina.S_un.S_un_b;
            iAddr = (pAddr[0]<<24)|(pAddr[1]<<16)|(pAddr[2]<<8)|(pAddr[3]<<0);

            // set it into the host structure, return success
            SockaddrInSetAddr(host, iAddr);
            return(0);
        }

        // unable to get address
        return(-2);
    }

    // unsupported family
    memset(host, 0, hostlen);
    return(-3);
}
