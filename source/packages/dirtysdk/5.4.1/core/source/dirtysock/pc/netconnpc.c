// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock NetConn for Windows (PC twin of xenon/netconnxenon.c): starts the socket layer (dirtynetwin.c, on
/// Winsock) and reports the network and the local user. There is no Xbox LIVE: the connection goes up to '+onl'
/// when the PC build reports a network (XNetGetEthernetLinkStatus / XNetGetTitleXnAddr of the XNet layer on
/// Winsock, port/platform/xnet.cpp, enabled with SK8_NETWORK=1) and fails with '-net' otherwise, so every online
/// service above (Plasma's WinDirtyConnect state, the game's login) sees "no network".
///
/// The local user is the one the XUser layer reports (port/platform/xonline.cpp: user 0 signed in locally with an
/// offline XUID); 'xuid' and 'gtag' answer for it. Friends, invites, user info and the security gateway do not exist
/// on PC and answer empty / FALSE.
///
/// A later online lane (LAN / a FESL server) starts here: with SK8_NETWORK=1 NetConnConnect brings the state to
/// '+onl' as soon as the host has an address, which lets Plasma connect to the FESL host the title parameters name.

#include "dirtydefs.h"
#include "dirtylib.h"
#include "dirtymem.h"
#include "dirtynet.h"
#include "netconn.h"
#include "platform/platform.h"

#include <stdlib.h>
#include <string.h>
#include <xtl.h>
#include <winsockx.h>
#include <xonline.h>

/*** Defines **********************************************************************************/

#define NETCONN_MEMID           ('ncon')    //!< memory module id of the module state
#define NETCONN_MAXUSERS        (4)         //!< users (controller ports)

/*** Type Definitions *************************************************************************/

/// Module state.
typedef struct NetConnRefT
{
    int iMemGroup;                          //!< dirtymem group of the allocations
    unsigned int uConnStatus;               //!< 'conn' status: 0 idle, '~con' connecting, '+onl', '-net'
    unsigned char bConnecting;              //!< NetConnConnect called, status not resolved yet
    unsigned char bSyslink;                 //!< started with -syslink (LAN play)
    unsigned char _pad[2];
    unsigned int uThreadId;                 //!< thread that started the module
} NetConnRefT;

/*** Variables ********************************************************************************/

static NetConnRefT *_NetConn_pRef = NULL;

/*** Private Functions ************************************************************************/

/**
  \brief Whether the host has a usable network: an active link and an address with a gateway or DNS server, as
         the XNet layer reports them.
  \return  TRUE when there is a network.
*/
static int _NetConnNetworkUp(void)
{
    XNADDR XnAddr;
    DWORD dwStatus;

    if ((XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE) == 0)
    {
        return(FALSE);
    }
    dwStatus = XNetGetTitleXnAddr(&XnAddr);
    return(((dwStatus & XNET_GET_XNADDR_NONE) == 0) && ((dwStatus & (XNET_GET_XNADDR_GATEWAY|XNET_GET_XNADDR_DNS)) != 0));
}

/**
  \brief Idle function: resolves a pending NetConnConnect.
  \param pData   Module state.
  \param uTick   Current tick.
*/
static void _NetConnUpdate(void *pData, unsigned int uTick)
{
    NetConnRefT *pRef = (NetConnRefT *)pData;

    if ((pRef == NULL) || (pRef->bConnecting == FALSE))
    {
        return;
    }
    pRef->bConnecting = FALSE;
    if (_NetConnNetworkUp())
    {
        pRef->uConnStatus = '+onl';
        NetPrintfCode("netconnpc: network up\n");
    }
    else
    {
        pRef->uConnStatus = '-net';
        NetPrintfCode("netconnpc: no network (set SK8_NETWORK=1 to use the host's network)\n");
    }
}

/*** Public functions *************************************************************************/

/**
  \brief Bring the network connection module to life: start XNet (Winsock) and the DirtySock socket layer.
  \param pParams  Startup parameters: -syslink (LAN play); the Xbox -nosecure / -coop / -maxkey are accepted and
                  have no effect (there is no security layer).
  \return         Negative=error, zero=success.
*/
int NetConnStartup(const char *pParams)
{
    NetConnRefT *pRef = _NetConn_pRef;
    int iMemGroup = DirtyMemGroupQuery();
    XNetStartupParams XNetParams;

    if (pParams == NULL)
    {
        pParams = "";
    }

    if (pRef != NULL)
    {
        NetPrintfCode("netconnpc: NetConnStartup() called while module is already active\n");
        return(-1);
    }

    if ((pRef = (NetConnRefT *)DirtyMemAlloc(sizeof(*pRef), NETCONN_MEMID, iMemGroup)) == NULL)
    {
        NetPrintfCode("netconnpc: unable to allocate module state\n");
        return(-2);
    }
    memset(pRef, 0, sizeof(*pRef));
    pRef->iMemGroup = iMemGroup;
    pRef->bSyslink = (strstr(pParams, "-syslink") != NULL) ? TRUE : FALSE;

    // start Winsock (through the XNet layer; a second XNetStartup of the title is harmless)
    memset(&XNetParams, 0, sizeof(XNetParams));
    XNetParams.cfgSizeOfStruct = sizeof(XNetParams);
    XNetParams.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;
    if (XNetStartup(&XNetParams) != 0)
    {
        NetPrintfCode("netconnpc: unable to initialize network stack\n");
        DirtyMemFree(pRef, NETCONN_MEMID, iMemGroup);
        return(-3);
    }

    // start up dirtysock
    SocketCreate(THREAD_PRIORITY_HIGHEST);

    NetConnIdleAdd(_NetConnUpdate, pRef);
    pRef->uThreadId = GetCurrentThreadId();

    _NetConn_pRef = pRef;
    NetPrintfCode("netconnpc: started (%s)\n", Sk8NetworkEnabled() ? "network enabled" : "offline");
    return(0);
}

