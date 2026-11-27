// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LocalBackend: job submission, the lock-free job table, the job threads and the garbage collector
/// of the local (CPU thread) scheduler.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (function order
/// from Skate It's job_manager 2.02.00, names of locals are reconstructions); the #line directives put
/// the asserts on the binary's lines. The unity build (BB_runtime) defines gTimeOutCallback and the
/// GetAllocator / EntryPoint / Event bodies earlier, which this file's code inlines.

#include "local_backend.h"
#include "local_job_instance.h"
#include "job_manager/job_scheduler.h"
#include "job_manager/timer.h"
#include "eaassert/eaassert.h"

#include <xtl.h>

namespace EA {
namespace Jobs {
namespace LocalBackend {

namespace {

/// Job metrics handed to the profiling callback per call.
enum { kMetricsBatchSize = 23 };

/// Seconds AddNotReady looks for a free job slot before it asks the time-out callback (a macro: the
/// binary compares with a pooled literal, a const float here would have storage of its own).
#define JM_ADD_JOB_TIME_OUT_SECONDS 12.0f

} // namespace

/**
  \brief Makes the job table (queueSize free slots) and the thread table (no thread started).
  \param queueSize    Number of job slots.
  \param threadEvent  The event idle job threads sleep on.
*/
// 0x83123B68
LocalBackend::LocalBackend(int queueSize, Detail::ThreadEvent &threadEvent)
    : mJobInstances(0),
      mQueueSize(queueSize),
      mThreadEvent(threadEvent),
      mSubmissionIdCounter(0),
      mProfilerCallback(0),
      mProfilerContext(0),
      mPreviousSubmissionIndex(0)
{
    mJobInstances = new JobInstance[queueSize];
    mPriorityQueue = new Detail::PriorityQueueEntry[queueSize];
}

/**
  \brief Ends and joins every job thread, collects the finished jobs and frees the tables.
*/
// 0x83123E90
LocalBackend::~LocalBackend()
{
    for (int i = 0; i < MAX_NUM_THREADS; ++i)
        mThreads[i].RequestEnd();

    for (int i = 0; i < MAX_NUM_THREADS; ++i)
        mThreads[i].WaitForEnd();

    TryToRunJobInstanceGarbageCollector();

    delete[] mJobInstances;
    delete[] mPriorityQueue;
}

/**
  \brief Gets the write that enables a job instance (see PriorityQueueEntry::GetEnabler).
  \param jih       The job instance.
  \param location  Receives the address to write.
  \param value     Receives the value to write there.
*/
// 0x8311F770
void LocalBackend::GetEnabler(JobInstanceHandle jih, unsigned int *&location, unsigned int &value) const
{
    Detail::PriorityQueueEntry::GetEnabler(reinterpret_cast<const unsigned __int64 *>(&mPriorityQueue[jih.GetIndex()]), location, value);
}

#line 62
/**
  \brief The job instance a handle refers to, if the handle is still current.
  \param jih  The handle.
  \return     The instance, or NULL once its slot holds another submission.
*/
// 0x8311F7B0
JobInstance *LocalBackend::ToJobInstance(const JobInstanceHandle &jih)
{
    EA_ASSERT(static_cast<int>(jih.GetIndex()) < mQueueSize);

    if (jih.GetSubmissionId() == mPriorityQueue[jih.GetIndex()].GetSubmissionId())
        return &mJobInstances[jih.GetIndex()];

    return 0;
}

// 0x8311F868
const JobInstance *LocalBackend::ToJobInstance(const JobInstanceHandle &jih) const
{
    return const_cast<LocalBackend *>(this)->ToJobInstance(jih);
}

#line 80
/**
  \brief Submits a job that waits for its enabler: claims a free slot (searching on from the last
         submission) and fills its instance. With no free slot it collects finished jobs and searches
         again; after JM_ADD_JOB_TIME_OUT_SECONDS it asks the time-out callback whether to keep trying.
  \param entryPoint  The job's code and settings.
  \param params      The job's four arguments.
  \return            The new instance, or a null handle if the time-out callback gave up.
*/
// 0x83124028
JobInstanceHandle LocalBackend::AddNotReady(const EntryPoint &entryPoint, const unsigned int *params)
{
    EA_ASSERT(JOB_ENVIRONMENT_LOCAL == entryPoint.GetEnvironment());

    // A job with no thread to run it would never finish.
    EA_ASSERT_MSG(GetNumThreads() > 0, "Job Manager: trying to add a local job without at least one thread available to run it. Did you forget to call StartWithDefaultThreads(JobScheduler&) or JobScheduler::AddThread(...) perhaps?");

    const unsigned __int64 submissionId = mSubmissionIdCounter.Increment();
    const unsigned __int64 startTicks = GetTicks();

    int index = mPreviousSubmissionIndex + 1;
    for (;;)
    {
        for (; index < mQueueSize; ++index)
        {
            if (mPriorityQueue[index].NotInQueue())
            {
                const Detail::PriorityQueueEntry entry(Detail::PriorityQueueEntry::AWAITING_NOTIFICATION, (unsigned char)entryPoint.GetPriority(),
                                                       submissionId, (unsigned char)entryPoint.GetAffinity());

                // Another thread may claim the slot first: only a swap from NOT_IN_QUEUE makes it ours.
                const Detail::PriorityQueueEntry previous(InterlockedCompareExchange64((LONG64 volatile *)&mPriorityQueue[index],
                                                                                       entry.GetValue(), Detail::PriorityQueueEntry::NOT_IN_QUEUE));
                if (previous.NotInQueue())
                {
                    mJobInstances[index].Initialize(entryPoint, params);
                    mPreviousSubmissionIndex = index;
                    return JobInstanceHandle(this, (unsigned short)index, submissionId);
                }
            }
        }

        // The table is full: free the finished jobs' slots and search it again from the start.
        index = 0;
        TryToRunJobInstanceGarbageCollector();

#line 136
        if ((TicksToSeconds(GetTicks() - startTicks) >= JM_ADD_JOB_TIME_OUT_SECONDS) && GetTimeOutCallback() && !GetTimeOutCallback()())
        {
            EA_FAIL_MSG("Job Manager - Failed to add job to queue, too dangerous to continue");
            return JobInstanceHandle();
        }
    }
}

/**
  \brief Frees the slots of finished jobs (unless another thread is already doing it, then it just
         yields): reports their metrics to the profiling callback, in batches, and clears them. A
         job some thread still sleeps on keeps its slot until the last sleeper has left.
*/
// 0x83123690
void LocalBackend::TryToRunJobInstanceGarbageCollector()
{
    static EA::Thread::AtomicInt<unsigned int> sGarbageCollectorLock(0);

    Detail::AutoTryLock lock(sGarbageCollectorLock.SetValueConditional(1, 0), sGarbageCollectorLock);
    if (!lock.HoldingLock())
    {
        EA::Thread::ThreadSleep();
        return;
    }

    JobMetrics metrics[kMetricsBatchSize];
    int numMetrics = 0;

    for (int i = 0; i < mQueueSize; ++i)
    {
        if (mPriorityQueue[i].IsDone())
        {
            // Taking the last sleep-on reference fails while a thread sleeps on the job.
            if (!mJobInstances[i].GetAllowSleepOn() || mJobInstances[i].GetSleepOnReferenceCount().Zero())
            {
                if (mProfilerCallback)
                {
                    mJobInstances[i].GetMetrics(metrics[numMetrics]);
                    if (++numMetrics == kMetricsBatchSize)
                    {
                        mProfilerCallback(metrics, kMetricsBatchSize, mProfilerContext);
                        numMetrics = 0;
                    }
                }

                mJobInstances[i].Clear();
                mPriorityQueue[i].MakeAvailableToAllThreads();
            }
        }
    }

    if ((numMetrics > 0) && mProfilerCallback)
        mProfilerCallback(metrics, numMetrics, mProfilerContext);
}

/**
  \brief Number of submitted jobs that have not finished.
*/
// 0x83121478
int LocalBackend::GetNumJobsInFlight() const
{
    int numJobsInFlight = 0;

    for (int i = 0; i < mQueueSize; ++i)
    {
        if (!mPriorityQueue[i].IsDone() && !mPriorityQueue[i].NotInQueue())
            ++numJobsInFlight;
    }

    return numJobsInFlight;
}

#line 196
/**
  \brief Starts a job thread in the first free thread slot.
  \param jtp  The thread's parameters.
  \return     The thread, or a null handle if every slot is in use.
*/
// 0x83121510
JobThreadHandle LocalBackend::AddThread(const JobThreadParameters &jtp)
{
    for (int i = 0; i < MAX_NUM_THREADS; ++i)
    {
        if (mThreads[i].NotInUse())
        {
            mThreads[i].Start(jtp, *this);
            return JobThreadHandle(this, i);
        }
    }

    EA_FAIL_MSG("Job Manager: trying to start more threads than we have room for");
    return JobThreadHandle();
}

/**
  \brief Number of job threads started (and not joined).
*/
// 0x8311F870
int LocalBackend::GetNumThreads() const
{
    int numThreads = MAX_NUM_THREADS;

    for (int i = 0; i < MAX_NUM_THREADS; ++i)
    {
        if (mThreads[i].NotInUse())
            --numThreads;
    }

    return numThreads;
}

// 0x831215D8
void LocalBackend::RequestEnd(JobThreadHandle jth)
{
    mThreads[jth.Handle()].RequestEnd();
}

// 0x83121600
void LocalBackend::WaitForEnd(JobThreadHandle jth)
{
    mThreads[jth.Handle()].WaitForEnd();
}

/**
  \brief Tells whether a job instance has finished (a handle whose slot was reused counts as done).
*/
// 0x83121668
bool LocalBackend::IsDone(JobInstanceHandle jih) const
{
    if (ToJobInstance(jih))
        return mPriorityQueue[jih.GetIndex()].IsDone();

    return true;
}

// 0x8311F8D8
JobThreadHandle LocalBackend::GetThreadHandle(int index)
{
    return JobThreadHandle(this, index);
}

// 0x8311F8E8
unsigned __int64 LocalBackend::GetThreadId(JobThreadHandle jth) const
{
    return ToJobThreadId(mThreads[jth.Handle()].GetId());
}

#line 259
/**
  \brief The parameters a job thread was started with.
*/
// 0x83121710
JobThreadParameters LocalBackend::GetThreadParameters(JobThreadHandle jth) const
{
    EA_ASSERT(jth.Valid());
    return mThreads[jth.Handle()].GetParameters();
}

#line 266
/**
  \brief Adds an event played when a job instance begins or ends (before it is enabled).
*/
// 0x83124338
void LocalBackend::AddEvent(JobInstanceHandle jih, const Event &event, Event::When when)
{
    JobInstance *ji = ToJobInstance(jih);
    EA_ASSERT(ji && mPriorityQueue[jih.GetIndex()].AwaitingNotification());
    ji->AddEvent(event, when);
}

#line 272
/**
  \brief Adds a barrier to a job instance: an event that enables the job (writes its enabler) and
         that other jobs play when they end.
  \return The barrier event.
*/
// 0x831217D0
Event LocalBackend::AddBarrier(JobInstanceHandle jih)
{
    JobInstance *ji = ToJobInstance(jih);
    EA_ASSERT(ji && mPriorityQueue[jih.GetIndex()].AwaitingNotification());

    unsigned int *writeLocation = 0;
    unsigned int writeValue = 0;
    GetEnabler(jih, writeLocation, writeValue);

    return Event(Event::EVENT_TYPE_WRITE, writeValue, writeLocation, ji->GetAndIncBarrierCount());
}

#line 286
/**
  \brief Sleeps the calling thread until a job instance is done (the job must allow it).
*/
// 0x83123930
void LocalBackend::SleepOn(JobInstanceHandle jih)
{
    if (!IsDone(jih))
    {
        JobInstance *ji = ToJobInstance(jih);
        if (ji)
        {
            EA_ASSERT_MSG(ji->GetAllowSleepOn(), "Job Manager: Did you forget to call SetAllowSleepOn?");

            // The reference keeps the garbage collector from freeing the semaphore under the sleeper.
            Detail::ReferenceCount::AutoScope scope(ji->GetSleepOnReferenceCount());
            if (scope.Valid())
            {
                if (!IsDone(jih))
                    ji->SleepOn();
            }
        }
    }
}

// 0x8311F928
void LocalBackend::SetProfilingCallback(void (*profilingCallback)(const JobMetrics *, int, void *))
{
    mProfilerCallback = profilingCallback;
}

// 0x8311F930
void LocalBackend::SetProfilingContext(void *context)
{
    mProfilerContext = context;
}

/**
  \brief Reports the finished jobs' metrics now (by running the garbage collector).
*/
// 0x83123A30
void LocalBackend::FlushProfile()
{
    TryToRunJobInstanceGarbageCollector();
}

/**
  \brief Runs the best ready job the affinity allows, on the calling thread.
  \param affinity  The jobs the thread may run.
  \return          true if a job was run.
*/
// 0x83124658
bool LocalBackend::RunSingleJob(JobAffinity affinity)
{
    // Entries are ordered by their values: status, then (complemented) affinity, then priority, then
    // submission id. Setting the affinity bits this thread may not run makes those jobs sort last.
    Detail::PriorityQueueEntry affinityMask(0);
    affinityMask.SetAffinity((unsigned char)affinity);

    unsigned __int64 bestValue = Detail::PriorityQueueEntry::NOT_IN_QUEUE;
    int bestIndex = -1;
    for (int i = 0; i < mQueueSize; ++i)
    {
        const unsigned __int64 value = mPriorityQueue[i].GetValue() | affinityMask.GetValue();
        if (value < bestValue)
        {
            bestValue = value;
            bestIndex = i;
        }
    }

    if (bestIndex < 0)
        return false;

    const Detail::PriorityQueueEntry entry(mPriorityQueue[bestIndex].GetValue());
    if (!(unsigned char)(affinity & entry.GetAffinity()) || !entry.IsReadyToRun())
        return false;

    // Claim the job; another thread may have taken it since it was read.
    const bool claimed = ((unsigned __int64)InterlockedCompareExchange64((LONG64 volatile *)&mPriorityQueue[bestIndex], entry.GetRunningValue(), entry.GetValue()) == entry.GetValue());
    if (!claimed)
        return false;

    JobInstance *ji = &mJobInstances[bestIndex];
    ji->Run();

    if (ji->GetAllowSleepOn())
    {
        // Hold a reference while marking the job done, so its semaphore outlives the notification.
        ji->GetSleepOnReferenceCount().Increment();
        mPriorityQueue[bestIndex].SetValue(mPriorityQueue[bestIndex].GetDoneValue());
        ji->NotifySleepers();
        ji->GetSleepOnReferenceCount().Decrement();
    }
    else
    {
        mPriorityQueue[bestIndex].SetValue(mPriorityQueue[bestIndex].GetDoneValue());
    }

    return true;
}

/**
  \brief Wakes every sleeping job thread (a job became ready).
*/
// 0x8311F938
void LocalBackend::WakeThreads()
{
    mThreadEvent.WakeAll();
}

/**
  \brief Sleeps a job thread on the thread event until WakeThreads or the timeout.
  \param timeoutMs  The timeout in milliseconds.
*/
// 0x8311F9A8
void LocalBackend::PutMeToSleep(unsigned int timeoutMs)
{
    mThreadEvent.Sleep(timeoutMs);
}

} // namespace LocalBackend
} // namespace Jobs
} // namespace EA
