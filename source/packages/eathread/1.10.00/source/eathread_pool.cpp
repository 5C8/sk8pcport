// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Thread::ThreadPool: a pool of worker threads that run queued jobs, growing on demand.

#include "eathread/eathread_pool.h"

#include "eathread/eathread.h"
#include "eathread/eathread_thread.h" // EA::Thread::IRunnable

#include <new>

namespace EA {
namespace Thread {

/// The most threads a pool can have: Init limits mnMaxCount to it.
enum { kMaxThreadCount = 16 };

/**
  \brief Sets up the default pool parameters: no minimum, at most kDefaultMaxCount threads, none
         started up front, idle threads end after kDefaultIdleTimeout milliseconds.
*/
// 0x831FF6F8
ThreadPoolParameters::ThreadPoolParameters()
: mnMinCount(ThreadPool::kDefaultMinCount),
  mnMaxCount(ThreadPool::kDefaultMaxCount),
  mnInitialCount(ThreadPool::kDefaultInitialCount),
  mnIdleTimeoutMilliseconds(ThreadPool::kDefaultIdleTimeout),
  mDefaultThreadParameters()
{
}

/**
  \brief Constructs an empty job (no function to run; a worker that gets it ends). The job id is
         left unset.
*/
// 0x831FDC50
ThreadPool::Job::Job()
: mpRunnable(NULL),
  mpFunction(NULL),
  mpContext(NULL)
{
}

/**
  \brief Constructs the bookkeeping of a worker thread: idle, not quitting, no thread or pool yet.
*/
// 0x831FDC68
ThreadPool::ThreadInfo::ThreadInfo()
: mbActive(false),
  mbQuit(false),
  mpThread(NULL),
  mpThreadPool(NULL),
  mCurrentJob()
{
}

/**
  \brief Constructs a thread pool.
  \param pThreadPoolParameters  The parameters to initialize it with, or NULL.
  \param bDefaultParameters     With NULL parameters: whether to initialize it with default
                                parameters or leave it for a later Init call.
*/
// 0x83203198
ThreadPool::ThreadPool(const ThreadPoolParameters *pThreadPoolParameters, bool bDefaultParameters)
: mbInitialized(false),
  mnMinCount(0),
  mnMaxCount(0),
  mnCurrentCount(0),
  mnActiveCount(0),
  mnIdleTimeoutMilliseconds(0),
  mnPauseCount(0),
  mnLastJobID(0),
  mDefaultThreadParameters(),
  mThreadCondition(NULL, false), // Initialized by Init.
  mThreadMutex(NULL, false),     // Initialized by Init.
  mThreadInfoList(),
  mJobList()
{
    if ((pThreadPoolParameters == NULL) && bDefaultParameters)
    {
        ThreadPoolParameters parameters;
        Init(&parameters);
    }
    else
    {
        Init(pThreadPoolParameters);
    }
}

/**
  \brief Shuts the pool down, waiting for all queued jobs to be done.
*/
// 0x83202558
ThreadPool::~ThreadPool()
{
    Shutdown(kJobWaitAll, kTimeoutNone);
    EAT_ASSERT(mJobList.empty() && mThreadInfoList.empty() && (mnCurrentCount == 0) && (mnActiveCount == 0) && (mThreadMutex.GetLockCount() == 0));
}

} // namespace Thread
} // namespace EA

/**
  \brief Tells whether T is an unsigned type, for asserts that would otherwise compare an unsigned
         value with 0.
*/
// 0x831FEA90: EATIsUnsigned<unsigned int>
template <class T>
bool EATIsUnsigned(T)
{
    return (((T)(-1)) >= 0);
}

