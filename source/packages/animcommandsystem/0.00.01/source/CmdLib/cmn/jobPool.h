// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The animation command system's job pool: jobs of one job code that collect work units and are
/// handed, with their dependencies, to the game's IJobScheduler.

#ifndef SOURCE_CMDLIB_CMN_JOBPOOL_H
#define SOURCE_CMDLIB_CMN_JOBPOOL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "DataBuf.h"
#include "user/acsuserinclude.h"

namespace AnimCmdSys {

class IJobScheduler;

// The asserts below carry the line numbers they have in the original jobPool.h (#line): they pass
// __LINE__, and these are the binary's values.

/// A pool of jobs running one job code. The current job's data counts its work units (the word at
/// mWorkUnitOffset); a full job is scheduled with its dependencies and the next one becomes
/// current. Flush schedules the last job, SyncScheduledJobs waits for every job scheduled.
class JobPool
{
    IJobScheduler *mJobScheduler;
    void **mJobPool;
    void **mJobDataPool;
    void *mJobCodeHandle;
    unsigned int mNumJobsAtFlush;
    unsigned int mDataSize;
    unsigned int mWorkUnitOffset;
    unsigned int mMaxWorkUnits;
    unsigned short mCurrJob;
    unsigned short mMaxJobs;
    ACSJobCategory mJobCategory;
    void **mCurrJobDependencies;
    unsigned char mMaxDep;
    unsigned char mNumDep;

public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::JobPool")

    JobPool(IJobScheduler *JobScheduler, unsigned int NumMaxJobs, unsigned int NumMaxDepJobs, unsigned int NumMaxWorkUnits, void *jobCodeHandle);
    ~JobPool();
    void InitializeJobPoolJob(unsigned int jobId, void *dataptr, void *jobhandle, unsigned int workunitoffset, unsigned int dataSize, ACSJobCategory jobCat);
    void ReInitJobs();

    /// Schedules the current job (one past mMaxJobs allowed) and remembers how many to wait for.
    void Flush()
    {
        ScheduleCurrJob(true);
        mNumJobsAtFlush = mCurrJob;
    }

    void SyncScheduledJobs();
    void AddCurrJobDepend(void *depJobHandle);

    bool IsCurrJobReadyToBeScheduled() { return GetCurrWorkUnits() == mMaxWorkUnits; }
    bool IsJobEmpty();
    bool ScheduleCurrJobIfReady();
    void *GetJobData(unsigned int);

    void *GetCurrJobHandle() { return mJobPool[mCurrJob]; }

#line 59
    unsigned int GetCurrJobId() { XCORE_ASSERT_MSG(mCurrJob < mMaxJobs, "ACS Internal Error:: Returning an invalid job id\n"); return mCurrJob; }
    void *GetCurrJobData();

    // Job data must be 16-byte aligned.
    void SetCurrJobData(void *dataptr)
    {
#line 66
        XCORE_ASSERT_MSG(((unsigned int)dataptr & 0xF) == 0, "ACS Error:: Job data ptr not aligned!\n");
        mJobDataPool[mCurrJob] = dataptr;
    }
    unsigned int GetNumJobsAtFlush();
    unsigned int MaxJobs() { return mMaxJobs; }
    void SetDataSize(unsigned int datasize) { mDataSize = datasize; }
    void SetParam(unsigned int idx, unsigned int param) { mJobScheduler->SetParamForJob(mJobPool[mCurrJob], idx, param); }
    void SetMaxWorkUnits(unsigned int);

