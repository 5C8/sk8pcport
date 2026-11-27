// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The pose engine: queues the pose commands (SQT to local, local to global, SQT to global, SQT to
/// global with a matrix multiply) as ops into jobs of four job pools, and the job functions that
/// run those ops.

#include "poseengine.h"

#include "source/CmdLib/cmn/animcommandsystemImpl.h"
#include "source/CmdLib/cmn/jobPool.h"
#include "source/CmdLib/cmn/userCmds.h"
#include "source/CmdLib/cmn/SQTEngine/sqtengine.h"
#include "source/animlib/cmn/animtools.h"

#include <xtl.h>

namespace AnimCmdSys {

/// Jobs in each of the pose engine's job pools (and work buffers of the matrix multiply ops).
enum { kPoseJobsPerPool = 14 };

/// A pose job takes at most mMaxPoseOps / kPoseJobOpsDivisor + 1 ops.
enum { kPoseJobOpsDivisor = 6 };

/// Work buffers the destructor frees (fewer than the kPoseJobsPerPool allocated).
enum { kPoseWorkBuffersFreed = 6 };

// The functions sit on the lines they have in the original poseEngine.cpp (#line: the opening
// brace on the PDB's line), so that the asserts pass the binary's __LINE__ values.

/**
  \brief Creates the pose engine. The job pools and their data are created by EnQueueCmd when
         the first command of their kind comes.
  \param impl          The command system.
  \param JobScheduler  The scheduler the pose jobs go to.
  \param MaxPoseOps    Most pose ops of one kind per frame.
*/
#line 46
// 0x8379E988
PoseEngine::PoseEngine(AnimCommandSystemImpl *impl, IJobScheduler *JobScheduler, unsigned int MaxPoseOps)
{
    mAcs = impl;
    mMaxPoseOps = MaxPoseOps;
    mJobScheduler = JobScheduler;
    mSQTtoLocal = NULL;
    mLocaltoGlobal = NULL;
    mPose = NULL;
    mPoseWithMatMult = NULL;
    mpSQTtoLocalJobData = NULL;
    mpSQTtoLocalCmdData = NULL;
    mCurrSQTtoLocalJobCmdOffset = 0;
    mCurrSQTtoLocalCmdOffset = 0;
    mpLocaltoGlobalJobData = NULL;
    mpLocaltoGlobalCmdData = NULL;
    mCurrLocaltoGlobalJobCmdOffset = 0;
    mCurrLocaltoGlobalCmdOffset = 0;
    mpSQTtoGlobalJobData = NULL;
    mpSQTtoGlobalCmdData = NULL;
    mCurrSQTtoGlobalJobCmdOffset = 0;
    mCurrSQTtoGlobalCmdOffset = 0;
    mpSQTtoGlobalMatMultJobData = NULL;
    mpSQTtoGlobalMatMultCmdData = NULL;
    mCurrSQTtoGlobalMatMultJobCmdOffset = 0;
    mCurrSQTtoGlobalMatMultCmdOffset = 0;
    workBuffer = NULL;
    mMaxDepJobs = 0;

    // A pose job can depend on every job of the SQT engine.
    mMaxDepJobs = impl->mSqtProcEng->GetMaxNumJobs();
    mJobCategory = impl->mJobAffinity;
}

/**
  \brief Frees the work buffers, the job pools and their job and op data.
*/
#line 59
// 0x837A4D40
PoseEngine::~PoseEngine()
{
    if (workBuffer != NULL)
    {
        for (unsigned int i = 0; i < kPoseWorkBuffersFreed; i++)
        {
            XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).Free(workBuffer[i]);
            AllocationAccounting(sizeof(rw::math::vpu::Matrix44) * mAcs->mDataBuff->GetNumBones(), false);
        }
        // Takes off the size of the pointer, not of the table.
        Free(workBuffer, sizeof(workBuffer), "AnimCmd::WorkBuffer");
    }

    if (mPoseWithMatMult != NULL)
    {
        Free(mpSQTtoGlobalMatMultJobData, sizeof(PoseJobData) * mMaxSQTtoGlobalMatMultJobs, "AnimCmdSys::PoseEngine");
        Free(mpSQTtoGlobalMatMultCmdData, sizeof(poseSQTtoGlobalMatMult::SQTtoGlobalMatMultOpData) * mMaxPoseOps, "AnimCmdSys::PoseEngine");
        delete mPoseWithMatMult;
    }

    if (mPose != NULL)
    {
        Free(mpSQTtoGlobalJobData, sizeof(PoseJobData) * mMaxSQTtoGlobalJobs, "AnimCmdSys::PoseEngine");
        Free(mpSQTtoGlobalCmdData, sizeof(poseSQTtoGlobal::SQTtoGlobalOpData) * mMaxPoseOps, "AnimCmdSys::PoseEngine");
        delete mPose;
    }

