// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SQT engine: queues the commands on SQT poses (blends, mirror, add, replace, scale) into
/// jobs and the job code (ACSsqtBlend_job) that runs them.

#include "sqtengine.h"

#include "source/CmdLib/cmn/animcommandsystemImpl.h"
#include "source/CmdLib/cmn/gbldefs.h"
#include "source/CmdLib/cmn/FetchEngine/fetchengine.h"
#include "source/CmdLib/cmn/jobPool.h"
#include "source/CmdLib/cmn/userCmds.h"
#include "source/animlib/cmn/animtools.h"

#include <xtl.h>

namespace AnimCmdSys {

/// Jobs of an SQT engine.
enum { kNumSQTJobs = 18 };

/// Most ops that fit one job; with more, each job takes a tenth of them (plus one).
enum { kMaxSQTOpsInOneJob = 164 };

// The functions sit on the lines they have in the original sqtEngine.cpp (#line: the opening brace
// on the PDB's line), so that the asserts pass the binary's __LINE__ values.

/**
  \brief Creates the SQT engine: the job pool and the job and op records.
  \param a           The command system (gives the job handles, the job affinity and the fetch
                     engine, whose jobs an SQT job can depend on).
  \param JobScheduler  The scheduler the jobs go to.
  \param MaxSQTOps   Most SQT ops queued between two ReInitJobs.
*/
#line 21
// 0x837A9CA8
SQTProcessEngine::SQTProcessEngine(AnimCommandSystemImpl *a, IJobScheduler *JobScheduler, unsigned int MaxSQTOps)
{
    void *codehandle;

    mJobScheduler = JobScheduler;
    mMaxOps = MaxSQTOps;
    mMaxJobs = kNumSQTJobs;
    mBlend = NULL;
    void **jobHandles = a->RequestJobHandles("ACSsqtBlend", mMaxJobs, codehandle);

    unsigned int maxWorkUnits = MaxSQTOps;
    if (maxWorkUnits > kMaxSQTOpsInOneJob) maxWorkUnits = mMaxOps / 10 + 1;

    // A job can depend on every fetch job and on the previous SQT job.
    mBlend = new JobPool(mJobScheduler, mMaxJobs, a->mFetchEng->GetMaxNumJobs() + 1, maxWorkUnits, codehandle);
    mpSQTJobData = (sqtBlendSQTs::SQTJobData *)Alloc(sizeof(sqtBlendSQTs::SQTJobData) * mMaxJobs, "AnimCmdSys::SQTEngineJobs");
    mpSQTCmdData = (sqtBlendSQTs::SQTOpData *)Alloc(sizeof(sqtBlendSQTs::SQTOpData) * mMaxOps, "AnimCmdSys::SQTEngineJobs");

    mCurrSQTJobCmdOffset = 0;
    mCurrSQTCmdOffset = 0;
    mpSQTJobData->numSQTOps = 0;

    // The job records are handed to the pool only when a job is scheduled (SetCurrJobData).
    for (unsigned int jobId = 0; jobId < mMaxJobs; jobId++)
        mBlend->InitializeJobPoolJob(jobId, NULL, jobHandles[jobId], 0, 0, a->mJobAffinity);
}

/**
  \brief Frees the job and op records and the job pool.
*/
#line 48
// 0x83790EE0
SQTProcessEngine::~SQTProcessEngine()
{
    Free(mpSQTJobData, sizeof(sqtBlendSQTs::SQTJobData) * mMaxJobs, "AnimCmdSys::SQTEngineJobs");
    Free(mpSQTCmdData, sizeof(sqtBlendSQTs::SQTOpData) * mMaxOps, "AnimCmdSys::SQTEngineJobs");
    delete mBlend;
}

/**
  \brief Returns the number of jobs of the job pool (0 without one).
*/
#line 56
// 0x83790F88
const unsigned int SQTProcessEngine::GetMaxNumJobs()
{
    if (mBlend != NULL)
        return mBlend->MaxJobs();
    return 0;
}

/**
  \brief Queues an SQT command: adds its op to the current job (scheduling the job first when it
         is full) and gives the job the command's dependencies.
  \param cmd            The command (blend, channel blend, n-blend, mirror, add, replace or scale).
  \param skel           The skeleton (bone count, trajectory node and bone list go to the job).
  \param dataBuff       The data buffers (the command's inputs and output).
  \param extraOutput    A second destination of the result (NULL: none).
  \param depJobHandles  The jobs the command depends on (NULL entries are skipped).
  \param numDep         Number of entries in depJobHandles.
  \return               The handle of the job the op is in.
*/
#line 61
// 0x8379FB80
void *SQTProcessEngine::EnQueueCmd(Command *__restrict cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep)
{
#line 68
    __dcbt(0, cmd);

    sqtBlendSQTs::SQTJobData *__restrict jobData = &mpSQTJobData[mBlend->GetCurrJobId()];
    XCORE_ASSERT_MSG(mCurrSQTCmdOffset < mMaxOps, "ACS Error:: Ran out of SQT job data slots  -possibly maximums not set corrently\n");

    sqtBlendSQTs::SQTOpData *opData = &mpSQTCmdData[mCurrSQTCmdOffset];
    sqtBlendSQTs::SQTOpData *jobOpData = &mpSQTCmdData[mCurrSQTJobCmdOffset];

    __dcbt(0, jobOpData);
    __dcbt(128, jobOpData);
    __dcbt(0, opData);
    __dcbt(128, opData);

    if (mCurrSQTCmdOffset - mCurrSQTJobCmdOffset == (int)mBlend->MaxWorkUnits())
    {
        // The current job is full: schedule it and start the next one at this op.
        mBlend->SetCurrJobData(jobData);
        mBlend->SetDataSize(sizeof(sqtBlendSQTs::SQTJobData));
        mBlend->ScheduleCurrJob(false);

        // The pool's next job is the next record (no GetCurrJobId check here).
        jobData++;

        mCurrSQTJobCmdOffset = mCurrSQTCmdOffset;
        jobData->numSQTOps = 0;
        jobOpData = &mpSQTCmdData[mCurrSQTJobCmdOffset];
    }

    SkelImpl *skelImpl = skel->pImpl;
    CMDID type = cmd->GetType();

#line 99
    jobData->jobData = jobOpData;
    jobData->numSQTOps++;
    jobData->numBones = skelImpl->GetNumBones();
    jobData->TrajNode = skelImpl->GetTrajectoryNode();
    jobData->BoneMirrorList = skelImpl->GetAllParents();
    opData->cmdtype = type;

    opData->alpha = (type == UNIFORMSCALESQT) ? cmd->GetScaleFactor() : cmd->GetInputCoef();

    if (type == NBLEND)
    {
        // n-blend: the SQTs of the n-blend list entry (input 1), input 2 of them, and their
        // coefficients.
#line 108
        unsigned int numInputs = cmd->GetInputId2();
        opData->ArbitraryInt = numInputs;
        xcore::XVectorPtr<int> sqtIds = dataBuff->GetNBlendSQTIdsAtLoc(cmd->GetInputId1());
        for (unsigned int i = 0; i < numInputs; i++)
        {
            unsigned int sqtId = sqtIds[i];
            opData->NBlendSQTPtrs[i] = (unsigned int)dataBuff->GetDataAtLoc(sqtId & ~ACS_NBLEND_FIXED_SQT, (sqtId & ACS_NBLEND_FIXED_SQT) ? FIXED : DYNAMIC).GetPtr();
        }

#line 115
        opData->NBlendCoefList = (unsigned int)dataBuff->GetNBlendCoefsAtLoc(cmd->GetInputId1()).GetPtr();
    }
    else
    {
#line 120
        opData->SQTInput1 = (unsigned int)dataBuff->GetDataAtLoc(cmd->GetInputId1(), cmd->GetFixedInputId1() ? FIXED : DYNAMIC).GetPtr();

        opData->SQTInput2 = (unsigned int)dataBuff->GetDataAtLoc(cmd->GetInputId2(), cmd->GetFixedInputId2() ? FIXED : DYNAMIC).GetPtr();
        opData->ArbitraryInt = cmd->GetStartId();
    }

    // Mirror and scale take the trajectory use, the others whether input 1 is a fixed buffer.
    opData->ArbitraryShort = (type == UNIFORMSCALESQT || type == MIRROR) ? cmd->GetUseTraj() : cmd->GetFixedInputId1();

    opData->SQTOutput = (unsigned int)dataBuff->GetDataAtLoc(cmd->GetOutput(), DYNAMIC).GetPtr();

#line 132
    opData->extraOutput = (unsigned int)extraOutput;
    mCurrSQTCmdOffset++;

    void *jobHandle = mBlend->GetCurrJobHandle();
    for (unsigned int i = 0; i < numDep; i++)
    {
        // A dependency on the op's own job is dropped.
        if (depJobHandles[i] != NULL && depJobHandles[i] != jobHandle)
            mBlend->AddCurrJobDepend(depJobHandles[i]);
    }

#line 232
    return jobHandle;
}

/**
  \brief Schedules the current job if it has ops, and remembers the jobs to wait for.
*/
#line 238
// 0x837A55F8
void SQTProcessEngine::Flush()
{
    __dcbt(0, mBlend);
    if (mBlend != NULL && mCurrSQTCmdOffset > mCurrSQTJobCmdOffset)
    {
        mBlend->SetCurrJobData(&mpSQTJobData[mBlend->GetCurrJobId()]);
        mBlend->SetDataSize(sizeof(sqtBlendSQTs::SQTJobData));
        mBlend->Flush();

        // The next ops start a new job.
        mCurrSQTJobCmdOffset = mCurrSQTCmdOffset;
#line 252
        mpSQTJobData[mBlend->GetCurrJobId()].numSQTOps = 0;
    }
}

/**
  \brief Waits for the jobs scheduled up to the last Flush.
*/
#line 259
// 0x83790FA8
void SQTProcessEngine::SyncJobs()
{
    if (mBlend != NULL)
        mBlend->SyncScheduledJobs();
}

/**
  \brief Clears the jobs and the queued ops for the next frame.
*/
#line 269
// 0x837A0458
void SQTProcessEngine::ReInitJobs()
{
    if (mBlend != NULL)
        mBlend->ReInitJobs();

    mCurrSQTJobCmdOffset = 0;
    mCurrSQTCmdOffset = 0;
    if (mpSQTJobData != NULL)
        mpSQTJobData->numSQTOps = 0;
}

/**
  \brief The SQT job: runs each op's SQT operation on the job's skeleton, and copies the result
         to the op's extra output if it has one.
  \param spuID        Unused.
  \param data         The job's sqtBlendSQTs::SQTJobData.
  \param dataSize     Unused.
  \param extraparams  Unused.
*/
#line 286
// 0x837A04B0
void ACSsqtBlend_job(unsigned int spuID, void *data, unsigned int dataSize, unsigned int extraparams)
{
    sqtBlendSQTs::SQTJobData *jobData = (sqtBlendSQTs::SQTJobData *)data;
    sqtBlendSQTs::SQTOpData *ops = jobData->jobData;
    unsigned int numOps = jobData->numSQTOps;

    for (unsigned int i = 0; i < numOps; i++)
    {
        sqtBlendSQTs::SQTOpData *opData = &ops[i];
        switch (opData->cmdtype)
        {
        case BLEND:
            AnimCore::Anim_Tools::Blend(jobData->numBones, (SQTDataInternal *)opData->SQTInput1, (SQTDataInternal *)opData->SQTInput2, opData->alpha, (SQTDataInternal *)opData->SQTOutput);
            break;

        case CHANNELBLEND:
            AnimCore::Anim_Tools::ChannelBlend(jobData->numBones, (SQTDataInternal *)opData->SQTInput1, (SQTDataInternal *)opData->SQTInput2, opData->alpha, opData->ArbitraryInt != 0, (SQTDataInternal *)opData->SQTOutput);
            break;

        case NBLEND:
            AnimCore::Anim_Tools::NBlend(jobData->numBones, (SQTDataInternal **)opData->NBlendSQTPtrs, (float *)opData->NBlendCoefList, opData->ArbitraryInt, (SQTDataInternal *)opData->SQTOutput);
            break;

        case MIRROR:
            AnimCore::Anim_Tools::Mirror(jobData->numBones, jobData->BoneMirrorList, (SQTDataInternal *)opData->SQTInput1, (SQTDataInternal *)opData->SQTOutput, (TrajectoryUse)opData->ArbitraryShort);
            break;

        case ADDSQT:
            AnimCore::Anim_Tools::AddSQT(jobData->numBones, (SQTDataInternal *)opData->SQTInput1, (SQTDataInternal *)opData->SQTInput2, (SQTDataInternal *)opData->SQTOutput, opData->ArbitraryInt != 0);
            break;

        case REPLACESQT:
            // The coefficient holds the number of SQTs to replace as a fraction of
            // kMaxBonesPerCharacter (userCmdsCmdBuff.cpp ReplaceSQT encodes it).
            AnimCore::Anim_Tools::ReplaceSQT(jobData->numBones, (SQTDataInternal *)opData->SQTInput1, (SQTDataInternal *)opData->SQTInput2, opData->ArbitraryShort != 0, opData->ArbitraryInt, 0, (int)(opData->alpha * (float)kMaxBonesPerCharacter + 1.0f), (SQTDataInternal *)opData->SQTOutput);
            break;

        case UNIFORMSCALESQT:
            // The scale command's bone list is the skeleton's parent list.
            AnimCore::Anim_Tools::UniformScaleSQT(jobData->numBones, jobData->BoneMirrorList, jobData->TrajNode, (SQTDataInternal *)opData->SQTInput1, opData->alpha, opData->ArbitraryShort != 0, opData->ArbitraryInt, (SQTDataInternal *)opData->SQTOutput);
            break;

        default:
#line 376
            XCORE_ASSERT_MSG(false, "Unknown command in the sqtEngine\n");
            break;
        }

        if (opData->extraOutput != 0)
            XMemCpy((void *)opData->extraOutput, (const void *)opData->SQTOutput, sizeof(SQTDataInternal) * jobData->numBones);
    }
}

} // namespace AnimCmdSys
