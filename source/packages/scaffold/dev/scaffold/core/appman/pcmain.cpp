// (c) Electronic Arts. All Rights Reserved.
/// \file
/// PCExecutionMan, the PC execution manager (timer, render and load threads), and the program
/// entry point: the PC twin of xbox2main.cpp.  main starts the PC platform layer (command line,
/// log, crash handler, d:/cache: mapping, input, the game window: sk8pc/platform.h), sets up
/// printing, the allocator and the RenderWare debug and file system managers exactly as the
/// console does, then runs AppMan on a PCExecutionMan.
///
/// Differences to XBox2ExecutionMan, all forced by the host:
///  * the waitable timer is a high-resolution one where Windows has it (10 / 1803+), else a
///    normal one with the scheduler at 1 ms (PlatformStartup); the timer thread keeps the
///    console's pacing loop unchanged (period minus the 60-frame average error), so the main
///    loop still runs at the fixed TimerHz (60) the game's simulation assumes (in an online game
///    that 60 Hz fires at 61.5 Hz, the online pace: sk8pc/pace.h);
///  * hardware threads (timer thread 5, render thread 2, file system 5) are passed on as hints
///    (XSetThreadProcessor / EA::Thread mnProcessor set the ideal processor, never an affinity);
///  * the main thread owns the window: Update() dispatches its messages, Wait() waits with
///    MsgWaitForMultipleObjects so the window stays responsive while the main loop sleeps;
///  * closing the window requests the game exit (AppMan::RequestExitGame), with a watchdog that
///    ends the process when the clean shutdown does not finish; Exit() does the same instead of
///    asserting.

#include "appman.h"

#include "eathread/eathread_thread.h"
#include "renderengine/device.h"
#include "rw/core/debug/manager.h"
#include "rw/core/filesys/manager.h"
#include "rw/core/timer/detail/inlines.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "xcore/impl/thread.h"
#include "xcore/impl/xallocator.h"

#include "sk8pc/fsguard.h"
#include "sk8pc/locktrace.h"
#include "sk8pc/log.h"
#include "sk8pc/pace.h"
#include "sk8pc/platform.h"
#include "sk8pc/window.h"

#include <xtl.h>

#include <stdlib.h>

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

enum
{
    kPCTimerUnitsPerSecond = 10000000,  ///< Waitable timer units (100 ns) per second.
    kPCNumFrameSamples = 60,            ///< Frames the timer thread averages the frame time over.
    kPCExitWatchdogSeconds = 15         ///< Time a clean shutdown may take after the window closed.
};

/// TEST ONLY: SK8_TEST_TIMER_HZ=<hz> paces the main loop at that rate where the game asks for 60 (any other rate the game
/// asks for scaled alike): a console slower or faster than its online peers (docs/online/README.md, "Testing").
static int TestTimerHz(int timerHz)
{
    static const int test = [] {
        const char *value = getenv("SK8_TEST_TIMER_HZ");
        const int hz = value != NULL ? atoi(value) : 0;
        if (hz > 0)
            sk8pc::Logf("[sk8pc] execution: TEST main loop at %d Hz for 60\n", hz);
        return hz;
    }();
    if (test <= 0 || timerHz <= 0)
        return timerHz;
    const int scaled = timerHz * test / 60;
    return scaled > 0 ? scaled : 1;
}

/// PC execution manager: a timer thread (waitable timer, measured frame times) wakes the main
/// loop TimerHz times a second, a render thread runs AppMan::RenderLoop and a load thread runs
/// Load() requests in the background.  The main thread also owns the game window.
class PCExecutionMan : public ExecutionMan
{
    void *WaitEvent;
    void *TimerHandle;
    _LARGE_INTEGER TimerDueTime;
    __int64 TimerPeriod;
    int TimerHz;
    volatile bool IsTimerEnding;
    volatile bool HasRenderEnded;
    void *MainThreadId;
    void *LoadThreadHandle;
    void *LoadEvent;
    volatile bool IsLoadEnding;
    void (*volatile mpLoadFunction)(void *);
    void *mpLoadUserContext;
    EA::Thread::Thread LoadThread;
    EA::Thread::Thread TimerThread;
    EA::Thread::Thread RenderThread;
    xcore::StopWatch mStopWatch;
    __int64 RequestedPeriod;
    __int64 SystematicError;
    __int64 SystematicErrorBuffer[kPCNumFrameSamples];
    __int64 FrameTimeBuffer[kPCNumFrameSamples];
    __int64 FrameTime;
    __int64 BufferIndex;
    volatile bool mExitRequested;

public:
    PCExecutionMan();

