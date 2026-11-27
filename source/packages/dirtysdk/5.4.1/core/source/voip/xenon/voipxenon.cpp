// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock Voip for Xbox 360: voice chat through the XHV engine. A worker thread polls the local
/// talker's voice data into the connection list and submits received voice to XHV; privileges, mute
/// lists, friends-only communication and headset status decide which peers are sent to and heard.

/*** Include files ****************************************************************************/

#include <xtl.h>
#include <xonline.h>
#include <xaudio.h>
#include <xhv.h>

#include <string.h>

// dirtysock includes
#include "platform/platform.h"
#include "dirtyerr.h"
#include "dirtymem.h"
#include "netconn.h"

// voip includes
#include "core/source/voip/xbox/voippriv.h"
#include "core/source/voip/xbox/voipconnection.h"
#include "voip.h"

#ifndef VOIP_USE_XHV_PREVIEW_LIB
// if we aren't using the new XHV lib then we need to amputate the high quality voicechat mode
static void *const null_xhv_high_quality_voice_mode = 0;
#define XHV_HIGH_QUALITY_VOICECHAT_MODE null_xhv_high_quality_voice_mode
#else
#include <xhvpv.h>
#endif

/*** Defines **********************************************************************************/

#define VOIP_MEMID              ('voip')        //!< memory id of the module state
#define VOIP_HIGHQUALSIZE       (47)            //!< size of a high quality voice data bundle
#define VOIP_LOWQUALSIZE        (10)            //!< size of a low quality (XHV voice chat mode) voice data bundle

#define VOIP_CONNID_NONE        (-1)            //!< VoipConnect4: take a free connection
#define VOIP_CONNID_ALL         (-2)            //!< VoipRemote: status of all connections
#define VOIP_FLAG_INVALID       (0x80000000)    //!< VoipRemote: no connection list or invalid connection id

// VoipConnect4 errors
#define VOIP_CONNECT_NOFREECONN (-3)            //!< no free connection
#define VOIP_CONNECT_BADCONNID  (-4)            //!< connection id out of range

// C++ scopes the enumerators of the VoipConnectionT state enum inside it.
#define ST_ACTV VoipConnectionT::ST_ACTV

/*** Type Definitions *************************************************************************/

/// Voip module state: the XHV engine, the connection list, the event callback, the worker thread and
/// the local talker's port, quality and privileges.
struct VoipRefT
{
    PIXHVENGINE             pXHVEngine;         //!< XHV Engine pointer
    HANDLE                  hListener;          //!< listener for xenon events
    VoipConnectionlistT     Connectionlist;     //!< virtual connection list

    void                    (*pCallback)(VoipRefT *, VoipCbTypeE, int, void *); //!< voip event callback
    void                    *pUserData;         //!< user data for callback
    unsigned int            uLastFrom;          //!< most recent from status, used for callback tracking
    unsigned int            uLastHsetStatus;    //!< most recent headset status, used for callback tracking
    unsigned int            uLastLocalStatus;   //!< most recent local status, used for callback tracking

    DWORD                   dwThreadId;         //!< thread ID
    CRITICAL_SECTION        ThreadCrit;         //!< critical section used for thread synchronization
    volatile unsigned int   iThreadActive;      //!< control variable used during thread creation and exit
    volatile HANDLE         hThread;            //!< thread handle used to signal shutdown

    unsigned int            uUserSendMask;      //!< user-specified send mask (VoipMicrophone)
    unsigned int            uUserRecvMask;      //!< user-specified recv mask (VoipSpeaker)
    unsigned int            uFriendsMask;       //!< connections we may talk to under friends-only privileges

    int                     iActivePort;        //!< which port has the active headset
    int                     iLockedPort;        //!< locked port, or negative if port locking not active

    PXHV_PROCESSING_MODE    pSelectedQuality;   //!< selected transmission quality selected
    PXHV_PROCESSING_MODE    pActiveQuality;     //!< transmission quality currently in use

    unsigned int            uPortHeadsetStatus; //!< bitfield indicating which ports have headsets

    BOOL                    bPrivileged;        //!< whether we are communication-priveleged or not
    BOOL                    bFriendsPrivileged; //!< whether we are communication-priveleged to friends or not
    BOOL                    bUpdateMute;        //!< true if we need to check mute list

    int                     iFriendVersion;     //!< version of friends list. Used to detect friends change
};

/*** Variables ********************************************************************************/

// Private Variables
static void (*gpRawDataReadyCb)(unsigned long, void *, unsigned long, int *) = NULL;

//! pointer to module state
static VoipRefT *_Voip_pRef = NULL;

/*** Private Functions ************************************************************************/

/**
  \brief Convert the textual machine address of a user ('$' and 16 lowercase hex digits, see
         DirtyAddrFromHostAddr) to the user's XUID.
  \param pXuid         [out] The XUID.
  \param pMachineAddr  The machine address text.
*/
// 0x83A6F230
static void _VoipConvertMachineAddrToXuid(unsigned __int64 *pXuid, const char *pMachineAddr)
{
    const char *pAddrText;
    char cNum;
    int iChar;

    // convert from string to qword, skipping the leading '$'
    for (iChar = 0, *pXuid = 0, pAddrText = pMachineAddr + 1; iChar < 16; iChar++)
    {
        // make room for next entry
        *pXuid <<= 4;

        // add in character
        cNum = pAddrText[iChar];
        cNum -= ((cNum >= 0x30) && (cNum < 0x3a)) ? '0' : 0x57;
        *pXuid |= cNum;
    }
}

