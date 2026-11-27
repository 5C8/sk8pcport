// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock VoIP for Windows (PC twin of voip/xenon/voipxenon.cpp, which runs on the XHV voice engine). The PC build
/// has no voice chat yet: VoipStartup reports that VoIP could not start (NULL), which the callers handle (Plasma's
/// game manager runs the game without voice), and every other function is a no-op on the NULL module.
/// A real PC VoIP (capture, codec, playback through the PC audio layer) would replace this file.

#include "dirtydefs.h"
#include "voip.h"
#include "platform/platform.h"

#include <string.h>

extern "C" {

VoipRefT *VoipStartup(int iMaxPeers)
{
    NetPrintfCode("voippc: no voice chat on PC (VoipStartup(%d) returns NULL)\n", iMaxPeers);
    return(NULL);
}

VoipRefT *VoipGetRef(void)
{
    return(NULL);
}

void VoipShutdown(VoipRefT *pVoip)
{
}

void VoipSetLocalUser(VoipRefT *pVoip, const char *pUserID)
{
}

void VoipSetEventCallback(VoipRefT *pVoip, void (*pCallback)(VoipRefT *, VoipCbTypeE, int, void *), void *pUserData)
{
}

int VoipConnect4(VoipRefT *pVoip, int iConnID, const char *pMachineAddr, unsigned int uAddress, unsigned int uManglePort, unsigned int uGamePort, unsigned int uClientId, unsigned int uSessionId)
{
    return(-3);     // no free connection
}

void VoipDisconnect(VoipRefT *pVoip, int iConnID)
{
}

void VoipRemove(VoipRefT *pVoip, int iConnID)
{
}

int VoipRemote(VoipRefT *pVoip, int iConnID)
{
    return((int)0x80000000);    // no connection list
}

int VoipLocal(VoipRefT *pVoip)
{
    return(0);      // no microphone, no headset
}

void VoipMicrophone(VoipRefT *pVoip, unsigned int uConnMask)
{
}

void VoipSpeaker(VoipRefT *pVoip, unsigned int uConnMask)
{
}

int VoipStatus(VoipRefT *pVoip, int iSelect, int iValue)
{
    return(0);      // 'hset' (headset) and the other selectors: nothing there
}

int VoipControl(VoipRefT *pVoip, int iSelect, int iValue)
{
    return(-1);
}

int VoipGetProfileStat(VoipRefT *pVoip, VoipProfStatE eProfStat)
{
    return(0);
}

int VoipGetProfileTime(VoipRefT *pVoip)
{
    return(0);
}

void VoipSpkrCallback(VoipRefT *pVoip, void (*pCallback)(unsigned short *, int, void *), void *pUserData)
{
}

} // extern "C"