    if (mSQTtoLocal != NULL)
    {
        Free(mpSQTtoLocalJobData, sizeof(PoseJobData) * mMaxSQTtoLocalJobs, "AnimCmdSys::PoseEngine");
        Free(mpSQTtoLocalCmdData, sizeof(poseSQTtoLocal::SQTtoLocalOpData) * (mMaxPoseOps + 1) / 2, "AnimCmdSys::PoseEngine");
        delete mSQTtoLocal;
    }

    if (mLocaltoGlobal != NULL)
    {
        Free(mpLocaltoGlobalJobData, sizeof(PoseJobData) * mMaxLocaltoGlobalJobs, "AnimCmdSys::PoseEngine");
        Free(mpLocaltoGlobalCmdData, sizeof(poseLocaltoGlobal::LocaltoGlobalOpData) * (mMaxPoseOps + 1) / 2, "AnimCmdSys::PoseEngine");
        delete mLocaltoGlobal;
    }
}

/**
  \brief Waits for the scheduled jobs of all job pools.
*/
#line 110
// 0x83790C98
void PoseEngine::SyncJobs()
{
    if (mPoseWithMatMult != NULL)
        mPoseWithMatMult->SyncScheduledJobs();
    if (mPose != NULL)
        mPose->SyncScheduledJobs();
    if (mSQTtoLocal != NULL)
        mSQTtoLocal->SyncScheduledJobs();
    if (mLocaltoGlobal != NULL)
        mLocaltoGlobal->SyncScheduledJobs();
}

/**
  \brief Clears the jobs of all job pools and empties their job and op data for the next frame.
*/
#line 126
// 0x8379EA18
void PoseEngine::ReInitJobs()
{
    if (mPoseWithMatMult != NULL)
        mPoseWithMatMult->ReInitJobs();
    if (mPose != NULL)
        mPose->ReInitJobs();
    if (mSQTtoLocal != NULL)
        mSQTtoLocal->ReInitJobs();
    if (mLocaltoGlobal != NULL)
        mLocaltoGlobal->ReInitJobs();

    mCurrSQTtoLocalJobCmdOffset = 0;
    mCurrSQTtoLocalCmdOffset = 0;
    if (mpSQTtoLocalJobData != NULL)
        mpSQTtoLocalJobData->numPoseOps = 0;

    mCurrLocaltoGlobalJobCmdOffset = 0;
    mCurrLocaltoGlobalCmdOffset = 0;
    if (mpLocaltoGlobalJobData != NULL)
        mpLocaltoGlobalJobData->numPoseOps = 0;

    mCurrSQTtoGlobalJobCmdOffset = 0;
    mCurrSQTtoGlobalCmdOffset = 0;
    if (mpSQTtoGlobalJobData != NULL)
        mpSQTtoGlobalJobData->numPoseOps = 0;

    mCurrSQTtoGlobalMatMultJobCmdOffset = 0;
    mCurrSQTtoGlobalMatMultCmdOffset = 0;
    if (mpSQTtoGlobalMatMultJobData != NULL)
        mpSQTtoGlobalMatMultJobData->numPoseOps = 0;
}

/**
  \brief Schedules the current job of every job pool that has ops not yet scheduled, and starts
         the next job of each with no ops.
*/
#line 160
// 0x837A5200
void PoseEngine::Flush()
{
    if (mPoseWithMatMult != NULL && mCurrSQTtoGlobalMatMultCmdOffset > mCurrSQTtoGlobalMatMultJobCmdOffset)
    {
        mPoseWithMatMult->SetCurrJobData(&mpSQTtoGlobalMatMultJobData[mPoseWithMatMult->GetCurrJobId()]);
        mPoseWithMatMult->SetDataSize(sizeof(PoseJobData));
        mPoseWithMatMult->Flush();
        mCurrSQTtoGlobalMatMultJobCmdOffset = mCurrSQTtoGlobalMatMultCmdOffset;
        mpSQTtoGlobalMatMultJobData[mPoseWithMatMult->GetCurrJobId()].numPoseOps = 0;
    }

    if (mPose != NULL && mCurrSQTtoGlobalCmdOffset > mCurrSQTtoGlobalJobCmdOffset)
    {
        mPose->SetCurrJobData(&mpSQTtoGlobalJobData[mPose->GetCurrJobId()]);
        mPose->SetDataSize(sizeof(PoseJobData));
        mPose->Flush();
        mCurrSQTtoGlobalJobCmdOffset = mCurrSQTtoGlobalCmdOffset;
        mpSQTtoGlobalJobData[mPose->GetCurrJobId()].numPoseOps = 0;
    }

    if (mSQTtoLocal != NULL && mCurrSQTtoLocalCmdOffset > mCurrSQTtoLocalJobCmdOffset)
    {
        mSQTtoLocal->SetCurrJobData(&mpSQTtoLocalJobData[mSQTtoLocal->GetCurrJobId()]);
        mSQTtoLocal->SetDataSize(sizeof(PoseJobData));
        mSQTtoLocal->Flush();
        mCurrSQTtoLocalJobCmdOffset = mCurrSQTtoLocalCmdOffset;
        mpSQTtoLocalJobData[mSQTtoLocal->GetCurrJobId()].numPoseOps = 0;
    }

    if (mLocaltoGlobal != NULL && mCurrLocaltoGlobalCmdOffset > mCurrLocaltoGlobalJobCmdOffset)
    {
        mLocaltoGlobal->SetCurrJobData(&mpLocaltoGlobalJobData[mLocaltoGlobal->GetCurrJobId()]);
        mLocaltoGlobal->SetDataSize(sizeof(PoseJobData));
        mLocaltoGlobal->Flush();
        mCurrLocaltoGlobalJobCmdOffset = mCurrLocaltoGlobalCmdOffset;
        mpLocaltoGlobalJobData[mLocaltoGlobal->GetCurrJobId()].numPoseOps = 0;
    }
}