    virtual void Init(int timerHz);

    virtual void InitRenderThread();

    virtual void PurgeRenderThread();

    virtual void PurgeTimerThread();

    virtual void Purge();

    virtual void Wait();

    virtual void Wakeup();

    virtual void Exit();

    virtual void SetTimerHz(int timerHz);

    virtual int GetTimerHz();

    virtual void Load(void (*pLoadFunction)(void *), void *pUserContext);

    virtual bool IsLoadDone();

    virtual void Update();

    virtual void *GetCurrentThreadId() { return EA::Thread::GetThreadId(); }

    virtual void *GetMainThreadId() { return MainThreadId; }

    virtual void *GetRenderThreadId() { return RenderThread.GetId(); }

    virtual void *GetLoadThreadId() { return LoadThread.GetId(); }

    /// The window was closed (main thread, from the message dispatch).
    static void OnWindowClose(void *context);

private:
    void RequestExit(const char *why);

    static int loadThread(void *context);

    static int timerThread(void *context);

    static int renderThread(void *context);
};

/**
  \brief An execution manager whose threads are not started yet (Init starts them); its stopwatch
         counts microseconds.
*/
PCExecutionMan::PCExecutionMan()
    : WaitEvent(NULL)
    , TimerHandle(NULL)
    , mStopWatch(rw::core::timer::Stopwatch::UnitsMicroseconds)
    , mExitRequested(false)
{
}

/**
  \brief Starts the execution manager on the main thread: creates the wait and load events and the
         waitable timer, clears the frame statistics, starts the load and timer threads and arms
         the timer for the first period.
  \param timerHz  How many times a second the timer thread runs the main loop's timer function.
*/
void PCExecutionMan::Init(int timerHz)
{
    MainThreadId = EA::Thread::GetThreadId();
    EA::Thread::SetThreadPriority(EA::Thread::kThreadPriorityDefault);

    WaitEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
    XCORE_ASSERT(WaitEvent);

    mpLoadFunction = NULL;
    mpLoadUserContext = NULL;
    IsLoadEnding = false;
    LoadEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
    XCORE_ASSERT(LoadEvent);

    // A manual-reset timer like the console's; high resolution when the host has it.
    TimerHandle = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_MANUAL_RESET | CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (TimerHandle == NULL)
    {
        TimerHandle = CreateWaitableTimer(NULL, TRUE, NULL);
        sk8pc::Log("[sk8pc] execution: no high-resolution waitable timer, using a normal one\n");
    }
    XCORE_ASSERT(TimerHandle);

    // PC: before the timer thread starts, which paces its first tick by TimerPeriod right away (the console's waits for
    // the timer armed below): started first, it could read them unset and never wake the main loop.
    timerHz = TestTimerHz(timerHz);
    TimerHz = timerHz;
    IsTimerEnding = false;
    BufferIndex = 0;
    TimerPeriod = kPCTimerUnitsPerSecond / timerHz;
    TimerDueTime.QuadPart = -TimerPeriod;
    for (int i = 0; i < kPCNumFrameSamples; ++i)
    {
        SystematicErrorBuffer[i] = 0;
        FrameTimeBuffer[i] = 0;
    }
    SystematicError = 0;

    mStopWatch.Start();
    RequestedPeriod = TimerPeriod;

    sk8pc::SetCloseHandler(&PCExecutionMan::OnWindowClose, this);

    {
        EA::Thread::ThreadParameters loadThreadParms;
        loadThreadParms.mpName = "load_thread";
        LoadThread.Begin(loadThread, this, &loadThreadParms);
    }
    {
        EA::Thread::ThreadParameters timerThreadParms;
        timerThreadParms.mpName = "timer_thread";
        TimerThread.Begin(timerThread, this, &timerThreadParms);
    }

    SetWaitableTimer(TimerHandle, &TimerDueTime, 0, NULL, NULL, FALSE);
    sk8pc::Logf("[sk8pc] execution: main loop paced at %d Hz\n", timerHz);
}

/**
  \brief Hands the D3D device over to a new render thread, which runs AppMan::RenderLoop
         (hardware thread 2 on the console: an ideal-processor hint here).
*/
void PCExecutionMan::InitRenderThread()
{
    HasRenderEnded = false;

    // The render thread owns the device until PurgeRenderThread takes it back.
    D3DDevice *device = renderengine::Device::GetD3DDevice();
    XCORE_ASSERT(device);
    device->ReleaseThreadOwnership();

    EA::Thread::ThreadParameters renderThreadParms;
    renderThreadParms.mnPriority = EA::Thread::kThreadPriorityDefault;
    renderThreadParms.mpName = "render_thread";
    renderThreadParms.mnProcessor = 2;
    EA::Thread::ThreadId renderThreadID = RenderThread.Begin(renderThread, this, &renderThreadParms);
    XCORE_ASSERT(renderThreadID != EA::Thread::kThreadIdInvalid);
}

