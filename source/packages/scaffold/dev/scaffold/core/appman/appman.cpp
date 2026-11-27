// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The application manager's loops: AppMan::Run installs the RenderWare and EA assert and message
/// callbacks, starts the execution manager and runs the main loop on the calling thread (module
/// switches through loads on the load thread, background loads, module updates), while the render
/// thread runs RenderLoop; ExecutionMan's thread entry points call back into AppMan.
///
/// The asserts and print macros pass __LINE__ and the binary has those numbers: the #line
/// directives put them on their lines of the original file.

#include "appman.h"

#include "eaassert/eaassert.h"
#include "eathread/eathread.h"
#include "juicecore/juicecore.h"
#include "renderengine/device.h"
#include "rw/core/debug/debug.h"
#include "rw/core/timer/detail/inlines.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/print.h"
#include "xcore/impl/thread.h"
#include "xcore/impl/xallocator.h"
#if defined(SK8_PC)
#include "scaffold/singletons/thexallocator.h"
#include <stdio.h>
#include <stdlib.h>
#endif

#include <xtl.h>

#if defined(SK8_PC)
// RE_PC_HITCH (renderengine_pc re_pc_perf.cpp, docs/perf_profile.md): the main thread's update times for the
// frame-time hitch log. HitchClock is 0 while the log is off.
namespace re_pc
{
unsigned long long HitchClock();
void HitchMainUpdate(unsigned long long ns);
}
#endif

AppMan *AppMan::sTheAppMan;

/// The memory system's singleton (the assert callbacks check its heaps). Global, not in the unnamed
/// namespace: scaffoldxallocator.cpp declares the same typedef and both are in the scaffold_lib
/// bulk build.
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

namespace {

/// How long Juice waits for a registered thread to report activity before it reports a hang (ms).
enum { kHangTimeout = 120000 };

/**
  \brief RenderWare's message callback for named channels: prints the message on RwMESSAGE.
  \param channelname  The RenderWare channel (not used).
  \param file         Where the message comes from (not used).
  \param line         Its line (not used).
  \param format       printf format of the message; nothing is printed when NULL.
  \param args         The format's arguments.
*/
#line 20
// 0x83733F78
void RwDebugMessageCallback(const char *channelname, const char *file, unsigned int line, const char *format, va_list args)
{
    if (format != NULL)
    {
        XCORE_PRINTV("RwMESSAGE", format, args);
        XCORE_PRINT("RwMESSAGE", "\n");
    }
}

/**
  \brief RenderWare's message callback for channel objects: prints the message on RwMESSAGE.
  \param channel  The RenderWare channel (not used).
  \param file     Where the message comes from (not used).
  \param line     Its line (not used).
  \param format   printf format of the message; nothing is printed when NULL.
  \param args     The format's arguments.
*/
#line 29
// 0x83733FF8
void RwDebugMessageChannelCallback(rw::core::debug::Channel *channel, const char *file, unsigned int line, const char *format, va_list args)
{
    if (format != NULL)
    {
        XCORE_PRINTV("RwMESSAGE", format, args);
        XCORE_PRINT("RwMESSAGE", "\n");
    }
}

/**
  \brief RenderWare's assert callback: prints the failed assert on RwASSERT, flushes the output
         and validates the heaps (a corrupted heap is a common cause).
  \param condition  The asserted expression.
  \param file       Source file of the assert.
  \param function   Function of the assert.
  \param line       Line of the assert.
  \param format     printf format of the assert's message, or NULL.
  \param argList    The format's arguments.
  \param flags      rw::core::debug::AssertFlags (not used).
  \return           true: the caller breaks into the debugger.
*/
#line 41
// 0x83740068
bool RwDebugPrintAssertCallback(const char *condition, const char *file, const char *function, unsigned int line, const char *format, va_list argList, unsigned int flags)
{
    XCORE_PRINT("RwASSERT", "\nAssert condition = %s", condition);
    XCORE_PRINT("RwASSERT", "\nAssert file = %s", file);
    XCORE_PRINT("RwASSERT", "\nAssert line = %d", line);
    XCORE_PRINT("RwASSERT", "\nAssert function = %s", function);
    if (format != NULL)
    {
        XCORE_PRINT("RwASSERT", "\nAssert message = ");
        XCORE_PRINTV("RwASSERT", format, argList);
    }

    xcore::GetPrintManager()->Flush();

    TheXAllocator::Get().ValidateHeaps();
    return true;
}

/**
  \brief EAAssert's failure callback: prints the failed assert on EAASSERT, flushes the output
         and validates the heaps.
  \param expr      The asserted expression.
  \param filename  Source file of the assert.
  \param line      Line of the assert.
  \param function  Function of the assert.
  \param msg       printf format of the assert's message, or NULL.
  \param args      The format's arguments.
  \return          true: the caller breaks into the debugger.
*/
#line 72
// 0x837401D8
bool EAAssertFailure(const char *expr, const char *filename, int line, const char *function, const char *msg, va_list args)
{
    XCORE_PRINT("EAASSERT", "\nAssert expr = %s", expr);
    XCORE_PRINT("EAASSERT", "\nAssert file = %s", filename);
    XCORE_PRINT("EAASSERT", "\nAssert line = %d", line);
    XCORE_PRINT("EAASSERT", "\nAssert function = %s", function);
    if (msg != NULL)
    {
        XCORE_PRINT("EAASSERT", "\nAssert message = ");
        XCORE_PRINTV("EAASSERT", msg, args);
    }

    xcore::GetPrintManager()->Flush();

    TheXAllocator::Get().ValidateHeaps();
    return true;
}

} // namespace