/**
  \brief Queues a pose command into the job pool of its kind, creating the pool (and its job and
         op data; for the matrix multiply also the work buffers) on the first command of a kind.
  \param cmd            The pose command (SQTTOLOCAL, LOCALTOGLOBAL, POSEWITHMATMULT, else POSE).
  \param skel           The skeleton.
  \param dataBuff       The data buffers.
  \param extraOutput    Where the job also copies its output matrices (0: nowhere).
  \param depJobHandles  The jobs the command depends on (NULL entries are skipped).
  \param numDep         Number of entries in depJobHandles.
  \return               The handle of the job the command is in.
*/
#line 212
// 0x837A9470
void *PoseEngine::EnQueueCmd(Command *__restrict cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep)
{
    void *codehandle;

    // Prefetch the command: its fields are read several times below.

    __dcbt(0, cmd);

    switch (cmd->GetType())
    {
    case SQTTOLOCAL:
        if (mSQTtoLocal == NULL)
        {
            mMaxSQTtoLocalJobs = kPoseJobsPerPool;
            void **jobHandles = mAcs->RequestJobHandles("ACSposeSQTtoLocal", mMaxSQTtoLocalJobs, codehandle);
            unsigned int maxWorkUnits = mMaxPoseOps / kPoseJobOpsDivisor + 1;
            mSQTtoLocal = new JobPool(mJobScheduler, mMaxSQTtoLocalJobs, mMaxDepJobs + 1, maxWorkUnits, codehandle);
            mpSQTtoLocalJobData = (PoseJobData *)Alloc(sizeof(PoseJobData) * mMaxSQTtoLocalJobs, "AnimCmdSys::PoseEngine");
            // Half as many ops as the other kinds.
            mpSQTtoLocalCmdData = (poseSQTtoLocal::SQTtoLocalOpData *)Alloc(sizeof(poseSQTtoLocal::SQTtoLocalOpData) * (mMaxPoseOps + 1) / 2, "AnimCmdSys::PoseEngine");
            mCurrSQTtoLocalJobCmdOffset = 0;
            mCurrSQTtoLocalCmdOffset = 0;
            mpSQTtoLocalJobData->numPoseOps = 0;
            for (unsigned int jobId = 0; jobId < mMaxSQTtoLocalJobs; jobId++)
                mSQTtoLocal->InitializeJobPoolJob(jobId, NULL, jobHandles[jobId], 0, 0, mJobCategory);
        }

        return SQTtoLocal(cmd, skel, dataBuff, extraOutput, depJobHandles, numDep);

    case LOCALTOGLOBAL:
        if (mLocaltoGlobal == NULL)
        {
            mMaxLocaltoGlobalJobs = kPoseJobsPerPool;
            void **jobHandles = mAcs->RequestJobHandles("ACSposeLocaltoGlobal", mMaxLocaltoGlobalJobs, codehandle);
            unsigned int maxWorkUnits = mMaxPoseOps / kPoseJobOpsDivisor + 1;
            mLocaltoGlobal = new JobPool(mJobScheduler, mMaxLocaltoGlobalJobs, mMaxDepJobs + 1, maxWorkUnits, codehandle);
            mpLocaltoGlobalJobData = (PoseJobData *)Alloc(sizeof(PoseJobData) * mMaxLocaltoGlobalJobs, "AnimCmdSys::PoseEngine");
            mpLocaltoGlobalCmdData = (poseLocaltoGlobal::LocaltoGlobalOpData *)Alloc(sizeof(poseLocaltoGlobal::LocaltoGlobalOpData) * (mMaxPoseOps + 1) / 2, "AnimCmdSys::PoseEngine");
            mCurrLocaltoGlobalJobCmdOffset = 0;
            mCurrLocaltoGlobalCmdOffset = 0;
            mpLocaltoGlobalJobData->numPoseOps = 0;
            for (unsigned int jobId = 0; jobId < mMaxLocaltoGlobalJobs; jobId++)
                mLocaltoGlobal->InitializeJobPoolJob(jobId, NULL, jobHandles[jobId], 0, 0, mJobCategory);
        }

        return LocaltoGlobal(cmd, skel, dataBuff, extraOutput, depJobHandles, numDep);

#line 278
    case POSEWITHMATMULT:
        // One work buffer (a matrix per bone) per job.
        if (workBuffer == NULL)
        {
            mMaxSQTtoGlobalMatMultJobs = kPoseJobsPerPool;
            workBuffer = (xcore::XVectorPtr<rw::math::vpu::Matrix44> *)Alloc(sizeof(xcore::XVectorPtr<rw::math::vpu::Matrix44>) * mMaxSQTtoGlobalMatMultJobs, "AnimCmd::WorkBuffer");
            XCORE_ASSERT(workBuffer != 0);
            for (unsigned int i = 0; i < mMaxSQTtoGlobalMatMultJobs; i++)
            {
                workBuffer[i] = XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<rw::math::vpu::Matrix44>(dataBuff->GetNumBones(), "AnimCmd::WorkBuffer");
                AllocationAccounting(sizeof(rw::math::vpu::Matrix44) * dataBuff->GetNumBones(), true);
            }
        }

        if (mPoseWithMatMult == NULL)
        {
            mMaxSQTtoGlobalMatMultJobs = kPoseJobsPerPool;
            void **jobHandles = mAcs->RequestJobHandles("ACSposeMatMult", mMaxSQTtoGlobalMatMultJobs, codehandle);
            unsigned int maxWorkUnits = mMaxPoseOps / kPoseJobOpsDivisor + 1;
            mPoseWithMatMult = new JobPool(mJobScheduler, mMaxSQTtoGlobalMatMultJobs, mMaxDepJobs + 1, maxWorkUnits, codehandle);
            mpSQTtoGlobalMatMultJobData = (PoseJobData *)Alloc(sizeof(PoseJobData) * mMaxSQTtoGlobalMatMultJobs, "AnimCmdSys::PoseEngine");
            mpSQTtoGlobalMatMultCmdData = (poseSQTtoGlobalMatMult::SQTtoGlobalMatMultOpData *)Alloc(sizeof(poseSQTtoGlobalMatMult::SQTtoGlobalMatMultOpData) * mMaxPoseOps, "AnimCmdSys::PoseEngine");
            mCurrSQTtoGlobalMatMultJobCmdOffset = 0;
            mCurrSQTtoGlobalMatMultCmdOffset = 0;
            mpSQTtoGlobalMatMultJobData->numPoseOps = 0;
            for (unsigned int jobId = 0; jobId < mMaxSQTtoGlobalMatMultJobs; jobId++)
                mPoseWithMatMult->InitializeJobPoolJob(jobId, NULL, jobHandles[jobId], 0, 0, mJobCategory);
        }

        return PoseWithMatMult(cmd, skel, dataBuff, extraOutput, depJobHandles, numDep);

    default:
        if (mPose == NULL)
        {
            mMaxSQTtoGlobalJobs = kPoseJobsPerPool;
            void **jobHandles = mAcs->RequestJobHandles("ACSpose", mMaxSQTtoGlobalJobs, codehandle);
            unsigned int maxWorkUnits = mMaxPoseOps / kPoseJobOpsDivisor + 1;
            mPose = new JobPool(mJobScheduler, mMaxSQTtoGlobalJobs, mMaxDepJobs + 1, maxWorkUnits, codehandle);
            mpSQTtoGlobalJobData = (PoseJobData *)Alloc(sizeof(PoseJobData) * mMaxSQTtoGlobalJobs, "AnimCmdSys::PoseEngine");
            mpSQTtoGlobalCmdData = (poseSQTtoGlobal::SQTtoGlobalOpData *)Alloc(sizeof(poseSQTtoGlobal::SQTtoGlobalOpData) * mMaxPoseOps, "AnimCmdSys::PoseEngine");
            mCurrSQTtoGlobalJobCmdOffset = 0;
            mCurrSQTtoGlobalCmdOffset = 0;
            mpSQTtoGlobalJobData->numPoseOps = 0;
            for (unsigned int jobId = 0; jobId < mMaxSQTtoGlobalJobs; jobId++)
                mPose->InitializeJobPoolJob(jobId, NULL, jobHandles[jobId], 0, 0, mJobCategory);
        }

        return Pose(cmd, skel, dataBuff, extraOutput, depJobHandles, numDep);
    }
}

