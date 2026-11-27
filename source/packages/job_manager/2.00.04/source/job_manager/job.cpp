// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Job: a job object with its entry point, parameters, dependencies and events, for job trees.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (parameter and
/// local names from the Skate 2 PDB, job_manager 2.05.02); the #line directives put the asserts on the
/// binary's lines. The JobInstanceHandle and JobScheduler calls are inlined by the unity build.

#include "job_manager/job.h"
#include "job_manager/job_scheduler.h"
#include "job_manager/job_instance_handle.h"
#include "eaassert/eaassert.h"

#if defined(EA_PLATFORM_XENON)
// Reads a general-purpose register (a compiler intrinsic).
extern "C" unsigned int __gregister_get(unsigned int);
#pragma intrinsic(__gregister_get)
#else
#include <xtl.h>    // GetCurrentThreadStackLimits: the PC twin of the r1 back-chain walk
#endif

namespace EA {
namespace Jobs {

/**
  \brief Makes an empty job with the default entry point.
  \param name  The job's name (NULL for none).
*/
// 0x83122698
Job::Job(const char *name)
{
    Clear();
    SetName(name);
}

/**
  \brief Frees the job's dependency, dependent and event lists.
*/
// 0x83122780
Job::~Job()
{
}

/**
  \brief Resets the job: default entry point, no parameters, no dependencies, dependents or events.
*/
// 0x83120A18
void Job::Clear()
{
    mEntryPoint = EntryPoint();
    mBreadCrumb = VISIT_NOT_INITIALIZED;
    for (int i = 0; i < MAX_NUM_PARAMS; ++i)
        mParams[i] = 0;

    mDependencies.Clear();
    mDependents.Clear();
    for (int when = 0; when < Event::EVENT_WHEN_NUM; ++when)
        mEvents[when].Clear();
}

/**
  \brief Sets the four parameters the entry point is called with.
*/
// 0x8311E748
void Job::SetParams(unsigned int param0, unsigned int param1, unsigned int param2, unsigned int param3)
{
    mParams[0] = param0;
    mParams[1] = param1;
    mParams[2] = param2;
    mParams[3] = param3;
}

/**
  \brief Enables the job's instance (it must have been added to a scheduler).
*/
// 0x83120B30
void Job::Enable()
{
    mJobInstanceHandle.Enable();
}

/**
  \brief Gets the write that enables the job's instance.
  \param location  Receives the address to write.
  \param value     Receives the value to write there.
*/
// 0x83120BA0
void Job::GetEnabler(unsigned int *&location, unsigned int &value) const
{
    mJobInstanceHandle.GetEnabler(location, value);
}

/**
  \brief Waits until the job is done (nothing to wait on before it has been added).
  \param waitOnCallback   Asked between checks; WAIT_ON_CANCEL stops the wait (NULL: wait).
  \param callbackContext  Its argument.
  \param sleepInMs        Time to sleep between checks (negative: do not sleep).
*/
// 0x83122868
void Job::WaitOn(WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs) const
{
    if (mJobInstanceHandle.Valid())
        mJobInstanceHandle.WaitOn(waitOnCallback, callbackContext, sleepInMs);
}

#line 68
/**
  \brief Sleeps the calling thread until the job is done (the job must allow sleeping on it).
*/
// 0x83120BC8
void Job::SleepOn() const
{
    EA_ASSERT_MSG(mEntryPoint.GetAllowSleepOn(), "Job Manager: Did you forget to call SetAllowSleepOn?");
    if (mJobInstanceHandle.Valid())
        mJobInstanceHandle.SleepOn();
}

/**
  \brief The job this job depends on at index i.
*/
// 0x83120C98
Job *Job::GetDependency(int i) const
{
    return mDependencies[i].mJob;
}

/**
  \brief The job that depends on this job at index i.
*/
// 0x83120CC0
Job *Job::GetDependent(int i) const
{
    return mDependents[i];
}

#line 88
/**
  \brief Tells whether the job is done (a job never added counts as done).
*/
// 0x83120CE8
bool Job::IsDone() const
{
    EA_ASSERT(mJobInstanceHandle.Valid());
    if (mJobInstanceHandle.Valid())
        return mJobInstanceHandle.IsDone();
    return true;
}

/**
  \brief The number of jobs this job depends on.
*/
// 0x83120E00
int Job::GetNumDependencies() const
{
    return mDependencies.ListSize();
}

/**
  \brief The number of jobs that depend on this job.
*/
// 0x83120E60
int Job::GetNumDependents() const
{
    return mDependents.ListSize();
}

/**
  \brief The job's data (parameter 1, set by SetData).
*/
// 0x8311E760
void *Job::GetData() const
{
    return reinterpret_cast<void *>(mParams[1]);
}

/**
  \brief The size of the job's data (parameter 2, set by SetData).
*/
// 0x8311E768
unsigned int Job::GetDataSize() const
{
    return mParams[2];
}

#line 129
/**
  \brief Sets the job's data, passed as parameters 1 (address) and 2 (size); it must not be on the stack.
  \param data  The data (NULL with size 0 for none).
  \param size  Its size.
*/
// 0x8311E770
void Job::SetData(void *data, unsigned int size)
{
    // The calling thread's stack runs from the current frame (stack_end) up to the outermost frame
    // (stack_begin), found by following the frames' back chain.
#if defined(EA_PLATFORM_XENON)
    uint32_t stack_begin = __gregister_get(1); // r1, the stack pointer
    const uint32_t stack_end = stack_begin;
    while (*reinterpret_cast<uint32_t *>(stack_begin) != 0)
        stack_begin = *reinterpret_cast<uint32_t *>(stack_begin);
    EA_ASSERT_MSG((reinterpret_cast<uint32_t>(data) + size < stack_end || reinterpret_cast<uint32_t>(data) > stack_begin), "Data must not reside on the stack");
#else
    // PC: the same test against the thread's whole stack (no PowerPC back chain to follow).
    ULONG_PTR stack_low, stack_high;
    GetCurrentThreadStackLimits(&stack_low, &stack_high);
    EA_ASSERT_MSG((reinterpret_cast<uintptr_t>(data) + size < stack_low || reinterpret_cast<uintptr_t>(data) >= stack_high), "Data must not reside on the stack");
#endif
#line 157
    EA_ASSERT_MSG((((data == 0) && (size == 0)) || ((data != 0) && (size != 0))), "NULL jobs must have a data size of zero and non-NULL jobs must have non-zero size");

    mParams[1] = reinterpret_cast<uint32_t>(data);
    mParams[2] = size;
}

#line 162
/**
  \brief Makes this job wait for another: it runs only once job has begun or ended (by trigger), and it
         is listed among job's dependents.
*/
// 0x831228B0
void Job::DependsOn(Job *job, Event::When trigger)
{
    EA_ASSERT(job != 0);
    EA_ASSERT_MSG(this != job, "JM ERROR: Attempted to add a job as it's own dependency");
    mDependencies.Add(Dependency(*job, trigger));
    job->mDependents.Add(this);
}

/**
  \brief Adds an event run when the job begins or ends.
  \param event  The event.
  \param when   When it runs.
*/
// 0x83122988
void Job::AddEvent(const Event &event, Event::When when)
{
    mEvents[when].Add(event);
}

#line 175
/**
  \brief One step of JobScheduler::AddTree's walk over a job tree, done once per job and bread crumb.
  \param crumb      The step: add the job not ready, submit its events and dependencies, or enable it
                    when it depends on nothing.
  \param scheduler  The scheduler the tree is added to.
  \return           false when the job had already been visited with this crumb.
*/
// 0x83122998
bool Job::PrivateVisit(Job::PrivateVisitorBreadCrumb crumb, JobScheduler &scheduler)
{
    if (mBreadCrumb == crumb)
        return false;
    mBreadCrumb = crumb;

    if (crumb == VISIT_ADD_JOB_NOT_READY)
    {
        mJobInstanceHandle = scheduler.AddNotReady(mEntryPoint, mParams);
    }
    else if (crumb == VISIT_SUBMIT_EVENTS_AND_DEPS)
    {
        EA_ASSERT(mJobInstanceHandle.Valid());

        // Each dependency holds this job back with a barrier: an event of this job's instance that the
        // job it depends on runs when it begins or ends.
        if (mDependencies.ListSize() != 0)
        {
            Dependencies::Iterator it = mDependencies.GetIterator();
            while (it.Next())
            {
                Event event = mJobInstanceHandle.AddBarrier();
                it->mJob->mJobInstanceHandle.AddEvent(event, it->mTrigger);
            }
        }

        // Then the job's own events, for its begin and its end.
        for (int when = 0; when < Event::EVENT_WHEN_NUM; ++when)
        {
            Events::Iterator it = mEvents[when].GetIterator();
            while (it.Next())
                mJobInstanceHandle.AddEvent(*it, static_cast<Event::When>(when));
        }
    }
    else if (crumb == VISIT_ENABLE_IF_ZERO_DEPS)
    {
        EA_ASSERT(mJobInstanceHandle.Valid());
        if (mDependencies.ListSize() == 0)
            mJobInstanceHandle.Enable();
    }
    return true;
}

} // namespace Jobs
} // namespace EA