/**
  \brief Makes this the application manager: no module, nothing loading, all ticks and flags
         cleared. The execution manager and the timer rate are set by Run.
*/
// 0x8373AA48
AppMan::AppMan()
    : mActiveModule(NULL)
    , mLoadingModule(NULL)
    , mTimerTick(0)
    , mUpdateTick(0)
    , mRenderTick(0)
    , mpBackgroundLoadFunction(NULL)
    , mpBackgroundLoadCallback(NULL)
    , mpBackgroundLoadContext(NULL)
    , mLoadState(kLoadIdle)
    , mIsRenderEnding(0)
    , mIsFileError(0)
    , mRequestExitGame(0)
{
#line 117
    XCORE_ASSERT(sTheAppMan==0);
    sTheAppMan = this;
}

// 0x83734078
AppMan::~AppMan()
{
#line 123
    XCORE_ASSERT(sTheAppMan != 0);
    sTheAppMan = NULL;
}

/**
  \brief Runs the application: sets the 60 Hz timer rate, registers the debug callbacks, starts
         the execution manager, the application (Init) and the render thread, runs the main loop
         until it ends, then stops the timer thread and shuts the application down (Purge).
  \param ex  The platform's execution manager.
  \param ac  Number of command line arguments.
  \param av  The command line arguments.
  \return    0.
*/
// 0x837446C0
int AppMan::Run(ExecutionMan *ex, int ac, char **av)
{
    mTimerPeriod = 1.0f / 60.0f;
    mTimerHz = 60;

    Juice::JuiceHook::Instance()->ThreadMonitor();
    Juice::JuiceHook::Instance()->SetHangTimeout(kHangTimeout);

    rw::core::debug::SetDebugMessageFunction(RwDebugMessageCallback);
    rw::core::debug::SetDebugMessageChannelFunction(RwDebugMessageChannelCallback);
    rw::core::debug::SetDebugPrintAssertFunction(RwDebugPrintAssertCallback);
    EA::Assert::SetFailureCallback(EAAssertFailure);

    mExecutionMan = ex;
    mExecutionMan->Init(mTimerHz);
    Init(ac, av);
    mExecutionMan->InitRenderThread();

    MainLoop();

    xcore::ConsolePrintFunction("PurgeTimerThread\n");
    mExecutionMan->PurgeTimerThread();
    xcore::ConsolePrintFunction("Done PurgeTimerThread\n");
    Purge();
    return 0;
}

