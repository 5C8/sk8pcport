// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The fetch engine: runs fetch commands by having the game's fetch system write extract records
/// into the extract buffer, and schedules the jobs that process those records.

#include "fetchengine.h"

#include "source/CmdLib/cmn/animcommandsystemImpl.h"
#include "source/CmdLib/cmn/userCmds.h"

namespace AnimCmdSys {

/// Jobs a fetch engine has beyond the ones its extracts need at most per job.
enum { kExtraFetchJobs = 9 };

/// Alignment (in bytes) of the start of each job's records in the extract buffer.
enum { kFetchJobDataAlignment = 128 };

// The functions sit on the lines they have in the original fetchEngine.cpp (#line: the opening
// brace on the PDB's line), so that the asserts pass the binary's __LINE__ values.

/**
  \brief Creates the fetch engine: asks the fetch system for its limits, creates the job pool and
         allocates the extract buffer.
  \param impl            The command system (gives the job handles and the job affinity).
  \param fetchSys        The game's fetch system.
  \param fetchblendmode  Fetch blend mode flag.
  \param JobScheduler    The scheduler the fetch jobs go to.
  \param MaxFetchOps     Unused.
*/
#line 36
// 0x837A9EA8
FetchEngine::FetchEngine(AnimCommandSystemImpl *impl, IFetchFrame *fetchSys, bool fetchblendmode, IJobScheduler *JobScheduler, unsigned int MaxFetchOps)
    : mJobScheduler(JobScheduler), mGetSQTs(NULL), mFetchSys(fetchSys), mFetchblendmode(fetchblendmode), mCurrJobExtractOffset(0), mCurrFetchExtractOffset(0), mCurrFetchRecordCount(0)
{
    void *codehandle = NULL;
    unsigned int upperMaxWorkUnitsPerJob = 0;
    unsigned int maxExtractsPerFetch = 0;

    mFetchSys->InitFetchSysForACS(mMaxExtracts, mExtractRecordSize, upperMaxWorkUnitsPerJob, maxExtractsPerFetch, codehandle, true);
    XCORE_ASSERT_MSG(upperMaxWorkUnitsPerJob + mMaxExtracts != 0, "ACS Error:: Internal Error see Lisa\n");

    // Enough jobs for all extracts at the most per job, and a margin.
    unsigned int numJobs = (mMaxExtracts + upperMaxWorkUnitsPerJob - 1) / upperMaxWorkUnitsPerJob + kExtraFetchJobs;
    void **jobHandles = impl->AddtoJobHandles(codehandle, numJobs);

    // Room for all records, with each job's records starting on an aligned boundary.
    mExtractBufferSize = (mExtractRecordSize * mMaxExtracts + numJobs * kFetchJobDataAlignment + (kFetchJobDataAlignment - 1)) & ~(kFetchJobDataAlignment - 1);

    mGetSQTs = new JobPool(JobScheduler, numJobs, 1, mMaxExtracts, codehandle);
    for (unsigned int jobId = 0; jobId < mGetSQTs->MaxJobs(); jobId++)
        mGetSQTs->InitializeJobPoolJob(jobId, NULL, jobHandles[jobId], 0, 0, impl->mJobAffinity);

    mMaxBytesPerFetch = mExtractRecordSize * maxExtractsPerFetch;
    mMaxBytesPerJob = mExtractRecordSize * upperMaxWorkUnitsPerJob;
    mExtractBuffer = XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<unsigned char>(mExtractBufferSize, "AnimCmd::ExtractBuffer");
    // Counts the records only, not the alignment padding.
    AllocationAccounting(mExtractRecordSize * mMaxExtracts, true);
}

/**
  \brief Frees the extract buffer and the job pool.
*/
#line 64
// 0x837A5720
FetchEngine::~FetchEngine()
{
    AllocationAccounting(mExtractRecordSize * mMaxExtracts, false);
    XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).Free(mExtractBuffer);
    delete mGetSQTs;
}

