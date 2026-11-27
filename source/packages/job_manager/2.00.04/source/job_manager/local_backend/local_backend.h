// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LocalBackend: the scheduler backend that runs jobs on CPU threads (JOB_ENVIRONMENT_LOCAL).
///
/// The library shipped without debug info, so this file was rebuilt from the binary (layout from the
/// constructor, 1328 bytes; member names from Skate It's job_manager 2.02.00 / the Skate 2 PDB, which
/// have no thread event member and order the first members differently). The includes follow the
/// unity build's emission order of their inlines (priority_queue_entry.h, local_job_thread.h,
/// reference_count.h, thread_event.h, then this class's operator new).

#ifndef JOB_MANAGER_LOCAL_BACKEND_LOCAL_BACKEND_H
#define JOB_MANAGER_LOCAL_BACKEND_LOCAL_BACKEND_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "eathread/eathread_atomic.h"
#include "job_manager/allocator.h"
#include "job_manager/detail/priority_queue_entry.h"
#include "job_manager/detail/scheduler_backend.h"
#include "local_job_thread.h"
#include "../detail/reference_count.h"
#include "../detail/thread_event.h"

namespace EA {
namespace Jobs {
namespace LocalBackend {

class JobInstance;

/// The local scheduler: a fixed table of job slots (a priority queue entry and a JobInstance each),
/// claimed and handed between threads with 64-bit compare-and-swaps, and up to MAX_NUM_THREADS job
/// threads that sleep on the scheduler's thread event when no job is ready.
class LocalBackend : public Detail::SchedulerBackend
{
public:
    enum
    {
        MAX_NUM_THREADS = 32,
    };

private:
    JobInstance *mJobInstances;                 // mQueueSize instances, parallel to mPriorityQueue.
    Detail::PriorityQueueEntry *mPriorityQueue;
    int mQueueSize;
    Detail::ThreadEvent &mThreadEvent;          // What idle job threads sleep on (WakeThreads pulses it).
    JobThread mThreads[MAX_NUM_THREADS];
    EA::Thread::AtomicInt<unsigned __int64> mSubmissionIdCounter;
    void (*mProfilerCallback)(const JobMetrics *, int, void *);
    void *mProfilerContext;
    int mPreviousSubmissionIndex;               // Slot of the last submission: the search for a free one starts after it.

public:
    static void *operator new(unsigned int, void *);
    // 0x8311EE98
    static void *operator new(unsigned int size) { return GetAllocator().Alloc(size, "EA::Jobs::LocalBackend::LocalBackend", EA::Allocator::MEM_PERM, 16, 0); }
    static void *operator new[](unsigned int);
    // 0x83123D68
    static void operator delete(void *ptr) { if (ptr != NULL) GetAllocator().Free(ptr, 0); }
    static void operator delete[](void *);

private:
    LocalBackend(const LocalBackend &);

public:
    LocalBackend(int queueSize, Detail::ThreadEvent &threadEvent);

    virtual ~LocalBackend();

    virtual int GetNumJobsInFlight() const;

    virtual int GetNumThreads() const;

    virtual JobThreadHandle GetThreadHandle(int index);

    virtual JobThreadHandle AddThread(const JobThreadParameters &jtp);

    virtual void RequestEnd(JobThreadHandle jth);

    virtual void WaitForEnd(JobThreadHandle jth);

    virtual void WakeThreads();

    virtual unsigned __int64 GetThreadId(JobThreadHandle jth) const;

    virtual JobThreadParameters GetThreadParameters(JobThreadHandle jth) const;

    virtual JobInstanceHandle AddNotReady(const EntryPoint &entryPoint, const unsigned int *params);

    virtual void GetEnabler(JobInstanceHandle jih, unsigned int *&location, unsigned int &value) const;

    virtual bool IsDone(JobInstanceHandle jih) const;

    virtual void AddEvent(JobInstanceHandle jih, const Event &event, Event::When when);

    virtual Event AddBarrier(JobInstanceHandle jih);

    virtual void SleepOn(JobInstanceHandle jih);

    virtual void SetProfilingCallback(void (*profilingCallback)(const JobMetrics *, int, void *));

    virtual void SetProfilingContext(void *context);

    virtual void FlushProfile();

    virtual bool RunSingleJob(JobAffinity affinity);

    void PutMeToSleep(unsigned int timeoutMs);

private:
    LocalBackend &operator=(const LocalBackend &);

    void TryToRunJobInstanceGarbageCollector();

    // Declared in the reverse of the Skate 2 PDB's method list (its order for overloads).
    JobInstance *ToJobInstance(const JobInstanceHandle &jih);

    const JobInstance *ToJobInstance(const JobInstanceHandle &jih) const;
};

} // namespace LocalBackend
} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_LOCAL_BACKEND_LOCAL_BACKEND_H