/**
  \brief The main (simulation) thread's loop. Each pass updates the execution manager, steps the
         load state machine (switch to a loaded module, run a background load, or end the active
         module for kLoadEnd) and updates the active module. Returns when kLoadEnd has ended the
         last module, or when a game exit was requested, the application allows it and the render
         thread has finished.
*/
// 0x83742E88
void AppMan::MainLoop()
{
    Flush();

    void *threadId = mExecutionMan->GetCurrentThreadId();
    int gameID = Juice::JuiceHook::Instance()->ThreadGameRegister((unsigned int)threadId);
    Juice::JuiceHook::Instance()->SetThreadName((unsigned int)threadId, "Simulation_Thread");

    for (;;)
    {
        mExecutionMan->Update();

        if (!IsRequestingGameExit() || !CanExit())
        {
            // Juice's hang detection: report activity whenever an update has been done.
            static EA::Thread::AtomicInt<unsigned int> lastTick(0);
            if (mUpdateTick != lastTick)
            {
                lastTick = mUpdateTick;
                Juice::JuiceHook::Instance()->GameActivityEvent(gameID);
            }

            switch (mLoadState)
            {
                case kLoadModuleActive:
                    if (mExecutionMan->IsLoadDone())
                    {
                        mLoadState = kLoadModuleFinished;
                    }
                    break;

                case kLoadModuleFinished:
                    // Switch to the loaded module once the active one lets go of the focus.
                    mMutex.Lock();
                    if (mActiveModule != NULL && mActiveModule->LoseFocus())
                    {
                        mActiveModule->Purge();
                        delete mActiveModule;
                        mActiveModule = NULL;
                    }

                    if (mActiveModule == NULL)
                    {
                        mActiveModule = mLoadingModule;
                        mLoadingModule = NULL;
                        mActiveModule->GainFocus();
                        Flush();
                        mLoadState = kLoadIdle;
                    }
                    mMutex.Unlock();
                    break;

                case kLoadBackgroundActive:
                    if (mExecutionMan->IsLoadDone())
                    {
                        mLoadState = kLoadBackgroundFinished;
                    }
                    break;

                case kLoadBackgroundFinished:
                    if (mpBackgroundLoadCallback != NULL)
                    {
                        mpBackgroundLoadCallback(mpBackgroundLoadContext);
                    }
                    mpBackgroundLoadFunction = NULL;
                    mpBackgroundLoadCallback = NULL;
                    mpBackgroundLoadContext = NULL;
                    mLoadState = kLoadIdle;
                    break;

                case kLoadEnd:
                    // End the active module; the loop is over once there is none.
                    mMutex.Lock();
                    if (mActiveModule != NULL)
                    {
                        if (!mActiveModule->LoseFocus())
                        {
                            mMutex.Unlock();
                            break;
                        }
                        mActiveModule->Purge();
                        delete mActiveModule;
                        mActiveModule = NULL;
                    }
                    mMutex.Unlock();
                    return;

                case kLoadIdle:
                    // Start loading the next module, otherwise a requested background load.
                    if (mLoadingModule != NULL && mExecutionMan->IsLoadDone())
                    {
                        mExecutionMan->Load(LoadModuleFunction, mLoadingModule);
                        mLoadState = kLoadModuleActive;
                    }
                    else if (mpBackgroundLoadFunction != NULL && mExecutionMan->IsLoadDone())
                    {
                        mExecutionMan->Load(mpBackgroundLoadFunction, mpBackgroundLoadContext);
                        mLoadState = kLoadBackgroundActive;
                    }
                    break;
            }

            if (mActiveModule != NULL)
            {
                // A module that is not thread safe runs under the mutex (the render thread
                // renders it under the same mutex).
                bool threadSafe = mActiveModule->IsThreadSafe();
                if (!threadSafe)
                {
                    mMutex.Lock();
                }

                Profile::Manager::BeginFrame();
#if defined(SK8_PC)
                const unsigned __int64 hitchStart = re_pc::HitchClock();
#endif
                bool updated = mActiveModule->PreUpdate(PreUpdate());
                if (updated)
                {
                    mActiveModule->Update();
                    ++mUpdateTick;
#if defined(SK8_PC)
                    if (hitchStart != 0)
                    {
                        re_pc::HitchMainUpdate(re_pc::HitchClock() - hitchStart);
                    }
#endif
                }
                else
                {
                    mExecutionMan->Wait();
                }
                Profile::Manager::EndFrame(updated ? mActiveModule->GetAnalyzer() : NULL);

                if (!threadSafe)
                {
                    mMutex.Unlock();
                }
            }
            else if (!PreUpdate())
            {
                mExecutionMan->Wait();
            }
        }
        else if (CanExit())
        {
            // Exit requested and allowed: leave once the render thread has ended.
            if (IsRenderDoneEnding())
            {
                EA::Thread::ThreadSleep(1000);
                return;
            }
#if defined(SK8_PC)
            // The console spins and prints every pass; on PC that wrote ~300 MB of log in the exit
            // watchdog's 15 s when the render thread was stuck: print once, yield between checks.
            static bool printed = false;
            if (!printed)
            {
                printed = true;
                xcore::ConsolePrintFunction("Waiting for IsRenderDoneEnding to go false (Render thread sets this)\n");
            }
            EA::Thread::ThreadSleep(1);
#else
            xcore::ConsolePrintFunction("Waiting for IsRenderDoneEnding to go false (Render thread sets this)\n");
#endif
        }
        else
        {
            xcore::ConsolePrintFunction("Waiting for CanExit() to return true (memory card access?)\n");
        }
    }
}