/**
  \brief Returns the number of jobs of the job pool (0 without one).
*/
#line 74
// 0x83790FC0
const unsigned int FetchEngine::GetMaxNumJobs()
{
    if (mGetSQTs != NULL)
        return mGetSQTs->MaxJobs();
    return 0;
}

/**
  \brief Runs a fetch command: the fetch system writes its extract records after the current
         job's (scheduling the current job first when they might not fit), and the job gets the
         command's dependencies.
  \param cmd            The fetch command.
  \param skel           Unused.
  \param dataBuff       The data buffers (the SQT buffer of the command's output).
  \param extraOutput    Passed on to the fetch system.
  \param depJobHandles  The jobs the fetch depends on (NULL entries are skipped).
  \param numDep         Number of entries in depJobHandles.
  \return               The handle of the job the fetch is in.
*/
#line 78
// 0x837A7130
void *FetchEngine::EnQueueCmd(Command *__restrict cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep)
{
    // A fetch writes at most mMaxBytesPerFetch: when that could take the current job past
    // mMaxBytesPerJob, the job is scheduled with its records first and the next one starts at
    // the next aligned boundary.
    if (mMaxBytesPerFetch - mCurrJobExtractOffset + mCurrFetchExtractOffset > mMaxBytesPerJob)
    {
        mGetSQTs->SetCurrJobData(&mExtractBuffer[mCurrJobExtractOffset]);
        mGetSQTs->SetParam(kFetchJobRecordCountParam, mCurrFetchRecordCount);
        mGetSQTs->SetDataSize(kFetchJobDataSize);
        mGetSQTs->ScheduleCurrJob(false);
        mCurrFetchRecordCount = 0;
        mCurrJobExtractOffset = (mCurrFetchExtractOffset + (kFetchJobDataAlignment - 1)) & ~(kFetchJobDataAlignment - 1);
        mCurrFetchExtractOffset = mCurrJobExtractOffset;
    }

    // The fetched SQTs go to the dynamic SQT buffer of the command's output, the records after
    // the ones fetched so far.
    xcore::XVectorPtr<SQTExt> sqts = xcore::vector_cast<SQTExt>(dataBuff->GetDataAtLoc(cmd->GetOutput(), DYNAMIC));
    unsigned int numRecords = mFetchSys->FillExtractBuffers(cmd->GetType() == FETCHPOSE, cmd->GetGUID(),
                                                            cmd->GetPrevTime(), cmd->GetCurrTime(),
                                                            cmd->GetLoops(), cmd->GetBlendFrames() == 1, sqts,
                                                            (unsigned int)extraOutput,
                                                            (unsigned int)&mExtractBuffer[mCurrFetchExtractOffset]);

    mCurrFetchExtractOffset += mExtractRecordSize * numRecords;
    mCurrFetchRecordCount += numRecords;
    XCORE_ASSERT_MSG(mCurrFetchExtractOffset < mExtractBufferSize, "ACS Error: Number of extract records exceeded size of the extract buffer %d\n", mMaxExtracts);

    for (unsigned int i = 0; i < numDep; i++)
    {
        if (depJobHandles[i] != NULL)
            mGetSQTs->AddCurrJobDepend(depJobHandles[i]);
    }

    return mGetSQTs->GetCurrJobHandle();
}

/**
  \brief Waits for the scheduled fetch jobs.
*/
#line 148
// 0x83790FE0
void FetchEngine::SyncJobs()
{
    if (mGetSQTs != NULL)
        mGetSQTs->SyncScheduledJobs();
}

/**
  \brief Clears the jobs and empties the extract buffer for the next frame.
*/
#line 159
// 0x837A06D0
void FetchEngine::ReInitJobs()
{
    if (mGetSQTs != NULL)
        mGetSQTs->ReInitJobs();
    mCurrFetchRecordCount = 0;
    mCurrJobExtractOffset = 0;
    mCurrFetchExtractOffset = 0;
}

} // namespace AnimCmdSys