/**
  \brief Adds an SQT to local op (the input SQTs to the output local matrices) to the current
         SQT to local job, scheduling the job first when it is full.
  \param cmd            The command.
  \param skel           The skeleton.
  \param dataBuff       The data buffers.
  \param extraOutput    Where the job also copies the output matrices (0: nowhere).
  \param depJobHandles  The jobs the op depends on (NULL entries are skipped).
  \param numDep         Number of entries in depJobHandles.
  \return               The handle of the job the op is in.
*/
#line 354
// 0x8379EAE8
void *PoseEngine::SQTtoLocal(Command *cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep)
{
    // The job's data, the op's data and the job's first op's data (each job's ops are
    // consecutive in the op data).

    PoseJobData *__restrict jobData = &mpSQTtoLocalJobData[mSQTtoLocal->GetCurrJobId()];
    XCORE_ASSERT_MSG(mCurrSQTtoLocalCmdOffset < (mMaxPoseOps + 1) / 2, "ACS Error:: Ran out of SQTtoLocal job data slots  -possibly maximums not set corrently\n");
    poseSQTtoLocal::SQTtoLocalOpData *opData = &mpSQTtoLocalCmdData[mCurrSQTtoLocalCmdOffset];
    poseSQTtoLocal::SQTtoLocalOpData *jobOpData = &mpSQTtoLocalCmdData[mCurrSQTtoLocalJobCmdOffset];
    __dcbt(0, jobOpData);
    __dcbt(128, jobOpData);
    __dcbt(0, opData);
    __dcbt(128, opData);

    // The job is full: schedule it, and the op starts the next one.
    if (mCurrSQTtoLocalCmdOffset - mCurrSQTtoLocalJobCmdOffset == (int)mSQTtoLocal->MaxWorkUnits())
    {
        mSQTtoLocal->SetCurrJobData(jobData);
        mSQTtoLocal->SetDataSize(sizeof(PoseJobData));
        mSQTtoLocal->ScheduleCurrJob(false);
        jobData++;
        jobOpData = &mpSQTtoLocalCmdData[mCurrSQTtoLocalCmdOffset];
        jobData->numPoseOps = 0;
        mCurrSQTtoLocalJobCmdOffset = mCurrSQTtoLocalCmdOffset;
    }

    SkelImpl *skelImpl = skel->pImpl;
    jobData->jobData = (unsigned int)jobOpData;
    jobData->workBuffer = 0;
    jobData->numPoseOps++;
    int numBones = skelImpl->GetNumBones();
    int trajNode = skelImpl->GetTrajectoryNode();
    opData->extraOutput = (unsigned int)extraOutput;
    jobData->numBones = numBones;
    jobData->TrajNode = trajNode;
    opData->SQTInput = (unsigned int)dataBuff->GetDataAtLoc(cmd->GetInputId1(), cmd->GetFixedInputId1() ? FIXED : DYNAMIC).GetPtr();
    opData->MatrixOutput = (unsigned int)dataBuff->GetMAtLoc(cmd->GetOutput(), DYNAMIC).GetPtr();
    mCurrSQTtoLocalCmdOffset++;

    for (unsigned int i = 0; i < numDep; i++)
    {
        if (depJobHandles[i] != NULL)
            mSQTtoLocal->AddCurrJobDepend(depJobHandles[i]);
    }

    return mSQTtoLocal->GetCurrJobHandle();
}

