// <xmp.h> for the PC build (audio lane).
//
// The Xbox Music Player (the guide's user soundtrack). PC has no guide: the title always has playback
// control, the background-music override is a no-op (port/platform/xaudio.cpp) and no XMP notification
// (XN_XMP_*) is ever posted. XDK names and signatures.
#ifndef SK8_XDK_SHIM_XMP_H
#define SK8_XDK_SHIM_XMP_H

#include <xtl.h>

#define XN_XMP_FIRST                        XNID(0, _XNAREA_XMP, 0x0001)
#define XN_XMP_STATECHANGED                 XNID(0, _XNAREA_XMP, 0x0001)
#define XN_XMP_PLAYBACKBEHAVIORCHANGED      XNID(0, _XNAREA_XMP, 0x0002)
#define XN_XMP_PLAYBACKCONTROLLERCHANGED    XNID(0, _XNAREA_XMP, 0x0003)
#define XN_XMP_LAST                         XNID(0, _XNAREA_XMP, 0x0004)

typedef enum XMP_STATE
{
    XMP_STATE_IDLE = 0,
    XMP_STATE_PLAYING,
    XMP_STATE_PAUSED,
    XMP_STATE_BUSY
} XMP_STATE;

#ifdef __cplusplus
extern "C" {
#endif

DWORD WINAPI XMPTitleHasPlaybackControl(PBOOL pfTitleHasPlaybackControl);
DWORD WINAPI XMPOverrideBackgroundMusic(VOID);
DWORD WINAPI XMPRestoreBackgroundMusic(VOID);
DWORD WINAPI XMPGetStatus(XMP_STATE *pdwState);

#ifdef __cplusplus
}
#endif

#endif // SK8_XDK_SHIM_XMP_H