/**
  \brief Update the headset status bitmask and the local headset flag.
  \param pVoip  Voip module reference.
*/
// 0x83A6E4E0
static void _VoipUpdateHeadsetStatus(VoipRefT *pVoip)
{
    unsigned int bHeadsetPresent;
    unsigned int uStatus;
    int iPort;

    // update headset status
    for (iPort = 0, uStatus = 0; iPort < XUSER_MAX_COUNT; iPort++)
    {
        // get headset status for port (note this will only return TRUE if RegisterLocalTalker() has been called on this port!)
        bHeadsetPresent = pVoip->pXHVEngine->IsHeadsetPresent(iPort);
        uStatus |= bHeadsetPresent << iPort;

        // status change?
        if ((1 << iPort) & (pVoip->uPortHeadsetStatus ^ uStatus))
        {
            NetPrintfCode("voip: headset in port %d %s\n", iPort, (uStatus & (1 << iPort)) ? "inserted" : "removed");
        }
    }

    // update local flags
    if ((1 << pVoip->iActivePort) & uStatus)
    {
        pVoip->Connectionlist.uLocalStatus |= VOIP_LOCAL_HEADSETOK;
    }
    else
    {
        pVoip->Connectionlist.uLocalStatus &= ~VOIP_LOCAL_HEADSETOK;
    }

    // save updated status
    pVoip->uPortHeadsetStatus = uStatus;
}

/**
  \brief Update the friends mask (the connections a friends-only user may talk to) when the
         friends list changed.
  \param pVoip  Voip module reference.
*/
// 0x83A6E658
static void _VoipUpdateFriendsStatus(VoipRefT *pVoip)
{
    int iChannel;
    unsigned int uChannelMask;
    BOOL uFriendOnly;
    int index;

    if (pVoip->iFriendVersion != NetConnStatus('frnv', 0, NULL, 0))
    {
        // start with every connection allowed
        pVoip->uFriendsMask = ~(((unsigned int)-1) << pVoip->Connectionlist.iMaxConnections);

        // for each remote user R (channels) if one of the signed-in user U has friends-only comms and U and R are not-friend,
        // we prevent sending to R from this console.
        for (iChannel = 0; iChannel < pVoip->Connectionlist.iMaxConnections; iChannel++)
        {
            VoipConnectionT *pConnection = &pVoip->Connectionlist.pConnections[iChannel];

            uChannelMask = 1 << iChannel;

            for (index = 0; index < XUSER_MAX_COUNT; index++)
            {
                DWORD dwResult;
                dwResult = XUserCheckPrivilege(index, XPRIVILEGE_COMMUNICATIONS_FRIENDS_ONLY, &uFriendOnly);

                if ((dwResult == ERROR_SUCCESS) && uFriendOnly && !NetConnStatus('isfr', index, &pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser], 0))
                {
                    pVoip->uFriendsMask &= ~uChannelMask;
                }
            }
        }
        pVoip->iFriendVersion = NetConnStatus('frnv', 0, NULL, 0);
    }
}

/**
  \brief Process the mute list after a change, and cache the result for each active connection.
  \param pVoip  Voip module reference.
*/
// 0x83A6E810
static void _VoipUpdateMuteStatus(VoipRefT *pVoip)
{
    int iChannel;
    BOOL bMuted;

    // do we need an update?
    if (!pVoip->bUpdateMute)
    {
        return;
    }

    // process all active channels
    for (iChannel = 0; iChannel < pVoip->Connectionlist.iMaxConnections; iChannel++)
    {
        VoipConnectionT *pConnection = &pVoip->Connectionlist.pConnections[iChannel];

        // if not active yet, don't process
        if (pConnection->eState != ST_ACTV)
        {
            continue;
        }

        // refresh mute setting
        XUserMuteListQuery(pVoip->iActivePort, pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser], &bMuted);
        if (pConnection->bMuted != bMuted)
        {
            NetPrintfCode("voip: %d) muting is %s\n", iChannel, bMuted ? "enabled" : "disabled");
            pConnection->bMuted = bMuted;
        }
    }

    // clear update flag
    pVoip->bUpdateMute = FALSE;
}

/**
  \brief Update the communication privileges of the signed-in users.
  \param pVoip  Voip module reference.
*/
// 0x83A6E960
static void _VoipUpdatePrivileges(VoipRefT *pVoip)
{
    DWORD dwResult;

    // check global communications privilege
    dwResult = XUserCheckPrivilege(XUSER_INDEX_ANY, XPRIVILEGE_COMMUNICATIONS, &pVoip->bPrivileged);
    if (dwResult != ERROR_SUCCESS)
    {
        NetPrintfCode("voip: error 0x%08x trying to get XPRIVILEGE_COMMUNICATIONS\n", dwResult);
    }

    dwResult = XUserCheckPrivilege(XUSER_INDEX_ANY, XPRIVILEGE_COMMUNICATIONS_FRIENDS_ONLY, &pVoip->bFriendsPrivileged);
    if (dwResult != ERROR_SUCCESS)
    {
        NetPrintfCode("voip: error 0x%08x trying to get XPRIVILEGE_COMMUNICATIONS_FRIENDS_ONLY\n", dwResult);
    }

    // echo privilege status
    NetPrintfCode("voip: voice is %s\n", pVoip->bPrivileged ? "enabled" : (pVoip->bFriendsPrivileged ? "friends only" : "disabled"));
}

