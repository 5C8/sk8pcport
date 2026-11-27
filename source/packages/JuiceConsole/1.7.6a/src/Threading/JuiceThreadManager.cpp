// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ThreadManager: the Juice thread monitor. Tracks the game's threads (through the kernel's thread
/// notifications), reports their times, names, CPUs and call stacks to the server, detects hung
/// game threads from their activity counters, and runs the thread monkey (random yields).

#include "juicecore/juicecom.h"
#include "juicecore/juicecore.h"
#include "juicecore/juicerandom.h"
#include "system/juicesystemmanager.h"
#include "threading/juicethreadmanager.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

#include <xtl.h>
#include <xbox.h>

namespace Juice {

ThreadManager *(*ThreadManager::Instance)() = ThreadManager::InstanceFunction;

} // namespace Juice

/// The kernel thread notification NewThreadMonitor registers (JuiceThreadNotifyProc).
static _XTHREAD_NOTIFICATION juiceThreadNotification;

namespace Juice {

/// The exception the debugger takes a thread name from (see SetThreadName).
enum { kSetThreadNameException = 0x406D1388 };

/// tagTHREADNAME_INFO::dwType of a thread name.
enum { kThreadNameInfoType = 0x1000 };

/**
  \brief Returns the thread manager, constructing it on first use (what Instance points to).
*/
// 0x83701A90
ThreadManager *ThreadManager::InstanceFunction()
{
    static ThreadManager threadManagerInstance;
    return &threadManagerInstance;
}

/**
  \brief Handles a thread message from the server (its arguments are read from mCom).
  \param message  The message id.
*/
// 0x83701B00
void ThreadManager::ProcessMessage(const int message)
{
    switch (message)
    {
        case THREAD_PAUSE:
        {
            unsigned int id = mCom->GetInt();
            PauseThread(id);
            break;
        }

        case THREAD_CONTINUE:
        {
            unsigned int id = mCom->GetInt();
            ContinueThread(id);
            break;
        }

        case THREAD_REQUEST_ALL_CALLSTACKS:
            SendCallStacks();
            break;

        case THREAD_SET_UPDATE_INTERVAL:
            mThreadUpdateInterval = mCom->GetInt();
            break;

        case THREAD_SET_JUICE_CYCLE:
        {
            unsigned int rate = mCom->GetInt();
            SetJuiceCycle(rate);
            break;
        }

        case THREAD_MONKEY:
        {
            unsigned int onoff = mCom->GetInt();
            if (onoff == 0)
                mThreadMonkeyEnabled = false;
            else if (onoff == 1)
                mThreadMonkeyEnabled = true;
            break;
        }

        case THREAD_MONKEY_TYPE:
        {
            // The yield mode, then its settings: frequency (percent of calls that yield) and
            // range for random yields, or the fixed yield.
            int state = mCom->GetInt();
            mThreadMonkeyInfo.mState = static_cast<eThreadMonkeyState>(state);
            if (state == THREAD_MONKEY_RANDOM)
            {
                int freq = mCom->GetInt();
                int randMin = mCom->GetInt();
                int randMax = mCom->GetInt();
                mThreadMonkeyInfo.mRandMin = randMin;
                mThreadMonkeyInfo.mRandMax = randMax;
                mThreadMonkeyInfo.mFrequency = freq;
            }
            if (state == THREAD_MONKEY_FIXED)
            {
                int fixedRate = mCom->GetInt();
                mThreadMonkeyInfo.mFixedRate = fixedRate;
            }
            break;
        }

        case THREAD_DELAY:
        {
            // Sets the delay of the registered game thread with that thread id.
            unsigned int threadID = mCom->GetInt();
            unsigned int msDelay = mCom->GetInt();
            for (unsigned int i = 1; i < mkRegisteredThreadMax; ++i)
            {
                if (mJuiceRegisteredThreadList[i].mThreadID == threadID)
                    mJuiceRegisteredThreadList[i].mThreadDelay = msDelay;
            }
            break;
        }

        case THREAD_SET_TIMEOUT:
        {
            // Sets the hang time-out of the registered game thread with that thread id.
            unsigned int threadID = mCom->GetInt();
            int timeout = mCom->GetInt();
            for (unsigned int i = 1; i < mkRegisteredThreadMax; ++i)
            {
                if (mJuiceRegisteredThreadList[i].mThreadID == threadID)
                    mJuiceRegisteredThreadList[i].mHangTimeout = timeout;
            }
            break;
        }

        case THREAD_CONSOLE_INIT:
        {
            int threadMonitorFlag = mCom->GetInt();
            if (threadMonitorFlag == 1)
            {
                mThreadMonitorEnabled = true;
            }
            else
            {
                mThreadMonitorEnabled = false;
                ReleaseAllThreads();
            }
            mInitialized = true;
            break;
        }

        default:
            // 173 is the line of this call in the original source (passed as __LINE__ there).
            DebugSystem::WarningOnMsg(173, __FUNCTION__, __FILE__, message, "Invalid command %d was sent to the Thread Manager.");
            break;
    }
}

/**
  \brief Tells the server the thread manager is ready and registers the game threads registered
         so far.
  \param communicator  The communicator to the server.
*/
// 0x83701ED0
void ThreadManager::Initialize(cJuiceCom *communicator)
{
    Processor::Initialize(communicator);
    mCom = communicator;
    mCom->NewMsg(THREAD_MANAGER_INIT);
    mCom->EndMsg();
    mCom->Send();
    RegisterThreadsWithServer();
}

/**
  \brief Sends a checkpoint of all threads once per update interval while monitoring.
*/
// 0x83701F40
void ThreadManager::Update()
{
    if (mThreadMonitorEnabled)
    {
        mThreadIntervalCurrent += SystemManager::Instance()->GetTimeElapsed(mThreadIntervalStart);
        if (mThreadIntervalCurrent > mThreadUpdateInterval)
            CheckPoint("Checkpoint");
    }
}

/**
  \brief Releases the threads that ended (marked for deletion).
*/
// 0x83701FD8
void ThreadManager::Disable()
{
    unsigned int threadsUpdated = 0;
    unsigned int numThreads = GetThreadCount();

    for (int i = 0; i < mkThreadBufferSize && threadsUpdated < numThreads; ++i)
    {
        ThreadInfoNode *pThreadInfo = GetThreadAtIndex(i);
        if (pThreadInfo->GetID() != 0)
        {
            ++threadsUpdated;
            if (pThreadInfo->GetMarkForDelete() == true)
                pThreadInfo->ReleaseHandle();
        }
    }
}

/**
  \return  A free node of the thread buffer, or NULL when all are in use.
*/
// 0x83702090
ThreadInfoNode *ThreadManager::GetEmptyThreadInfo()
{
    ThreadInfoNode *pThreadInfo = NULL;

    for (int i = 0; i < mkThreadBufferSize; ++i)
    {
        if (mThreadBuff[i].GetID() == 0)
        {
            pThreadInfo = &mThreadBuff[i];
            break;
        }
    }

    return pThreadInfo;
}

/**
  \param id  A thread id.
  \return    The node of that thread, or NULL when it is not tracked (or marked for deletion).
*/
// 0x83702120
ThreadInfoNode *ThreadManager::GetThreadInfo(unsigned int id)
{
    ThreadInfoNode *pThreadInfo = NULL;

    for (int i = 0; i < mkThreadBufferSize; ++i)
    {
        if (mThreadBuff[i].GetID() == id)
        {
            pThreadInfo = &mThreadBuff[i];
            break;
        }
    }

    return pThreadInfo;
}

// 0x837021B8
ThreadInfoNode *ThreadManager::GetThreadAtIndex(unsigned int idx)
{
    ThreadInfoNode *pThreadInfo = NULL;
    pThreadInfo = &mThreadBuff[idx];
    return pThreadInfo;
}

/**
  \brief Starts tracking the calling thread (kernel thread notification on its creation).
*/
// 0x837021E8
void ThreadManager::RegisterThread()
{
    ThreadInfoNode *pThreadInfo = NULL;
    unsigned int tID = 0;
    void *hThread = NULL;

    pThreadInfo = GetEmptyThreadInfo();
    if (pThreadInfo != NULL)
    {
        tID = GetCurrentThreadId();
        hThread = GetCurrentThread();
        int cpu = -1;
        cpu = GetCurrentProcessorNumber();
        pThreadInfo->SetCpuId(cpu);
        DebugSystem::WinPrint("JUICE REGISERTING Thread ID: %p on CPU %d\n", tID, cpu);
        pThreadInfo->SetID(tID);
        // SetHandle duplicates the pseudo handle into a real one.
        pThreadInfo->SetHandle(hThread);
        ++mThreadCount;
    }
    else
    {
        // 319 is the line of this assert in the original source (passed as __LINE__ there).
        JuiceHook::Instance()->AssertLog(319, __FUNCTION__, __FILE__, "FALSE", "Thread Registration Assertion - Thread was not registered.");
        DebugSystem::WinPrint("ERROR Registering Thread ID: %d", GetCurrentThreadId());
        DebugSystem::WinPrint("Thread Count: %d\n", mThreadCount);
    }
}

/**
  \brief Stops tracking the calling thread (kernel thread notification on its end): while
         connected the node is only marked for deletion, so the next update reports the end.
*/
// 0x83702318
void ThreadManager::ReleaseThread()
{
    ThreadInfoNode *pThreadInfo = NULL;
    unsigned int tID = 0;

    tID = GetCurrentThreadId();
    pThreadInfo = GetThreadInfo(tID);
    DebugSystem::WinPrint("JUICE marking thread for delete");

    if (pThreadInfo != NULL)
    {
        if (JuiceHook::Instance()->IsConnected())
        {
            int cpu = -1;
            cpu = GetCurrentProcessorNumber();
            pThreadInfo->SetCpuId(cpu);
            DebugSystem::WinPrint(" Thread: %p ", pThreadInfo->GetID());
            pThreadInfo->SetMarkForDelete(true);
        }
        else
        {
            pThreadInfo->ReleaseHandle();
        }
    }
}

/**
  \brief Releases every tracked thread.
*/
// 0x837023E8
void ThreadManager::ReleaseAllThreads()
{
    for (int i = 0; i < mkThreadBufferSize; ++i)
    {
        if (mThreadBuff[i].GetID() != 0)
            mThreadBuff[i].ReleaseHandle();
    }
}

// 0x83702468
unsigned int ThreadManager::GetThreadCount()
{
    return mThreadCount;
}

// 0x83702478
void ThreadManager::DecrementThreadCount()
{
    --mThreadCount;
}

/**
  \brief Suspends a tracked thread.
  \param threadID  The thread's id.
*/
// 0x83702498
void ThreadManager::PauseThread(unsigned int threadID)
{
    void *tHandle = GetThreadInfo(threadID)->GetHandle();
    SuspendThread(tHandle);
}

/**
  \brief Resumes a thread PauseThread suspended.
  \param threadID  The thread's id.
*/
// 0x837024D8
void ThreadManager::ContinueThread(unsigned int threadID)
{
    ResumeThread(GetThreadInfo(threadID)->GetHandle());
}

/**
  \brief Records the CPU of the calling thread, when it is tracked.
*/
// 0x83702510
void ThreadManager::ThreadInfoUpdate()
{
    unsigned int tid = CurrentThreadID();
    ThreadInfoNode *pThreadInfo = GetThreadInfo(tid);

    if (pThreadInfo != NULL)
        pThreadInfo->ThreadInfoUpdate();
}

// 0x83702560
bool ThreadManager::ThreadMonitorEnabled()
{
    return mThreadMonitorEnabled;
}

/**
  \brief Counts one activity of a registered game thread (what tells it from a hung one); hangs
         the thread for good once InflictHang was called (to test the hang detection).
  \param juiceThreadID  The game thread's Juice id (from ThreadGameRegister).
*/
// 0x83702570
void ThreadManager::GameActivityEvent(unsigned int juiceThreadID)
{
    if (juiceThreadID < mkRegisteredThreadMax)
    {
        mJuiceRegisteredThreadList[juiceThreadID].mActivityCounter++;
        if (mHangInflicted)
        {
            for (;;)
            {
            }
        }
    }
}

/**
  \brief Sets the hang time-out of every registered game thread.
  \param timeOut  The time-out in milliseconds.
*/
// 0x837025D0
void ThreadManager::SetHangTimeout(unsigned int timeOut)
{
    for (unsigned int i = 1; i < mkRegisteredThreadMax; ++i)
        mJuiceRegisteredThreadList[i].mHangTimeout = timeOut;
}

/**
  \brief Sets the hang time-out of one registered game thread.
  \param juiceThreadID  The game thread's Juice id.
  \param timeOut        The time-out in milliseconds.
*/
// 0x83702620
void ThreadManager::SetHangTimeout(unsigned int juiceThreadID, unsigned int timeOut)
{
    if (juiceThreadID < mkRegisteredThreadMax)
        mJuiceRegisteredThreadList[juiceThreadID].mHangTimeout = timeOut;
}

// 0x83702658
unsigned int ThreadManager::CurrentThreadID()
{
    unsigned int tID = 0;
    tID = GetCurrentThreadId();
    return tID;
}

/**
  \brief Names a thread for the debugger: raises the exception debuggers read thread names from
         (and continues past it when no debugger handles it).
  \param dwThreadID    The thread's id.
  \param szThreadName  The name.
*/
// 0x83702698
void ThreadManager::SetThreadName(unsigned int dwThreadID, char *szThreadName)
{
    tagTHREADNAME_INFO info;

    DebugSystem::WinPrint("Thread ID: %d; Thread Name: %s\n", dwThreadID, szThreadName);
    info.dwType = kThreadNameInfoType;
    info.szName = szThreadName;
    info.dwThreadID = dwThreadID;
    info.dwFlags = 0;

    __try
    {
        RaiseException(kSetThreadNameException, 0, sizeof(info) / sizeof(DWORD), reinterpret_cast<DWORD *>(&info));
    }
    __except (EXCEPTION_CONTINUE_EXECUTION)
    {
    }
}

/**
  \brief Kernel thread notification: registers created threads and releases ending ones while
         the thread monitor is enabled.
  \param fCreate  Nonzero when the calling thread was created, zero when it ends.
*/
// 0x83702738
void __stdcall JuiceThreadNotifyProc(int fCreate)
{
    if (ThreadManager::Instance()->ThreadMonitorEnabled())
    {
        if (fCreate)
            ThreadManager::Instance()->RegisterThread();
        else
            ThreadManager::Instance()->ReleaseThread();
    }
}

/**
  \brief Starts monitoring: tracks the calling (main) thread, makes its creation time the time
         zero of the reported thread times and has the kernel notify JuiceThreadNotifyProc of
         thread creation and ends.
*/
// 0x83702808
void ThreadManager::NewThreadMonitor()
{
    RegisterThread();
    GetThreadAtIndex(0)->GetStartTime();
    juiceThreadNotification.pfnNotifyRoutine = JuiceThreadNotifyProc;
    XRegisterThreadNotifyRoutine(&juiceThreadNotification, TRUE);
}

/**
  \brief Creates the manager (monitoring enabled, thread monkey disabled with a fixed yield of
         200, default intervals, 20 s hang time-outs) and registers it in JuiceMgrAccess.
*/
// 0x83702878
ThreadManager::ThreadManager()
{
    mThreadMonkeyEnabled = false;
    mNewRegisteredThread = false;
    // Juice thread id 0 is never handed out (ThreadGameRegister returns it on failure).
    mJuiceThreadIDCount = 1;
    mThreadMgrMutex.Create();
    mThreadCount = 0;
    mInitialized = false;
    mThreadIntervalStart = 0;
    mThreadIntervalCurrent = 0;
    mCheckPointCount = 0;
    mEnabled = true;
    mThreadMonitorEnabled = true;
    mHangInflicted = false;
    mMonkeyFrequency = 10000;
    mThreadJuiceUpdate = mkDefaultJuiceUpdateFrequencyMS;
    mThreadUpdateInterval = mkDefualtThreadCheckpointInterval;
    mThreadMonkeyInfo.mState = THREAD_MONKEY_FIXED;
    mThreadMonkeyInfo.mFrequency = 50;
    mThreadMonkeyInfo.mRandMin = 1;
    mThreadMonkeyInfo.mRandMax = 200;
    mThreadMonkeyInfo.mFixedRate = 200;

    int hangTimeout = 20000;
    for (unsigned int i = 1; i < mkRegisteredThreadMax; ++i)
    {
        if (mJuiceRegisteredThreadList[i].mHangTimeout == 0)
            mJuiceRegisteredThreadList[i].mHangTimeout = hangTimeout;
        mJuiceRegisteredThreadList[i].mLastActivityCounter = 0xFFFFFFFF;
        mJuiceRegisteredThreadList[i].mIsHung = false;
    }

    JuiceMgrAccess::pJuiceThreadMgr = this;
}

// 0x83702A80
unsigned int ThreadManager::GetJuiceCycle()
{
    return mThreadJuiceUpdate;
}

// 0x83702A90
void ThreadManager::SetJuiceCycle(unsigned int rate)
{
    mThreadJuiceUpdate = rate;
}

/**
  \brief Checks every registered game thread for a hang.
*/
// 0x83702AA8
void ThreadManager::CheckThreadsForHangs()
{
    for (unsigned int i = 1; i < mJuiceThreadIDCount; ++i)
    {
        // The registered threads fill the list from Juice id 1 on.
        if (mJuiceRegisteredThreadList[i].mThreadID == 0)
            break;
        CheckForHang(i);
    }
}

/**
  \param juiceThreadID  A game thread's Juice id.
  \return               The delay the server set for it, or 0 when not connected.
*/
// 0x83702B28
int ThreadManager::GetDelayForThread(unsigned int juiceThreadID)
{
    if (JuiceHook::Instance()->IsConnected())
        return mJuiceRegisteredThreadList[juiceThreadID].mThreadDelay;
    return 0;
}

/**
  \brief Hang detection for one registered game thread: a thread whose activity counter has not
         moved for longer than its time-out is reported hung (ERROR_THREAD_HANG with all call
         stacks), and revived (ERROR_THREAD_REVIVE) once the counter moves again. A paused game
         counts as activity.
  \param juiceThreadID  The game thread's Juice id.
*/
// 0x83702B90
void ThreadManager::CheckForHang(unsigned int juiceThreadID)
{
    if (mThreadMonitorEnabled)
    {
        if (mNewRegisteredThread)
        {
            mNewRegisteredThread = false;
            RegisterThreadsWithServer();
        }

        if (SystemManager::Instance()->IsGamePaused())
        {
            GameActivityEvent(juiceThreadID);
        }
        else if (!mJuiceRegisteredThreadList[juiceThreadID].mIsHung)
        {
            unsigned int currentActivityCounter = GetActivityCount(juiceThreadID);
            if (mJuiceRegisteredThreadList[juiceThreadID].mLastActivityCounter != currentActivityCounter)
            {
                // The thread was active since the last check: restart its hang timer.
                mJuiceRegisteredThreadList[juiceThreadID].mHangTime = 0;
                mJuiceRegisteredThreadList[juiceThreadID].mHangTimeStart = SystemManager::Instance()->GetCurrentSystemTime();
            }
            else
            {
                mJuiceRegisteredThreadList[juiceThreadID].mHangTime += SystemManager::Instance()->GetTimeElapsed(mJuiceRegisteredThreadList[juiceThreadID].mHangTimeStart);
                if (mJuiceRegisteredThreadList[juiceThreadID].mHangTime > mJuiceRegisteredThreadList[juiceThreadID].mHangTimeout)
                {
                    mJuiceRegisteredThreadList[juiceThreadID].mIsHung = true;
                    mCom->NewMsg(ERROR_THREAD_HANG);
                    mCom->PutInt(JuiceHook::Instance()->GetFrame());
                    mCom->PutInt(mJuiceRegisteredThreadList[juiceThreadID].mThreadID);
                    mCom->PutInt(mJuiceRegisteredThreadList[juiceThreadID].mHangTimeout);
                    mCom->EndMsg();
                    mCom->Send();
                    SendCallStacks();
                }
            }
            mJuiceRegisteredThreadList[juiceThreadID].mLastActivityCounter = currentActivityCounter;
        }
        else
        {
            // Hung: revived once its activity counter moves again.
            unsigned int currentActivityCounter = GetActivityCount(juiceThreadID);
            if (mJuiceRegisteredThreadList[juiceThreadID].mLastActivityCounter != currentActivityCounter)
            {
                mCom->NewMsg(ERROR_THREAD_REVIVE);
                mCom->PutInt(mJuiceRegisteredThreadList[juiceThreadID].mThreadID);
                mCom->EndMsg();
                mCom->Send();
                mJuiceRegisteredThreadList[juiceThreadID].mHangTime = 0;
                mJuiceRegisteredThreadList[juiceThreadID].mHangTimeStart = SystemManager::Instance()->GetCurrentSystemTime();
                mJuiceRegisteredThreadList[juiceThreadID].mIsHung = false;
            }
        }
    }
}

/**
  \brief The thread monkey's yield for the calling game thread.
  \return  The fixed yield, or (in random mode, for mFrequency percent of the calls) a random
           yield; else 0.
*/
// 0x83702F18
int ThreadManager::GetMonkeyYieldValue()
{
    if (mThreadMonkeyInfo.mState == THREAD_MONKEY_RANDOM)
    {
        unsigned int doThreadMonkey = JuiceRandom::Instance()->GetRandom() % 100;
        if (doThreadMonkey <= mThreadMonkeyInfo.mFrequency)
        {
            // Shipped as is: the minimum is subtracted and added back, so the yield is a random
            // value below mRandMax (mRandMin has no effect).
            int yieldRate = mThreadMonkeyInfo.mRandMax - mThreadMonkeyInfo.mRandMin + mThreadMonkeyInfo.mRandMin;
            if (yieldRate > 0)
                return JuiceRandom::Instance()->GetRandom() % yieldRate;
        }
    }
    else if (mThreadMonkeyInfo.mState == THREAD_MONKEY_FIXED)
    {
        return mThreadMonkeyInfo.mFixedRate;
    }

    return 0;
}

// 0x83702FF0
bool ThreadManager::GetThreadMonkeyState()
{
    return mThreadMonkeyEnabled;
}

/**
  \brief Sends the server a THREAD_CHECKPOINT for every tracked thread (frame, checkpoint count,
         interval, times, suspend count, priority, hook hits) and starts the next interval.
  \param type  What triggered the checkpoint ("Checkpoint" from Update).
*/
// 0x83703000
void ThreadManager::CheckPoint(char *type)
{
    UpdateThreadInfo();

    unsigned int threadsUpdated = 0;
    unsigned int numThreads = GetThreadCount();
    unsigned int start;
    unsigned int end;
    unsigned int execution;

    ++mCheckPointCount;
    for (int i = 0; i < mkThreadBufferSize && threadsUpdated < numThreads; ++i)
    {
        ThreadInfoNode *pThreadInfo = GetThreadAtIndex(i);
        if (pThreadInfo->GetID() != 0)
        {
            mCom->NewMsg(THREAD_CHECKPOINT);
            mCom->PutString(type);
            mCom->PutInt(JuiceHook::Instance()->GetFrame());
            mCom->PutInt(CurrentThreadID());
            mCom->PutInt(mCheckPointCount);
            mCom->PutInt(mThreadIntervalCurrent);
            pThreadInfo->GetTimes(start, end, execution);
            mCom->PutInt(pThreadInfo->GetOriginalID());
            mCom->PutInt(start);
            mCom->PutInt(execution);
            mCom->PutInt(pThreadInfo->GetSuspendCount());
            mCom->PutInt(pThreadInfo->GetPriority());
            mCom->PutInt(pThreadInfo->GetHookHits());
            ++threadsUpdated;
            mCom->EndMsg();
        }
    }

    mThreadIntervalCurrent = 0;
    mThreadIntervalStart = SystemManager::Instance()->GetCurrentSystemTime();
}

/**
  \brief Sends the server the call stacks of all tracked threads (a header, then one
         ERROR_THREAD_CALLSTACK per thread not marked for deletion) while monitoring.
*/
// 0x83703200
void ThreadManager::SendCallStacks()
{
    if (mThreadMonitorEnabled)
    {
        UpdateThreadInfo();

        unsigned int threadsUpdated = 0;
        unsigned int numThreads = GetThreadCount();
        unsigned int start;
        unsigned int end;
        unsigned int execution;

        mCom->NewMsg(ERROR_THREAD_CALLSTACK_HEADER);
        mCom->PutInt(CurrentThreadID());
        mCom->PutInt(numThreads);
        mCom->EndMsg();

        for (int i = 0; i < mkThreadBufferSize && threadsUpdated < numThreads; ++i)
        {
            ThreadInfoNode *pThreadInfo = GetThreadAtIndex(i);
            if (pThreadInfo->GetID() != 0)
            {
                if (!pThreadInfo->GetMarkForDelete())
                {
                    unsigned int stackvalues[32];
                    unsigned int stackLevels = 0;

                    pThreadInfo->GetTimes(start, end, execution);
                    stackLevels = pThreadInfo->GetCallStack(stackvalues, sizeof(stackvalues) / sizeof(stackvalues[0]));
                    mCom->NewMsg(ERROR_THREAD_CALLSTACK);
                    mCom->PutInt(pThreadInfo->GetID());
                    mCom->PutInt(start);
                    mCom->PutInt(execution);
                    mCom->PutInt(pThreadInfo->GetSuspendCount());
                    mCom->PutInt(pThreadInfo->GetPriority());
                    mCom->PutInt(stackLevels);
                    for (unsigned int i = 0; i < stackLevels; ++i)
                        mCom->PutInt(stackvalues[i]);
                    mCom->EndMsg();
                }

                ++threadsUpdated;
            }
        }
    }
}

/**
  \brief Registers a game thread for hang detection (and thread delays and the thread monkey);
         the server learns of it in the next CheckForHang.
  \param threadID  The thread's id.
  \return          Its Juice id, or 0 when the list is full.
*/
// 0x83703418
int ThreadManager::ThreadGameRegister(unsigned int threadID)
{
    int newJuiceThreadID = 0;

    if (mJuiceThreadIDCount < mkRegisteredThreadMax - 1)
    {
        mThreadMgrMutex.Lock();
        mJuiceRegisteredThreadList[mJuiceThreadIDCount].mThreadID = threadID;
        mNewRegisteredThread = true;
        newJuiceThreadID = mJuiceThreadIDCount++;
        mThreadMgrMutex.Unlock();
    }

    return newJuiceThreadID;
}

/**
  \brief Sends the server a THREAD_REGISTER for a registered game thread (thread id, Juice id,
         start time), when the thread is tracked.
  \param juiceThreadID  The game thread's Juice id.
*/
// 0x837034B8
void ThreadManager::RegisterThreadWithServer(unsigned int juiceThreadID)
{
    if (mJuiceRegisteredThreadList[juiceThreadID].mThreadID > 0)
    {
        ThreadInfoNode *pThreadInfo = GetThreadInfo(mJuiceRegisteredThreadList[juiceThreadID].mThreadID);
        if (pThreadInfo != NULL)
        {
            mCom->NewMsg(THREAD_REGISTER);
            mCom->PutInt(mJuiceRegisteredThreadList[juiceThreadID].mThreadID);
            mCom->PutInt(juiceThreadID);
            mCom->PutInt(pThreadInfo->GetStartTime());
            mCom->EndMsg();
        }
        else
        {
            DebugSystem::WinPrint("Error: RegisterThreadWithServer() was unable to find the hadle to register %d\n", juiceThreadID);
        }
    }
}

/**
  \brief Sends the server a THREAD_REGISTER for every registered game thread.
*/
// 0x837035A0
void ThreadManager::RegisterThreadsWithServer()
{
    for (unsigned int i = 1; i < mJuiceThreadIDCount; ++i)
        RegisterThreadWithServer(i);
}

/**
  \brief Counts a Juice hook hit for the calling thread, when monitoring and it is tracked.
*/
// 0x83703600
void ThreadManager::HookHit()
{
    if (mThreadMonitorEnabled)
    {
        unsigned int tid = CurrentThreadID();
        ThreadInfoNode *pThreadInfo = GetThreadInfo(tid);
        if (pThreadInfo != NULL)
            pThreadInfo->HookHit();
    }
}

/**
  \brief Makes the next GameActivityEvent hang its thread (to test the hang detection).
*/
// 0x83703660
void ThreadManager::InflictHang()
{
    mHangInflicted = true;
}

// 0x83703678
unsigned int ThreadManager::GetActivityCount(unsigned int juiceThreadID)
{
    return mJuiceRegisteredThreadList[juiceThreadID].mActivityCounter;
}

/**
  \brief Refreshes every tracked thread from the debug monitor and sends the server what changed:
         its name (once), a new CPU, and the end of a thread marked for deletion (with its times
         and exit code), which is then released.
*/
// 0x837036A0
void ThreadManager::UpdateThreadInfo()
{
    unsigned int threadsUpdated = 0;
    unsigned int numThreads = GetThreadCount();

    for (int i = 0; i < mkThreadBufferSize && threadsUpdated < numThreads; ++i)
    {
        ThreadInfoNode *pThreadInfo = GetThreadAtIndex(i);
        if (pThreadInfo->GetID() != 0)
        {
            ++threadsUpdated;

            const char *name = NULL;
            pThreadInfo->UpdateInfo(name);
            if (!pThreadInfo->GetSentName() && name != NULL)
            {
                mCom->NewMsg(THREAD_NAME);
                mCom->PutInt(pThreadInfo->GetOriginalID());
                mCom->PutInt(pThreadInfo->GetStartTime());
                mCom->PutString(name);
                mCom->EndMsg();
                pThreadInfo->SetSentName(true);
            }

            if (pThreadInfo->GetLastCpuId() != pThreadInfo->GetCpuId())
            {
                mCom->NewMsg(THREAD_CPU);
                mCom->PutInt(pThreadInfo->GetOriginalID());
                mCom->PutInt(pThreadInfo->GetStartTime());
                mCom->PutInt(pThreadInfo->GetCpuId());
                mCom->EndMsg();
                DebugSystem::WinPrint("JUICE SENDING Thread ID: %p is CPU %d\n", pThreadInfo->GetOriginalID(), pThreadInfo->GetCpuId());
                pThreadInfo->SetLastCpuId(pThreadInfo->GetCpuId());
            }

            if (pThreadInfo->GetMarkForDelete() == true)
            {
                unsigned int start;
                unsigned int end;
                unsigned int exec;

                pThreadInfo->GetTimes(start, end, exec);
                mCom->NewMsg(THREAD_END);
                mCom->PutInt(pThreadInfo->GetOriginalID());
                mCom->PutInt(start);
                mCom->PutInt(end);
                mCom->PutInt(exec);
                mCom->PutInt(pThreadInfo->GetExitCode());
                mCom->EndMsg();
                pThreadInfo->ReleaseHandle();
            }
        }
    }
}

/**
  \return  The calling thread's id.
*/
// 0x83703948
unsigned int ThreadManager::GetOSThreadID()
{
    return GetCurrentThreadId();
}

} // namespace Juice
