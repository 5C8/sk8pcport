// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock Voip (C linkage): the Xbox 360 voice chat API (startup, module reference, local user,
/// event callback, connections, remote and local status, microphone and speaker masks, status and
/// control, profiling stubs), with the status flags, the callback event types and the profile
/// statistics.

#ifndef VOIP_H
#define VOIP_H

#if defined _MSC_VER
    #pragma once
#endif

/*** Defines **********************************************************************************/

// remote status flags (VoipConnectionT uRemoteStatus)
#define VOIP_REMOTE_CONNECTED       (1)     //!< connection established
#define VOIP_REMOTE_RECVVOICE       (2)     //!< voice packets being received
#define VOIP_REMOTE_BROADCONN       (4)     //!< broadband connection
#define VOIP_REMOTE_ACTIVE          (8)     //!< remote voice active
#define VOIP_REMOTE_DISCONNECTED    (128)   //!< connection closed

// local status flags (VoipConnectionlistT uLocalStatus, VoipLocal)
#define VOIP_LOCAL_MICON            (0x10)  //!< microphone on
#define VOIP_LOCAL_BROADBAND        (0x20)  //!< broadband connection
#define VOIP_LOCAL_HEADSETOK        (0x40)  //!< a headset is connected to the active port
#define VOIP_LOCAL_SENDVOICE        (0x100) //!< voice packets being sent

/*** Type Definitions *************************************************************************/

/// Event types passed to the callback set with VoipSetEventCallback.
typedef enum VoipCbTypeE
{
    VOIP_CBTYPE_HSETEVENT = 0,      //!< a headset has been inserted or removed
    VOIP_CBTYPE_FROMEVENT = 1,      //!< VoipStatus('from') change
    VOIP_CBTYPE_SENDEVENT = 2       //!< VOIP_LOCAL_SENDVOICE change
} VoipCbTypeE;

/// Profile statistics selectors for VoipGetProfileStat (Xenon has no profile data).
typedef enum VoipProfStatE
{
    VOIP_PROFSTAT_RECORD = 0,
    VOIP_PROFSTAT_COMPRESS = 1,
    VOIP_PROFSTAT_DECOMPRESS = 2,
    VOIP_PROFSTAT_PLAY = 3,
    VOIP_NUMPROFSTATS = 4
} VoipProfStatE;

/// Voip module state (opaque; defined in voipxenon.cpp).
typedef struct VoipRefT VoipRefT;

/*** Functions ********************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

VoipRefT *VoipStartup(int iMaxPeers);

VoipRefT *VoipGetRef(void);

void VoipShutdown(VoipRefT *pVoip);

void VoipSetLocalUser(VoipRefT *pVoip, const char *pUserID);

void VoipSetEventCallback(VoipRefT *pVoip, void (*pCallback)(VoipRefT *, VoipCbTypeE, int, void *), void *pUserData);

// iConnID -1 takes a free connection; returns the connection id, -3 if none is free or -4 for an
// invalid id. pMachineAddr: the remote machine address text (converted to the remote user's XUID),
// or NULL; uManglePort is not used on Xenon (uGamePort is the connect and bind port).
int VoipConnect4(VoipRefT *pVoip, int iConnID, const char *pMachineAddr, unsigned int uAddress, unsigned int uManglePort, unsigned int uGamePort, unsigned int uClientId, unsigned int uSessionId);

void VoipDisconnect(VoipRefT *pVoip, int iConnID);

void VoipRemove(VoipRefT *pVoip, int iConnID);

// VOIP_REMOTE_* flags of connection iConnID, or of all connections for iConnID -2; 0x80000000 for
// an invalid id or no connection list.
int VoipRemote(VoipRefT *pVoip, int iConnID);

// VOIP_LOCAL_* flags (VOIP_LOCAL_HEADSETOK cleared when a locked port is not the active one).
int VoipLocal(VoipRefT *pVoip);

void VoipMicrophone(VoipRefT *pVoip, unsigned int uConnMask);

void VoipSpeaker(VoipRefT *pVoip, unsigned int uConnMask);

int VoipStatus(VoipRefT *pVoip, int iSelect, int iValue);

int VoipControl(VoipRefT *pVoip, int iSelect, int iValue);

int VoipGetProfileStat(VoipRefT *pVoip, VoipProfStatE eProfStat);

int VoipGetProfileTime(VoipRefT *pVoip);

void VoipSpkrCallback(VoipRefT *pVoip, void (*pCallback)(unsigned short *, int, void *), void *pUserData);

#ifdef __cplusplus
}
#endif

#endif // VOIP_H