/**
  \brief Set the send and receive masks and the playback priority of each active connection from
         the mute status, the privileges and the user masks.
  \param pVoip  Voip module reference.
*/
// 0x83A6EA60
static void _VoipUpdateRemoteStatus(VoipRefT *pVoip)
{
    unsigned int uSendMask, uRecvMask, uChannelMask, bEnabled;
    DWORD dwPriority;
    int iChannel;

    // process all active channels
    for (iChannel = 0; iChannel < pVoip->Connectionlist.iMaxConnections; iChannel++)
    {
        VoipConnectionT *pConnection = &pVoip->Connectionlist.pConnections[iChannel];

        // if not active, don't process
        if (pConnection->eState != ST_ACTV)
        {
            continue;
        }

        // calculate channel mask
        uChannelMask = 1 << iChannel;

        // decide whether this channel should be enabled or not
        bEnabled = !pConnection->bMuted && (pVoip->bPrivileged || (pVoip->bFriendsPrivileged && (pVoip->uFriendsMask & uChannelMask)));

        // set send/recv masks based on enable + user send override
        if (bEnabled && ((pVoip->uUserSendMask & uChannelMask) != 0))
        {
            uSendMask = pVoip->Connectionlist.uSendMask | uChannelMask;
        }
        else
        {
            uSendMask = pVoip->Connectionlist.uSendMask & ~uChannelMask;
        }

        // set send/recv masks based on enable + user recv override
        if (bEnabled && ((pVoip->uUserRecvMask & uChannelMask) != 0))
        {
            uRecvMask = pVoip->Connectionlist.uRecvMask | uChannelMask;
            dwPriority = XHV_PLAYBACK_PRIORITY_MAX;
        }
        else
        {
            uRecvMask = pVoip->Connectionlist.uRecvMask & ~uChannelMask;
            dwPriority = XHV_PLAYBACK_PRIORITY_NEVER;
        }

        // set send/recv masks and priority
        if (uSendMask != pVoip->Connectionlist.uSendMask)
        {
            VoipConnectionSetSendMask(&pVoip->Connectionlist, uSendMask);
        }
        if (uRecvMask != pVoip->Connectionlist.uRecvMask)
        {
            VoipConnectionSetRecvMask(&pVoip->Connectionlist, uRecvMask);
        }
        pVoip->pXHVEngine->SetPlaybackPriority(pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser], pVoip->iActivePort, dwPriority);
    }
}

/**
  \brief Connection list callback: submit a voice packet received from a remote peer to XHV for
         playback.
  \param pRemoteUser   User we're receiving the voice data from.
  \param pVoicePacket  Voice packet we're receiving.
  \param pUserData     Voip module reference.
*/
// 0x83A6E158
static void _VoipReceiveVoiceDataCb(unsigned __int64 *pRemoteUser, VoipPacketT *pVoicePacket, void *pUserData)
{
    VoipRefT *pVoip = (VoipRefT *)pUserData;
    HRESULT hResult;

    // submit the voice bundles for playback (low quality: the voice chat mode packets)
    {
        VoipLowQualityPacketT *pLowQualPacket = (VoipLowQualityPacketT *)pVoicePacket;
        DWORD dwSize = pLowQualPacket->uNumPackets * VOIP_LOWQUALSIZE;
        hResult = pVoip->pXHVEngine->SubmitIncomingChatData(*pRemoteUser, pLowQualPacket->Data, &dwSize);
    }

    if (hResult != S_OK)
    {
        NetPrintfCode("voip: SubmitIncomingChatData() failed (err=%s)\n", DirtyErrGetName(hResult));
    }
}

/**
  \brief Pull the voice data XHV has queued for the active local talker.
  \param pVoip    Voip module reference.
  \param pBuffer  [out] The voice data.
  \param pSize    [in/out] Size of the buffer; on return the size of the data read.
  \return         Return code from GetLocalChatData.
*/
// 0x83A6EDD8
static HRESULT _VoipGetLocalChatData(VoipRefT *pVoip, unsigned char *pBuffer, unsigned long *pSize)
{
    return(pVoip->pXHVEngine->GetLocalChatData(pVoip->iActivePort, pBuffer, pSize, NULL));
}

/**
  \brief Poll XHV for local voice data and send it to the active connections.
  \param pVoip  Voip module reference.
*/
// 0x83A6ECB0
static void _VoipPollForVoiceData(VoipRefT *pVoip)
{
    unsigned char aBuffer[VOIP_HIGHQUALSIZE];
    DWORD dwSize = (pVoip->pActiveQuality == &XHV_HIGH_QUALITY_VOICECHAT_MODE) ? VOIP_HIGHQUALSIZE : VOIP_LOWQUALSIZE;

    // no ports active, so bail
    if (pVoip->iActivePort < 0)
    {
        return;
    }

    // pull any data that is queued up
    while (_VoipGetLocalChatData(pVoip, aBuffer, &dwSize) >= 0)
    {
        // make sure sizes match, or we're in trouble
        if (pVoip->pActiveQuality == &XHV_HIGH_QUALITY_VOICECHAT_MODE)
        {
            if (dwSize != VOIP_HIGHQUALSIZE)
            {
                NetPrintfCode("voip: invalid voice data size %d (should be %d)\n", dwSize, VOIP_HIGHQUALSIZE);
                return;
            }
        }
        else if (dwSize != VOIP_LOWQUALSIZE)
        {
            NetPrintfCode("voip: invalid voice data size %d (should be %d)\n", dwSize, VOIP_LOWQUALSIZE);
            return;
        }

        // send data to active connections
        VoipConnectionSend(&pVoip->Connectionlist, aBuffer, dwSize);
    }
}

/**
  \brief Connection list callback: register a remote user with the XHV engine, or unregister one.
  \param pRemoteUser  The remote user.
  \param pUserData    Voip module reference.
  \param bRegister    TRUE to register, FALSE to unregister.
*/
// 0x83A6E230
static void _VoipRegisterRemoteTalkerCb(unsigned __int64 *pRemoteUser, void *pUserData, unsigned int bRegister)
{
    VoipRefT *pVoip = (VoipRefT *)pUserData;
    PIXHVENGINE pXHVEngine = pVoip->pXHVEngine;

    // don't (un)register a null user
    if (*pRemoteUser == 0)
    {
        return;
    }

    if (bRegister)
    {
        // register remote user
        pXHVEngine->RegisterRemoteTalker(*pRemoteUser, NULL, NULL, NULL);
        pXHVEngine->StartRemoteProcessingModes(*pRemoteUser, pVoip->pSelectedQuality, 1);
    }
    else
    {
        // unregister remote user
        pXHVEngine->SetPlaybackPriority(*pRemoteUser, pVoip->iActivePort, XHV_PLAYBACK_PRIORITY_NEVER);
        pXHVEngine->UnregisterRemoteTalker(*pRemoteUser);
    }

    // need to update mute list
    pVoip->bUpdateMute = TRUE;
}