    unsigned int MaxWorkUnits() { return mMaxWorkUnits; }
    void ScheduleCurrJob(bool flush);
    bool ValidateJobHandles();

protected:
    void *GetJobHandle(unsigned int jobId) { return mJobPool[jobId]; }
    void SetJobWorkUnits(unsigned int jobId, unsigned int value);
    unsigned int GetCurrWorkUnits();
};

/**
  \brief Creates a pool of NumMaxJobs jobs that run the job code jobCodeHandle.
  \param JobScheduler     The scheduler the jobs go to.
  \param NumMaxJobs       Most jobs in the pool (it must fit an unsigned short).
  \param NumMaxDepJobs    Most dependencies of one job.
  \param NumMaxWorkUnits  Work units that fill one job.
  \param jobCodeHandle    The loaded job code (must not be NULL).
*/
inline JobPool::JobPool(IJobScheduler *JobScheduler, unsigned int NumMaxJobs, unsigned int NumMaxDepJobs, unsigned int NumMaxWorkUnits, void *jobCodeHandle)
    : mJobScheduler(JobScheduler), mJobPool(NULL), mJobDataPool(NULL), mJobCodeHandle(jobCodeHandle), mNumJobsAtFlush(0), mWorkUnitOffset(0), mMaxWorkUnits(NumMaxWorkUnits), mCurrJob(0), mMaxJobs(NumMaxJobs), mMaxDep(NumMaxDepJobs), mNumDep(0)
{
#line 133
    XCORE_ASSERT(mJobCodeHandle != 0);
    XCORE_ASSERT_MSG(NumMaxJobs == mMaxJobs, "ACS Internal Error:: Overflow on Max Jobs\n");
    mJobPool = (void **)Alloc(sizeof(void *) * mMaxJobs, "AnimCmdSys::Jobs");
    mJobDataPool = (void **)Alloc(sizeof(void *) * mMaxJobs, "AnimCmdSys::Jobs");
    mCurrJobDependencies = (void **)Alloc(sizeof(void *) * NumMaxDepJobs, "AnimCmdSys::Jobs");
}

// The dependency list is not freed (its bytes stay counted in the system's memory use).
inline JobPool::~JobPool()
{
    Free(mJobPool, sizeof(void *) * mMaxJobs, "AnimCmdSys::Jobs");
    Free(mJobDataPool, sizeof(void *) * mMaxJobs, "AnimCmdSys::Jobs");
}

/**
  \brief Schedules the current job if its work units are complete.
  \return true if it was scheduled.
*/
inline bool JobPool::ScheduleCurrJobIfReady()
{
    if (GetCurrWorkUnits() == mMaxWorkUnits)
    {
        ScheduleCurrJob(false);
        return true;
    }
    return false;
}

/**
  \brief Sets up job jobId of the pool: its handle and data, and where and how big the data is.
*/
inline void JobPool::InitializeJobPoolJob(unsigned int jobId, void *dataptr, void *jobhandle, unsigned int workunitoffset, unsigned int dataSize, ACSJobCategory jobCat)
{
#line 160
    XCORE_ASSERT(jobhandle != 0);
    mJobPool[jobId] = jobhandle;
    mJobDataPool[jobId] = dataptr;
    mWorkUnitOffset = workunitoffset;
    mDataSize = dataSize;
    mJobCategory = jobCat;
    SetJobWorkUnits(jobId, 0);
}

/**
  \brief Clears the jobs used since the last ReInitJobs and makes the first job current again.
*/
inline void JobPool::ReInitJobs()
{
    for (unsigned int jobId = 0; jobId < mCurrJob; jobId++)
    {
        if (GetJobHandle(jobId) != NULL)
            mJobScheduler->ClearJob(GetJobHandle(jobId));
    }

    mCurrJob = 0;
    SetJobWorkUnits(mCurrJob, 0);
    mNumJobsAtFlush = 0;
    mNumDep = 0;
}

/**
  \brief Waits for the jobs scheduled up to the last Flush.
*/
inline void JobPool::SyncScheduledJobs()
{
    for (unsigned int jobId = 0; jobId < mNumJobsAtFlush; jobId++)
        mJobScheduler->WaitForJob(GetJobHandle(jobId), JOB_CATEGORY_2);
}

/**
  \brief Gives the current job to the scheduler (code, category, data, dependencies) and makes
         the next job current.
  \param flush  true when flushing: the last job may then be the one past mMaxJobs.
*/
inline void JobPool::ScheduleCurrJob(bool flush)
{
    void *jobHandle = mJobPool[mCurrJob];
    mJobScheduler->SetCodeForJob(jobHandle, mJobCodeHandle);
#line 206
    XCORE_ASSERT_MSG(((unsigned int)mJobDataPool[mCurrJob] & 0xF) == 0, "ACS Error:: Job data ptr not aligned!\n");
    mJobScheduler->SetCategoryForJob(jobHandle, mJobCategory);
    mJobScheduler->SetDataForJob(jobHandle, mJobDataPool[mCurrJob], mDataSize);

    void **dependency = mCurrJobDependencies;
    for (unsigned int i = 0; i < mNumDep; i++, dependency++)
        mJobScheduler->SetDepForJob(jobHandle, *dependency);

    mCurrJob++;
#line 217
    XCORE_ASSERT_MSG(mCurrJob < mMaxJobs + flush, "ACS Error:: Internally exceeded max number of jobs\n");
    SetJobWorkUnits(mCurrJob, 0);
    mNumDep = 0;
}

/**
  \brief Sets the work unit count of job jobId (if it has data).
*/
inline void JobPool::SetJobWorkUnits(unsigned int jobId, unsigned int value)
{
    // The count is the word mWorkUnitOffset words into the job data (GetCurrWorkUnits reads it
    // mWorkUnitOffset bytes in: the same word only while the offset is 0).
    unsigned int *jobData = (unsigned int *)mJobDataPool[jobId];
    if (jobData != NULL)
        jobData[mWorkUnitOffset] = value;
}

/**
  \brief Returns the work unit count of the current job.
*/
inline unsigned int JobPool::GetCurrWorkUnits()
{
    char *jobData = (char *)mJobDataPool[mCurrJob];
#line 240
    XCORE_ASSERT_MSG(jobData != NULL, "ACS Internal Error:: Curr Job Data not valid\n");
    return *(unsigned int *)(jobData + mWorkUnitOffset);
}

/**
  \brief Adds a job the current job depends on (once).
  \param depJobHandle  The job to wait for.
*/
inline void JobPool::AddCurrJobDepend(void *depJobHandle)
{
#line 249
    XCORE_ASSERT(depJobHandle != 0);

    // dependency ends one past the last dependency: where a new one goes. It never points into
    // the pool (restrict: mNumDep and mMaxDep stay in registers across the store).
    bool found = false;
    void **__restrict dependency = mCurrJobDependencies;
    for (unsigned int i = 0; i < mNumDep; i++, dependency++)
    {
        if (*dependency == depJobHandle)
            found = true;
    }

    if (!found)
    {
        *dependency = depJobHandle;
        mNumDep++;
#line 263
        XCORE_ASSERT_MSG(mNumDep <= mMaxDep, "ACS Internal Error:: Num of job dependencies =%d exceeds maximum = %d\n", mNumDep, mMaxDep);
    }
}

} // namespace AnimCmdSys

#endif // SOURCE_CMDLIB_CMN_JOBPOOL_H
