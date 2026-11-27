// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ParallelForEach: runs one entry point over a BatchDesc's elements as several parallel jobs.

#ifndef JOB_UTIL_PARALLEL_FOR_EACH_H
#define JOB_UTIL_PARALLEL_FOR_EACH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "job_manager/entry_point.h"
#include "job_util/batch_desc.h"

namespace EA {
namespace Jobs {

class JobScheduler;

/// Submits numJobs jobs of one entry point that share a copy of a BatchDesc (divided evenly or
/// dynamically), followed by a gather job that completes when they are all done.
class ParallelForEach
{
    JobScheduler *mJobScheduler;
    EntryPoint mEntryPoint;
    BatchDesc *mBatchDesc;
    BatchDivisionEnum mBatchDivisionEnum;
    int mNumJobs;
    unsigned int mParam2;
    unsigned int mParam3;
    bool mAllowSleepOn;
    JobInstanceHandle mGatherJob;

public:
    ParallelForEach();

    ParallelForEach(JobScheduler &jobScheduler, const EntryPoint &entryPoint, const BatchDesc &batchDesc, int numJobs, BatchDivisionEnum batchDivisionEnum);

    void SetJobScheduler(JobScheduler &jobScheduler);

    JobScheduler &GetJobScheduler() const;

    void SetEntryPoint(EntryPoint &entryPoint);

    EntryPoint GetEntryPoint() const;

    void SetBatchDesc(BatchDesc &batchDesc);

    BatchDesc GetBatchDesc() const;

    void SetNumJobs(int numJobs);

    int GetNumJobs() const;

    void SetBatchDivision(BatchDivisionEnum batchDivisionEnum);

    BatchDivisionEnum GetBatchDivision() const;

    void SetParam2(unsigned int param2);

    unsigned int GetParam2() const;

    void SetParam3(unsigned int param3);

    unsigned int GetParam3() const;

    void SetAllowSleepOn(bool b);

    bool GetAllowSleepOn() const;

    void Run();

    void WaitOn(WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs) const;

    void SleepOn() const;

    bool IsDone() const;

    ~ParallelForEach();

private:
    void InitDyanmicCounter();

    ParallelForEach &operator=(const ParallelForEach &);

    ParallelForEach(const ParallelForEach &);
};

} // namespace Jobs
} // namespace EA

#endif // JOB_UTIL_PARALLEL_FOR_EACH_H
