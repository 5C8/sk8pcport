// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobInstanceHandle: refers to one submitted job instance of a scheduler.
///
/// The library shipped without debug info, so this file was rebuilt from the binary and the PDB type
/// (names of parameters are reconstructions). The class was in entry_point.h in the generated tree;
/// the PDB file lists name this header, and the map flags its small members inline. entry_point.h
/// includes this header at its end so that its includers keep seeing the class.

#ifndef JOB_MANAGER_JOB_INSTANCE_HANDLE_H
#define JOB_MANAGER_JOB_INSTANCE_HANDLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "entry_point.h"
#include "event.h"
#include "wait_on.h"

namespace EA {
namespace Jobs {

/// Handle to one submitted job instance: enable it, wait on it, attach events to it.
class JobInstanceHandle
{
    unsigned __int64 mSubmissionId;
    unsigned short mIndex;
    unsigned short mPadding;
    Detail::SchedulerBackend *mSchedulerBackend;

public:
    // 0x8311E608
    JobInstanceHandle(Detail::SchedulerBackend *schedulerBackend, unsigned short index, unsigned __int64 submissionId)
        : mSubmissionId(submissionId), mIndex(index), mSchedulerBackend(schedulerBackend)
    {
    }

    // 0x8311E5F0 (inline: job_util's ParallelForEach inlines it)
    JobInstanceHandle()
        : mSubmissionId(0), mIndex(0), mSchedulerBackend(0)
    {
    }

    // 0x8311E618: a handle refers to a job once it has a backend and a non-zero index or id.
    bool Valid() const
    {
        return (mSchedulerBackend != 0) && ((mIndex != 0) || (mSubmissionId != 0));
    }

    // 0x8311E658
    unsigned __int64 GetSubmissionId() const
    {
        return mSubmissionId;
    }

    // 0x8311E660
    unsigned short GetIndex() const
    {
        return mIndex;
    }

    void GetEnabler(unsigned int *&, unsigned int &) const;

    void Enable();

    void SleepOn() const;

    void WaitOn(WaitOnControl (*)(void *), void *, int) const;

    bool IsDone() const;

    void AddEvent(const Event &, Event::When);

    Event AddBarrier();
};

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_JOB_INSTANCE_HANDLE_H