/// Asks the main loop and the render thread to end (the main loop returns once CanExit allows it).
// 0x8373ABC0
void AppMan::RequestExitGame()
{
    xcore::ConsolePrintFunction("Appman Call: RequestExitGame\n");
    mRequestExitGame = 1;
    mIsRenderEnding = 1;
}

/// The longest frame time passed to the module's Render (s); longer frames are rendered as this.
static cVarFloatRef kMaxDtBeforeRenderDrop("AppMan", "kMaxDtBeforeRenderDrop", "Max dT before dropping Render", 1.9f, 0.0f, 10.0f, NULL);

#if defined(SK8_PC)
// SK8_MEMCAT_LOG=<seconds>: every <seconds> the xcore heaps' allocated bytes and the memory categories
// whose allocated bytes grew most since the last report (leak hunting).
static void Sk8PcMemCategoryLog()
{
    static const int every = getenv("SK8_MEMCAT_LOG") != NULL ? atoi(getenv("SK8_MEMCAT_LOG")) : 0;
    if (every <= 0)
        return;
    static DWORD last = GetTickCount();
    if (GetTickCount() - last < static_cast<DWORD>(every) * 1000u)
        return;
    last = GetTickCount();
    xcore::XAllocator &xa = TheXAllocator::Get();
    for (unsigned int h = 0; h < xa.GetNumHeaps(); ++h)
    {
        const xcore::tHeapInfo *hi = xa.GetHeapInfo(h);
        if (hi != NULL)
            printf("[memcat] heap %u %s: %u of %u KB, %u allocs %u frees\n", h, hi->mName, hi->mAllocSize >> 10, hi->mHeapSize >> 10,
                   hi->mNumAllocs, hi->mNumFrees);
    }
    static unsigned int prev[512];
    struct Row { int grow; unsigned int id; };
    Row rows[512];
    unsigned int n = 0;
    for (unsigned int c = 0; c < xa.GetNumCategories() && c < 512; ++c)
    {
        const xcore::tCategoryInfo *ci = xa.GetCategoryInfo(c);
        if (ci == NULL)
            continue;
        const unsigned int now = ci->mMemStats[0].mAllocSize + ci->mMemStats[1].mAllocSize + ci->mMemStatsSmallBlock.mAllocSize;
        rows[n].grow = static_cast<int>(now - prev[c]);
        rows[n].id = c;
        prev[c] = now;
        ++n;
    }
    for (unsigned int k = 0; k < 8; ++k)
    {
        unsigned int best = n;
        for (unsigned int i = 0; i < n; ++i)
            if (rows[i].grow > 0 && (best == n || rows[i].grow > rows[best].grow))
                best = i;
        if (best == n)
            break;
        const xcore::tCategoryInfo *ci = xa.GetCategoryInfo(rows[best].id);
        printf("[memcat]   +%d bytes  %s (now %u)\n", rows[best].grow, ci->mName != NULL ? ci->mName : "?", prev[rows[best].id]);
        rows[best].grow = 0;
    }
    fflush(stdout);
}
#endif

