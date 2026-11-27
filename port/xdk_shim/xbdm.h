// <xbdm.h> for the PC build: the Xbox debug monitor names the code uses (owner: platform lane).
//
// Implemented in port/platform/xdebug.cpp.  Only DmCaptureStackBackTrace is real; the rest of
// the debug-monitor API (thread info, module walks, crash dumps, reboot) is stubs, added as the
// packages that call it (JuiceConsole, sk8/code/juice) join the build.
#ifndef SK8_XDK_SHIM_XBDM_H
#define SK8_XDK_SHIM_XBDM_H

#include <xtl.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DM_MAX_STACK_DEPTH 64

#ifndef XBDM_NOERR
#define XBDM_NOERR        ((HRESULT)0x02DA0000L)
#define XBDM_UNDEFINED    ((HRESULT)0x82DA0000L)
#endif

// Writes up to Count return addresses of the calling thread's stack to Callers, innermost
// first; unused entries are set to NULL (the callers rely on the NULL terminator).
HRESULT WINAPI DmCaptureStackBackTrace(ULONG Count, PVOID* Callers);

// ---- the rest of the debug-monitor API JuiceConsole uses (XDK 2.0.5632 signatures) --------
// All stubs on PC (xdebug.cpp): they log once and return XBDM_UNDEFINED, i.e. "no debug
// monitor", which every caller already handles.

// Module load notification structure
typedef struct _DMN_MODLOAD {
    char Name[MAX_PATH];
    PVOID BaseAddress;
    ULONG Size;
    ULONG TimeStamp;
    ULONG CheckSum;
    ULONG Flags;
    PVOID PDataAddress;
    ULONG PDataSize;
    DWORD ThreadId;
} DMN_MODLOAD, *PDMN_MODLOAD;

// reboot
#define DMBOOT_TITLE 0
#define DMBOOT_WAIT  1
#define DMBOOT_COLD  4
#define DMBOOT_STOP  8
HRESULT WINAPI DmReboot(DWORD dwFlags);
HRESULT WINAPI DmRebootEx(DWORD dwFlags, LPCSTR szImagePath, LPCSTR szMediaPath, LPCSTR szDbgCmdLine);

// crash dump
HRESULT WINAPI DmCrashDump(BOOL fReturn);

typedef struct _DM_THREADINFOEX {
    DWORD    Size; // Size of this structure
    DWORD    SuspendCount;
    DWORD    Priority;
    LPVOID   TlsBase;
    LPVOID   StartAddress;
    LPVOID   StackBase;
    LPVOID   StackLimit;
    FILETIME CreateTime;
    DWORD    StackSlackSpace;
    PCHAR    ThreadNameAddress;
    DWORD    ThreadNameLength; // Including NULL termination
    UCHAR    CurrentProcessor;
    DWORD    LastError;
} DM_THREADINFOEX, *PDM_THREADINFOEX;

// thread routines. The console's XCONTEXT is the PowerPC register set; on PC it is the host
// CONTEXT (the code passes a _CONTEXT).
typedef CONTEXT XCONTEXT, *PXCONTEXT;
HRESULT WINAPI DmGetThreadContext(DWORD dwThreadId, PXCONTEXT pdmcr);
HRESULT WINAPI DmGetThreadInfoEx(DWORD dwThreadId, PDM_THREADINFOEX pdmti);

// loaded modules
typedef struct _DM_WALK_MODULES *PDM_WALK_MODULES;
HRESULT WINAPI DmWalkLoadedModules(PDM_WALK_MODULES *, PDMN_MODLOAD);
HRESULT WINAPI DmCloseLoadedModules(PDM_WALK_MODULES);

// XBE info
typedef struct _DM_XBE {
    char LaunchPath[MAX_PATH+1];
    DWORD TimeStamp;
    DWORD CheckSum;
    DWORD StackSize;
} DM_XBE, *PDM_XBE;
HRESULT WINAPI DmGetXbeInfo(LPCSTR szName, PDM_XBE);

// title to launch
#define DMTITLE_PERSIST    0x0001
#define DMTITLE_UNPERSIST  0x0002
HRESULT WINAPI DmSetTitleEx(LPCSTR szDir, LPCSTR szTitle, LPCSTR szCmdLine, DWORD dwFlags);

// console name (sk8/code/juice): no debug monitor, so no name on PC
HRESULT WINAPI DmGetXboxName(LPSTR, LPDWORD);

#ifdef __cplusplus
}
#endif

#endif // SK8_XDK_SHIM_XBDM_H