/**
  \brief Adds a local to global op (the input local matrices to the output global matrices) to the
         current local to global job, scheduling the job first when it is full.
  \param cmd            The command.
  \param skel           The skeleton.
  \param dataBuff       The data buffers.
  \param extraOutput    Where the job also copies the output matrices (0: nowhere).
  \param depJobHandles  The jobs the op depends on (NULL entries are skipped).
  \param numDep         Number of entries in depJobHandles.
  \return               The handle of the job the op is in.
*/
#line 413
// 0x8379EEB0
void *PoseEngine::LocaltoGlobal(Command *cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep)
{
    // The job's data, the op's data and the job's first op's data (each job's ops are
    // consecutive in the op data).

    PoseJobData *__restrict jobData = &mpLocaltoGlobalJobData[mLocaltoGlobal->GetCurrJobId()];
    XCORE_ASSERT_MSG(mCurrLocaltoGlobalCmdOffset < (mMaxPoseOps + 1) / 2, "ACS Error:: Ran out of LocaltoGlobal job data slots  -possibly maximums not set corrently\n");
    poseLocaltoGlobal::LocaltoGlobalOpData *opData = &mpLocaltoGlobalCmdData[mCurrLocaltoGlobalCmdOffset];
    poseLocaltoGlobal::LocaltoGlobalOpData *jobOpData = &mpLocaltoGlobalCmdData[mCurrLocaltoGlobalJobCmdOffset];
    __dcbt(0, jobOpData);
    __dcbt(128, jobOpData);
    __dcbt(0, opData);
    __dcbt(128, opData);

    // The job is full: schedule it, and the op starts the next one.
    if (mCurrLocaltoGlobalCmdOffset - mCurrLocaltoGlobalJobCmdOffset == (int)mLocaltoGlobal->MaxWorkUnits())
    {
        mLocaltoGlobal->SetCurrJobData(jobData);
        mLocaltoGlobal->SetDataSize(sizeof(PoseJobData));
        mLocaltoGlobal->ScheduleCurrJob(false);
        jobData++;
        jobOpData = &mpLocaltoGlobalCmdData[mCurrLocaltoGlobalCmdOffset];
        jobData->numPoseOps = 0;
        mCurrLocaltoGlobalJobCmdOffset = mCurrLocaltoGlobalCmdOffset;
    }

    SkelImpl *skelImpl = skel->pImpl;
    jobData->jobData = (unsigned int)jobOpData;
    jobData->workBuffer = 0;
    jobData->numPoseOps++;
    int numBones = skelImpl->GetNumBones();
    int trajNode = skelImpl->GetTrajectoryNode();
    int *boneList = skelImpl->GetAllParents();
    opData->extraOutput = (unsigned int)extraOutput;
    jobData->numBones = numBones;
    jobData->TrajNode = trajNode;
    jobData->BoneList = boneList;
    opData->MatrixInput = (unsigned int)dataBuff->GetMAtLoc(cmd->GetInputId1(), cmd->GetFixedInputId1() ? FIXED : DYNAMIC).GetPtr();
    opData->MatrixOutput = (unsigned int)dataBuff->GetMAtLoc(cmd->GetOutput(), DYNAMIC).GetPtr();
    mCurrLocaltoGlobalCmdOffset++;

    for (unsigned int i = 0; i < numDep; i++)
    {
        if (depJobHandles[i] != NULL)
            mLocaltoGlobal->AddCurrJobDepend(depJobHandles[i]);
    }

    return mLocaltoGlobal->GetCurrJobHandle();
}