namespace EA {
namespace Thread {

/**
  \brief Initializes the pool and starts its initial threads; a pool can be initialized only once.
  \param pThreadPoolParameters  The parameters (thread counts, idle timeout, thread parameters).
  \return                       true if the pool was initialized, false if it already was or
                                pThreadPoolParameters is NULL.
*/
// 0x83202F98
bool ThreadPool::Init(const ThreadPoolParameters *pThreadPoolParameters)
{
    if (!mbInitialized && (pThreadPoolParameters != NULL) && (mnCurrentCount == 0))
    {
        mbInitialized = true;

        mnMinCount = pThreadPoolParameters->mnMinCount;
        mnMaxCount = pThreadPoolParameters->mnMaxCount;
        mnCurrentCount = (int)pThreadPoolParameters->mnInitialCount;
        mnIdleTimeoutMilliseconds = pThreadPoolParameters->mnIdleTimeoutMilliseconds;
        mDefaultThreadParameters = pThreadPoolParameters->mDefaultThreadParameters;

        if (mnMaxCount > kMaxThreadCount)
            mnMaxCount = kMaxThreadCount;

        // mnMinCount is unsigned, so it needs no check against 0.
        EAT_ASSERT(EATIsUnsigned(mnMinCount));

        if (mnCurrentCount < (int)mnMinCount)
            mnCurrentCount = (int)mnMinCount;

        if (mnCurrentCount > (int)mnMaxCount)
            mnCurrentCount = (int)mnMaxCount;

        // The pool's threads cannot share one user-supplied stack.
        if (mDefaultThreadParameters.mpStack != NULL)
            mDefaultThreadParameters.mpStack = NULL;

        ConditionParameters mnp;
        mThreadCondition.Init(&mnp);

        MutexParameters mtp;
        mThreadMutex.Init(&mtp);

        // AdjustThreadCount starts threads up to the desired count, counting them from 0.
        mThreadMutex.Lock();
        const int nDesiredCount = mnCurrentCount;
        mnCurrentCount = 0;
        AdjustThreadCount((unsigned int)nDesiredCount);
        mThreadMutex.Unlock();

        return true;
    }

    return false;
}

/**
  \brief Waits for the jobs (as jobWait says), then ends all threads of the pool.
  \param jobWait          kJobWaitAll to wait for all queued jobs, kJobWaitCurrent for the running
                          ones only (the queued ones stay), kJobWaitNone to discard the queued
                          jobs without waiting.
  \param timeoutAbsolute  Absolute time to stop waiting for the jobs at.
  \return                 true if the jobs were done (or the pool was not initialized), false on
                          timeout. The threads are ended in either case.
*/
// 0x832022C8
bool ThreadPool::Shutdown(JobWait jobWait, const ThreadTime &timeoutAbsolute)
{
    int nResult;

    if (mbInitialized)
    {
        mbInitialized = false;

        nResult = WaitForJobCompletion(-1, jobWait, timeoutAbsolute);

        mThreadMutex.Lock();

        if (jobWait == kJobWaitNone)
            mJobList.clear();

        // Tell every thread to quit and wake them all up.
        for (ThreadInfoList::iterator it = mThreadInfoList.begin(), itEnd = mThreadInfoList.end(); it != itEnd; ++it)
        {
            ThreadInfo *const pThreadInfo = *it;
            pThreadInfo->mbQuit = true;
        }

        mThreadCondition.Signal(true);
        mThreadMutex.Unlock();

        // Each thread removes itself from the list as it ends.
        while (!mThreadInfoList.empty())
            ThreadSleep(1);

        mnPauseCount = 0;
    }
    else
    {
        nResult = kResultOK;
    }

    return (nResult == kResultOK);
}

/**
  \brief The function each worker thread runs: takes jobs from the queue and runs them, waiting
         for new ones while the queue is empty, until told to quit or idle for longer than the
         idle timeout.
  \param pContext  The thread's ThreadInfo.
  \return          0.
*/
// 0x832027C8
int ThreadPool::ThreadFunction(void *pContext)
{
    ThreadInfo *const pThreadInfo = (ThreadInfo *)pContext;
    ThreadPool *const pThreadPool = pThreadInfo->mpThreadPool;
    Mutex *const pMutex = &pThreadPool->mThreadMutex;
    Condition *const pCondition = &pThreadPool->mThreadCondition;

    pMutex->Lock();

    while (!pThreadInfo->mbQuit)
    {
        if (!pThreadPool->mJobList.empty())
        {
            pThreadInfo->mCurrentJob = pThreadPool->mJobList.front();
            pThreadPool->mJobList.pop_front();
            pThreadInfo->mbActive = true;
            ++pThreadPool->mnActiveCount;

            // The job runs with the mutex unlocked.
            pMutex->Unlock();

            if (pThreadInfo->mCurrentJob.mpRunnable != NULL)
                pThreadInfo->mCurrentJob.mpRunnable->Run(pThreadInfo->mCurrentJob.mpContext);
            else if (pThreadInfo->mCurrentJob.mpFunction != NULL)
                pThreadInfo->mCurrentJob.mpFunction(pThreadInfo->mCurrentJob.mpContext);
            else
                pThreadInfo->mbQuit = true; // An empty job tells the thread to end.

            pMutex->Lock();
            --pThreadPool->mnActiveCount;
            pThreadInfo->mbActive = false;
        }
        else
        {
            // Wait for a job; a thread that stays idle until the timeout (or fails to wait) ends.
            const ThreadTime timeoutAbsolute = GetThreadTime() + pThreadPool->mnIdleTimeoutMilliseconds;

            if (pCondition->Wait(pMutex, timeoutAbsolute) != Condition::kResultOK)
                pThreadInfo->mbQuit = true;
        }
    }

    pThreadPool->RemoveThread(pThreadInfo);
    pMutex->Unlock();

    return 0;
}

/**
  \brief Queues a job and wakes a waiting thread for it (unless the pool is paused), first
         starting another thread if all are busy and the maximum count allows.
  \param job       The job (copied into the queue).
  \param ppThread  If not NULL, receives NULL: the thread that will run the job is not known yet.
  \return          kResultDeferred (queued), or kResultError if the pool is not initialized.
*/
// 0x83202B38
ThreadPool::Result ThreadPool::QueueJob(const Job &job, Thread **ppThread, bool /*bEnableDeferred*/)
{
    if (mbInitialized)
    {
        mThreadMutex.Lock();

        EAT_ASSERT(mnActiveCount <= mnCurrentCount);

        if (mnActiveCount >= mnCurrentCount)
        {
            // No thread is free: start another one if the pool may grow.
            if (mnCurrentCount < (int)mnMaxCount)
                AdjustThreadCount((unsigned int)(mnCurrentCount + 1));
        }

        mJobList.push_back(job);
        FixThreads();

        if (mnPauseCount == 0)
            mThreadCondition.Signal(false);

        mThreadMutex.Unlock();

        if (ppThread != NULL)
            *ppThread = NULL;

        return kResultDeferred;
    }

    return kResultError;
}

/**
  \brief Queues a job that calls pRunnable->Run(pContext).
  \param pRunnable        The object to run.
  \param pContext         Passed to Run.
  \param ppThread         If not NULL, receives NULL (see QueueJob).
  \param bEnableDeferred  Passed to QueueJob (which always queues the job).
  \return                 The job id (for WaitForJobCompletion), or kResultError.
*/
// 0x83202CE8
int ThreadPool::Begin(IRunnable *pRunnable, void *pContext, Thread **ppThread, bool bEnableDeferred)
{
    const int nJobID = ++mnLastJobID;

    Job job;
    job.mnJobID = nJobID;
    job.mpRunnable = pRunnable;
    job.mpFunction = NULL;
    job.mpContext = pContext;

    if (QueueJob(job, ppThread, bEnableDeferred) != kResultError)
        return nJobID;

    return kResultError;
}

/**
  \brief Queues a job that calls pFunction(pContext).
  \param pFunction        The function to run.
  \param pContext         Passed to pFunction.
  \param ppThread         If not NULL, receives NULL (see QueueJob).
  \param bEnableDeferred  Passed to QueueJob (which always queues the job).
  \return                 The job id (for WaitForJobCompletion), or kResultError.
*/
// 0x83202D70
int ThreadPool::Begin(int (*pFunction)(void *), void *pContext, Thread **ppThread, bool bEnableDeferred)
{
    const int nJobID = ++mnLastJobID;

    Job job;
    job.mnJobID = nJobID;
    job.mpRunnable = NULL;
    job.mpFunction = pFunction;
    job.mpContext = pContext;

    if (QueueJob(job, ppThread, bEnableDeferred) != kResultError)
        return nJobID;

    return kResultError;
}

/**
  \brief Waits until a job, or the pool's jobs, are done, polling every 10 milliseconds.
  \param nJob             The id Begin returned, or -1 for the pool's jobs as jobWait says.
  \param jobWait          With nJob -1: kJobWaitAll waits for the queued and running jobs,
                          kJobWaitCurrent only for the running ones, kJobWaitNone not at all.
  \param timeoutAbsolute  Absolute time to stop waiting at.
  \return                 kResultOK when the jobs are done (or job nJob does not exist),
                          kResultTimeout otherwise.
*/
// 0x832009E0
int ThreadPool::WaitForJobCompletion(int nJob, JobWait jobWait, const ThreadTime &timeoutAbsolute)
{
    int nResult = kResultError;

    if (nJob == -1)
    {
        // The jobs are done without the mutex here: the threads need it to finish them.
        if (jobWait == kJobWaitNone)
        {
            nResult = kResultOK;
        }
        else if (jobWait == kJobWaitCurrent)
        {
            while ((mnActiveCount != 0) && (GetThreadTime() < timeoutAbsolute))
                ThreadSleep(10);

            nResult = (mnActiveCount == 0) ? kResultOK : kResultTimeout;
        }
        else
        {
            while (((mnActiveCount != 0) || !mJobList.empty()) && (GetThreadTime() < timeoutAbsolute))
                ThreadSleep(10);

            nResult = ((mnActiveCount != 0) || !mJobList.empty()) ? kResultTimeout : kResultOK;
        }
    }
    else
    {
        bool bJobExists;

        for (;;)
        {
            bJobExists = false;

            mThreadMutex.Lock();

            // Is the job still queued...
            for (JobList::iterator it = mJobList.begin(); it != mJobList.end(); ++it)
            {
                const Job &job = *it;

                if (job.mnJobID == nJob)
                {
                    bJobExists = true;
                    nResult = kResultTimeout;
                }
            }

            // ...or being run?
            for (ThreadInfoList::iterator it = mThreadInfoList.begin(); it != mThreadInfoList.end(); ++it)
            {
                const ThreadInfo *const pThreadInfo = *it;

                if (pThreadInfo->mbActive && (pThreadInfo->mCurrentJob.mnJobID == nJob))
                {
                    bJobExists = true;
                    nResult = kResultTimeout;
                }
            }

            mThreadMutex.Unlock();

            if (!bJobExists || (GetThreadTime() >= timeoutAbsolute))
                break;

            ThreadSleep(10);
        }

        if (!bJobExists)
            nResult = kResultOK;
    }

    return nResult;
}

/**
  \brief Pauses or resumes the pool. While paused, queued jobs do not wake waiting threads (busy
         threads still take the next queued job). Pauses nest.
  \param bPause  true to pause, false to undo one pause; undoing the last one wakes the threads
                 if jobs are queued.
*/
// 0x83200DB0
void ThreadPool::Pause(bool bPause)
{
    if (bPause)
    {
        ++mnPauseCount;
    }
    else if (--mnPauseCount == 0)
    {
        mThreadMutex.Lock();

        if (!mJobList.empty())
            mThreadCondition.Signal(true);

        mThreadMutex.Unlock();
    }
}

/**
  \brief Starts threads, or queues empty jobs that end threads, until the pool has nDesiredCount.
         The caller holds the mutex and has checked nDesiredCount against the minimum and maximum.
  \param nDesiredCount  The number of threads the pool is to have.
*/
// 0x83202DF8
void ThreadPool::AdjustThreadCount(unsigned int nDesiredCount)
{
    int nAdjustment = (int)(nDesiredCount - mnCurrentCount);

    while (nAdjustment > 0)
    {
        ThreadInfo *const pThreadInfo = new ThreadInfo;

        pThreadInfo->mbActive = false;
        pThreadInfo->mbQuit = false;
        pThreadInfo->mpThreadPool = this;
        pThreadInfo->mpThread = new Thread;

        AddThread(pThreadInfo);
        pThreadInfo->mpThread->Begin(ThreadFunction, pThreadInfo, &mDefaultThreadParameters);

        nAdjustment--;
    }

    // A thread that takes an empty job ends.
    while (nAdjustment < 0)
    {
        QueueJob(Job(), NULL, true);
        nAdjustment++;
    }

    FixThreads();
}

/**
  \brief Adds a thread to the pool's list and count. The caller holds the mutex.
  \param pThreadInfo  The thread's bookkeeping.
*/
// 0x83200E78
void ThreadPool::AddThread(ThreadInfo *pThreadInfo)
{
    mThreadInfoList.push_back(pThreadInfo);
    ++mnCurrentCount;
}

/**
  \brief Removes a thread from the pool and frees its Thread and bookkeeping. The caller (the
         ending thread itself) holds the mutex.
  \param pThreadInfo  The thread's bookkeeping.
*/
// 0x832026A0
void ThreadPool::RemoveThread(ThreadInfo *pThreadInfo)
{
    ThreadInfoList::iterator it = mThreadInfoList.find(pThreadInfo);
    EAT_ASSERT(it != mThreadInfoList.end());

    if (it != mThreadInfoList.end())
    {
        delete pThreadInfo->mpThread;
        pThreadInfo->mpThread = NULL;
        mThreadInfoList.erase(it);
        delete pThreadInfo;
        --mnCurrentCount;
    }
}

/**
  \brief Restarts the threads of the pool that have ended unexpectedly. The caller holds the mutex.
*/
// 0x83202A38
void ThreadPool::FixThreads()
{
    for (ThreadInfoList::iterator it = mThreadInfoList.begin(), itEnd = mThreadInfoList.end(); it != itEnd; ++it)
    {
        ThreadInfo *const pThreadInfo = *it;

        if (pThreadInfo->mpThread->GetStatus() == Thread::kStatusEnded)
            pThreadInfo->mpThread->Begin(ThreadFunction, pThreadInfo, &mDefaultThreadParameters);
    }
}

/**
  \brief Allocates and constructs a thread pool with default parameters.
  \return  The new pool, or NULL if the allocation failed.
*/
// 0x83203318
ThreadPool *ThreadPoolFactory::CreateThreadPool()
{
    return new ThreadPool;
}

/**
  \brief Shuts down, destroys and frees a pool made by CreateThreadPool.
  \param pThreadPool  The pool, or NULL.
*/
// 0x83202AF8
void ThreadPoolFactory::DestroyThreadPool(ThreadPool *pThreadPool)
{
    delete pThreadPool;
}

/**
  \brief Returns the memory size ConstructThreadPool needs.
*/
// 0x831FDC90
unsigned int ThreadPoolFactory::GetThreadPoolSize()
{
    return sizeof(ThreadPool);
}

/**
  \brief Constructs a thread pool with default parameters in caller-provided memory.
  \param pMemory  At least GetThreadPoolSize() bytes.
  \return         The pool (at pMemory), or NULL if pMemory is NULL.
*/
// 0x83203368
ThreadPool *ThreadPoolFactory::ConstructThreadPool(void *pMemory)
{
    return new (pMemory) ThreadPool;
}

/**
  \brief Shuts down and destroys a pool made by ConstructThreadPool without freeing its memory.
  \param pThreadPool  The pool.
*/
// 0x832027C0
void ThreadPoolFactory::DestructThreadPool(ThreadPool *pThreadPool)
{
    pThreadPool->~ThreadPool();
}

} // namespace Thread
} // namespace EA