/**
  \brief Register or unregister the primary remote user of every active connection.
  \param pVoip      Voip module reference.
  \param bRegister  TRUE to register, FALSE to unregister.
*/
// 0x83A6F3C0
static void _VoipRegisterRemoteTalkers(VoipRefT *pVoip, unsigned int bRegister)
{
    int iConnID;

    for (iConnID = 0; iConnID < pVoip->Connectionlist.iMaxConnections; iConnID++)
    {
        VoipConnectionT *pConnection = &pVoip->Connectionlist.pConnections[iConnID];
        if (pConnection->eState == ST_ACTV)
        {
            _VoipRegisterRemoteTalkerCb(&pConnection->RemoteUsers[pConnection->iPrimaryRemoteUser], pVoip, bRegister);
        }
    }
}

/**
  \brief Register the local talker on the given port, unregistering the previous one.
  \param pVoip    Voip module reference.
  \param iPortID  Port to register the talker on.
  \return         TRUE if the local talker was successfully registered, else FALSE.
*/
// 0x83A6F470
static int _VoipRegisterLocalTalker(VoipRefT *pVoip, int iPortID)
{
    // if a previous local user was registered, unregister them
    if (pVoip->iActivePort != -1)
    {
        pVoip->pXHVEngine->StopLocalProcessingModes(pVoip->iActivePort, pVoip->pActiveQuality, 1);
        pVoip->pXHVEngine->UnregisterLocalTalker(pVoip->iActivePort);
        pVoip->Connectionlist.uLocalStatus &= ~(VOIP_LOCAL_MICON|VOIP_LOCAL_HEADSETOK);
        pVoip->iActivePort = -1;
    }

    // register local talker
    NetPrintfCode("voip: registering local talker to port %d\n", iPortID);
    if (pVoip->pXHVEngine->RegisterLocalTalker(iPortID) == S_OK)
    {
        // enable voice chat
        pVoip->pXHVEngine->StartLocalProcessingModes(iPortID, pVoip->pSelectedQuality, 1);
        pVoip->pActiveQuality = pVoip->pSelectedQuality;
        pVoip->iActivePort = iPortID;

        // tell connectionlist who is "active" user
        pVoip->Connectionlist.iPrimaryLocalUser = pVoip->iActivePort;
    }

    // return if we were able to set the local talker or not
    return(pVoip->iActivePort == iPortID);
}

/**
  \brief Switch to a new local port (only one local talker is supported).
  \param pVoip  Voip module reference.
  \param iPort  Port to register the talker on.
  \return       TRUE if the local talker was successfully registered, else FALSE.
*/
// 0x83A6F340
static int _VoipSetLocalPort(VoipRefT *pVoip, int iPort)
{
    int iSuccess;

    // make sure we're not already set
    if (pVoip->iActivePort == iPort)
    {
        return(TRUE);
    }

    // unregister remote talkers from current port
    _VoipRegisterRemoteTalkers(pVoip, FALSE);

    // register the local talker
    iSuccess = _VoipRegisterLocalTalker(pVoip, iPort);

    // register remote talkers to new port
    _VoipRegisterRemoteTalkers(pVoip, TRUE);

    // return if local talker registeration succeeded or not
    return(iSuccess);
}

/**
  \brief Switch to a new chat quality level (needs the XHV preview library; without it only the
         message is printed).
  \param pVoip          Voip module reference.
  \param iQualityLevel  1 for high quality chat, 0 for standard.
  \return               TRUE if the local talker was successfully registered, else FALSE.
*/
// 0x83A6FDB8
static int _VoipSetQualityLevel(VoipRefT *pVoip, int iQualityLevel)
{
    int iSuccess;

    #ifndef VOIP_USE_XHV_PREVIEW_LIB
    NetPrintfCode("voip: SetQualityLevel not supported without XHV_PREVIEW_LIB\n");
    return(TRUE);
    #endif

    // convert the BOOL to a Xenon quality level
    if (iQualityLevel)
    {
        pVoip->pSelectedQuality = &XHV_HIGH_QUALITY_VOICECHAT_MODE;
    }
    else
    {
        pVoip->pSelectedQuality = &XHV_VOICECHAT_MODE;
    }

    // make sure we're not already set
    if (pVoip->pActiveQuality == pVoip->pSelectedQuality)
    {
        return(TRUE);
    }

    // unregister remote talkers from current port and quality level
    _VoipRegisterRemoteTalkers(pVoip, FALSE);

    // register the local talker
    iSuccess = _VoipRegisterLocalTalker(pVoip, pVoip->iActivePort);

    // register remote talkers to new quality level
    _VoipRegisterRemoteTalkers(pVoip, TRUE);

    // return if local talker registeration succeeded or not
    return(iSuccess);
}

/**
  \brief Connect a peer: start the connection under the thread critical section.
  \param pVoip        Voip module reference.
  \param iConnID      Connection to start.
  \param pRemoteUser  The remote user, or NULL.
  \param uAddress     Remote peer address.
  \param uPort        Port to connect on (also the bind port).
  \param uClientId    Remote client id.
  \param uSessionId   Session identifier.
*/
// 0x83A6F7A8
static void _VoipConnect(VoipRefT *pVoip, int iConnID, unsigned __int64 *pRemoteUser, unsigned int uAddress, unsigned int uPort, unsigned int uClientId, unsigned int uSessionId)
{
    EnterCriticalSection(&pVoip->ThreadCrit);
    VoipConnectionStart(&pVoip->Connectionlist, iConnID, pRemoteUser, uAddress, uPort, uPort, uClientId, uSessionId);
    LeaveCriticalSection(&pVoip->ThreadCrit);
}