/**
  \brief Adds an SQT to global op (the input SQTs to the output global matrices) to the current
         pose job, scheduling the job first when it is full.
  \param cmd            The command.
  \param skel           The skeleton.
  \param dataBuff       The data buffers.
  \param extraOutput    Where the job also copies the output matrices (0: nowhere).
  \param depJobHandles  The jobs the op depends on (NULL entries are skipped).
  \param numDep         Number of entries in depJobHandles.
  \return               The handle of the job the op is in.
*/
#line 475
// 0x8379F2A0
void *PoseEngine::Pose(Command *cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep)
{
    // The job's data, the op's data and the job's first op's data (each job's ops are
    // consecutive in the op data).


    PoseJobData *__restrict jobData = &mpSQTtoGlobalJobData[mPose->GetCurrJobId()];
    XCORE_ASSERT_MSG(mCurrSQTtoGlobalCmdOffset < mMaxPoseOps, "ACS Error:: Ran out of SQTtoGlobal job data slots  -possibly maximums not set corrently\n");
    poseSQTtoGlobal::SQTtoGlobalOpData *opData = &mpSQTtoGlobalCmdData[mCurrSQTtoGlobalCmdOffset];
    poseSQTtoGlobal::SQTtoGlobalOpData *jobOpData = &mpSQTtoGlobalCmdData[mCurrSQTtoGlobalJobCmdOffset];
    __dcbt(0, jobOpData);
    __dcbt(128, jobOpData);
    __dcbt(0, opData);
    __dcbt(128, opData);

    // The job is full: schedule it, and the op starts the next one.
    if (mCurrSQTtoGlobalCmdOffset - mCurrSQTtoGlobalJobCmdOffset == (int)mPose->MaxWorkUnits())
    {
        mPose->SetCurrJobData(jobData);
        mPose->SetDataSize(sizeof(PoseJobData));
        mPose->ScheduleCurrJob(false);
        jobData++;
        jobOpData = &mpSQTtoGlobalCmdData[mCurrSQTtoGlobalCmdOffset];
        jobData->numPoseOps = 0;
        mCurrSQTtoGlobalJobCmdOffset = mCurrSQTtoGlobalCmdOffset;
    }

    SkelImpl *skelImpl = skel->pImpl;
    jobData->jobData = (unsigned int)jobOpData;
    jobData->workBuffer = 0;
    jobData->numPoseOps++;
    int numBones = skelImpl->GetNumBones();
    int trajNode = skelImpl->GetTrajectoryNode();
    int *boneList = skelImpl->GetAllParents();
    opData->extraOutput = (unsigned int)extraOutput;
    jobData->numBones = numBones;
    jobData->TrajNode = trajNode;
    jobData->BoneList = boneList;
    opData->SQTInput = (unsigned int)dataBuff->GetDataAtLoc(cmd->GetInputId1(), cmd->GetFixedInputId1() ? FIXED : DYNAMIC).GetPtr();
    opData->MatrixOutput = (unsigned int)dataBuff->GetMAtLoc(cmd->GetOutput(), DYNAMIC).GetPtr();
    mCurrSQTtoGlobalCmdOffset++;

    for (unsigned int i = 0; i < numDep; i++)
    {
        if (depJobHandles[i] != NULL)
            mPose->AddCurrJobDepend(depJobHandles[i]);
    }

    return mPose->GetCurrJobHandle();
}

