// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobInstance: the local backend's record of one queued job (entry point, parameters, events,
/// metrics, sleepers); and AutoTryLock, a scoped try-lock on an atomic flag.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (layout from the
/// code, 656 bytes as Skate It's job_manager 2.02.00; names from Skate It / the Skate 2 PDB). Which
/// header held AutoTryLock is UNPROVEN: the unity build emits its inlines between this header's and
/// local_job_thread.h's.

#ifndef JOB_MANAGER_LOCAL_BACKEND_LOCAL_JOB_INSTANCE_H
#define JOB_MANAGER_LOCAL_BACKEND_LOCAL_JOB_INSTANCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "eathread/eathread_atomic.h"
#include "eathread/eathread_semaphore.h"
#include "job_manager/allocator.h"
#include "job_manager/entry_point.h"
#include "job_manager/event.h"
#include "job_manager/profiling.h"
#include "job_manager/detail/bucket_list_node.h"
#include "../detail/reference_count.h"

namespace EA {
namespace Jobs {
namespace LocalBackend {

/// One slot of the local backend's job table (parallel to its priority queue): what to run, the
/// events to play around the run, the run's metrics, and the semaphore SleepOn waits on.
class JobInstance
{
public:
    /// What a run measured (overlays the parameters, which are not needed once the job has run).
    struct Metrics
    {
        unsigned __int64 mThreadId;
        unsigned __int64 mTicksAtBegin;
        unsigned __int64 mTicksAtEnd;
    };

    enum
    {
        NumEventsPerBucket = 16,
    };

    typedef Detail::BucketListNode<Event, NumEventsPerBucket> EventList;

private:
    unsigned int mBarrierCount;             // Barriers still to be run before the job may start.
    bool mBreakOnEntry;
    EntryPoint mEntryPoint;
    unsigned __int64 mTicksAtSubmission;
    union
    {
        unsigned int mParams[4];            // Until the run: the job's arguments.
        Metrics mMetrics;                   // After it: what it measured.
    };
    EventList mEventList[Event::EVENT_WHEN_NUM];
    Detail::ReferenceCount mSleepOnReferenceCount;
    EA::Thread::Semaphore *mSleepOnSemaphore;   // Only for jobs that allow SleepOn.

public:
    static void *operator new(unsigned int, void *);
    static void *operator new(unsigned int);
    // The local backend's job table is one array from the job allocator.
    // 0x8311F620
    static void *operator new[](unsigned int size) { return GetAllocator().Alloc(size, "EA::Jobs::LocalBackend::JobInstance", EA::Allocator::MEM_PERM, 16, 0); }
    // 0x8311F678
    static void operator delete(void *ptr) { if (ptr != NULL) GetAllocator().Free(ptr, 0); }
    // 0x8311F6C8
    static void operator delete[](void *ptr) { if (ptr != NULL) GetAllocator().Free(ptr, 0); }

private:
    JobInstance(const JobInstance &);

public:
    JobInstance();

    // 0x83123620
    ~JobInstance()
    {
    }

    void Clear();
    void Initialize(const EntryPoint &entryPoint, const unsigned int *params);
    void Run();
    void AddEvent(const Event &event, Event::When when);
    unsigned int *GetAndIncBarrierCount();
    void GetMetrics(JobMetrics &metrics);
    Detail::ReferenceCount &GetSleepOnReferenceCount();
    void SleepOn();
    void NotifySleepers();
    bool GetAllowSleepOn();

private:
    JobInstance &operator=(const JobInstance &);

    void PlayEventList(Event::When when);
};

} // namespace LocalBackend

namespace Detail {

/// Holds a lock taken with a try (an atomic flag set from 0 to 1 by the caller) and clears the flag
/// when the scope ends, if the try succeeded.
class AutoTryLock
{
public:
    // 0x8311F718
    AutoTryLock(bool holdingLock, EA::Thread::AtomicInt<unsigned int> &lock)
        : mHoldingLock(holdingLock), mLock(lock)
    {
    }

    // 0x83121410
    ~AutoTryLock()
    {
        if (mHoldingLock)
            mLock.SetValue(0);
    }

    // 0x8311F728
    bool HoldingLock() const { return mHoldingLock; }

private:
    bool mHoldingLock;
    EA::Thread::AtomicInt<unsigned int> &mLock;
};

} // namespace Detail
} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_LOCAL_BACKEND_LOCAL_JOB_INSTANCE_H
