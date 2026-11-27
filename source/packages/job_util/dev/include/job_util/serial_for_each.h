// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SerialForEach: a ParallelForEach with a single job, so the batches run one after another.

#ifndef JOB_UTIL_SERIAL_FOR_EACH_H
#define JOB_UTIL_SERIAL_FOR_EACH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "job_util/parallel_for_each.h"

namespace EA {
namespace Jobs {

/// Runs an entry point over a BatchDesc's elements in one job (a one-job ParallelForEach).
class SerialForEach
{
    ParallelForEach mParallelForEach;

public:
    SerialForEach() {}

    // 0x82D094A0
    SerialForEach(JobScheduler &jobScheduler, const EntryPoint &entryPoint, const BatchDesc &batchDesc)
    : mParallelForEach(jobScheduler, entryPoint, batchDesc, 1, BATCH_DIVISION_EVEN)
    {
    }

    void SetJobScheduler(JobScheduler &jobScheduler) { mParallelForEach.SetJobScheduler(jobScheduler); }

    JobScheduler &GetJobScheduler() const { return mParallelForEach.GetJobScheduler(); }

    void SetEntryPoint(EntryPoint &entryPoint) { mParallelForEach.SetEntryPoint(entryPoint); }

    EntryPoint GetEntryPoint() const { return mParallelForEach.GetEntryPoint(); }

    void SetBatchDesc(BatchDesc &batchDesc) { mParallelForEach.SetBatchDesc(batchDesc); }

    BatchDesc GetBatchDesc() const { return mParallelForEach.GetBatchDesc(); }

    void SetParam2(unsigned int param2) { mParallelForEach.SetParam2(param2); }

    unsigned int GetParam2() const { return mParallelForEach.GetParam2(); }

    void SetParam3(unsigned int param3) { mParallelForEach.SetParam3(param3); }

    unsigned int GetParam3() const { return mParallelForEach.GetParam3(); }

    void SetAllowSleepOn(bool b) { mParallelForEach.SetAllowSleepOn(b); }

    bool GetAllowSleepOn() const { return mParallelForEach.GetAllowSleepOn(); }

    // 0x82D094E8
    void Run() { mParallelForEach.Run(); }

    // 0x82D094F0
    void WaitOn(WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs) const
    {
        mParallelForEach.WaitOn(waitOnCallback, callbackContext, sleepInMs);
    }

    void SleepOn() const { mParallelForEach.SleepOn(); }

    bool IsDone() const { return mParallelForEach.IsDone(); }

private:
    SerialForEach &operator=(const SerialForEach &);

    SerialForEach(const SerialForEach &);
};

} // namespace Jobs
} // namespace EA

#endif // JOB_UTIL_SERIAL_FOR_EACH_H
