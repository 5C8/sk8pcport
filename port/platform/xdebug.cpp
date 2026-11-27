// xdebug.cpp - Xbox debug monitor (xbdm) API family on PC (declared in port/xdk_shim/xbdm.h).
#include <xbdm.h>
#include "sk8pc/stub.h"

#if !defined(_WIN32) && (defined(__linux__) && !defined(__ANDROID__))
#include <execinfo.h>
#endif

extern "C" HRESULT WINAPI DmCaptureStackBackTrace(ULONG Count, PVOID* Callers)
{
    if (!Callers || Count == 0)
        return XBDM_UNDEFINED;
    for (ULONG i = 0; i < Count; ++i)
        Callers[i] = nullptr;
#if defined(_WIN32)
    // Skip this frame so the first entry is the caller's return address, as on the console.
    CaptureStackBackTrace(1, Count > 62 ? 62 : Count, Callers, nullptr);
    return XBDM_NOERR;
#elif defined(__linux__) && !defined(__ANDROID__)
    void* frames[66];
    const int want = static_cast<int>(Count > 64 ? 64 : Count) + 1;
    const int got = backtrace(frames, want);
    for (int i = 1; i < got; ++i)
        Callers[i - 1] = frames[i];
    return XBDM_NOERR;
#else
    SK8_STUB_MSG("no stack capture on this host");
    return XBDM_UNDEFINED;
#endif
}


// ---- debug-monitor stubs: no debug monitor on PC, every call answers XBDM_UNDEFINED ----------

extern "C" HRESULT WINAPI DmReboot(DWORD dwFlags)
{
    (void)dwFlags;
    SK8_STUB();
    return XBDM_UNDEFINED;
}

extern "C" HRESULT WINAPI DmRebootEx(DWORD dwFlags, LPCSTR szImagePath, LPCSTR szMediaPath, LPCSTR szDbgCmdLine)
{
    (void)dwFlags;
    (void)szImagePath;
    (void)szMediaPath;
    (void)szDbgCmdLine;
    SK8_STUB();
    return XBDM_UNDEFINED;
}

extern "C" HRESULT WINAPI DmCrashDump(BOOL fReturn)
{
    (void)fReturn;
    SK8_STUB();
    return XBDM_UNDEFINED;
}

extern "C" HRESULT WINAPI DmGetThreadContext(DWORD dwThreadId, PXCONTEXT pdmcr)
{
    (void)dwThreadId;
    (void)pdmcr;
    SK8_STUB();
    return XBDM_UNDEFINED;
}

extern "C" HRESULT WINAPI DmGetThreadInfoEx(DWORD dwThreadId, PDM_THREADINFOEX pdmti)
{
    (void)dwThreadId;
    (void)pdmti;
    SK8_STUB();
    return XBDM_UNDEFINED;
}

extern "C" HRESULT WINAPI DmWalkLoadedModules(PDM_WALK_MODULES *ppWalk, PDMN_MODLOAD pModLoad)
{
    (void)ppWalk;
    (void)pModLoad;
    SK8_STUB();
    return XBDM_UNDEFINED;
}

extern "C" HRESULT WINAPI DmCloseLoadedModules(PDM_WALK_MODULES pWalk)
{
    (void)pWalk;
    return XBDM_NOERR;
}

extern "C" HRESULT WINAPI DmGetXbeInfo(LPCSTR szName, PDM_XBE pXbe)
{
    (void)szName;
    (void)pXbe;
    SK8_STUB();
    return XBDM_UNDEFINED;
}

extern "C" HRESULT WINAPI DmSetTitleEx(LPCSTR szDir, LPCSTR szTitle, LPCSTR szCmdLine, DWORD dwFlags)
{
    (void)szDir;
    (void)szTitle;
    (void)szCmdLine;
    (void)dwFlags;
    SK8_STUB();
    return XBDM_UNDEFINED;
}

// Kernel exports JuiceConsole declares itself (src/Threading/juicethreadinfonode.cpp): keep the
// calling thread from being suspended inside the debug monitor. Nothing to do on PC.
extern "C" VOID NTAPI KeEnterCriticalRegion(VOID)
{
}

extern "C" VOID NTAPI KeLeaveCriticalRegion(VOID)
{
}

extern "C" HRESULT WINAPI DmGetXboxName(LPSTR szName, LPDWORD pcch)
{
    (void)szName;
    (void)pcch;
    SK8_STUB();
    return XBDM_UNDEFINED;
}