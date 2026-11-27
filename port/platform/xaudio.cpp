// XAudio / XMP names the game calls outside rwaudiocore's Dac (port/xdk_shim/xaudio.h, xmp.h).
//
// PC has no XAudio engine to configure (the Dac's PC twin outputs through port/audio/pc) and no guide music
// player: the title always has playback control and the background-music override is a no-op.
#include <xtl.h>
#include <xaudio.h>
#include <xmp.h>

extern "C" VOID WINAPI XAudioSetDebugPrintLevel(DWORD dwLevel)
{
    (void)dwLevel;
}

extern "C" DWORD WINAPI XMPTitleHasPlaybackControl(PBOOL pfTitleHasPlaybackControl)
{
    if (pfTitleHasPlaybackControl)
        *pfTitleHasPlaybackControl = TRUE;
    return ERROR_SUCCESS;
}

extern "C" DWORD WINAPI XMPOverrideBackgroundMusic(VOID)
{
    return ERROR_SUCCESS;
}

extern "C" DWORD WINAPI XMPRestoreBackgroundMusic(VOID)
{
    return ERROR_SUCCESS;
}

extern "C" DWORD WINAPI XMPGetStatus(XMP_STATE *pdwState)
{
    if (pdwState)
        *pdwState = XMP_STATE_IDLE;
    return ERROR_SUCCESS;
}
