// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobScheduler: adds jobs, job trees and job threads, and waits on jobs.

#ifndef JOB_MANAGER_JOB_SCHEDULER_H
#define JOB_MANAGER_JOB_SCHEDULER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "job.h"
#include "job_thread_handle.h"
#include "eathread/eathread_futex.h"

namespace EA {
namespace Jobs {

namespace Detail {
/// Wakes the job threads when work arrives (defined in the job_manager library only).
class ThreadEvent;
} // namespace Detail

class JobThreadParameters;

/// The job scheduler: queues jobs (single entry points or trees of Job objects) for its job threads,
/// and waits on them.
class JobScheduler
{
public:
    enum
    {
        DEFAULT_QUEUE_SIZE = 128,
    };

private:
    Detail::ThreadEvent *mThreadEvent;
    Detail::SchedulerBackend *mSchedulers[1];
    EA::Thread::Futex mLock;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size) { return GetAllocator().Alloc(size, "EA::Jobs::JobScheduler", EA::Allocator::MEM_TEMP, 16, 0); }

    static void *operator new[](unsigned int);

    static void operator delete(void *ptr) { if (ptr != NULL) GetAllocator().Free(ptr, 0); }

    static void operator delete[](void *);

private:
    JobScheduler(const JobScheduler &);

public:
    JobScheduler();

    ~JobScheduler();

    void Initialize(int, int);

    void Destroy();

    void Add(Job &);

    JobInstanceHandle Add(const EntryPoint &, unsigned int, unsigned int, unsigned int, unsigned int);

    JobInstanceHandle Add(const EntryPoint &, const unsigned int *);

    JobInstanceHandle AddNotReady(const EntryPoint &, unsigned int, unsigned int, unsigned int, unsigned int);

    JobInstanceHandle AddNotReady(const EntryPoint &, const unsigned int *);

    void AddTree(Job &);

    void AddJobs(Job *, int);

    JobThreadHandle AddThread(const JobThreadParameters &);

    JobThreadHandle GetThreadHandle(JobEnvironment, int) const;

    int GetNumThreads(JobEnvironment) const;

    void WaitOnAllJobs(WaitOnControl (*)(void *), void *, int) const;

    bool JoinLocalQueueForOneJob(JobAffinity);

    void SetProfilingCallback(void (*)(const JobMetrics *, int, void *));

    void SetProfilingContext(void *);

    void FlushProfile();

private:
    JobScheduler &operator=(const JobScheduler &);

    void AddTreeImpl(Job &, Job::PrivateVisitorBreadCrumb);
};

// Free functions of job_scheduler.cpp (the binary has them; this header is UNPROVEN as their home).
// The time-out callback is called by a wait that looks deadlocked; the SPU print callback does
// nothing on this platform; StartWithDefaultThreads adds five job threads.
void SetTimeOutCallback(bool (*timeOutCallback)());
bool (*GetTimeOutCallback())();
void SetSpuPrintCallback(void (*spuPrintCallback)(const char *));
void (*GetSpuPrintCallback())(const char *);
void StartWithDefaultThreads(JobScheduler &jobScheduler);

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_JOB_SCHEDULER_H