/**
  \brief Waits until the render thread has left AppMan::RenderLoop, then takes the D3D device
         back for the calling thread.
*/
void PCExecutionMan::PurgeRenderThread()
{
    while (!HasRenderEnded)
    {
        Wait();
    }
    D3DDevice *device = renderengine::Device::GetD3DDevice();
    XCORE_ASSERT(device);
    device->AcquireThreadOwnership();
}

/**
  \brief Stops the timer thread: asks it to end and waits until it has.
*/
void PCExecutionMan::PurgeTimerThread()
{
    IsTimerEnding = true;
    while (IsTimerEnding)
    {
        Wait();
    }
}

/**
  \brief Shuts down: closes the waitable timer, stops the load thread (waiting until it has
         ended) and closes the events.
*/
void PCExecutionMan::Purge()
{
    CloseHandle(TimerHandle);
    TimerHandle = NULL;

    IsLoadEnding = true;
    SetEvent(LoadEvent);
    while (IsLoadEnding)
    {
        Wait();
    }

    sk8pc::SetCloseHandler(NULL, NULL);
    CloseHandle(WaitEvent);
    WaitEvent = NULL;
    CloseHandle(LoadEvent);
    LoadEvent = NULL;
}

/**
  \brief Sleeps until another thread calls Wakeup.  On the main thread the window's messages are
         dispatched meanwhile.
*/
void PCExecutionMan::Wait()
{
    if (sk8pc::IsWindowThread())
    {
        sk8pc::WaitPumpingMessages(WaitEvent, ~0u);
        return;
    }
    DWORD ret = WaitForSingleObject(WaitEvent, INFINITE);
    XCORE_ASSERT(ret == WAIT_OBJECT_0);
}

/**
  \brief Wakes up the thread sleeping in Wait.
*/
void PCExecutionMan::Wakeup()
{
    SetEvent(WaitEvent);
}

/**
  \brief Not implemented on Xbox 360 (asserts); on PC: asks the game to exit, as closing the
         window does.
*/
void PCExecutionMan::Exit()
{
    RequestExit("ExecutionMan::Exit");
}

void PCExecutionMan::RequestExit(const char *why)
{
    if (mExitRequested)
        return;
    mExitRequested = true;
    sk8pc::Logf("[sk8pc] exit requested (%s)\n", why);
    sk8pc::ArmExitWatchdog(kPCExitWatchdogSeconds);
    AppMan::GetAppMan()->RequestExitGame();
    Wakeup();
}

void PCExecutionMan::OnWindowClose(void *context)
{
    static_cast<PCExecutionMan *>(context)->RequestExit("window closed");
}

/**
  \brief Sets the timer frequency; the timer thread uses the new period from its next wakeup on.
  \param timerHz  How many times a second the timer thread runs the main loop's timer function.
*/
void PCExecutionMan::SetTimerHz(int timerHz)
{
    timerHz = TestTimerHz(timerHz);
    TimerHz = timerHz;
    TimerPeriod = kPCTimerUnitsPerSecond / timerHz;
}

/**
  \brief The timer frequency.
*/
int PCExecutionMan::GetTimerHz()
{
    return TimerHz;
}