/**
  \brief Update the Voip state: system notifications, mute, friends, remote and headset status,
         local voice data and the connections.
  \param pVoip  Voip module reference.
*/
// 0x83A6E3F8
static void _VoipUpdate(VoipRefT *pVoip)
{
    DWORD dwNotify;
    ULONG ulParam;

    // check for mutelist changes
    if (XNotifyGetNext(pVoip->hListener, XN_SYS_MUTELISTCHANGED, &dwNotify, &ulParam))
    {
        NetPrintfCode("voip: mutelist change->0x%02x\n", ulParam);
        pVoip->bUpdateMute = TRUE;
    }

    // update voice privileges on sign-in notification
    if (XNotifyGetNext(pVoip->hListener, XN_SYS_SIGNINCHANGED, &dwNotify, &ulParam))
    {
        _VoipUpdatePrivileges(pVoip);
    }

    // update mute status, if warranted
    _VoipUpdateMuteStatus(pVoip);

    // update friend status to remote users of local user
    _VoipUpdateFriendsStatus(pVoip);

    // update status of remote users
    _VoipUpdateRemoteStatus(pVoip);

    // update headset status
    _VoipUpdateHeadsetStatus(pVoip);

    // poll microphone for voice data
    _VoipPollForVoiceData(pVoip);

    // update connections
    VoipConnectionUpdate(&pVoip->Connectionlist);
}

/**
  \brief Voip worker thread: waits for startup to finish, then updates the module every 20 ms
         until VoipShutdown stops it.
  \param pParam  Voip module reference.
*/
// 0x83A6E350
static void _VoipThread(void *pParam)
{
    VoipRefT *pVoip = (VoipRefT *)pParam;

    // wait until we're started up
    while (pVoip->iThreadActive == 0)
    {
        Sleep(1);
    }
    pVoip->iThreadActive = 2;

    // execute until we're killed
    while (pVoip->iThreadActive != 0)
    {
        EnterCriticalSection(&pVoip->ThreadCrit);
        _VoipUpdate(pVoip);
        LeaveCriticalSection(&pVoip->ThreadCrit);

        Sleep(20);
    }

    // indicate we're exiting
    pVoip->hThread = NULL;
}

/**
  \brief Default (empty) user event callback.
  \param pVoip      Voip module reference.
  \param eCbType    Type of event.
  \param iValue     Event-specific information.
  \param pUserData  Callback user data.
*/
// 0x83A6EE40
static void _VoipCallback(VoipRefT *pVoip, VoipCbTypeE eCbType, int iValue, void *pUserData)
{
}

/**
  \brief NetConn idle function: issue the user callbacks for headset, 'from' and send voice
         changes from the thread DirtySock runs in.
  \param pData  Voip module reference.
  \param uTick  Current tick count.
*/
// 0x83A6EE70
static void _VoipIdle(void *pData, unsigned int uTick)
{
    VoipRefT *pVoip = (VoipRefT *)pData;

    // check for state changes and trigger callback
    if (pVoip->uLastHsetStatus != pVoip->uPortHeadsetStatus)
    {
        pVoip->pCallback(pVoip, VOIP_CBTYPE_HSETEVENT, pVoip->uPortHeadsetStatus, pVoip->pUserData);
        pVoip->uLastHsetStatus = pVoip->uPortHeadsetStatus;
    }
    if (pVoip->uLastFrom != pVoip->Connectionlist.uRecvVoice)
    {
        pVoip->pCallback(pVoip, VOIP_CBTYPE_FROMEVENT, pVoip->Connectionlist.uRecvVoice, pVoip->pUserData);
        pVoip->uLastFrom = pVoip->Connectionlist.uRecvVoice;
    }
    if (pVoip->uLastLocalStatus != pVoip->Connectionlist.uLocalStatus)
    {
        if ((pVoip->uLastLocalStatus ^ pVoip->Connectionlist.uLocalStatus) & VOIP_LOCAL_SENDVOICE)
        {
            pVoip->pCallback(pVoip, VOIP_CBTYPE_SENDEVENT, pVoip->Connectionlist.uLocalStatus & VOIP_LOCAL_SENDVOICE, pVoip->pUserData);
        }
        pVoip->uLastLocalStatus = pVoip->Connectionlist.uLocalStatus;
    }
}

/*** Public Functions *************************************************************************/

