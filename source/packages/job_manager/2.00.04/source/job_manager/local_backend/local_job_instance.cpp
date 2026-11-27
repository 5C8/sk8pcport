// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobInstance: filling a job slot, running the job with its events, metrics and SleepOn.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (function order
/// from Skate It's job_manager 2.02.00, names of locals are reconstructions); the #line directive puts
/// SleepOn's assert on the binary's line 145.

#include "local_job_instance.h"
#include "job_manager/timer.h"
#include "eaassert/eaassert.h"
#include "job_manager/job_thread_id.h"

#include <new>
#include <xtl.h>

namespace EA {
namespace Jobs {
namespace LocalBackend {

/**
  \brief Makes an empty slot (default entry point, empty event lists, no semaphore).
*/
// 0x83123A38
JobInstance::JobInstance()
    : mBarrierCount(0),
      mBreakOnEntry(false),
      mSleepOnReferenceCount(0),
      mSleepOnSemaphore(0)
{
}

/**
  \brief Releases a finished job's slot: drops the last sleep-on reference and frees the semaphore.
*/
// 0x831218D0
void JobInstance::Clear()
{
    mSleepOnReferenceCount.Zero();

    if (mSleepOnSemaphore)
    {
        mSleepOnSemaphore->~Semaphore();
        GetAllocator().Free(mSleepOnSemaphore, 0);
        mSleepOnSemaphore = 0;
    }
}

/**
  \brief Fills the slot for a new submission.
  \param entryPoint  The job's code and settings.
  \param params      The job's four arguments.
*/
// 0x83121968
void JobInstance::Initialize(const EntryPoint &entryPoint, const unsigned int *params)
{
    mEntryPoint = entryPoint;
    mTicksAtSubmission = GetTicks();

    mParams[0] = params[0];
    mParams[1] = params[1];
    mParams[2] = params[2];
    mParams[3] = params[3];

    mBarrierCount = 0;
    mSleepOnReferenceCount.Reset();
    mBreakOnEntry = entryPoint.GetBreakOnEntry();

    // Only jobs that allow SleepOn get the semaphore sleepers wait on.
    if (entryPoint.GetAllowSleepOn())
    {
        mSleepOnSemaphore = (EA::Thread::Semaphore *)GetAllocator().Alloc(sizeof(EA::Thread::Semaphore), "EA::Jobs::LocalBackend::JobInstance::Initialize::SleepOnSemaphore", 0);
        if (mSleepOnSemaphore)
            new (mSleepOnSemaphore) EA::Thread::Semaphore(0);
    }

    for (int when = 0; when < Event::EVENT_WHEN_NUM; ++when)
        mEventList[when].Clear();
}

/**
  \brief Runs the job: its begin events, the job (breaking into the debugger first if asked), its
         end events; records the run's metrics over the parameters.
*/
// 0x831243E8
void JobInstance::Run()
{
    PlayEventList(Event::EVENT_WHEN_JOB_BEGIN);

    if (mBreakOnEntry)
        DebugBreak();

    const unsigned __int64 ticksAtBegin = GetTicks();

    if (mEntryPoint.GetLocalJob())
        mEntryPoint.GetLocalJob()(mParams[0], mParams[1], mParams[2], mParams[3]);

    mMetrics.mThreadId = GetJobThreadId();
    mMetrics.mTicksAtBegin = ticksAtBegin;
    mMetrics.mTicksAtEnd = GetTicks();

    PlayEventList(Event::EVENT_WHEN_JOB_END);
}

/**
  \brief Wakes one thread sleeping on the job (each woken sleeper wakes the next).
*/
// 0x8311FA08
void JobInstance::NotifySleepers()
{
    if (mSleepOnSemaphore)
        mSleepOnSemaphore->Post();
}

/**
  \brief Runs the events added for one moment of the job, in the order they were added.
  \param when  Begin or end.
*/
// 0x83123AD0
void JobInstance::PlayEventList(Event::When when)
{
    EventList::Iterator it = mEventList[when].GetIterator();
    while (it.Next())
        it->Run();
}

/**
  \brief Counts one more barrier and gives the counter (a barrier event decrements it).
  \return The barrier counter.
*/
// 0x8311FA20
unsigned int *JobInstance::GetAndIncBarrierCount()
{
    ++mBarrierCount;
    return &mBarrierCount;
}

// 0x83123B50
void JobInstance::AddEvent(const Event &event, Event::When when)
{
    mEventList[when].Add(event);
}

/**
  \brief Gives the finished run's metrics and entry point (for the profiling callback).
  \param metrics  Receives them.
*/
// 0x8311FA30
void JobInstance::GetMetrics(JobMetrics &metrics)
{
    metrics.threadId = mMetrics.mThreadId;
    metrics.ticksAtSubmission = mTicksAtSubmission;
    metrics.ticksAtBegin = mMetrics.mTicksAtBegin;
    metrics.ticksAtEnd = mMetrics.mTicksAtEnd;
    metrics.entryPoint = mEntryPoint;
}

// 0x8311FA68
Detail::ReferenceCount &JobInstance::GetSleepOnReferenceCount()
{
    return mSleepOnReferenceCount;
}

#line 138
/**
  \brief Sleeps the calling thread until the job has run (NotifySleepers), then wakes the next
         sleeper.
*/
// 0x83121AA0
void JobInstance::SleepOn()
{
    EA_ASSERT_MSG(GetAllowSleepOn(), "Job Manager: Did you forget to call SetAllowSleepOn?");

    if (mSleepOnSemaphore)
    {
        mSleepOnSemaphore->Wait();
        mSleepOnSemaphore->Post();
    }
}

/**
  \brief Tells whether the job allows SleepOn (it has a semaphore).
*/
// 0x8311FA70
bool JobInstance::GetAllowSleepOn()
{
    return mSleepOnSemaphore != 0;
}

} // namespace LocalBackend
} // namespace Jobs
} // namespace EA
