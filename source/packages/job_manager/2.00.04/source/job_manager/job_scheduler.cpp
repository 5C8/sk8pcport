// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobScheduler: adds jobs, job trees and job threads to the scheduler backends, and waits on them.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (parameter and
/// local names from the Skate 2 PDB, job_manager 2.05.02); the #line directives put the asserts on the
/// binary's lines. Definitions are in the binary's emission order. The unity build inlines the
/// AddNotReady overloads, JobInstanceHandle::Enable and parts of Job::PrivateVisit into the callers.

#include "job_manager/job_scheduler.h"
#include "job_manager/job_thread_parameters.h"
#include "job_manager/timer.h"
#include "job_manager/wait_on.h"
#include "job_manager/detail/scheduler_backend.h"
#include "local_backend/local_backend.h"
#include "detail/thread_event.h"
#include "eaassert/eaassert.h"

namespace EA {
namespace Jobs {

namespace Detail {
// PriorityQueueEntry's constants (declared in detail/priority_queue_entry.h; see the note there).
const unsigned __int64 PriorityQueueEntry::NOT_IN_QUEUE = 0xFFFFFFFFFFFFFFFFui64;
const unsigned __int64 PriorityQueueEntry::SUBMISSION_ID_MASK = 0x0001FFFFFFFFFFFFui64;
} // namespace Detail

/**
  \brief Makes a scheduler with no backend; Initialize creates it.
*/
// 0x8311EEF0
JobScheduler::JobScheduler()
{
    mSchedulers[JOB_ENVIRONMENT_LOCAL] = 0;
    mThreadEvent = 0;
}

/**
  \brief Destroys the backend and the thread event (Destroy).
*/
// 0x83123B60
JobScheduler::~JobScheduler()
{
    Destroy();
}

#line 30
/**
  \brief Creates the thread event and the local backend.
  \param functionJobQueueSize   Size of the local backend's job queue.
  \param spuThreadJobQueueSize  Unused on this platform (no SPUs).
*/
// 0x83124498
void JobScheduler::Initialize(int functionJobQueueSize, int spuThreadJobQueueSize)
{
    EA_ASSERT(mThreadEvent == 0);
    mThreadEvent = new Detail::ThreadEvent;

    EA_ASSERT(mSchedulers[JOB_ENVIRONMENT_LOCAL] == 0);
    mSchedulers[JOB_ENVIRONMENT_LOCAL] = new LocalBackend::LocalBackend(functionJobQueueSize, *mThreadEvent);
}

/**
  \brief Adds a job instance that does not run until it is enabled.
  \param entryPoint  The job's code and settings.
  \param param0      The job's parameters.
  \param param1
  \param param2
  \param param3
  \return            The job instance.
*/
// 0x831210C8
JobInstanceHandle JobScheduler::AddNotReady(const EntryPoint &entryPoint, unsigned int param0, unsigned int param1, unsigned int param2, unsigned int param3)
{
    const unsigned int params[4] = { param0, param1, param2, param3 };
    return AddNotReady(entryPoint, params);
}

/**
  \brief Adds a job instance that does not run until it is enabled.
  \param entryPoint  The job's code and settings.
  \param params      The job's four parameters.
  \return            The job instance.
*/
// 0x8311EF30
JobInstanceHandle JobScheduler::AddNotReady(const EntryPoint &entryPoint, const unsigned int *params)
{
    return mSchedulers[entryPoint.GetEnvironment()]->AddNotReady(entryPoint, params);
}

/**
  \brief Adds a job instance and enables it.
  \param ep      The job's code and settings.
  \param param0  The job's parameters.
  \param param1
  \param param2
  \param param3
  \return        The job instance.
*/
// 0x83121128
JobInstanceHandle JobScheduler::Add(const EntryPoint &ep, unsigned int param0, unsigned int param1, unsigned int param2, unsigned int param3)
{
    JobInstanceHandle jobInstanceHandle = AddNotReady(ep, param0, param1, param2, param3);
    jobInstanceHandle.Enable();
    return jobInstanceHandle;
}

/**
  \brief Adds a job instance and enables it.
  \param ep      The job's code and settings.
  \param params  The job's four parameters.
  \return        The job instance.
*/
// 0x8311EF80
JobInstanceHandle JobScheduler::Add(const EntryPoint &ep, const unsigned int *params)
{
    JobInstanceHandle jobInstanceHandle = AddNotReady(ep, params);
    jobInstanceHandle.Enable();
    return jobInstanceHandle;
}

/**
  \brief Adds a job object: its instance, its barriers and events, then enables it if it depends on
         no other job.
  \param job  The job.
*/
// 0x83122DA8
void JobScheduler::Add(Job &job)
{
    job.PrivateVisit(Job::VISIT_ADD_JOB_NOT_READY, *this);
    job.PrivateVisit(Job::VISIT_SUBMIT_EVENTS_AND_DEPS, *this);
    job.PrivateVisit(Job::VISIT_ENABLE_IF_ZERO_DEPS, *this);
}

/**
  \brief Adds an array of job objects, each step for all of them before the next, so the jobs can
         depend on one another.
  \param jobs     The jobs.
  \param numJobs  Their number.
*/
// 0x83122EF0
void JobScheduler::AddJobs(Job *jobs, int numJobs)
{
    for (int i = 0; i < numJobs; ++i)
        jobs[i].PrivateVisit(Job::VISIT_ADD_JOB_NOT_READY, *this);
    for (int i = 0; i < numJobs; ++i)
        jobs[i].PrivateVisit(Job::VISIT_SUBMIT_EVENTS_AND_DEPS, *this);
    for (int i = 0; i < numJobs; ++i)
        jobs[i].PrivateVisit(Job::VISIT_ENABLE_IF_ZERO_DEPS, *this);
}

/**
  \brief Visits a job and, the first time, the jobs it depends on and that depend on it (recursive
         form of AddTree's walk).
  \param job    The job.
  \param crumb  The visiting step.
*/
// 0x831230D0
void JobScheduler::AddTreeImpl(Job &job, Job::PrivateVisitorBreadCrumb crumb)
{
    if (job.PrivateVisit(crumb, *this))
    {
        for (int i = 0; i < job.GetNumDependencies(); ++i)
            AddTreeImpl(*job.GetDependency(i), crumb);
        for (int i = 0; i < job.GetNumDependents(); ++i)
            AddTreeImpl(*job.GetDependent(i), crumb);
    }
}

#line 135
/**
  \brief Adds every job of a job tree (all jobs reachable through dependencies and dependents),
         each step for all of them before the next.
  \param jobInTree  Any job of the tree.
*/
// 0x831231A0
void JobScheduler::AddTree(Job &jobInTree)
{
    enum { maxJobsAddTreeCanDo = 1024 };
    Job *jobsToAdd[maxJobsAddTreeCanDo];
    unsigned int current = 0;
    unsigned int next = 1;

    // Breadth-first walk: each job is added not ready the first time it is reached, and queued in
    // jobsToAdd to have its own dependencies and dependents walked.
    jobInTree.PrivateVisit(Job::VISIT_ADD_JOB_NOT_READY, *this);
    jobsToAdd[0] = &jobInTree;
    do
    {
        Job *job = jobsToAdd[current];

        const int numDependencies = job->GetNumDependencies();
        for (int i = 0; i < numDependencies; ++i)
        {
            Job *dependency = job->GetDependency(i);
            if (dependency->GetCrumb() != Job::VISIT_ADD_JOB_NOT_READY)
            {
                dependency->PrivateVisit(Job::VISIT_ADD_JOB_NOT_READY, *this);
                jobsToAdd[next++] = dependency;
                EA_ASSERT(next < maxJobsAddTreeCanDo);
            }
        }

        // Then the jobs that depend on this one, the same way (a tree is walked in both directions,
        // so any of its jobs can be passed in).
        const int numDependents = job->GetNumDependents();
        for (int i = 0; i < numDependents; ++i)
        {
            Job *dependent = job->GetDependent(i);
            if (dependent->GetCrumb() != Job::VISIT_ADD_JOB_NOT_READY)
            {
                dependent->PrivateVisit(Job::VISIT_ADD_JOB_NOT_READY, *this);
                jobsToAdd[next++] = dependent;
                EA_ASSERT(next < maxJobsAddTreeCanDo);
            }
        }

        ++current;
    }
    while (current != next);

    // Then every job's barriers and events, then enable the jobs that depend on none.
    for (unsigned int i = 0; i < current; ++i)
        jobsToAdd[i]->PrivateVisit(Job::VISIT_SUBMIT_EVENTS_AND_DEPS, *this);
    for (unsigned int i = 0; i < current; ++i)
        jobsToAdd[i]->PrivateVisit(Job::VISIT_ENABLE_IF_ZERO_DEPS, *this);
}

/**
  \brief Waits until no job is in flight.
  \param waitOnCallback   Asked between checks; WAIT_ON_CANCEL stops the wait (NULL: wait).
  \param callbackContext  Its argument.
  \param sleepInMs        Time to sleep between checks (negative: do not sleep).
*/
// 0x831211D0
void JobScheduler::WaitOnAllJobs(WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs) const
{
    bool printedDeadlockWarning = false;
    const unsigned __int64 startTicks = GetTicks();
    while ((mSchedulers[JOB_ENVIRONMENT_LOCAL]->GetNumJobsInFlight() != 0)
           && Detail::WaitOnYieldHelper(waitOnCallback, callbackContext, sleepInMs, startTicks, printedDeadlockWarning))
    {
    }
}

#line 208
/**
  \brief Starts a job thread in a backend.
  \param jtp  The thread's environment and parameters.
  \return     The new thread.
*/
// 0x83121248
JobThreadHandle JobScheduler::AddThread(const JobThreadParameters &jtp)
{
    EA_ASSERT(jtp.environment < JOB_ENVIRONMENT_NUM);
    EA::Thread::AutoFutex autoFutex(mLock);
    return mSchedulers[jtp.environment]->AddThread(jtp);
}

/**
  \brief Deletes the backend and the thread event.
*/
// 0x83123588
void JobScheduler::Destroy()
{
    for (int env = 0; env < JOB_ENVIRONMENT_NUM; ++env)
    {
        delete mSchedulers[env];
        mSchedulers[env] = 0;
    }

    delete mThreadEvent;
    mThreadEvent = 0;
}

/**
  \brief Sets the context passed to the profiling callback.
*/
// 0x8311F010
void JobScheduler::SetProfilingContext(void *context)
{
    mSchedulers[JOB_ENVIRONMENT_LOCAL]->SetProfilingContext(context);
}

/**
  \brief Sets the callback that receives each job's metrics.
*/
// 0x8311F028
void JobScheduler::SetProfilingCallback(void (*c)(const JobMetrics *, int, void *))
{
    mSchedulers[JOB_ENVIRONMENT_LOCAL]->SetProfilingCallback(c);
}

/**
  \brief Hands the profiling records gathered so far to the callback.
*/
// 0x8311F040
void JobScheduler::FlushProfile()
{
    mSchedulers[JOB_ENVIRONMENT_LOCAL]->FlushProfile();
}

#line 252
/**
  \brief The number of job threads of an environment.
*/
// 0x8311F058
int JobScheduler::GetNumThreads(JobEnvironment env) const
{
    EA_ASSERT(env < JOB_ENVIRONMENT_NUM);
    return mSchedulers[env]->GetNumThreads();
}

#line 259
/**
  \brief A job thread of an environment, by index.
*/
// 0x8311F0F0
JobThreadHandle JobScheduler::GetThreadHandle(JobEnvironment env, int index) const
{
    EA_ASSERT(env < JOB_ENVIRONMENT_NUM);
    return mSchedulers[env]->GetThreadHandle(index);
}

/**
  \brief Runs one queued job on the calling thread, if the backend can.
  \param affinity  Which jobs may run.
  \return          true if a job ran.
*/
// 0x8311F188
bool JobScheduler::JoinLocalQueueForOneJob(JobAffinity affinity)
{
    return mSchedulers[JOB_ENVIRONMENT_LOCAL]->RunSingleJob(affinity);
}

namespace {

/// Called by a wait that looks deadlocked (see Detail::WaitOnYieldHelper).
bool (*gTimeOutCallback)() = 0;

} // namespace

/**
  \brief Sets the callback called when a wait looks deadlocked.
*/
// 0x8311F1A0
void SetTimeOutCallback(bool (*timeOutCallback)())
{
    gTimeOutCallback = timeOutCallback;
}

/**
  \brief The callback called when a wait looks deadlocked.
*/
// 0x8311F1B0
bool (*GetTimeOutCallback())()
{
    return gTimeOutCallback;
}

/**
  \brief Sets the callback that prints SPU jobs' output: nothing to do on this platform (no SPUs).
*/
// 0x8311F1C0
void SetSpuPrintCallback(void (*)(const char *))
{
}

/**
  \brief The SPU print callback: none on this platform.
*/
// 0x8311F1C8
void (*GetSpuPrintCallback())(const char *)
{
    return 0;
}

/**
  \brief Starts five local job threads, on hardware threads 1 to 5 (the main thread keeps 0).
  \param jobScheduler  The scheduler.
*/
// 0x83121360 (file UNPROVEN: emitted between job_scheduler.cpp's and local_backend.cpp's functions)
void StartWithDefaultThreads(JobScheduler &jobScheduler)
{
    for (int i = 0; i < 5; ++i)
    {
        JobThreadParameters jtp;
        jtp.processor = i + 1;
        jobScheduler.AddThread(jtp);
    }
}

} // namespace Jobs
} // namespace EA
