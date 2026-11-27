// locktrace.cpp - lock tracker (debug aid, off by default) and hang watchdog (always on) (sk8pc/locktrace.h).
#include "sk8pc/locktrace.h"
#include "sk8pc/crash.h"
#include "sk8pc/log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#endif

extern "C" void (*gEAThreadLockTraceHook)(int event, const void* lock, void* returnAddress);

namespace sk8pc {

#if defined(_WIN32)

namespace {

enum { kMaxLocks = 4096, kMaxThreads = 256 };

struct LockEntry
{
    const void* lock;      // NULL: free slot
    DWORD owner;           // 0: not held
    int recursion;
    void* acquiredAt;      // return address of the outermost acquisition
};

struct WaitEntry
{
    DWORD thread;          // 0: free slot
    const void* lock;      // NULL: not waiting
    void* waitAt;
    DWORD since;           // GetTickCount when the wait began
};

LockEntry gLocks[kMaxLocks];
WaitEntry gWaits[kMaxThreads];
SRWLOCK gTableLock = SRWLOCK_INIT;
bool gEnabled = false;
unsigned gLimitSeconds = 10;   // SK8_LOCK_TRACE=<s> or SK8_HANG_SECONDS=<s>; SK8_HANG_SECONDS=0: no watchdog
enum { kMaxHangDumps = 3 };    // minidumps per session (each ~40 MB)

// Open addressing on the lock address (the table lock is held).
LockEntry* FindLock(const void* lock, bool create)
{
    size_t h = ((size_t)lock >> 3) * 2654435761u;
    for (unsigned i = 0; i < kMaxLocks; ++i)
    {
        LockEntry& e = gLocks[(h + i) % kMaxLocks];
        if (e.lock == lock)
            return &e;
        if (e.lock == NULL)
        {
            if (!create)
                return NULL;
            e.lock = lock;
            e.owner = 0;
            e.recursion = 0;
            e.acquiredAt = NULL;
            return &e;
        }
    }
    return NULL;
}

WaitEntry* FindThread(DWORD thread)
{
    for (unsigned i = 0; i < kMaxThreads; ++i)
        if (gWaits[i].thread == thread)
            return &gWaits[i];
    for (unsigned i = 0; i < kMaxThreads; ++i)
        if (gWaits[i].thread == 0)
        {
            gWaits[i].thread = thread;
            gWaits[i].lock = NULL;
            return &gWaits[i];
        }
    return NULL;
}

void Hook(int event, const void* lock, void* ra)
{
    const DWORD me = GetCurrentThreadId();
    AcquireSRWLockExclusive(&gTableLock);
    WaitEntry* w = FindThread(me);
    switch (event)
    {
        case 0:  // wait
            if (w)
            {
                w->lock = lock;
                w->waitAt = ra;
                w->since = GetTickCount();
            }
            break;
        case 1:  // acquired
        {
            if (w)
                w->lock = NULL;
            LockEntry* e = FindLock(lock, true);
            if (e)
            {
                if (e->owner == me)
                    ++e->recursion;
                else
                {
                    e->owner = me;
                    e->recursion = 1;
                    e->acquiredAt = ra;
                }
            }
            break;
        }
        case 2:  // released
        {
            if (w)
                w->lock = NULL;
            LockEntry* e = FindLock(lock, false);
            if (e && e->owner == me && --e->recursion <= 0)
            {
                e->owner = 0;
                e->recursion = 0;
            }
            break;
        }
        case 3:  // destroyed: the slot stays (open addressing) but holds nothing
        {
            LockEntry* e = FindLock(lock, false);
            if (e)
            {
                e->owner = 0;
                e->recursion = 0;
            }
            break;
        }
    }
    ReleaseSRWLockExclusive(&gTableLock);
}

unsigned (*gMainTick)() = NULL;
unsigned (*gRenderTick)() = NULL;

DWORD WINAPI WatchdogThread(void*)
{
    unsigned lastMain = gMainTick(), lastRender = gRenderTick();
    DWORD mainSince = GetTickCount(), renderSince = mainSince;
    bool reported = false;
    DWORD rateSince = GetTickCount();
    // SK8_LOCK_DUMP_AT=<seconds>: one full dump at that time after start, stalled or not.
    char at[16];
    const DWORD n = GetEnvironmentVariableA("SK8_LOCK_DUMP_AT", at, sizeof(at));
    const DWORD dumpAt = (n > 0 && n < sizeof(at)) ? (DWORD)atoi(at) * 1000 : 0;
    const DWORD started = rateSince;
    bool dumped = false;
    unsigned rateMain = lastMain, rateRender = lastRender;
    // Armed once both loops have run (the first module load may hold the main loop for a long time).
    const unsigned firstMain = lastMain, firstRender = lastRender;
    bool armed = false;
    unsigned dumps = 0;
    for (;;)
    {
        Sleep(500);
        const DWORD now = GetTickCount();
        const unsigned m = gMainTick(), r = gRenderTick();
        if (dumpAt && !dumped && now - started >= dumpAt)
        {
            dumped = true;
            CrashDumpAllThreads("SK8_LOCK_DUMP_AT");
            LockTraceDump("SK8_LOCK_DUMP_AT");
        }
        if (gEnabled && now - rateSince >= 5000)
        {
            // Rates for the log: updates and render frames per second over the last interval.
            Logf("[hang] rates: main %.1f updates/s, render %.1f frames/s\n", (m - rateMain) * 1000.0 / (now - rateSince),
                 (r - rateRender) * 1000.0 / (now - rateSince));
            rateSince = now;
            rateMain = m;
            rateRender = r;
        }
        if (m != lastMain)
        {
            lastMain = m;
            mainSince = now;
        }
        if (r != lastRender)
        {
            lastRender = r;
            renderSince = now;
        }
        if (!armed)
        {
            armed = m != firstMain && r != firstRender;
            if (!armed)
                continue;
        }
        // A debugger that stopped the game is not a hang.
        if (IsDebuggerPresent())
        {
            mainSince = renderSince = now;
            continue;
        }
        const bool mainStalled = now - mainSince > gLimitSeconds * 1000;
        const bool renderStalled = now - renderSince > gLimitSeconds * 1000;
        if ((mainStalled || renderStalled) && !reported)
        {
            reported = true;
            char why[200];
            snprintf(why, sizeof(why), "watchdog: no progress for %u s (main loop %s at tick %u, render loop %s at tick %u)",
                     gLimitSeconds, mainStalled ? "STALLED" : "ok", m, renderStalled ? "STALLED" : "ok", r);
            LockTraceDump(why);
            if (dumps < kMaxHangDumps)
            {
                ++dumps;
                CrashReportHang(why, 120000);   // every thread's stack in the log + a minidump
            }
            else
            {
                CrashDumpAllThreads(why);
            }
        }
        if (!mainStalled && !renderStalled && reported)
        {
            reported = false;
            Log("[hang] watchdog: progress again\n");
        }
    }
}

} // namespace

void LockTraceInit()
{
    char v[32];
    const DWORD h = GetEnvironmentVariableA("SK8_HANG_SECONDS", v, sizeof(v));
    if (h > 0 && h < sizeof(v))
        gLimitSeconds = (unsigned)atoi(v);
    const DWORD n = GetEnvironmentVariableA("SK8_LOCK_TRACE", v, sizeof(v));
    if (n == 0 || n >= sizeof(v) || v[0] == '0')
        return;
    const int seconds = atoi(v);
    if (seconds > 1)
        gLimitSeconds = (unsigned)seconds;
    gEnabled = true;
    gEAThreadLockTraceHook = &Hook;
    Logf("[sk8pc] SK8_LOCK_TRACE: lock tracker on, hang watchdog limit %u s\n", gLimitSeconds);
}

bool LockTraceEnabled()
{
    return gEnabled;
}

void HangWatchdogStart(unsigned (*mainTick)(), unsigned (*renderTick)())
{
    if (gLimitSeconds == 0 || !mainTick || !renderTick)
        return;
    gMainTick = mainTick;
    gRenderTick = renderTick;
    Logf("[sk8pc] hang watchdog: a report (all thread stacks + a minidump) when the main or render loop stops for %u s\n",
         gLimitSeconds);
    HANDLE t = CreateThread(NULL, 0, WatchdogThread, NULL, 0, NULL);
    if (t)
    {
        typedef HRESULT(WINAPI * SetThreadDescriptionFn)(HANDLE, PCWSTR);
        SetThreadDescriptionFn set =
            (SetThreadDescriptionFn)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "SetThreadDescription");
        if (set)
            set(t, L"sk8pc_hang_watchdog");
        CloseHandle(t);
    }
}