/**
  \brief Shut down the network code and return to idle state.
  \param uShutdownFlags  NETCONN_SHUTDOWN_NETACTIVE leaves the socket layer up.
  \return                Zero, or -1 when the module was not started.
*/
int NetConnShutdown(unsigned int uShutdownFlags)
{
    if (_NetConn_pRef == NULL)
    {
        return(-1);
    }

    NetConnIdleDel(_NetConnUpdate, _NetConn_pRef);
    NetConnIdleShutdown();

    if ((uShutdownFlags & NETCONN_SHUTDOWN_NETACTIVE) == 0)
    {
        NetConnDisconnect();
        SocketDestroy(0);
        XNetCleanup();
    }

    DirtyMemFree(_NetConn_pRef, NETCONN_MEMID, _NetConn_pRef->iMemGroup);
    _NetConn_pRef = NULL;
    return(0);
}

/**
  \brief Return the index of the user with the given gamertag or XUID.
  \param pGamertag  Gamertag to look for, or NULL.
  \param pList      XUID to look for (when pGamertag is NULL).
  \param iListSize  Unused.
  \return           Negative=user not signed in, else index of user.
*/
int NetConnQuery(const char *pGamertag, NetConfigRecT *pList, int iListSize)
{
    int iUser;

    for (iUser = 0; iUser < NETCONN_MAXUSERS; iUser++)
    {
        if (XUserGetSigninState(iUser) == eXUserSigninState_NotSignedIn)
        {
            continue;
        }
        if (pGamertag != NULL)
        {
            char strName[XUSER_NAME_SIZE];
            if ((XUserGetName(iUser, strName, sizeof(strName)) == ERROR_SUCCESS) && !strcmp(strName, pGamertag))
            {
                return(iUser);
            }
        }
        else if (pList != NULL)
        {
            XUID Xuid;
            if ((XUserGetXUID(iUser, &Xuid) == ERROR_SUCCESS) && (Xuid != 0) && !memcmp(pList, &Xuid, sizeof(Xuid)))
            {
                return(iUser);
            }
        }
    }
    return(-1);
}

/**
  \brief Start the network connection. It resolves on the next NetConnIdle: '+onl' with a network, '-net' without.
  \param pConfig  Unused.
  \param pParms   Unused (the Xbox build's LIVE service id).
  \return         Positive=connecting, negative=no network.
*/
int NetConnConnect(const NetConfigRecT *pConfig, const char *pParms)
{
    NetConnRefT *pRef = _NetConn_pRef;

    if (pRef == NULL)
    {
        return(-1);
    }
    if (!Sk8NetworkEnabled())
    {
        // offline build: fail at once so the caller reports "no network" without waiting
        pRef->uConnStatus = '-net';
        return(-1);
    }
    pRef->uConnStatus = '~con';
    pRef->bConnecting = TRUE;
    return(1);
}

/**
  \brief Bring the network connection down; NetConnConnect brings it back up.
  \return  Zero.
*/
int NetConnDisconnect(void)
{
    NetConnRefT *pRef = _NetConn_pRef;

    if (pRef != NULL)
    {
        pRef->uConnStatus = 0;
        pRef->bConnecting = FALSE;
    }
    return(0);
}

/**
  \brief Set module behavior based on input selector; every selector is passed to SocketControl() (the Xbox
         build's 'frrt' friends refresh, 'serv' service and 'titl'/'xlsp' title server selectors have no meaning
         here and succeed).
*/
int NetConnControl(int iControl, int iValue, int iValue2, void *pValue, void *pValue2)
{
    if (_NetConn_pRef == NULL)
    {
        NetPrintfCode("netconnpc: warning - calling NetConnControl() while module is not initialized\n");
        return(-1);
    }
    if ((iControl == 'frrt') || (iControl == 'serv') || (iControl == 'titl') || (iControl == 'xlsp'))
    {
        return(0);
    }
    return(SocketControl(NULL, iControl, iValue, pValue, pValue2));
}

