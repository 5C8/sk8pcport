// <xtl.h> for the PC build.
//
// On the Xbox 360 <xtl.h> is the umbrella header of the XDK: the Win32 subset (windef / winbase /
// winnt types, kernel32-style threading, file and time APIs) plus the Xbox-only X* functions.
// Here the Win32 part comes from the real <windows.h>; the Xbox-only part is declared in
// <xbox.h> and implemented (or stubbed with SK8_STUB) in port/platform.
//
// packages/xenonsdk is never on the PC include path; this directory answers the SDK header
// names instead.  Graphics (<d3d9.h>, <xgraphics.h>, D3DX) and audio (<xaudio.h>, XMA) names
// are owned by the graphics / audio lanes; the files here carry only what non-renderer,
// non-audio code needs in order to parse.
#ifndef SK8_XDK_SHIM_XTL_H
#define SK8_XDK_SHIM_XTL_H

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    // The XDK's <xtl.h> pulls Winsock in through <winsockx.h>; keep <windows.h> from dragging in
    // the incompatible winsock 1 header so <winsock2.h> can follow in any order.
    #include <winsock2.h>
    #include <windows.h>
    // <winuser.h> macros the XDK's Win32 subset does not have, which collide with enumerators
    // (rwaudiocore Dac::EVENT_MAX).
    #undef EVENT_MIN
    #undef EVENT_MAX
    // ... and with method names (PlasmaSDK ExtensibleMessageService::SendMessage, challenge
    // cLuaMessageDeliveryInfo::GetMessage, presentation GetObject, debug dumper DrawText).  The XDK
    // has no user32 / gdi32, so none of their A/W name macros exist there; a TU that sees them
    // renames its methods (GetMessageA) while one that does not keeps the plain name.
    #undef SendMessage
    #undef PostMessage
    #undef GetMessage
    #undef PeekMessage
    #undef DispatchMessage
    #undef GetObject
    #undef DrawText
    #undef LoadImage
    #undef LoadString
    #undef LoadIcon
    #undef LoadCursor
    #undef LoadBitmap
    #undef LoadMenu
    #undef CreateFont
    #undef CreateWindow
    #undef MessageBox
    #undef FindWindow
    #undef GetClassName
    #undef RegisterClass
    #undef GetWindowText
    #undef SetWindowText
    #undef GetProp
    #undef SetProp
    #undef RemoveProp
    #undef CharUpper
    #undef CharLower
    #undef CharNext
    #undef CharPrev
#else
    #include <windows.h>               // POSIX hosts: the Win32 subset of port/compat/win32 (docs/linux_port.md)
#endif

#include <xbox.h>
#include <pix.h>        // PIX events / markers: nothing on x86, as in the XDK

// The XDK's <xtl.h> includes <winsockx.h>: Winsock 2 plus the XNet types (XNADDR, XNKID, ...)
// that headers use after including only <xtl.h>; likewise <xonline.h> (XUID, XOVERLAPPED, XUser*,
// XNotify, XOnline*, XSession*).  Both are the network lane's.
#include <winsockx.h>
#include <xonline.h>

// The XDK's <xtl.h> reaches <ppcintrinsics.h> (__lwsync, __dcbt, __fsel, the VMX128 intrinsics);
// code relies on that.  The PC replacement (port/compat/ppc) is C++ only.
#ifdef __cplusplus
    #include <ppcintrinsics.h>
#endif

#endif // SK8_XDK_SHIM_XTL_H