void LockTraceDump(const char* why)
{
    if (!gEnabled)
        return;
    // Copy under the table lock, describe outside it (symbol lookups are slow).
    static LockEntry locks[kMaxLocks];
    static WaitEntry waits[kMaxThreads];
    AcquireSRWLockExclusive(&gTableLock);
    memcpy(locks, gLocks, sizeof(locks));
    memcpy(waits, gWaits, sizeof(waits));
    ReleaseSRWLockExclusive(&gTableLock);

    Logf("[locks] %s: held locks\n", why);
    char where[1024];
    for (unsigned i = 0; i < kMaxLocks; ++i)
    {
        if (!locks[i].lock || !locks[i].owner)
            continue;
        CrashDescribeAddress(locks[i].acquiredAt, where, sizeof(where));
        Logf("[locks]   lock %p held by thread %lu x%d, acquired from %s\n", locks[i].lock, locks[i].owner,
             locks[i].recursion, where);
    }
    Logf("[locks] waiting threads\n");
    const DWORD now = GetTickCount();
    for (unsigned i = 0; i < kMaxThreads; ++i)
    {
        if (!waits[i].thread || !waits[i].lock)
            continue;
        DWORD owner = 0;
        for (unsigned j = 0; j < kMaxLocks; ++j)
            if (locks[j].lock == waits[i].lock)
                owner = locks[j].owner;
        CrashDescribeAddress(waits[i].waitAt, where, sizeof(where));
        Logf("[locks]   thread %lu waits %lu ms for lock %p (held by %lu) from %s\n", waits[i].thread,
             now - waits[i].since, waits[i].lock, owner, where);
    }
}

#else

void LockTraceInit() {}
bool LockTraceEnabled() { return false; }
void HangWatchdogStart(unsigned (*)(), unsigned (*)()) {}
void LockTraceDump(const char*) {}

#endif

} // namespace sk8pc
