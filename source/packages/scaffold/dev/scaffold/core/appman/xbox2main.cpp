// (c) Electronic Arts. All Rights Reserved.
/// \file
/// XBox2ExecutionMan, the Xbox 360 execution manager (timer, render and load threads), and the
/// program entry point: main sets up printing, the allocator and the RenderWare debug and file
/// system managers, then runs AppMan on an XBox2ExecutionMan.
///
/// The asserts pass __LINE__ and the binary has those numbers: the #line directives put them on
/// their lines of the original file.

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

#include <xtl.h>

enum
{
    kTimerUnitsPerSecond = 10000000,    ///< Waitable timer units (100 ns) per second.
    kNumFrameSamples = 60               ///< Frames the timer thread averages the frame time over.
};

/// Xbox 360 execution manager: a timer thread (waitable timer, measured frame times) wakes the
/// main loop TimerHz times a second, a render thread runs AppMan::RenderLoop and a load thread
/// runs Load() requests in the background.
class XBox2ExecutionMan : public ExecutionMan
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
    __int64 SystematicErrorBuffer[60];
    __int64 FrameTimeBuffer[60];
    __int64 FrameTime;
    __int64 BufferIndex;

public:
    XBox2ExecutionMan();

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

    virtual void *GetCurrentThreadId();

    virtual void *GetMainThreadId();

    virtual void *GetRenderThreadId();

    virtual void *GetLoadThreadId();

private:
    static int loadThread(void *context);

    static int timerThread(void *context);

    static int renderThread(void *context);
};

#line 29

// Exit and the four thread id getters were defined inline in the class body in the original file
// (their PDB lines 34 and 44-47 lie inside it, and Exit's literals are pooled like those of every
// inline function): they are inline here too.

/**
  \brief Not implemented on Xbox 360: asserts.
*/
// 0x837358A8
inline void XBox2ExecutionMan::Exit()
{
#line 34
    XCORE_ASSERT_MSG(false, "Not Implemented\n");
}

/**
  \brief The calling thread's id.
  \return  EA::Thread id of the calling thread.
*/
// 0x837358F0
inline void *XBox2ExecutionMan::GetCurrentThreadId()
{
    return EA::Thread::GetThreadId();
}

/**
  \brief The id of the thread that called Init (the main loop's thread).
  \return  EA::Thread id of the main thread.
*/
// 0x837358F8
inline void *XBox2ExecutionMan::GetMainThreadId()
{
    return MainThreadId;
}

/**
  \brief The id of the render thread.
  \return  EA::Thread id of the render thread.
*/
// 0x83735900
inline void *XBox2ExecutionMan::GetRenderThreadId()
{
    return RenderThread.GetId();
}

/**
  \brief The id of the load thread.
  \return  EA::Thread id of the load thread.
*/
// 0x83735908
inline void *XBox2ExecutionMan::GetLoadThreadId()
{
    return LoadThread.GetId();
}

/**
  \brief An execution manager whose threads are not started yet (Init starts them); its stopwatch
         counts microseconds.
*/
// 0x83735830
XBox2ExecutionMan::XBox2ExecutionMan()
    : mStopWatch(rw::core::timer::Stopwatch::UnitsMicroseconds)
{
}

/**
  \brief Starts the execution manager on the main thread: creates the wait and load events and the
         waitable timer, starts the load and timer threads, clears the frame statistics and arms
         the timer for the first period.
  \param timerHz  How many times a second the timer thread runs the main loop's timer function.
*/
#line 90
// 0x83740AE8
void XBox2ExecutionMan::Init(int timerHz)
{
    MainThreadId = EA::Thread::GetThreadId();
    EA::Thread::SetThreadPriority(EA::Thread::kThreadPriorityDefault);

    // Wait sleeps on WaitEvent until Wakeup signals it.
    WaitEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
    XCORE_ASSERT(WaitEvent);

    mpLoadFunction = NULL;
    mpLoadUserContext = NULL;
    IsLoadEnding = false;
    LoadEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
    XCORE_ASSERT(LoadEvent);

    TimerHandle = CreateWaitableTimer(NULL, TRUE, NULL);
    XCORE_ASSERT(TimerHandle);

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

    TimerHz = timerHz;
    IsTimerEnding = false;
    BufferIndex = 0;
    TimerPeriod = kTimerUnitsPerSecond / timerHz;
    // A negative due time is relative to now.
    TimerDueTime.QuadPart = -TimerPeriod;
    for (int i = 0; i < kNumFrameSamples; ++i)
    {
        SystematicErrorBuffer[i] = 0;
        FrameTimeBuffer[i] = 0;
    }
    SystematicError = 0;

    mStopWatch.Start();
    RequestedPeriod = TimerPeriod;
    SetWaitableTimer(TimerHandle, &TimerDueTime, 0, NULL, NULL, FALSE);
}