/**
  \brief The render thread's loop: renders the active module each pass (under the mutex, owning
         the D3D device) with the time since the previous pass, until mIsRenderEnding is set;
         then stops the render engine and clears mIsRenderEnding, which tells the main loop the
         render thread is done.
*/
// 0x83743470
void AppMan::RenderLoop()
{
    void *threadId = mExecutionMan->GetCurrentThreadId();
    int gameID = Juice::JuiceHook::Instance()->ThreadGameRegister((unsigned int)threadId);
    Juice::JuiceHook::Instance()->SetThreadName((unsigned int)threadId, "Presentation_Thread");

    xcore::StopWatch stopWatch(rw::core::timer::Stopwatch::UnitsSeconds);

    while (mIsRenderEnding != 1)
    {
        Juice::JuiceHook::Instance()->GameActivityEvent(gameID);

        float dt = stopWatch.GetElapsedTimeFloat();
        stopWatch.Restart();
        if (dt >= kMaxDtBeforeRenderDrop)
        {
            dt = kMaxDtBeforeRenderDrop;
        }

        mMutex.Lock();
        if (mActiveModule != NULL)
        {
            Profile::Manager::BeginFrame();

            D3DDevice *device = renderengine::Device::GetD3DDevice();
#line 483
            XCORE_ASSERT(device);
            device->AcquireThreadOwnership();

            mActiveModule->Render(dt);
            ++mRenderTick;
#if defined(SK8_PC)
            Sk8PcMemCategoryLog();
#endif

            device = renderengine::Device::GetD3DDevice();
#line 498
            XCORE_ASSERT(device);
            device->ReleaseThreadOwnership();

            Profile::Manager::EndFrame(mActiveModule->GetRenderAnalyzer());
        }
        mMutex.Unlock();
    }

    xcore::ConsolePrintFunction("calling renderengine::Device::Stop\n");
    renderengine::Device::Stop();
    xcore::ConsolePrintFunction("Done calling renderengine::Device::Stop\n");

    mIsRenderEnding = 0;
}

/// The timer thread's tick: counts it, runs the application's TimerCallback and wakes the main loop.
// 0x837340F0
void AppMan::TimerFunction()
{
    ++mTimerTick;
    TimerCallback();
    mExecutionMan->Update();
    mExecutionMan->Wakeup();
}

/// The load thread's function for a module switch: loads the module.
// 0x83734160
void AppMan::LoadModuleFunction(void *pLoadModule)
{
#line 533
    XCORE_ASSERT(pLoadModule);
    static_cast<AppModule *>(pLoadModule)->Load();
}

// 0x837341C0
ExecutionMan::ExecutionMan()
{
}

/// The timer thread's entry into the application manager.
// 0x837341D0
void ExecutionMan::TimerFunction()
{
    AppMan::GetAppMan()->TimerFunction();
}

/// The render thread's entry into the application manager.
// 0x83743778
void ExecutionMan::RenderFunction()
{
    AppMan::GetAppMan()->RenderLoop();
}

/// The application manager's execution manager.
// 0x83734278
ExecutionMan *ExecutionMan::GetTheExecutionMan()
{
    return AppMan::GetAppMan()->mExecutionMan;
}
