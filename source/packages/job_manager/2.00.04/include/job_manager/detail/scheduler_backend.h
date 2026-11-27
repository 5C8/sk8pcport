// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SchedulerBackend: the interface JobScheduler forwards to, one implementation per job environment.
///
/// The library shipped without debug info, so this file was rebuilt from the binary: the 20 vtable
/// slots of ??_7SchedulerBackend (0x8226D8A8) and LocalBackend (0x8226DC98), in the order and with the
/// names of Skate 2's job_manager 2.05.02 detail/scheduler_backend.h, less the members that version
/// added (GetAllowSleepOn, the calling-thread and sleep-timeout settings). The map flags every member
/// defined here inline; the unity build emits them after job.cpp's functions, so job_instance_handle.cpp
/// is the first source to include this header (job.cpp reaches the backend only through
/// JobInstanceHandle's members, which the unity build inlines).

#ifndef JOB_MANAGER_DETAIL_SCHEDULER_BACKEND_H
#define JOB_MANAGER_DETAIL_SCHEDULER_BACKEND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "job_manager/entry_point.h"
#include "job_manager/job_thread_handle.h"
#include "job_manager/job_thread_parameters.h"

namespace EA {
namespace Jobs {
namespace Detail {

/// The scheduler implementation behind JobScheduler: threads, job submission, enabling and waiting.
/// Only the local (CPU thread) backend exists on this platform.
class SchedulerBackend
{
    SchedulerBackend(const SchedulerBackend &);

public:
    // 0x8311E8F8
    SchedulerBackend()
    {
    }

    // 0x8311E908
    virtual ~SchedulerBackend()
    {
    }

    virtual int GetNumJobsInFlight() const = 0;

    virtual int GetNumThreads() const = 0;

    virtual JobThreadHandle GetThreadHandle(int) = 0;

    virtual JobThreadHandle AddThread(const JobThreadParameters &) = 0;

    virtual void RequestEnd(JobThreadHandle) = 0;

    virtual void WaitForEnd(JobThreadHandle) = 0;

    // 0x8311E918
    virtual void WakeThreads()
    {
    }

    virtual unsigned __int64 GetThreadId(JobThreadHandle) const = 0;

    virtual JobThreadParameters GetThreadParameters(JobThreadHandle) const = 0;

    virtual JobInstanceHandle AddNotReady(const EntryPoint &, const unsigned int *) = 0;

    virtual void GetEnabler(JobInstanceHandle, unsigned int *&, unsigned int &) const = 0;

    virtual bool IsDone(JobInstanceHandle) const = 0;

    virtual void AddEvent(JobInstanceHandle, const Event &, Event::When) = 0;

    virtual Event AddBarrier(JobInstanceHandle) = 0;

    virtual void SleepOn(JobInstanceHandle) = 0;

    // 0x8311E920
    virtual void SetProfilingCallback(void (*)(const JobMetrics *, int, void *))
    {
    }

    // 0x8311E928
    virtual void SetProfilingContext(void *)
    {
    }

    // 0x8311E930
    virtual void FlushProfile()
    {
    }

    // 0x8311E938: backends that cannot run a job on the calling thread run none.
    virtual bool RunSingleJob(JobAffinity)
    {
        return false;
    }
};

} // namespace Detail
} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_DETAIL_SCHEDULER_BACKEND_H