/**
  \brief Check general network connection status (the selectors of netconnxenon.c).
  \param iKind     Selector: 'open' module started; 'addr' local address; 'bbnd' TRUE; 'conn'/'star' connection
                   status; 'onln' TRUE when '+onl'; 'plug' link active; 'type' interface type; 'macx' MAC address;
                   'xadd' XNADDR; 'xuid'/'gtag' the user's XUID / name; 'gate', 'secu', 'slnk', 'frnd', 'frnv',
                   'isfr', 'invt', 'xnfo', 'host', 'sadr', 'serv', 'tsrv', 'xlsp' (LIVE only) report nothing;
                   others are passed through to SocketInfo().
  \param iData     (optional) Selector specific (user index for the user selectors).
  \param pBuf      (optional) Pointer to output buffer.
  \param iBufSize  (optional) Size of output buffer.
  \return          Selector result.
*/
int NetConnStatus(int iKind, int iData, void *pBuf, int iBufSize)
{
    NetConnRefT *pRef = _NetConn_pRef;

    if (iKind == 'open')
    {
        return(pRef != NULL);
    }
    if (pRef == NULL)
    {
        NetPrintfCode("netconnpc: warning - calling NetConnStatus() while module is not initialized\n");
        return(-1);
    }
    if (GetCurrentThreadId() == pRef->uThreadId)
    {
        _NetConnUpdate(pRef, 0);
    }

    if (iKind == 'addr')
    {
        return(SocketGetLocalAddr());
    }
    if (iKind == 'bbnd')
    {
        return(TRUE);
    }
    if ((iKind == 'bpsd') || (iKind == 'bpsu') || (iKind == 'mrtt'))
    {
        return(-1);
    }
    if ((iKind == 'conn') || (iKind == 'star'))
    {
        return((int)pRef->uConnStatus);
    }
    if (iKind == 'onln')
    {
        return(pRef->uConnStatus == '+onl');
    }
    if (iKind == 'plug')
    {
        return((XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE) ? TRUE : FALSE);
    }
    if (iKind == 'slnk')
    {
        return(pRef->bSyslink);
    }
    if (iKind == 'type')
    {
        return(_NetConnNetworkUp() ? NETCONN_IFTYPE_ETHER : -1);
    }
    if ((iKind == 'macx') || (iKind == 'xadd'))
    {
        XNADDR XnAddr;
        XNetGetTitleXnAddr(&XnAddr);
        if (iKind == 'macx')
        {
            if ((pBuf != NULL) && (iBufSize >= (int)sizeof(XnAddr.abEnet)) && _NetConnNetworkUp())
            {
                memcpy(pBuf, XnAddr.abEnet, sizeof(XnAddr.abEnet));
                return(TRUE);
            }
            return(FALSE);
        }
        if ((pBuf != NULL) && (iBufSize >= (int)sizeof(XnAddr)))
        {
            memcpy(pBuf, &XnAddr, sizeof(XnAddr));
            return(0);
        }
        return(-1);
    }
    if (iKind == 'xuid')
    {
        XUID Xuid = 0;
        if ((pBuf == NULL) || (iBufSize < (int)sizeof(Xuid)) || (iData < 0) || (iData >= NETCONN_MAXUSERS))
        {
            return(-1);
        }
        XUserGetXUID(iData, &Xuid);
        memcpy(pBuf, &Xuid, sizeof(Xuid));
        return(0);
    }
    if (iKind == 'gtag')
    {
        char strName[XUSER_NAME_SIZE];
        if ((pBuf == NULL) || (iBufSize < (int)sizeof(strName)) || (iData < 0) || (iData >= NETCONN_MAXUSERS))
        {
            return(FALSE);
        }
        memset(strName, 0, sizeof(strName));
        XUserGetName(iData, strName, sizeof(strName));
        memcpy(pBuf, strName, sizeof(strName));
        return(TRUE);
    }
    if ((iKind == 'gate') || (iKind == 'secu') || (iKind == 'frnd') || (iKind == 'frnv') || (iKind == 'isfr') ||
        (iKind == 'invt') || (iKind == 'host') || (iKind == 'sadr'))
    {
        return(0);
    }
    if ((iKind == 'xnfo') || (iKind == 'serv') || (iKind == 'xkey') || (iKind == 'xkid'))
    {
        return(-1);
    }
    if ((iKind == 'tsrv') || (iKind == 'xlsp'))
    {
        return(0);
    }
    if (iKind == 'locl')
    {
        return('zzZZ');  // LOBBYAPI_LOCALITY_UNKNOWN (netconnxenon.c)
    }

    return(SocketInfo(NULL, iKind, iData, pBuf, iBufSize));
}

/**
  \brief Sleep the application (yield thread) for some number of milliseconds.
  \param iMilliSecs  Number of milliseconds to sleep.
*/
void NetConnSleep(int iMilliSecs)
{
    Sleep(iMilliSecs);
}
