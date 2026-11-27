// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The set data engine: queues set data commands (copies of SQT or matrix buffers) into jobs and
/// the job code (ACSsetData_job) that does the copies.

#include "setdataengine.h"

#include "scaffold/profiling/impl/profileimpl.h"
#include "source/CmdLib/cmn/animcommandsystemImpl.h"
#include "source/CmdLib/cmn/jobPool.h"
#include "source/CmdLib/cmn/userCmds.h"

#include <xtl.h>

namespace AnimCmdSys {

/// Jobs of a set data engine.
enum { kNumSetDataJobs = 12 };

/// Most ops that fit one job; with more, each job takes a quarter of them (plus one).
enum { kMaxSetDataOpsInOneJob = 104 };

// The functions sit on the lines they have in the original setDataEngine.cpp (#line: the opening
// brace on the PDB's line), so that the asserts and the profiler pass the binary's __LINE__ values.

/**
  \brief Creates the set data engine: the job pool and the job and op records.
  \param a             The command system (gives the job handles and the job affinity).
  \param JobScheduler  The scheduler the jobs go to.
  \param MaxOps        Most set data ops queued between two ReInitJobs.
*/
#line 21
// 0x837AA150
SetDataEngine::SetDataEngine(AnimCommandSystemImpl *a, IJobScheduler *JobScheduler, unsigned int MaxOps)
{
    void *codehandle;

    mJobScheduler = JobScheduler;
    mMaxOps = MaxOps;
    mMaxJobs = kNumSetDataJobs;
    mSets = NULL;
    void **jobHandles = a->RequestJobHandles("ACSsetData", mMaxJobs, codehandle);

    unsigned int maxWorkUnits = MaxOps;
    if (maxWorkUnits > kMaxSetDataOpsInOneJob) maxWorkUnits = (mMaxOps >> 2) + 1;

    mSets = new JobPool(mJobScheduler, mMaxJobs, 1, maxWorkUnits, codehandle);
    mpSetJobData = (setData::SetJobData *)Alloc(sizeof(setData::SetJobData) * mMaxJobs, "AnimCmdSys::SetEngineJobs");
    mpSetCmdData = (setData::SetOpData *)Alloc(sizeof(setData::SetOpData) * mMaxOps, "AnimCmdSys::SetEngineJobs");

    mCurrSetJobCmdOffset = 0;
    mCurrSetCmdOffset = 0;
    mpSetJobData->numSetDataOps = 0;

    // The job records are handed to the pool only when a job is scheduled (SetCurrJobData).
    for (unsigned int jobId = 0; jobId < mMaxJobs; jobId++)
        mSets->InitializeJobPoolJob(jobId, NULL, jobHandles[jobId], 0, 0, a->mJobAffinity);
}

/**
  \brief Frees the job and op records and the job pool.
*/
#line 49
// 0x83790FF8
SetDataEngine::~SetDataEngine()
{
    Free(mpSetJobData, sizeof(setData::SetJobData) * mMaxJobs, "AnimCmdSys::SetEngineJobs");
    Free(mpSetCmdData, sizeof(setData::SetOpData) * mMaxOps, "AnimCmdSys::SetEngineJobs");
    delete mSets;
}

/**
  \brief Queues a set data command: adds its op to the current job (scheduling the job first
         when it is full) and gives the job the command's dependencies.
  \param cmd            The set data command.
  \param skel           The skeleton (its bone count goes to the job).
  \param dataBuff       The data buffers (the dynamic SQT or matrix buffer of the command's data id).
  \param extraOutput    A second destination of the data (NULL: none).
  \param depJobHandles  The jobs the command depends on (NULL entries are skipped).
  \param numDep         Number of entries in depJobHandles.
  \return               The handle of the job the op is in.
*/
#line 61
// 0x837A7890
void *SetDataEngine::EnQueueCmd(Command *__restrict cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep)
{
#line 65
    PROFILE_FUNCTION();

#line 69
    setData::SetJobData *__restrict jobData = &mpSetJobData[mSets->GetCurrJobId()];
    XCORE_ASSERT_MSG(mCurrSetCmdOffset < mMaxOps, "ACS Error:: Ran out of setData job data slots  -possibly maximums not set corrently\n");
    setData::SetOpData *__restrict opData = &mpSetCmdData[mCurrSetCmdOffset];

    __dcbt(0, opData);
    __dcbt(128, opData);

    if (mCurrSetCmdOffset - mCurrSetJobCmdOffset == (int)mSets->MaxWorkUnits())
    {
        // The current job is full: schedule it and start the next one at this op.
        mSets->SetCurrJobData(jobData);
        mSets->SetDataSize(sizeof(setData::SetJobData));
        mSets->ScheduleCurrJob(false);

        mCurrSetJobCmdOffset = mCurrSetCmdOffset;
#line 84
        jobData = &mpSetJobData[mSets->GetCurrJobId()];
        jobData->numSetDataOps = 0;
    }

#line 92
    jobData->jobData = &mpSetCmdData[mCurrSetJobCmdOffset];
    opData->cmdtype = cmd->GetType();
    jobData->numSetDataOps++;
    jobData->numBones = skel->pImpl->GetNumBones();
    bool isSQTData = cmd->GetDataType() == SQTID;
    opData->IsSQTData = isSQTData;
    // Without a unit count the command copies one unit per bone.
    opData->numUnits = (cmd->GetNumUnits() != 0) ? cmd->GetNumUnits() : dataBuff->GetExtNumBones();
    opData->InputPtr = (unsigned int)cmd->GetDataPtr();
    if (isSQTData)
        opData->OutputPtr = (unsigned int)dataBuff->GetDataAtLoc(cmd->GetDataId(), DYNAMIC).GetPtr();
    else
        opData->OutputPtr = (unsigned int)dataBuff->GetMAtLoc(cmd->GetDataId(), DYNAMIC).GetPtr();
    opData->extraOutput = (unsigned int)extraOutput;
    mCurrSetCmdOffset++;

    void *jobHandle = mSets->GetCurrJobHandle();
    for (unsigned int i = 0; i < numDep; i++)
    {
        // A dependency on the op's own job is dropped.
        if (depJobHandles[i] != NULL && depJobHandles[i] != jobHandle)
            mSets->AddCurrJobDepend(depJobHandles[i]);
    }

#line 149
    return jobHandle;
}

/**
  \brief Schedules the current job if it has ops, and remembers the jobs to wait for.
*/
#line 155
// 0x837A57C0
void SetDataEngine::Flush()
{
    __dcbt(0, mSets);
    if (mSets != NULL && mCurrSetCmdOffset > mCurrSetJobCmdOffset)
    {
        mSets->SetCurrJobData(&mpSetJobData[mSets->GetCurrJobId()]);
        mSets->SetDataSize(sizeof(setData::SetJobData));
        mSets->Flush();

        // The next ops start a new job.
        mCurrSetJobCmdOffset = mCurrSetCmdOffset;
#line 169
        mpSetJobData[mSets->GetCurrJobId()].numSetDataOps = 0;
    }
}

/**
  \brief Waits for the jobs scheduled up to the last Flush.
*/
#line 175
// 0x83791098
void SetDataEngine::SyncJobs()
{
    if (mSets != NULL)
        mSets->SyncScheduledJobs();
}

/**
  \brief Clears the jobs and the queued ops for the next frame.
*/
#line 186
// 0x837A0718
void SetDataEngine::ReInitJobs()
{
    if (mSets != NULL)
        mSets->ReInitJobs();

    mCurrSetJobCmdOffset = 0;
    mCurrSetCmdOffset = 0;
    if (mpSetJobData != NULL)
        mpSetJobData->numSetDataOps = 0;
}

/**
  \brief The set data job: copies each op's SQTs or matrices from its input to its output, and
         one per bone to the op's extra output if it has one.
  \param spuID        Unused.
  \param data         The job's setData::SetJobData.
  \param dataSize     Unused.
  \param extraparams  Unused.
*/
#line 202
// 0x837910B0
void ACSsetData_job(unsigned int spuID, void *data, unsigned int dataSize, unsigned int extraparams)
{
    setData::SetJobData *jobData = (setData::SetJobData *)data;
    setData::SetOpData *ops = jobData->jobData;
    unsigned int numOps = jobData->numSetDataOps;

    for (unsigned int i = 0; i < numOps; i++)
    {
        setData::SetOpData *opData = &ops[i];

        switch (opData->cmdtype)
        {
        case SETDATA:
            if (opData->IsSQTData)
                XMemCpy((void *)opData->OutputPtr, (const void *)opData->InputPtr, sizeof(SQTDataInternal) * opData->numUnits);
            else
                XMemCpy((void *)opData->OutputPtr, (const void *)opData->InputPtr, sizeof(rw::math::vpu::Matrix44) * opData->numUnits);
            break;

        default:
#line 228
            XCORE_ASSERT_MSG(false, "ACS Internal Error::Unknown command in the setDataEngine\n");
            break;
        }

        if (opData->extraOutput != 0)
        {
            if (opData->IsSQTData)
                XMemCpy((void *)opData->extraOutput, (const void *)opData->OutputPtr, sizeof(SQTDataInternal) * jobData->numBones);
            else
                XMemCpy((void *)opData->extraOutput, (const void *)opData->OutputPtr, sizeof(rw::math::vpu::Matrix44) * jobData->numBones);
        }
    }
}

} // namespace AnimCmdSys