/**
  \brief The timer thread: paces the main loop (the console's loop, unchanged).
  \param context  The PCExecutionMan.
  \return         0.
*/
int PCExecutionMan::timerThread(void *context)
{
    PCExecutionMan *thisPtr = static_cast<PCExecutionMan *>(context);
    EA::Thread::SetThreadPriority(EA::Thread::kThreadPriorityDefault + 2);
    XSetThreadProcessor(GetCurrentThread(), 5);

    // Each period: wait for the timer, measure the frame that has just ended, run the main loop's
    // timer function and re-arm the timer. The timer is set to TimerPeriod minus the average
    // error of the last kPCNumFrameSamples frames (measured length minus the period asked for),
    // so that the frames last TimerPeriod on average.
    for (;;)
    {
        // PC: the period of this tick: TimerPeriod, or while this console is in an online game, where the game asks
        // for 60 Hz, the online pace (61.5 Hz, sk8pc/pace.h); every tick still simulates the game's 1/60 s.
        const __int64 period = (thisPtr->TimerHz == 60 && sk8pc::OnlinePace()) ? sk8pc::kOnlinePacePeriod : thisPtr->TimerPeriod;

        // PC: the precise timer wakes on an exact line of the period (sk8pc/pace.h); the console
        // timer is re-armed relative to the end of its own work, which put the wakes a few ms either
        // side of the line (SK8_PRECISE_TIMER=0).
        const bool precise = sk8pc::PacePreciseTimerEnabled();
        if (precise)
        {
            sk8pc::PaceTimerWait(period);
        }
        else
        {
            sk8pc::PaceTickPeriod(period);
            DWORD ret = WaitForSingleObject(thisPtr->TimerHandle, INFINITE);
            XCORE_ASSERT_MSG(ret == WAIT_OBJECT_0, "WaitForSingleObject failed\n");
        }

        // The stopwatch counts microseconds; the timer works in 100 ns units.
        __int64 frameTime = thisPtr->mStopWatch.GetElapsedTime() * 10;
        thisPtr->mStopWatch.Restart();

        thisPtr->SystematicErrorBuffer[thisPtr->BufferIndex] = frameTime - thisPtr->RequestedPeriod;
        thisPtr->FrameTimeBuffer[thisPtr->BufferIndex] = frameTime;

        thisPtr->SystematicError = 0;
        thisPtr->FrameTime = 0;
        for (int i = 0; i < kPCNumFrameSamples; ++i)
        {
            thisPtr->SystematicError += thisPtr->SystematicErrorBuffer[i];
            thisPtr->FrameTime += thisPtr->FrameTimeBuffer[i];
        }
        thisPtr->SystematicError /= kPCNumFrameSamples;
        thisPtr->FrameTime /= kPCNumFrameSamples;
        if (++thisPtr->BufferIndex >= kPCNumFrameSamples)
        {
            thisPtr->BufferIndex = 0;
        }

        thisPtr->RequestedPeriod = period - thisPtr->SystematicError;
        // A PC can stall far longer than a console (debugger, window drag, paging): never arm
        // the timer with a period that is not positive.
        if (thisPtr->RequestedPeriod < period / 4)
        {
            thisPtr->RequestedPeriod = period / 4;
        }

        if (thisPtr->IsTimerEnding)
        {
            break;
        }
        thisPtr->TimerFunction();

        if (!precise)
        {
            thisPtr->TimerDueTime.QuadPart = -thisPtr->RequestedPeriod;
            SetWaitableTimer(thisPtr->TimerHandle, &thisPtr->TimerDueTime, 0, NULL, NULL, FALSE);
        }
    }

    thisPtr->IsTimerEnding = false;
    thisPtr->Wakeup();
    return 0;
}

/**
  \brief The load thread: runs each function Load hands over, until Purge ends it.
  \param context  The PCExecutionMan.
  \return         0.
*/
int PCExecutionMan::loadThread(void *context)
{
    PCExecutionMan *thisPtr = static_cast<PCExecutionMan *>(context);
    EA::Thread::SetThreadPriority(EA::Thread::kThreadPriorityDefault);

    for (;;)
    {
        DWORD ret = WaitForSingleObject(thisPtr->LoadEvent, INFINITE);
        XCORE_ASSERT(ret == WAIT_OBJECT_0);
        if (thisPtr->IsLoadEnding)
        {
            break;
        }
        XCORE_ASSERT(thisPtr->mpLoadFunction);
        thisPtr->mpLoadFunction(thisPtr->mpLoadUserContext);
        thisPtr->mpLoadFunction = NULL;
        thisPtr->mpLoadUserContext = NULL;
        thisPtr->Wakeup();
    }

    thisPtr->IsLoadEnding = false;
    thisPtr->Wakeup();
    return 0;
}

/**
  \brief The render thread: runs AppMan::RenderLoop, then tells PurgeRenderThread it has ended.
  \param context  The PCExecutionMan.
  \return         0.
*/
int PCExecutionMan::renderThread(void *context)
{
    PCExecutionMan *thisPtr = static_cast<PCExecutionMan *>(context);
    thisPtr->RenderFunction();
    thisPtr->HasRenderEnded = true;
    thisPtr->Wakeup();
    return 0;
}

/**
  \brief Called by the main loop each pass (and by the timer thread's tick): on the main thread,
         dispatches the window's messages.
*/
void PCExecutionMan::Update()
{
    if (sk8pc::IsWindowThread())
    {
        sk8pc::PumpWindowMessages();
    }
}

