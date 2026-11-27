// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The application manager: AppMan runs the active AppModule, switches modules through background
/// loads and keeps the update and render ticks; ExecutionMan is its platform threading side.
///
/// The classes are in the order of the original header (ExecutionMan, AppModule, QueryModule,
/// AppMan; the binary's line numbers): AppMan's inline members call ExecutionMan's. Three AppMan
/// members assert with __LINE__ and the binary has those numbers: #line directives put them on
/// their lines of the original file.

#ifndef SCAFFOLD_CORE_APPMAN_APPMAN_H
#define SCAFFOLD_CORE_APPMAN_APPMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread_atomic.h"
#include "eathread/eathread_mutex.h"
#include "xcore/impl/assert.h"

namespace Profile {

class Analyzer;

} // namespace Profile

/// The platform side of the application: the main, render, timer and load threads, the main loop
/// wakeups and the timer rate (implemented per platform).
class ExecutionMan
{
    typedef void (*LoadFunction)(void *);

public:
    ExecutionMan();

    // 0x837339F0
    virtual ~ExecutionMan()
    {
    }

    virtual void Init(int) = 0;

    virtual void InitRenderThread() = 0;

    virtual void PurgeRenderThread() = 0;

    virtual void PurgeTimerThread() = 0;

    virtual void Purge() = 0;

    virtual void Wait() = 0;

    virtual void Wakeup() = 0;

    virtual void Exit() = 0;

    virtual void *GetCurrentThreadId() = 0;

    virtual void *GetMainThreadId() = 0;

    virtual void *GetRenderThreadId() = 0;

    virtual void *GetLoadThreadId() = 0;

    virtual void SetTimerHz(int) = 0;

    virtual int GetTimerHz() = 0;

    virtual void Load(void (*)(void *), void *) = 0;

    virtual bool IsLoadDone() = 0;

    virtual void Update() = 0;

protected:
    void TimerFunction();

    void RenderFunction();

    static ExecutionMan *GetTheExecutionMan();
};

/// One mode of the application (boot flow, front end, game, ...): loaded, given and relieved of
/// the focus, updated and rendered by AppMan. GetType returns the module class's MODULE_TYPE.
class AppModule
{
public:
    // 0x82BE8C10
    AppModule()
    {
    }

    // 0x82BE8C28
    virtual ~AppModule()
    {
    }

    virtual int GetType() const = 0;

    // 0x82BE8C40
    virtual void Load()
    {
    }

    // 0x82BE8C48
    virtual void Purge()
    {
    }

    // 0x82BE8C50
    virtual void GainFocus()
    {
    }

    // 0x82BE8C58
    virtual bool LoseFocus()
    {
        return true;
    }

    // 0x82BE8C68
    virtual bool PreUpdate(bool bAppUpdate)
    {
        return bAppUpdate;
    }

    // 0x82BE8C78
    virtual void Update()
    {
    }

    // 0x82BE8C80
    virtual bool Render(float dT)
    {
        return true;
    }

    // 0x82BE8C90
    virtual bool IsThreadSafe() const
    {
        return false;
    }

    // 0x82BE8CA0
    virtual Profile::Analyzer *GetAnalyzer()
    {
        return NULL;
    }

    // 0x82BE8CB0
    virtual Profile::Analyzer *GetRenderAnalyzer()
    {
        return NULL;
    }

    // 0x82BE8CC0
    virtual Profile::Analyzer *GetLoadingAnalyzer()
    {
        return NULL;
    }
};

/**
  \brief module as a T when it is one (its GetType is T::MODULE_TYPE).
  \return The module, or NULL when module is NULL or another kind of module.
*/
// 0x82ACDD98: QueryModule<Sk8::GameModule>
// 0x82C2AD30: QueryModule<Sk8::BootFlowModule>
// 0x82C2F8B0: QueryModule<Sk8::DebugFE>
template <typename T>
inline T *QueryModule(AppModule *module)
{
    if (module != NULL && module->GetType() == T::MODULE_TYPE)
    {
        return static_cast<T *>(module);
    }
    return NULL;
}

/// The application manager: runs the active AppModule on the main and render threads, switches
/// to the next module through a load on the load thread, runs background loads, and counts the
/// update and render ticks. One instance (sTheAppMan).
class AppMan
{
    // ExecutionMan's thread entry points run the private TimerFunction and RenderLoop and read
    // mExecutionMan (appman.cpp).
    friend class ExecutionMan;