/**
  \brief Prepare Voip for use: module state, connection list, XHV engine, worker thread and the
         system event listener.
  \param iMaxPeers  Maximum number of peers supported.
  \return           State reference that is passed to all other functions, or NULL.
*/
// 0x83A6DDF8
VoipRefT *VoipStartup(int iMaxPeers)
{
    XHV_INIT_PARAMS XHVParams;
    PIXHVENGINE pXHVEngine;
    HANDLE hWorkerThread;
    HRESULT hResult;
    XUID UserXuid = 0;
    VoipRefT *pVoip;
    int iMemGroup;

    // query current mem group
    iMemGroup = DirtyMemGroupQuery();

    // make sure we're not already started
    if (_Voip_pRef != NULL)
    {
        NetPrintfCode("voip: module startup called when not in a shutdown state\n");
        return(NULL);
    }

    // create and initialize module state
    if ((pVoip = (VoipRefT *)DirtyMemAlloc(sizeof(*pVoip), VOIP_MEMID, iMemGroup)) == NULL)
    {
        NetPrintfCode("voip: unable to allocate module state\n");
        return(NULL);
    }
    memset(pVoip, 0, sizeof(*pVoip));

    // set voip memgroup
    VoipMemGroupSet(iMemGroup);

    // set initial defaults
    pVoip->Connectionlist.uLocalStatus = VOIP_LOCAL_BROADBAND;
    pVoip->uUserSendMask = (unsigned)-1;
    pVoip->uUserRecvMask = (unsigned)-1;

    // create connection list
    if (VoipConnectionStartup(&pVoip->Connectionlist, &UserXuid, iMaxPeers) < 0)
    {
        NetPrintfCode("voip: unable to allocate connectionlist\n");
        DirtyMemFree(pVoip, VOIP_MEMID, iMemGroup);
        return(NULL);
    }

    // set up parameters
    memset(&XHVParams, 0, sizeof(XHVParams));
    XHVParams.dwMaxLocalTalkers = 1;
    XHVParams.dwMaxRemoteTalkers = iMaxPeers;

    XHV_PROCESSING_MODE rgModes[] = { XHV_VOICECHAT_MODE, XHV_LOOPBACK_MODE };
    XHVParams.dwNumLocalTalkerEnabledModes = 2;
    XHVParams.dwNumRemoteTalkerEnabledModes = 1;
    XHVParams.localTalkerEnabledModes = rgModes;
    XHVParams.remoteTalkerEnabledModes = rgModes;

    if (gpRawDataReadyCb != NULL)
    {
        XHVParams.pfnMicrophoneRawDataReady = gpRawDataReadyCb;
        XHVParams.bCustomVADProvided = TRUE;
    }

    // create the XVH engine
    hResult = XHVCreateEngine(&XHVParams, &hWorkerThread, &pXHVEngine);
    if (FAILED(hResult))
    {
        NetPrintfCode("voip: error 0x%08x creating XVH engine\n", hResult);
        DirtyMemFree(pVoip, VOIP_MEMID, iMemGroup);
        return(NULL);
    }

    // create thread critical section
    InitializeCriticalSection(&pVoip->ThreadCrit);

    // create our own worker thread, and crank its priority for best responsiveness
    pVoip->hThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)_VoipThread, pVoip, 0, &pVoip->dwThreadId);
    SetThreadPriority(pVoip->hThread, THREAD_PRIORITY_HIGHEST);

    // set up connectionlist callback interface
    VoipConnectionSetCallbacks(&pVoip->Connectionlist, _VoipReceiveVoiceDataCb, _VoipRegisterRemoteTalkerCb, pVoip);

    // save XHV ref
    pVoip->pXHVEngine = pXHVEngine;

    // register default user
    pVoip->iActivePort = pVoip->iLockedPort = -1;

    // initialize the quality level to standard
    pVoip->pActiveQuality = pVoip->pSelectedQuality = &XHV_VOICECHAT_MODE;

    // create listener for live events
    if ((pVoip->hListener = XNotifyCreateListener(XNOTIFY_ALL)) == 0)
    {
        NetPrintfCode("netconnxenon: unable to create live event listener\n");
    }

    // add callback idle function
    pVoip->pCallback = _VoipCallback;
    pVoip->uLastFrom = pVoip->Connectionlist.uRecvVoice;
    pVoip->uLastHsetStatus = pVoip->uPortHeadsetStatus;
    NetConnIdleAdd(_VoipIdle, pVoip);

    // tell thread to start executing
    pVoip->iThreadActive = 1;

    // save ref and return to caller
    _Voip_pRef = pVoip;
    return(pVoip);
}

/**
  \brief Return the current module reference.
  \return  Reference pointer, or NULL if the module is not active.
*/
// 0x83A6EFC0
VoipRefT *VoipGetRef(void)
{
    // return pointer to module state
    return(_Voip_pRef);
}

/**
  \brief Release all Voip resources: stop the worker thread, the connection list and the XHV
         engine, and free the module state.
  \param pVoip  Module state from VoipStartup.
*/
// 0x83A6EFF0
void VoipShutdown(VoipRefT *pVoip)
{
    // make sure we're really started up
    if (_Voip_pRef == NULL)
    {
        NetPrintfCode("voip: module shutdown called when not in a started state\n");
        return;
    }

    // make sure thread is active before proceeding
    while (pVoip->iThreadActive < 1)
        ;

    // tell thread to shut down and wait for shutdown confirmation
    for (pVoip->iThreadActive = 0; pVoip->hThread != NULL; )
    {
        NetPrintfCode("voip: waiting for shutdown\n");
        Sleep(1);
    }

    // del callback idle function
    NetConnIdleDel(_VoipIdle, pVoip);

    // shut down connectionlist
    VoipConnectionShutdown(&pVoip->Connectionlist);

    // unregister local talker
    if (pVoip->iActivePort != -1)
    {
        pVoip->pXHVEngine->UnregisterLocalTalker(pVoip->iActivePort);
    }

    // release XHV Engine
    pVoip->pXHVEngine->Release();

    // destroy listener
    if (pVoip->hListener != 0)
    {
        CloseHandle(pVoip->hListener);
    }

    // free module memory
    DirtyMemFree(pVoip, VOIP_MEMID, VoipMemGroupQuery());

    // clear pointer to module state
    _Voip_pRef = NULL;
}

/**
  \brief Set the local user: register the signed-in user with the given XUID as the local talker.
  \param pVoip    Module state from VoipStartup.
  \param pUserID  Local user's machine address text.
*/
// 0x83A6F138
void VoipSetLocalUser(VoipRefT *pVoip, const char *pUserID)
{
    XUID Xuid, LocalXuid;
    int iUserIdx;

    // convert textual form to binary form
    _VoipConvertMachineAddrToXuid(&LocalXuid, pUserID);

    // find index of user
    for (iUserIdx = 0; iUserIdx < XUSER_MAX_COUNT; iUserIdx++)
    {
        XUserGetXUID(iUserIdx, &Xuid);
        if (Xuid == LocalXuid)
        {
            NetPrintfCode("voip: setting local user to '%s' (idx=%d)\n", pUserID, iUserIdx);
            pVoip->Connectionlist.LocalUsers[iUserIdx] = LocalXuid;

            // register the local talker, then get initial privilege status
            _VoipSetLocalPort(pVoip, iUserIdx);
            _VoipUpdatePrivileges(pVoip);
            return;
        }
    }

    NetPrintfCode("voip: could not find user with XUID=%s\n", pUserID);
}