/**
  \brief Runs a function on the load thread; the previous load must have finished.
  \param pLoadFunction  The function to run.
  \param pUserContext   Its argument.
*/
void PCExecutionMan::Load(void (*pLoadFunction)(void *), void *pUserContext)
{
    XCORE_ASSERT_MSG(IsLoadDone(), "Cannot Load until current Load is finished!");
    mpLoadFunction = pLoadFunction;
    mpLoadUserContext = pUserContext;
    SetEvent(LoadEvent);
}

/**
  \brief Whether the load thread has finished the last Load.
*/
bool PCExecutionMan::IsLoadDone()
{
    return mpLoadFunction == NULL;
}

/**
  \brief Sets up the systems the application needs before AppMan runs, as on the console: the
         default print manager, the XAllocator as the default allocator, the RenderWare debug
         manager, and the RenderWare file system (6 search locations of up to 256 characters,
         device threads named rwfilesys, the d: device as current directory and search path).
*/
static void systemInit()
{
    typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorHolder;

    xcore::UseDefaultPrintManager();
    XAllocatorHolder::Instance().SetAsDefaultAllocator();

    rw::core::debug::Manager::CreateInstance(&XAllocatorHolder::Get().GetResourceAllocator(kMemCategory_Debug));

    rw::core::filesys::Options ops(&XAllocatorHolder::Get().GetResourceAllocator(kMemCategory_System));
    ops.mAllocator = &XAllocatorHolder::Get().GetResourceAllocator(kMemCategory_System);
    ops.mMaxSearchLocations = 6;
    ops.mMaxSearchPathLength = 256;
    rw::core::filesys::Manager *fileSys = rw::core::filesys::Manager::CreateInstance(ops);
    XCORE_ASSERT_MSG(fileSys != NULL, "rw::core::filesys::Manager::CreateInstance FAILED");

    EA::Thread::ThreadParameters fileSysThreadParams = fileSys->GetThreadParameters();
    fileSysThreadParams.mnProcessor = 5;
    fileSysThreadParams.mpName = "rwfilesys";
    fileSys->SetThreadParameters(fileSysThreadParams);

    fileSys->SetCWD("d:");
    fileSys->SetSearchPath("d:");
}

/**
  \brief Shuts down the RenderWare file system and debug managers.
*/
/// Reads AppMan's (protected) tick counters for the hang watchdog.
struct AppManTicks : public AppMan
{
    static unsigned Update(AppMan *a) { return (a->*(&AppManTicks::GetUpdateTick))(); }
    static unsigned Render(AppMan *a) { return (a->*(&AppManTicks::GetRenderTick))(); }
};

static unsigned MainLoopTick() { return AppManTicks::Update(AppMan::GetAppMan()); }

static unsigned RenderLoopTick() { return AppManTicks::Render(AppMan::GetAppMan()); }

namespace re_pc { void HitchFileOpen(unsigned long long ns, const void *path, bool wide); }  // RE_PC_HITCH

static void systemShutdown()
{
    rw::core::filesys::Manager::DestroyInstance();
    rw::core::debug::Manager::DestroyInstance();
}

/**
  \brief Program entry point: starts the PC platform layer, then runs the application on a
         PCExecutionMan with the game's own arguments (the port's "--" options removed).
  \param ac  Number of command line arguments.
  \param av  The command line arguments.
  \return    0.
*/
int main(int ac, char **av)
{
    int gameArgc = 0;
    char **gameArgv = NULL;
    if (!sk8pc::PlatformStartup(ac, av, &gameArgc, &gameArgv))
    {
        return 1;
    }

    systemInit();

    // SK8_LOCK_TRACE=1: the hang watchdog watches the main loop's and the render loop's ticks.
    sk8pc::HangWatchdogStart(&MainLoopTick, &RenderLoopTick);

    // RE_PC_HITCH (docs/perf_profile.md): file opens / stats are timed per thread for the hitch log.
    if (getenv("RE_PC_HITCH") != NULL)
    {
        sk8pc::FsSetTimingHook(&re_pc::HitchFileOpen);
    }

    {
        PCExecutionMan ex;
        AppMan::GetAppMan()->Run(&ex, gameArgc, gameArgv);
    }

    systemShutdown();
    sk8pc::PlatformShutdown();
    // The console never gets here (no exit path on Xbox 360): end the process without running the
    // game's static destructors, which were never written to run (sk8pc/platform.h).
    sk8pc::PlatformExit(0);
}