/**
  \brief Hands the D3D device over to a new render thread, which runs AppMan::RenderLoop on
         hardware thread 2.
*/
#line 140
// 0x83744878
void XBox2ExecutionMan::InitRenderThread()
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
#line 157
// 0x83735968
void XBox2ExecutionMan::PurgeRenderThread()
{
    // renderThread sets HasRenderEnded when RenderLoop returns.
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
// 0x837359F0
void XBox2ExecutionMan::PurgeTimerThread()
{
    // The timer thread clears IsTimerEnding when it leaves its loop.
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
// 0x83735A50
void XBox2ExecutionMan::Purge()
{
    CloseHandle(TimerHandle);
    TimerHandle = NULL;

    // The load thread wakes up, sees IsLoadEnding, clears it and ends.
    IsLoadEnding = true;
    SetEvent(LoadEvent);
    while (IsLoadEnding)
    {
        Wait();
    }

    CloseHandle(WaitEvent);
    WaitEvent = NULL;
    CloseHandle(LoadEvent);
    LoadEvent = NULL;
}

/**
  \brief Sleeps until another thread calls Wakeup.
*/
// 0x83735AE8
void XBox2ExecutionMan::Wait()
{
    DWORD ret = WaitForSingleObject(WaitEvent, INFINITE);
#line 205
    XCORE_ASSERT(ret == WAIT_OBJECT_0);
}

/**
  \brief Wakes up the thread sleeping in Wait.
*/
// 0x83735B30
void XBox2ExecutionMan::Wakeup()
{
    SetEvent(WaitEvent);
}

/**
  \brief Sets the timer frequency; the timer thread uses the new period from its next wakeup on.
  \param timerHz  How many times a second the timer thread runs the main loop's timer function.
*/
// 0x83735B38
void XBox2ExecutionMan::SetTimerHz(int timerHz)
{
    TimerHz = timerHz;
    TimerPeriod = kTimerUnitsPerSecond / timerHz;
}

/**
  \brief The timer frequency.
  \return  How many times a second the timer thread runs the main loop's timer function.
*/
// 0x83735B58
int XBox2ExecutionMan::GetTimerHz()
{
    return TimerHz;
}

/**
  \brief The timer thread (hardware thread 5): paces the main loop.
  \param context  The XBox2ExecutionMan.
  \return         0.
*/
#line 224
// 0x8373B8C0
int XBox2ExecutionMan::timerThread(void *context)
{
    XBox2ExecutionMan *thisPtr = static_cast<XBox2ExecutionMan *>(context);
    EA::Thread::SetThreadPriority(EA::Thread::kThreadPriorityDefault + 2);
    XSetThreadProcessor(GetCurrentThread(), 5);

    // Each period: wait for the timer, measure the frame that has just ended, run the main loop's
    // timer function and re-arm the timer. The timer is set to TimerPeriod minus the average
    // error of the last kNumFrameSamples frames (measured length minus the period asked for), so
    // that the frames last TimerPeriod on average.
    for (;;)
    {
        DWORD ret = WaitForSingleObject(thisPtr->TimerHandle, INFINITE);
        XCORE_ASSERT_MSG(ret == WAIT_OBJECT_0, "WaitForSingleObject failed\n");

        // The stopwatch counts microseconds; the timer works in 100 ns units.
        __int64 frameTime = thisPtr->mStopWatch.GetElapsedTime() * 10;
        thisPtr->mStopWatch.Restart();

        thisPtr->SystematicErrorBuffer[thisPtr->BufferIndex] = frameTime - thisPtr->RequestedPeriod;
        thisPtr->FrameTimeBuffer[thisPtr->BufferIndex] = frameTime;

        thisPtr->SystematicError = 0;
        thisPtr->FrameTime = 0;
        for (int i = 0; i < kNumFrameSamples; ++i)
        {
            thisPtr->SystematicError += thisPtr->SystematicErrorBuffer[i];
            thisPtr->FrameTime += thisPtr->FrameTimeBuffer[i];
        }
        thisPtr->SystematicError /= kNumFrameSamples;
        thisPtr->FrameTime /= kNumFrameSamples;
        if (++thisPtr->BufferIndex >= kNumFrameSamples)
        {
            thisPtr->BufferIndex = 0;
        }

        thisPtr->RequestedPeriod = thisPtr->TimerPeriod - thisPtr->SystematicError;

        if (thisPtr->IsTimerEnding)
        {
            break;
        }
        thisPtr->TimerFunction();

        thisPtr->TimerDueTime.QuadPart = -thisPtr->RequestedPeriod;
        SetWaitableTimer(thisPtr->TimerHandle, &thisPtr->TimerDueTime, 0, NULL, NULL, FALSE);
    }

    // Tell PurgeTimerThread that the thread has ended.
    thisPtr->IsTimerEnding = false;
    thisPtr->Wakeup();
    return 0;
}

/**
  \brief The load thread: runs each function Load hands over, until Purge ends it.
  \param context  The XBox2ExecutionMan.
  \return         0.
*/
#line 281
// 0x83735B60
int XBox2ExecutionMan::loadThread(void *context)
{
    XBox2ExecutionMan *thisPtr = static_cast<XBox2ExecutionMan *>(context);
    EA::Thread::SetThreadPriority(EA::Thread::kThreadPriorityDefault);

    // Purge and Load signal LoadEvent. Purge sets IsLoadEnding: the thread clears it, wakes the
    // main thread up and ends. Load sets mpLoadFunction: the thread runs it, clears it (which is
    // what IsLoadDone tests) and wakes the main thread up, which may be waiting in Wait for the
    // load to finish.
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
  \param context  The XBox2ExecutionMan.
  \return         0.
*/
// 0x83743858
int XBox2ExecutionMan::renderThread(void *context)
{
    XBox2ExecutionMan *thisPtr = static_cast<XBox2ExecutionMan *>(context);
    thisPtr->RenderFunction();
    thisPtr->HasRenderEnded = true;
    return 0;
}

/**
  \brief Nothing to do each frame on Xbox 360.
*/
// 0x83735C30
void XBox2ExecutionMan::Update()
{
}

/**
  \brief Runs a function on the load thread; the previous load must have finished.
  \param pLoadFunction  The function to run.
  \param pUserContext   Its argument.
*/
#line 332
// 0x83735C38
void XBox2ExecutionMan::Load(void (*pLoadFunction)(void *), void *pUserContext)
{
    XCORE_ASSERT_MSG(IsLoadDone(), "Cannot Load until current Load is finished!");
    mpLoadFunction = pLoadFunction;
    mpLoadUserContext = pUserContext;
    SetEvent(LoadEvent);
}

/**
  \brief Whether the load thread has finished the last Load.
  \return  true when no load function is pending or running.
*/
// 0x83735CA8
bool XBox2ExecutionMan::IsLoadDone()
{
    return mpLoadFunction == NULL;
}

/**
  \brief Sets up the systems the application needs before AppMan runs: the default print manager,
         the XAllocator as the default allocator, the RenderWare debug manager, and the RenderWare
         file system (6 search locations of up to 256 characters, device threads named rwfilesys
         on hardware thread 5, the DVD as current directory and search path).
*/
#line 346
// 0x83741F20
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
#line 370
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
// 0x83735CB8
static void systemShutdown()
{
    rw::core::filesys::Manager::DestroyInstance();
    rw::core::debug::Manager::DestroyInstance();
}

/**
  \brief Program entry point: runs the application on an XBox2ExecutionMan.
  \param ac  Number of command line arguments.
  \param av  The command line arguments.
  \return    0.
*/
// 0x83744928
int main(int ac, char **av)
{
    systemInit();

    XBox2ExecutionMan ex;
    AppMan::GetAppMan()->Run(&ex, ac, av);

    systemShutdown();
    return 0;
}
