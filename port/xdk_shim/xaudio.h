// <xaudio.h> for the PC build (audio lane).
//
// XAudio (the Xbox 360 audio engine) is not used on PC: rwaudiocore's Dac has a PC twin
// (source/plugins/pc/dac_pc.cpp) that pulls the mix through the platform audio sink
// (port/audio/pc, XAudio2 on Windows). What remains here is what game code calls outside the Dac:
// the voice interfaces stay opaque, the engine's debug print level is a no-op
// (port/platform/xaudio.cpp).
#ifndef SK8_XDK_SHIM_XAUDIO_H
#define SK8_XDK_SHIM_XAUDIO_H

#include <xauddefs.h>

struct IXAudioSourceVoice;
struct IXAudioSubmixVoice;
struct IXAudioVoice;

#ifdef __cplusplus
extern "C" {
#endif

VOID WINAPI XAudioSetDebugPrintLevel(DWORD dwLevel);

#ifdef __cplusplus
}
#endif

#endif // SK8_XDK_SHIM_XAUDIO_H