/**
  \brief Adds an SQT to global op with a matrix multiply (input SQTs and input matrices to the
         output global matrices, through the job's work buffer) to the current matrix multiply
         job, scheduling the job first when it is full.
  \param cmd            The command.
  \param skel           The skeleton.
  \param dataBuff       The data buffers.
  \param extraOutput    Where the job also copies the output matrices (0: nowhere).
  \param depJobHandles  The jobs the op depends on (NULL entries are skipped).
  \param numDep         Number of entries in depJobHandles.
  \return               The handle of the job the op is in.
*/
#line 538
// 0x8379F668
void *PoseEngine::PoseWithMatMult(Command *cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep)
{
    // The job's data, the op's data and the job's first op's data (each job's ops are
    // consecutive in the op data).

    PoseJobData *__restrict jobData = &mpSQTtoGlobalMatMultJobData[mPoseWithMatMult->GetCurrJobId()];
    XCORE_ASSERT_MSG(mCurrSQTtoGlobalMatMultCmdOffset < mMaxPoseOps, "ACS Error:: Ran out of SQTtoGlobalMatMult job data slots -possibly maximums not set corrently\n");
    poseSQTtoGlobalMatMult::SQTtoGlobalMatMultOpData *opData = &mpSQTtoGlobalMatMultCmdData[mCurrSQTtoGlobalMatMultCmdOffset];
    poseSQTtoGlobalMatMult::SQTtoGlobalMatMultOpData *jobOpData = &mpSQTtoGlobalMatMultCmdData[mCurrSQTtoGlobalMatMultJobCmdOffset];
    __dcbt(0, jobOpData);
    __dcbt(128, jobOpData);
    __dcbt(0, opData);
    __dcbt(128, opData);

    // The job is full: schedule it, and the op starts the next one.
    if (mCurrSQTtoGlobalMatMultCmdOffset - mCurrSQTtoGlobalMatMultJobCmdOffset == (int)mPoseWithMatMult->MaxWorkUnits())
    {
        mPoseWithMatMult->SetCurrJobData(jobData);
        mPoseWithMatMult->SetDataSize(sizeof(PoseJobData));
        mPoseWithMatMult->ScheduleCurrJob(false);
        jobData++;
        mCurrSQTtoGlobalMatMultJobCmdOffset = mCurrSQTtoGlobalMatMultCmdOffset;
        jobData->numPoseOps = 0;
        jobOpData = &mpSQTtoGlobalMatMultCmdData[mCurrSQTtoGlobalMatMultJobCmdOffset];
    }

    jobData->numPoseOps++;
    jobData->numBones = skel->pImpl->GetNumBones();
    jobData->TrajNode = skel->pImpl->GetTrajectoryNode();
    // Each job has its own work buffer.
    jobData->workBuffer = (unsigned int)workBuffer[mPoseWithMatMult->GetCurrJobId()].GetPtr();
    jobData->jobData = (unsigned int)jobOpData;
    jobData->BoneList = skel->pImpl->GetAllParents();
    opData->extraOutput = (unsigned int)extraOutput;
    opData->SQTInput = (unsigned int)dataBuff->GetDataAtLoc(cmd->GetInputId1(), cmd->GetFixedInputId1() ? FIXED : DYNAMIC).GetPtr();
    opData->MatrixInput = (unsigned int)dataBuff->GetMAtLoc(cmd->GetInputId2(), cmd->GetFixedInputId2() ? FIXED : DYNAMIC).GetPtr();
    opData->MatrixOutput = (unsigned int)dataBuff->GetMAtLoc(cmd->GetOutput(), DYNAMIC).GetPtr();
    mCurrSQTtoGlobalMatMultCmdOffset++;

    for (unsigned int i = 0; i < numDep; i++)
    {
        if (depJobHandles[i] != NULL)
            mPoseWithMatMult->AddCurrJobDepend(depJobHandles[i]);
    }

    return mPoseWithMatMult->GetCurrJobHandle();
}

/**
  \brief Job function of the SQT to local jobs: converts the SQTs of each op to local matrices,
         and copies them to the op's extra output if it has one.
  \param spuID        Unused.
  \param data         The job's PoseJobData.
  \param dataSize     Unused.
  \param extraparams  Unused.
*/
#line 614
// 0x83790D00
void ACSposeSQTToLocal_job(unsigned int spuID, void *data, unsigned int dataSize, unsigned int extraparams)
{
    PoseJobData *__restrict jobData = (PoseJobData *)data;
    poseSQTtoLocal::SQTtoLocalOpData *ops = (poseSQTtoLocal::SQTtoLocalOpData *)jobData->jobData;
    // Never set: the binary copies from whatever this holds (a register left over from the
    // call), not from the op's output matrices. Kept as the original has it.
    const rw::math::vpu::Matrix44 *localMatrices;

    for (unsigned int op = 0; op < jobData->numPoseOps; op++)
    {
        AnimCore::Anim_Tools::SQTtoLocal(jobData->numBones, (rw::math::vpu::Matrix44 *)ops[op].MatrixOutput, (SQTDataInternal *)ops[op].SQTInput);
#if defined(SK8_PC)
            // PC: the copy source is the op's output matrices, as in ACSposeMatMult_job. Reading the
            // never-set pointer is undefined (it was NULL here: a crash in the first pose job of
            // SpawnPlayer); on the console it was whatever the register held.
            localMatrices = (const rw::math::vpu::Matrix44 *)ops[op].MatrixOutput;
#endif
        if (ops[op].extraOutput != 0)
            XMemCpy((void *)ops[op].extraOutput, localMatrices, sizeof(rw::math::vpu::Matrix44) * jobData->numBones);
    }
}