    typedef void (*BackgroundLoadFunction)(void *);
    typedef void (*BackgroundLoadCallback)(void *);
public:
    enum eLoadState
    {
        kLoadIdle = 0,
        kLoadModuleActive = 1,
        kLoadModuleFinished = 2,
        kLoadBackgroundActive = 3,
        kLoadBackgroundFinished = 4,
        kLoadEnd = 5,
    };

private:
    static AppMan *sTheAppMan;
    AppModule *mActiveModule;
    AppModule *mLoadingModule;
    ExecutionMan *mExecutionMan;
    EA::Thread::Mutex mMutex;
    int mTimerHz;
    float mTimerPeriod;
    int mTimerTick;
    EA::Thread::AtomicInt<unsigned int> mUpdateTick;
    EA::Thread::AtomicInt<unsigned int> mRenderTick;
    void (*mpBackgroundLoadFunction)(void *);
    void (*mpBackgroundLoadCallback)(void *);
    void *mpBackgroundLoadContext;
    volatile AppMan::eLoadState mLoadState;
    EA::Thread::AtomicInt<unsigned int> mIsRenderEnding;
    EA::Thread::AtomicInt<unsigned int> mIsFileError;
    EA::Thread::AtomicInt<unsigned int> mRequestExitGame;

public:
    AppMan();

    virtual ~AppMan();

    int Run(ExecutionMan *ex, int ac, char **av);

    /// Makes nextmodule the module to load and switch to; the previous one must have finished.
    // 0x82BE8D30
    void SetNextModule(AppModule *nextmodule)
#line 169
    {
        XCORE_ASSERT_MSG(mLoadingModule == NULL, "The currently loading module hasn't finished yet!");
        mLoadingModule = nextmodule;
    }

    // 0x82BE8D98
    AppModule *GetNextModule()
    {
        return mLoadingModule;
    }

    /// Whether a module is waiting to be switched to or the load thread is still busy.
    // 0x82BE8DA8
    bool IsLoading() const
    {
        return mLoadingModule != NULL || !mExecutionMan->IsLoadDone();
    }

    // 0x82AC6ED0
    AppModule *GetActiveModule()
    {
        return mActiveModule;
    }

    // 0x82CBCA70
    void WakeUp()
    {
        mExecutionMan->Wakeup();
    }

    void RequestExitGame();

    void *GetCurrentThreadId();

    // 0x82CBCA90
    void *GetMainThreadId()
    {
        return mExecutionMan->GetMainThreadId();
    }

    // 0x82EB6770
    void *GetRenderThreadId()
    {
        return mExecutionMan->GetRenderThreadId();
    }

    void *GetLoadThreadId();

    // 0x82CBCAB0
    void SetTimerHz(int hz)
    {
        mExecutionMan->SetTimerHz(hz);
    }

    int GetTimerHz() const;

    // 0x82BF2BC8
    bool IsRequestingGameExit() const
    {
        return mRequestExitGame == 1;
    }

    // 0x8373A938
    bool IsRenderDoneEnding() const
    {
        return mIsRenderEnding == 0;
    }

    // 0x838367A0
    bool IsFileError() const
    {
        return mIsFileError == 1;
    }

    void SetIsFileError(bool);

    /**
      \brief Starts pLoadFunction(pLoadContext) on the load thread; pLoadCallback(pLoadContext)
             follows when it has finished. The previous background load must have finished.
    */
    // 0x82BE8E18
    void StartBackgroundLoad(void (*pLoadFunction)(void *), void (*pLoadCallback)(void *), void *pLoadContext)
#line 224
    {
        XCORE_ASSERT_MSG(mpBackgroundLoadFunction == NULL, "The current background load hasn't finished yet!");
        mpBackgroundLoadFunction = pLoadFunction;
        mpBackgroundLoadCallback = pLoadCallback;
        mpBackgroundLoadContext = pLoadContext;
    }

    virtual void SystemEvent(unsigned __int64, unsigned __int64) = 0;

    // 0x83733A48
#line 233
    static AppMan *GetAppMan() { XCORE_ASSERT(sTheAppMan); return sTheAppMan; }

    virtual bool CanExit() = 0;

protected:
    virtual void Init(int, char **) = 0;

    virtual void Purge() = 0;

    virtual int Flush() = 0;

    virtual bool PreUpdate() = 0;

    virtual void TimerCallback() = 0;

    virtual void PanicExit() = 0;

    virtual void PanicExitPrep() = 0;

    // 0x838EE0F0
    unsigned int GetUpdateTick() const
    {
        return mUpdateTick;
    }

    // 0x82C32DA0
    unsigned int GetRenderTick() const
    {
        return mRenderTick;
    }

private:
    void MainLoop();

    void RenderLoop();

    void TimerFunction();

    static void LoadModuleFunction(void *pLoadModule);
};

#endif // SCAFFOLD_CORE_APPMAN_APPMAN_H
