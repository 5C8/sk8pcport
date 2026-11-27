// <pix.h> for the PC build: the standalone PIX event / marker API.
//
// The XDK's own pix.h compiles these to nothing on x86 builds (and on retail builds); this is
// that branch. A PC profiler hook (platform lane, profiling) can replace the macros later.
#ifndef SK8_XDK_SHIM_PIX_H
#define SK8_XDK_SHIM_PIX_H

// the maximum string length for any of the PIX APIs is 32
#define MAX_PIX_STRING_LENGTH 32

#define PIXBeginNamedEvent 0&&
#define PIXEndNamedEvent()
#define PIXSetMarker 0&&
#define PIXNameThread 0&&
#define PIXAddNamedCounter 0&&

#endif // SK8_XDK_SHIM_PIX_H
