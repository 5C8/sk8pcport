// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobThreadHandle: refers to a job thread JobScheduler::AddThread created.

#ifndef JOB_MANAGER_JOB_THREAD_HANDLE_H
#define JOB_MANAGER_JOB_THREAD_HANDLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "job_thread_parameters.h"
#include "job_thread_id.h"

namespace EA {
namespace Jobs {

/// Refers to a job thread of a scheduler (null when default-constructed): ends it and waits for it.
class JobThreadHandle
{
    Detail::SchedulerBackend *mSchedulerBackend;
    unsigned int mHandle;

public:
    // 0x8311E718
    JobThreadHandle(Detail::SchedulerBackend *schedulerBackend, unsigned int handle)
        : mSchedulerBackend(schedulerBackend), mHandle(handle)
    {
    }

    JobThreadHandle() : mSchedulerBackend(NULL), mHandle(0)
    {
    }

    void RequestEnd();

    void WaitForEnd();

    unsigned __int64 GetId() const;

    JobThreadParameters GetParameters() const;

    // 0x8311E728
    bool Valid() const
    {
        return 0 != mSchedulerBackend;  // this operand order is what the binary compiles from (addi r11, r11, 0)
    }

    // 0x8311E740
    unsigned int Handle() const
    {
        return mHandle;
    }
};

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_JOB_THREAD_HANDLE_H