/**
  \brief Set the Voip event callback notification handler.
  \param pVoip      Module state from VoipStartup.
  \param pCallback  Event callback notification handler.
  \param pUserData  User data for callback handler.
*/
// 0x83A6F5E0
void VoipSetEventCallback(VoipRefT *pVoip, void (*pCallback)(VoipRefT *, VoipCbTypeE, int, void *), void *pUserData)
{
    pVoip->pCallback = pCallback;
    pVoip->pUserData = pUserData;
}

/**
  \brief Connect to a peer.
  \param pVoip        Module state from VoipStartup.
  \param iConnID      [0, iMaxPeers-1] for an explicit slot or VOIP_CONNID_NONE to auto-allocate.
  \param pUserID      Remote user's machine address text, or NULL.
  \param uAddress     Remote peer address.
  \param uManglePort  Port from demangler (not used: identical to the game port on Xbox).
  \param uGamePort    Port to connect on.
  \param uClientId    Remote client id to connect to.
  \param uSessionId   Session identifier.
  \return             Connection identifier (negative=error).
*/
// 0x83A6F620
int VoipConnect4(VoipRefT *pVoip, int iConnID, const char *pUserID, unsigned int uAddress, unsigned int uManglePort, unsigned int uGamePort, unsigned int uClientId, unsigned int uSessionId)
{
    if (iConnID == VOIP_CONNID_NONE)
    {
        // allocate a free connection
        if ((iConnID = VoipConnectionAllocate(&pVoip->Connectionlist)) < 0)
        {
            return(VOIP_CONNECT_NOFREECONN);
        }
    }
    else if ((iConnID >= 0) && (iConnID < pVoip->Connectionlist.iMaxConnections))
    {
        // stop the connection if it was in use
        if (pVoip->Connectionlist.pSocket != NULL)
        {
            EnterCriticalSection(&pVoip->ThreadCrit);
            VoipConnectionStop(&pVoip->Connectionlist, iConnID);
            LeaveCriticalSection(&pVoip->ThreadCrit);
        }
    }
    else
    {
        NetPrintfCode("voip: connect with iConnID=%d is invalid\n", iConnID);
        return(VOIP_CONNECT_BADCONNID);
    }

    if (pUserID != NULL)
    {
        XUID RemoteUser;

        // decode XUID, connect, then refresh the mute status for the new user
        _VoipConvertMachineAddrToXuid(&RemoteUser, pUserID);
        _VoipConnect(pVoip, iConnID, &RemoteUser, uAddress, uGamePort, uClientId, uSessionId);
        _VoipUpdateMuteStatus(pVoip);
    }
    else
    {
        _VoipConnect(pVoip, iConnID, NULL, uAddress, uGamePort, uClientId, uSessionId);
    }

    return(iConnID);
}

/**
  \brief Disconnect from a peer.
  \param pVoip    Module state from VoipStartup.
  \param iConnID  Which connection to disconnect (VOIP_CONNID_ALL for all).
*/
// 0x83A6F820
void VoipDisconnect(VoipRefT *pVoip, int iConnID)
{
    // acquire critical section to modify ConnectionList
    EnterCriticalSection(&pVoip->ThreadCrit);

    // shut down connection
    VoipConnectionStop(&pVoip->Connectionlist, iConnID);

    // release critical section
    LeaveCriticalSection(&pVoip->ThreadCrit);
}

/**
  \brief Remove a connection from the connection list.
  \param pVoip    Module state from VoipStartup.
  \param iConnID  Which connection to remove.
*/
// 0x83A6F870
void VoipRemove(VoipRefT *pVoip, int iConnID)
{
    // acquire critical section to modify ConnectionList
    EnterCriticalSection(&pVoip->ThreadCrit);

    // shut down connection
    VoipConnectionRemove(&pVoip->Connectionlist, iConnID);

    // release critical section
    LeaveCriticalSection(&pVoip->ThreadCrit);
}

/**
  \brief Return the remote status flags of a connection.
  \param pVoip    Module state from VoipStartup.
  \param iConnID  Which connection, or VOIP_CONNID_ALL for the flags of all connections.
  \return         VOIP_REMOTE_* flags, or VOIP_FLAG_INVALID.
*/
// 0x83A6F8C0
int VoipRemote(VoipRefT *pVoip, int iConnID)
{
    int iRemoteStatus = VOIP_FLAG_INVALID;

    if (pVoip->Connectionlist.pConnections != NULL)
    {
        if (iConnID == VOIP_CONNID_ALL)
        {
            for (iConnID = 0, iRemoteStatus = 0; iConnID < pVoip->Connectionlist.iMaxConnections; iConnID++)
            {
                iRemoteStatus |= (int)pVoip->Connectionlist.pConnections[iConnID].uRemoteStatus;
            }
        }
        else if ((iConnID >= 0) && (iConnID < pVoip->Connectionlist.iMaxConnections))
        {
            iRemoteStatus = (int)pVoip->Connectionlist.pConnections[iConnID].uRemoteStatus;
        }
    }
    return(iRemoteStatus);
}

