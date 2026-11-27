// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ParallelForEach: runs a batch job as parallel jobs on the job scheduler, ended by one gather job.

#include "job_util/parallel_for_each.h"

#include "job_manager/job_scheduler.h"

namespace EA {
namespace Jobs {

/**
  \brief Sets up a parallel run of entryPoint over a copy of batchDesc; Run() starts it.
  \param jobScheduler       Scheduler the jobs are added to.
  \param entryPoint         Code of the jobs: a local function taking the BatchDesc copy's address, the
                            job index, mParam2 and mParam3.
  \param batchDesc          The batch job; the jobs work on a copy of it, in memory from the job
                            allocator.
  \param numJobs            Number of jobs to split the batch job into.
  \param batchDivisionEnum  How the jobs divide the elements between them.
*/
// 0x8392C040
ParallelForEach::ParallelForEach(JobScheduler &jobScheduler, const EntryPoint &entryPoint, const BatchDesc &batchDesc, int numJobs, BatchDivisionEnum batchDivisionEnum) :
    mJobScheduler(&jobScheduler), mEntryPoint(entryPoint), mBatchDesc(new BatchDesc(batchDesc)),
    mBatchDivisionEnum(batchDivisionEnum), mNumJobs(numJobs), mParam2(0), mParam3(0), mAllowSleepOn(false)
{
}

/**
  \brief An empty ParallelForEach: the scheduler, entry point, batch job and job count are set before
         Run().
*/
// 0x8392C0F8
ParallelForEach::ParallelForEach() :
    mJobScheduler(NULL), mBatchDesc(NULL), mBatchDivisionEnum(BATCH_DIVISION_DYNAMIC), mNumJobs(0),
    mParam2(0), mParam3(0), mAllowSleepOn(false)
{
}

// 0x8392C170
void ParallelForEach::SetJobScheduler(JobScheduler &jobScheduler)
{
    mJobScheduler = &jobScheduler;
}

/// The scheduler the jobs are added to (asserts that one is set).
// 0x8392C178
JobScheduler &ParallelForEach::GetJobScheduler() const
{
    EA_ASSERT(mJobScheduler);
    return *mJobScheduler;
}

// 0x8392C1F0
void ParallelForEach::SetEntryPoint(EntryPoint &entryPoint)
{
    mEntryPoint = entryPoint;
}

// 0x8392C200
EntryPoint ParallelForEach::GetEntryPoint() const
{
    return mEntryPoint;
}

/// Sets the batch job: copies batchDesc over the current copy, or into a new one from the job allocator.
// 0x8392C238
void ParallelForEach::SetBatchDesc(BatchDesc &batchDesc)
{
    if (mBatchDesc == NULL)
        mBatchDesc = new BatchDesc(batchDesc);
    else
        *mBatchDesc = batchDesc;
}

/// A copy of the batch job (asserts that one is set).
// 0x8392C2D0
BatchDesc ParallelForEach::GetBatchDesc() const
{
    EA_ASSERT(mBatchDesc);
    return *mBatchDesc;
}

// 0x8392C368
void ParallelForEach::SetNumJobs(int numJobs)
{
    mNumJobs = numJobs;
}
// 0x8392C370
int ParallelForEach::GetNumJobs() const
{
    return mNumJobs;
}

/// Waits for the jobs to end (sleeping if allowed), then frees the BatchDesc copy.
// 0x8392C3D0
ParallelForEach::~ParallelForEach()
{
    if (mAllowSleepOn)
        mGatherJob.SleepOn();
    else
        mGatherJob.WaitOn(NULL, NULL, -1);
    delete mBatchDesc;
    mBatchDesc = NULL;
}

/// Adds the jobs and a gather job for them to the scheduler, then starts the jobs.
// 0x8392C458
void ParallelForEach::Run()
{
    EA_ASSERT(mBatchDesc);
    EA_ASSERT(mJobScheduler);
    EA_ASSERT(mNumJobs>0);
    EA_ASSERT(!mEntryPoint.IsNull());

    // The division travels with the BatchDesc copy; dynamic division claims batches from its counter.
    mBatchDesc->InitDynamicCounter();
    mBatchDesc->SetDivision(mBatchDivisionEnum, mNumJobs);

    // The jobs are only ever waited on through the gather job, never slept on.
    mEntryPoint.SetAllowSleepOn(false);

    // The gather job has no code. Each job's end releases one of its barriers (EVENT_WHEN_JOB_END);
    // WaitOn, SleepOn and IsDone wait on it.
    EntryPoint gatherEp;
    if (mAllowSleepOn)
        gatherEp.SetAllowSleepOn(true);
    mGatherJob = mJobScheduler->AddNotReady(gatherEp, 0, 0, 0, 0);

    // Each job is passed the BatchDesc copy's address, its job index, mParam2 and mParam3.
    const int maxNumJobs = 64;

    EA_ASSERT(mNumJobs <= maxNumJobs);
    JobInstanceHandle jobs[maxNumJobs];

    for (int i = 0; i < mNumJobs; ++i)
    {
        jobs[i] = mJobScheduler->AddNotReady(mEntryPoint, reinterpret_cast<unsigned int>(mBatchDesc), static_cast<unsigned int>(i), mParam2, mParam3);
        jobs[i].AddEvent(mGatherJob.AddBarrier(), Event::EVENT_WHEN_JOB_END);
    }

    // Enabled only once all are added, so that no job can end before every barrier is on the gather job.
    for (int i = 0; i < mNumJobs; ++i)
        jobs[i].Enable();
}

// 0x8392C378
void ParallelForEach::WaitOn(WaitOnControl (*waitOnCallback)(void *), void *callbackContext, int sleepInMs) const
{
    mGatherJob.WaitOn(waitOnCallback, callbackContext, sleepInMs);
}

// 0x8392C380
void ParallelForEach::SleepOn() const
{
    mGatherJob.SleepOn();
}

// 0x8392C388
bool ParallelForEach::IsDone() const
{
    return mGatherJob.IsDone();
}

// 0x8392C390
void ParallelForEach::SetAllowSleepOn(bool b)
{
    mAllowSleepOn = b;
}

// 0x8392C398
bool ParallelForEach::GetAllowSleepOn() const
{
    return mAllowSleepOn;
}

// 0x8392C3A0
void ParallelForEach::SetBatchDivision(BatchDivisionEnum batchDivisionEnum)
{
    mBatchDivisionEnum = batchDivisionEnum;
}

// 0x8392C3A8
BatchDivisionEnum ParallelForEach::GetBatchDivision() const
{
    return mBatchDivisionEnum;
}

// 0x8392C3B0
void ParallelForEach::SetParam2(unsigned int param2)
{
    mParam2 = param2;
}

// 0x8392C3B8
unsigned int ParallelForEach::GetParam2() const
{
    return mParam2;
}

// 0x8392C3C0
void ParallelForEach::SetParam3(unsigned int param3)
{
    mParam3 = param3;
}

// 0x8392C3C8
unsigned int ParallelForEach::GetParam3() const
{
    return mParam3;
}

} // namespace Jobs
} // namespace EA