/**
  \brief Job function of the local to global jobs: converts the local matrices of each op to
         global matrices, and copies them to the op's extra output if it has one.
  \param spuID        Unused.
  \param data         The job's PoseJobData.
  \param dataSize     Unused.
  \param extraparams  Unused.
*/
#line 631
// 0x83790D68
void ACSposeLocalToGlobal_job(unsigned int spuID, void *data, unsigned int dataSize, unsigned int extraparams)
{
    PoseJobData *__restrict jobData = (PoseJobData *)data;
    poseLocaltoGlobal::LocaltoGlobalOpData *ops = (poseLocaltoGlobal::LocaltoGlobalOpData *)jobData->jobData;
    // Never set: the binary copies from whatever this holds (a register left over from the
    // call), not from the op's output matrices. Kept as the original has it.
    const rw::math::vpu::Matrix44 *globalMatrices;

    for (unsigned int op = 0; op < jobData->numPoseOps; op++)
    {
        AnimCore::Anim_Tools::LocaltoGlobal(jobData->numBones, jobData->BoneList, jobData->TrajNode, (const rw::math::vpu::Matrix44 *)ops[op].MatrixInput, (rw::math::vpu::Matrix44 *)ops[op].MatrixOutput);
#if defined(SK8_PC)
            // PC: the copy source is the op's output matrices, as in ACSposeMatMult_job. Reading the
            // never-set pointer is undefined (it was NULL here: a crash in the first pose job of
            // SpawnPlayer); on the console it was whatever the register held.
            globalMatrices = (const rw::math::vpu::Matrix44 *)ops[op].MatrixOutput;
#endif
        if (ops[op].extraOutput != 0)
            XMemCpy((void *)ops[op].extraOutput, globalMatrices, sizeof(rw::math::vpu::Matrix44) * jobData->numBones);
    }
}

/**
  \brief Job function of the pose jobs: converts the SQTs of each op to global matrices, and
         copies them to the op's extra output if it has one.
  \param spuID        Unused.
  \param data         The job's PoseJobData.
  \param dataSize     Unused.
  \param extraparams  Unused.
*/
#line 647
// 0x83790DE0
void ACSpose_job(unsigned int spuID, void *data, unsigned int dataSize, unsigned int extraparams)
{
    PoseJobData *__restrict jobData = (PoseJobData *)data;
    poseSQTtoGlobal::SQTtoGlobalOpData *ops = (poseSQTtoGlobal::SQTtoGlobalOpData *)jobData->jobData;
    // Never set: the binary copies from whatever this holds (a register left over from the
    // call), not from the op's output matrices. Kept as the original has it.
    const rw::math::vpu::Matrix44 *globalMatrices;

    for (unsigned int op = 0; op < jobData->numPoseOps; op++)
    {
        AnimCore::Anim_Tools::Pose(jobData->numBones, jobData->BoneList, jobData->TrajNode, (rw::math::vpu::Matrix44 *)ops[op].MatrixOutput, (const SQTDataInternal *)ops[op].SQTInput);
#if defined(SK8_PC)
            // PC: the copy source is the op's output matrices, as in ACSposeMatMult_job. Reading the
            // never-set pointer is undefined (it was NULL here: a crash in the first pose job of
            // SpawnPlayer); on the console it was whatever the register held.
            globalMatrices = (const rw::math::vpu::Matrix44 *)ops[op].MatrixOutput;
#endif
        if (ops[op].extraOutput != 0)
            XMemCpy((void *)ops[op].extraOutput, globalMatrices, sizeof(rw::math::vpu::Matrix44) * jobData->numBones);
    }
}

/**
  \brief Job function of the matrix multiply pose jobs: converts the SQTs of each op to global
         matrices multiplied with the op's input matrices (through the job's work buffer), and
         copies them to the op's extra output if it has one.
  \param spuID        Unused.
  \param data         The job's PoseJobData.
  \param dataSize     Unused.
  \param extraparams  Unused.
*/
#line 663
// 0x83790E58
void ACSposeMatMult_job(unsigned int spuID, void *data, unsigned int dataSize, unsigned int extraparams)
{
    PoseJobData *__restrict jobData = (PoseJobData *)data;
    poseSQTtoGlobalMatMult::SQTtoGlobalMatMultOpData *ops = (poseSQTtoGlobalMatMult::SQTtoGlobalMatMultOpData *)jobData->jobData;

    for (unsigned int op = 0; op < jobData->numPoseOps; op++)
    {
        rw::math::vpu::Matrix44 *globalMatrices = (rw::math::vpu::Matrix44 *)ops[op].MatrixOutput;
        AnimCore::Anim_Tools::PoseWithMatMult(jobData->numBones, jobData->BoneList, jobData->TrajNode, globalMatrices, (const SQTDataInternal *)ops[op].SQTInput, (rw::math::vpu::Matrix44 *)ops[op].MatrixInput, (rw::math::vpu::Matrix44 *)jobData->workBuffer);
        if (ops[op].extraOutput != 0)
            XMemCpy((void *)ops[op].extraOutput, globalMatrices, sizeof(rw::math::vpu::Matrix44) * jobData->numBones);
    }
}

} // namespace AnimCmdSys
