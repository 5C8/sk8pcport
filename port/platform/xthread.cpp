// xthread.cpp - Xbox thread API family on PC (declared in port/xdk_shim/xbox.h).
#include <xbox.h>
#include "sk8pc/stub.h"

// XSetThreadProcessor: the game places threads on fixed Xenon hardware threads (0..5).  A PC has
// a different topology, so the index becomes a scheduling hint only: the thread's ideal
// processor is set to (index mod logical processor count) and its affinity is left alone.
// Returns the previous value like the XDK function (the hardware thread index is not tracked,
// so 0), or (DWORD)-1 on failure.
extern "C" DWORD WINAPI XSetThreadProcessor(HANDLE hThread, DWORD dwHardwareThread)
{
#if defined(_WIN32)
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    const DWORD count = si.dwNumberOfProcessors ? si.dwNumberOfProcessors : 1;
    const DWORD ideal = dwHardwareThread % (count > MAXIMUM_PROCESSORS ? MAXIMUM_PROCESSORS : count);
    if (SetThreadIdealProcessor(hThread, ideal) == (DWORD)-1)
        return (DWORD)-1;
    return 0;
#else
    (void)hThread;
    (void)dwHardwareThread;
    SK8_STUB_MSG("no ideal-processor hint on this host");
    return 0;
#endif
}


// XRegisterThreadNotifyRoutine: the kernel calls the routine on every thread create / exit.
// Not available on PC: the registration is accepted and nothing is ever notified.
extern "C" VOID WINAPI XRegisterThreadNotifyRoutine(PXTHREAD_NOTIFICATION pThreadNotification, BOOL fRegister)
{
    (void)pThreadNotification;
    (void)fRegister;
    SK8_STUB();
}

// XLaunchNewImage: reboots into another title and does not return on the console. On PC there is
// nothing to launch; it logs and returns to the caller.
extern "C" VOID WINAPI XLaunchNewImage(LPCSTR szImagePath, DWORD dwFlags)
{
    (void)szImagePath;
    (void)dwFlags;
    SK8_STUB();
}