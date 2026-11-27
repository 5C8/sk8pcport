// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ThreadPool: a pool of worker threads that run queued jobs (functions or IRunnable objects),
/// growing and shrinking between a minimum and a maximum thread count; with its parameters and
/// factory.
///
/// Holds what the generator put in source\eathread_pool.h (hp3, pre-final header placement): the Skate 1 EAThread
/// bulk unit lists include\eathread\eathread_pool.h next to eathread_pool.cpp and no source header, and EAThread
/// declares each public class in its eathread/eathread_<name>.h (as eathread_condition.h, moved by inc1).

#ifndef EATHREAD_EATHREAD_POOL_H
#define EATHREAD_EATHREAD_POOL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread_condition.h"
#include "eathread/eathread_list.h"
#include "eathread/eathread_thread.h"

namespace EA {
namespace Thread {

struct IRunnable;
struct ThreadPoolParameters;

/**
  \brief A pool of worker threads that run jobs: Begin() queues a job, an idle worker thread
         picks it up (a new thread is started when all are busy and the maximum count allows).
*/
class ThreadPool
{
public:
    /// Defaults of ThreadPoolParameters, Result codes of the job functions and the JobWait modes
    /// of Shutdown and WaitForJobCompletion.
    enum Default
    {
        kDefaultMinCount = 0,
        kDefaultMaxCount = 4,
        kDefaultInitialCount = 0,
        kDefaultIdleTimeout = 60000,
    };

    enum Result
    {
        kResultOK = 0,
        kResultError = -1,
        kResultTimeout = -2,
        kResultDeferred = -3,
    };

    enum JobWait
    {
        kJobWaitNone = 0,
        kJobWaitCurrent = 1,
        kJobWaitAll = 2,
    };

    /// A queued job: an IRunnable or a function, with its context.
    struct Job
    {
        int mnJobID;
        IRunnable *mpRunnable;
        int (*mpFunction)(void *);
        void *mpContext;

        Job();
    };

    typedef simple_list<ThreadPool::Job,details::ListDefaultAllocatorImpl<ThreadPool::Job> > JobList;
    /// A worker thread of the pool and the job it is running.
    struct ThreadInfo
    {
        bool mbActive;
        volatile bool mbQuit;
        Thread *mpThread;
        ThreadPool *mpThreadPool;
        ThreadPool::Job mCurrentJob;

        ThreadInfo();
    };

    typedef simple_list<ThreadPool::ThreadInfo *,details::ListDefaultAllocatorImpl<ThreadPool::ThreadInfo *> > ThreadInfoList;
protected:
    bool mbInitialized;
    unsigned int mnMinCount;
    unsigned int mnMaxCount;
    AtomicInt<int> mnCurrentCount;
    AtomicInt<int> mnActiveCount;
    unsigned int mnIdleTimeoutMilliseconds;
    AtomicInt<int> mnPauseCount;
    AtomicInt<int> mnLastJobID;
    ThreadParameters mDefaultThreadParameters;
    Condition mThreadCondition;
    Mutex mThreadMutex;
    simple_list<ThreadPool::ThreadInfo *,details::ListDefaultAllocatorImpl<ThreadPool::ThreadInfo *> > mThreadInfoList;
    simple_list<ThreadPool::Job,details::ListDefaultAllocatorImpl<ThreadPool::Job> > mJobList;

public:
    ThreadPool(const ThreadPoolParameters *pThreadPoolParameters = NULL, bool bDefaultParameters = true);

    ~ThreadPool();

    bool Init(const ThreadPoolParameters *pThreadPoolParameters);

    bool Shutdown(ThreadPool::JobWait jobWait = kJobWaitAll, const ThreadTime &timeoutAbsolute = kTimeoutNone);

    int Begin(int (*pFunction)(void *), void *pContext = NULL, Thread **ppThread = NULL, bool bEnableDeferred = false);

    int Begin(IRunnable *pRunnable, void *pContext = NULL, Thread **ppThread = NULL, bool bEnableDeferred = false);

    int WaitForJobCompletion(int nJob = -1, ThreadPool::JobWait jobWait = kJobWaitAll,
                             const ThreadTime &timeoutAbsolute = kTimeoutNone);

    void Pause(bool bPause);

protected:
    static int ThreadFunction(void *pContext);

    void AdjustThreadCount(unsigned int nDesiredCount);

    ThreadPool::Result QueueJob(const ThreadPool::Job &job, Thread **ppThread, bool formal);

    void AddThread(ThreadPool::ThreadInfo *pThreadInfo);

    void RemoveThread(ThreadPool::ThreadInfo *pThreadInfo);

    void FixThreads();

private:
    // Not copyable (declared, never defined).
    ThreadPool(const ThreadPool &);
    ThreadPool &operator=(const ThreadPool &);
};

/// Creates and destroys ThreadPool objects, in memory of their own or in memory the caller gives.
class ThreadPoolFactory
{
public:
    static ThreadPool *CreateThreadPool();

    static void DestroyThreadPool(ThreadPool *pThreadPool);

    static unsigned int GetThreadPoolSize();

    static ThreadPool *ConstructThreadPool(void *pMemory);

    static void DestructThreadPool(ThreadPool *pThreadPool);
};

/// How a ThreadPool is set up: thread counts, idle timeout and the parameters of its threads.
struct ThreadPoolParameters
{
    unsigned int mnMinCount;
    unsigned int mnMaxCount;
    unsigned int mnInitialCount;
    unsigned int mnIdleTimeoutMilliseconds;
    ThreadParameters mDefaultThreadParameters;

    ThreadPoolParameters();

private:
    // Not copyable (declared, never defined).
    ThreadPoolParameters(const ThreadPoolParameters &);
    ThreadPoolParameters &operator=(const ThreadPoolParameters &);
};

} // namespace Thread
} // namespace EA

#endif // EATHREAD_EATHREAD_POOL_H