/**
  \brief Return information about the local hardware state.
  \param pVoip  Module state from VoipStartup.
  \return       VOIP_LOCAL_* flags.
*/
// 0x83A6F9C0
int VoipLocal(VoipRefT *pVoip)
{
    unsigned int uLocalStatus = pVoip->Connectionlist.uLocalStatus;

    // do we need to ignore the headset flag?
    if ((pVoip->iLockedPort >= 0) && (pVoip->iActivePort != pVoip->iLockedPort))
    {
        uLocalStatus &= ~VOIP_LOCAL_HEADSETOK;
    }
    return(uLocalStatus);
}

/**
  \brief Select which peers to send voice to.
  \param pVoip      Module state from VoipStartup.
  \param uConnMask  Bitmask of the connections to send to (it takes lower priority than muting and
                    the privileges).
*/
// 0x83A6FA38
void VoipMicrophone(VoipRefT *pVoip, unsigned int uConnMask)
{
    pVoip->uUserSendMask = uConnMask;
}

/**
  \brief Select which peers to accept voice from.
  \param pVoip      Module state from VoipStartup.
  \param uConnMask  Bitmask of the connections to receive from (it takes lower priority than muting
                    and the privileges).
*/
// 0x83A6FA68
void VoipSpeaker(VoipRefT *pVoip, unsigned int uConnMask)
{
    pVoip->uUserRecvMask = uConnMask;
}

/**
  \brief Return status.
  \param pVoip    Module state from VoipStartup.
  \param iSelect  Status selector: 'from' (bitfield of the peers talking), 'hset' (bitfield of the
                  ports with headsets), 'lock' (locked port, negative=none), 'lprt' (local socket
                  port), 'micr' (who we're sending voice to), 'port' (active port), 'spkr' (who
                  we're accepting voice from), 'umic' / 'uspk' (user-specified send / recv masks).
  \param iValue   Selector-specific.
  \return         Selector-specific data, or -1 for an unknown selector.
*/
// 0x83A6FA98
int VoipStatus(VoipRefT *pVoip, int iSelect, int iValue)
{
    if (iSelect == 'from')
    {
        return(pVoip->Connectionlist.uRecvVoice);
    }
    if (iSelect == 'hset')
    {
        unsigned int uPortHeadsetStatus = pVoip->uPortHeadsetStatus;
        if (pVoip->iLockedPort >= 0)
        {
            uPortHeadsetStatus &= (1 << pVoip->iLockedPort);
        }
        return(uPortHeadsetStatus);
    }
    if (iSelect == 'lock')
    {
        return(pVoip->iLockedPort);
    }
    if (iSelect == 'lprt')
    {
        return(pVoip->Connectionlist.uBindPort);
    }
    if (iSelect == 'micr')
    {
        return(pVoip->Connectionlist.uSendMask);
    }
    if (iSelect == 'port')
    {
        return(pVoip->iActivePort);
    }
    if (iSelect == 'spkr')
    {
        return(pVoip->Connectionlist.uRecvMask);
    }
    if (iSelect == 'umic')
    {
        return(pVoip->uUserSendMask);
    }
    if (iSelect == 'uspk')
    {
        return(pVoip->uUserRecvMask);
    }
    return(-1);
}

/**
  \brief Set control options.
  \param pVoip    Module state from VoipStartup.
  \param iSelect  Control selector: 'clid' (client id), 'flsh' (send the queued voice data of
                  connection iValue now), 'lock' (lock the local port, negative=no lock), 'mrdr'
                  (raw microphone data callback, before VoipStartup), 'port' (active local port),
                  'qual' (voice quality, unsupported), 'serv' (server mode), 'time' (data timeout
                  in milliseconds).
  \param iValue   Selector-specific.
  \return         Selector-specific data, or -1 for an unknown selector.
*/
// 0x83A6FC30
int VoipControl(VoipRefT *pVoip, int iSelect, int iValue)
{
    if (iSelect == 'clid')
    {
        pVoip->Connectionlist.uClientId = iValue;
        return(0);
    }
    if (iSelect == 'flsh')
    {
        return(VoipConnectionFlush(&pVoip->Connectionlist, iValue));
    }
    if (iSelect == 'lock')
    {
        pVoip->iLockedPort = iValue;
        return(0);
    }
    if (iSelect == 'mrdr')
    {
        gpRawDataReadyCb = (PFNMICRAWDATAREADY)iValue;
        return(0);
    }
    if (iSelect == 'port')
    {
        return(_VoipSetLocalPort(pVoip, iValue));
    }
    if (iSelect == 'qual')
    {
        return(_VoipSetQualityLevel(pVoip, iValue));
    }
    if (iSelect == 'serv')
    {
        NetPrintfCode("voip: setting server mode = %d\n", iValue);
        pVoip->Connectionlist.bServer = (unsigned char)iValue;
        return(0);
    }
    if (iSelect == 'time')
    {
        pVoip->Connectionlist.iDataTimeout = iValue;
        return(0);
    }
    return(-1);
}

/**
  \brief Return profile data (not available on Xenon).
  \param pVoip      Module state from VoipStartup.
  \param eProfStat  Type of profile data to get.
  \return           Always 0.
*/
// 0x83A6FE88
int VoipGetProfileStat(VoipRefT *pVoip, VoipProfStatE eProfStat)
{
    return(0);
}

/**
  \brief Return the time of the previous profiling cycle (not available on Xenon).
  \param pVoip  Module state from VoipStartup.
  \return       Always 0.
*/
// 0x83A6FEB8
int VoipGetProfileTime(VoipRefT *pVoip)
{
    return(0);
}

/**
  \brief Set the speaker data callback (unused on Xenon).
  \param pVoip      Module state from VoipStartup.
  \param pCallback  Data callback.
  \param pUserData  User data.
*/
// 0x83A6FEE8
void VoipSpkrCallback(VoipRefT *pVoip, void (*pCallback)(unsigned short *, int, void *), void *pUserData)
{
}
