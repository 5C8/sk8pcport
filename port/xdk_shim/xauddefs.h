// <xauddefs.h> for the PC build - PLACEHOLDER (owner: audio lane).
//
// Added by the graphics lane only so that sk8/code/pch.h (through rwaudiocore's plugins/dac.h)
// parses: the types dac.h names in its Xbox-only members. The XAudio output path itself
// (rwaudiocore dac.cpp) is not in the PC build; the audio lane owns this file and the PC DAC sink.
#ifndef SK8_XDK_SHIM_XAUDDEFS_H
#define SK8_XDK_SHIM_XAUDDEFS_H

#include <xtl.h>

typedef DWORD XAUDIOLOOPCOUNT;

// XDK layout of the packet minus the XMA loop-region union arm (only its LoopStart/LoopLength
// arm is spelled outside XMA code).
typedef struct XAUDIOPACKET
{
    LPVOID pBuffer;
    DWORD BufferSize;
    XAUDIOLOOPCOUNT LoopCount;
    DWORD LoopStart;
    DWORD LoopLength;
    LPVOID pContext;
} XAUDIOPACKET, *LPXAUDIOPACKET;
typedef const XAUDIOPACKET *LPCXAUDIOPACKET;

struct XAUDIOVOICEPROCESSCALLBACK;
struct XAUDIOVOICEPACKETCALLBACK;
typedef const XAUDIOVOICEPROCESSCALLBACK *LPCXAUDIOVOICEPROCESSCALLBACK;
typedef const XAUDIOVOICEPACKETCALLBACK *LPCXAUDIOVOICEPACKETCALLBACK;

#endif // SK8_XDK_SHIM_XAUDDEFS_H
