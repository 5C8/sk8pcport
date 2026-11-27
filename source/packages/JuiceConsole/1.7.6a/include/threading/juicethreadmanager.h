// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ThreadManager: the Juice processor that tracks the game's threads (hang detection, the
/// thread monkey, call stacks).

#ifndef THREADING_JUICETHREADMANAGER_H
#define THREADING_JUICETHREADMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicecore/juicemutex.h"
#include "juicecore/juiceprocessor.h"
#include "threading/juicethreadinfonode.h"

namespace Juice {

class cJuiceCom;

/// Keeps a ThreadInfoNode per OS thread and a hang record per thread registered by the game;
/// reports them to the Juice server and can delay (thread monkey) or hang threads on request.
class ThreadManager : public Processor
{
public:
    /// Hang watch of one thread the game registered: its activity counter, how long it has
    /// been idle and the delay the server asked for.
    struct tThreadHangInfo
    {
        unsigned int mThreadID;
        unsigned int mLastActivityCounter;
        unsigned int mHangTime;
        unsigned int mHangTimeStart;
        unsigned int mActivityCounter;
        unsigned int mThreadDelay;
        unsigned int mHangTimeout;
        bool mIsHung;
    };

    /// How the thread monkey picks the yield it inflicts: random (up to mRandMax, mFrequency
    /// percent of the time) or always mFixedRate.
    enum eThreadMonkeyState
    {
        THREAD_MONKEY_RANDOM = 0,
        THREAD_MONKEY_FIXED = 1,
    };

    /// The thread monkey's settings (see eThreadMonkeyState).
    struct tThreadMonkeyInfo
    {
        unsigned int mFixedRate;
        unsigned int mRandMin;
        unsigned int mRandMax;
        unsigned int mFrequency;
        ThreadManager::eThreadMonkeyState mState;
    };

    static ThreadManager *(*Instance)();
private:
    static const int mkThreadBufferSize = 64;
    static const unsigned int mkRegisteredThreadMax = 24;
    static const int mkDefualtThreadCheckpointInterval = 500;
    static const int mkDefaultJuiceUpdateFrequencyMS = 5;
    int mMonkeyFrequency;
    bool mHangInflicted;
    bool mThreadMonkeyEnabled;
    bool mNewRegisteredThread;
    bool mThreadMonitorEnabled;
    unsigned int mJuiceThreadIDCount;
    unsigned int mThreadUpdateInterval;
    unsigned int mThreadCount;
    unsigned int mThreadJuiceUpdate;
    unsigned int mThreadIntervalStart;
    unsigned int mThreadIntervalCurrent;
    unsigned int mCheckPointCount;
    ThreadManager::tThreadMonkeyInfo mThreadMonkeyInfo;
    JuiceMutex mThreadMgrMutex;
    ThreadInfoNode mThreadBuff[mkThreadBufferSize];
    ThreadManager::tThreadHangInfo mJuiceRegisteredThreadList[mkRegisteredThreadMax];

public:
    static ThreadManager *InstanceFunction();

    virtual void ProcessMessage(const int message);

    virtual void Initialize(cJuiceCom *communicator);

    virtual void Update();

    virtual void Disable();

    virtual void CheckPoint(char *type);

    virtual void GameActivityEvent(unsigned int juiceThreadID);

    virtual int ThreadGameRegister(unsigned int threadID);

    virtual void SendCallStacks();

    virtual void InflictHang();

    virtual void HookHit();

    virtual int GetMonkeyYieldValue();

    virtual bool GetThreadMonkeyState();

    virtual int GetDelayForThread(unsigned int juiceThreadID);

    virtual bool ThreadMonitorEnabled();

    virtual void CheckThreadsForHangs();

    virtual void SetHangTimeout(unsigned int timeOut);

    virtual void SetHangTimeout(unsigned int juiceThreadID, unsigned int timeOut);

    virtual void SetThreadName(unsigned int dwThreadID, char *szThreadName);

    virtual void NewThreadMonitor();

    virtual void RegisterThread();

    virtual void ReleaseThread();

    virtual void ThreadInfoUpdate();

    void DecrementThreadCount();

    void PauseThread(unsigned int threadID);

    void ContinueThread(unsigned int threadID);

    ThreadInfoNode *GetThreadInfo(unsigned int id);

    unsigned int CurrentThreadID();

    unsigned int GetJuiceCycle();

    static unsigned int GetOSThreadID();

private:
    void ReleaseAllThreads();

    unsigned int GetThreadCount();

    ThreadInfoNode *GetThreadAtIndex(unsigned int idx);

    ThreadInfoNode *GetEmptyThreadInfo();

    void CheckForHang(unsigned int juiceThreadID);

    void SetJuiceCycle(unsigned int rate);

    void UpdateThreadInfo();

    unsigned int GetActivityCount(unsigned int juiceThreadID);

    void RegisterThreadsWithServer();

    void RegisterThreadWithServer(unsigned int juiceThreadID);

    ThreadManager();

    // 0x8371B818
    virtual ~ThreadManager()
    {
    }
};

void __stdcall JuiceThreadNotifyProc(int fCreate);

} // namespace Juice

#endif // THREADING_JUICETHREADMANAGER_H
