// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The animation command system: the AnimCommandSystem interface and its implementation, which
/// records commands into the command buffer and graph, saves and reloads command buffers, and
/// evaluates the commands as jobs of the fetch, SQT, pose and set data engines.

#include "animcommandsystemImpl.h"
#include "cmdSys.h"
#include "gbldefs.h"
#include "animcmd/animcommandsystem.h"
#include "EASTL/internal/fixed_pool.h"
#include "rw/math/vpu/matrix44affine.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "source/CmdLib/cmn/FetchEngine/fetchengine.h"
#include "source/CmdLib/cmn/PoseEngine/poseengine.h"
#include "source/CmdLib/cmn/SetDataEngine/setdataengine.h"
#include "source/CmdLib/cmn/SQTEngine/sqtengine.h"

#include <string.h>
#include <xtl.h>

// Bytes the animation command system has allocated, at most and now (in the binary's address
// order). File statics of AnimCommandSystem_lib.obj.
static unsigned int gPeakMemory;
static unsigned int gCurrMemory;

namespace AnimCmdSys {

/// Guards gCurrMemory and gPeakMemory.
EA::Thread::Mutex gMemMutex(NULL, true);

/// The absolute timeout AllocationAccounting locks gMemMutex with: a time long past, so Lock
/// tries once and gives up instead of waiting.
enum { kMemMutexTimeout = 2 };

/**
  \brief Counts bytes allocated or freed into the system's memory use and peak.
  \param bytes  Size of the block.
  \param add    true for an allocation, false for a free.
*/
// 0x83786CE8
void AllocationAccounting(unsigned int bytes, bool add)
{
    // The result of the lock is not checked: the counters are updated even if it timed out.
    gMemMutex.Lock(kMemMutexTimeout);

    if (add)
        gCurrMemory += bytes;
    else
        gCurrMemory -= bytes;
    if (gCurrMemory > gPeakMemory)
        gPeakMemory = gCurrMemory;

    gMemMutex.Unlock();
}

/**
  \brief Returns the bytes the animation command system has allocated now.
*/
// 0x83786D60
unsigned int GetCurrMemory()
{
    return gCurrMemory;
}

enum
{
    kMaxCharacters = 256,           // characters (anim entities) of one system
    kMaxJobHandles = 188,           // jobs in the job handle pool
    kMaxLoadedJobCodes = 10,        // job codes the system loads
    kUsageReportInterval = 600      // command sets between two buffer usage reports
};

/// Parameters of the reuse buffer job (ACSreuseBuffer_job's arguments after the SPU id).
enum
{
    kReuseJobRecordsParam = 1,      // the records (pairs of SQT buffer addresses)
    kReuseJobRecordCountParam = 2,  // number of records
    kReuseJobNumBonesParam = 3      // bones of an SQT buffer
};

// The functions below sit on the lines they have in the original animcommandsystem.cpp (#line):
// the asserts, prints and profile scopes pass __LINE__, and these are the binary's values.

/**
  \brief Creates the skeleton: nbBones bones, the trajectory bone and each bone's parent.
*/
#line 31
Skeleton::Skeleton(unsigned int nbBones, unsigned int trajNode, const int *parents)
{
    pImpl = new SkelImpl(nbBones, trajNode, parents);
}

#line 37
Skeleton::Skeleton(const Skeleton &skel)
{
    pImpl = new SkelImpl(*skel.pImpl);
}

#line 42
Skeleton::~Skeleton()
{
    delete pImpl;
}

/**
  \brief Returns the largest error of a fetched time: one fixed-point step of a fetch command's
         previous time plus one of its time delta (FetchCommand::SetPrevTime/SetCurrTime).
*/
#line 48
float AnimCommandSystem::QueryFetchTimeError()
{
    return 1.0f / FrameTimePrecision + 1.0f / FrameDeltaTimePrecision;
}

#line 53
void AnimCommandSystem::RegisterExtractMatrixCallback(unsigned int (*callback)(unsigned int, unsigned char, unsigned int), unsigned int userdata)
{
    pImpl->mExtractMatrixCallback = callback;
    pImpl->mExtractMatrixCallbackUserData = userdata;
}

#line 58
void AnimCommandSystem::RegisterExtractSQTCallback(unsigned int (*callback)(unsigned int, unsigned char, unsigned int), unsigned int userdata)
{
    pImpl->mExtractSQTCallback = callback;
    pImpl->mExtractSQTCallbackUserData = userdata;
}

#line 64
void AnimCommandSystem::RegisterSetSQTCallback(unsigned int (*callback)(unsigned int, unsigned char, unsigned int), unsigned int userdata)
{
    pImpl->mSetSQTCallback = callback;
    pImpl->mSetSQTCallbackUserData = userdata;
}

#line 70
void AnimCommandSystem::RegisterSetMatrixCallback(unsigned int (*callback)(unsigned int, unsigned char, unsigned int), unsigned int userdata)
{
    pImpl->mSetMatrixCallback = callback;
    pImpl->mSetMatrixCallbackUserData = userdata;
}

/**
  \brief Copies a pose into the next fixed SQT buffer.
  \return The buffer's id.
*/
#line 76
unsigned int AnimCommandSystem::RegisterFixedSQT(SQTExt *sqts)
{
    return pImpl->RegisterFixedSQT(sqts);
}

/**
  \brief Copies a matrix set into the next fixed matrix buffer.
  \return The buffer's id.
*/
#line 81
unsigned int AnimCommandSystem::RegisterFixedMatrix(rw::math::vpu::Matrix44Affine *mats)
{
    return pImpl->RegisterFixedMatrix(mats);
}

/**
  \brief Creates the implementation: the data buffers for numAnimEntities characters sized from
         params, and outside immediate mode the command system, the root list, and in command
         buffer mode the job handles, the reuse buffer tables and the four engines.
*/
#line 117
AnimCommandSystemImpl::AnimCommandSystemImpl(Skeleton *skel, unsigned int numAnimEntities, IFetchFrame *fetchFrameSys, IJobScheduler *jobScheduler, ACSParams params)
    : mSkel(*skel), mNumBonesInt(padNumBones()), mFetchSysHandle(fetchFrameSys), mpBufferMemStore(0), mpBufferMemSize(NULL), mMaxCmdInfoSize(0),
      mMode(params.mode), mFetchMode(params.fetchmode), mErrorCode(0), mBeginCommandsNodeId(0), mExtractMatrixCallback(NULL), mExtractSQTCallback(NULL),
      mSetSQTCallback(NULL), mSetMatrixCallback(NULL), mJobScheduler(jobScheduler), mJobHandlePool(NULL), mJobsAlloc(0), mJobAffinity(params.category),
      mNumNullJobs(1), mStartBuffSegmentId(0), mNumReuseBufferCmds(0), workBuffer(NULL), mpReuseBufferJobCode(NULL), mUsage(NULL), mShowUsage(false)
#line 119
{
    // Limits of the system and of its parameters.
    XCORE_ASSERT_MSG(skel->pImpl->GetNumBones() <= kMaxBonesPerCharacter, "ACS:: Num bones exceeds maximum number of bonespercharacter allowed in ACS - max %d\n", kMaxBonesPerCharacter);
    XCORE_ASSERT_MSG(numAnimEntities <= kMaxCharacters, "ACS:: Num characters exceeds maximum number of characters allowed in ACS - max %d\n", kMaxCharacters);
    XCORE_ASSERT_MSG(params.MaxTotalSQTCommandsPerAnimEntity >= params.MaxFetchCommandsPerAnimEntity, "ACS Error:: Total SQT commands < Number of fetch commands - impossible total includes fetch.  Fix initialization.\n");

    mInitiatedCommands = 0;
    mInCommands = 0;
    mInCommandSet = 0;
    mSetMatrixCallbackUserData = 0;
    mSetSQTCallbackUserData = 0;
    mExtractSQTCallbackUserData = 0;
    mExtractMatrixCallbackUserData = 0;

    // SQT buffers a character uses on average (fetches and set/replace SQT commands, at least 2),
    // and most it can reuse.
    float averageSQTs = params.AverageSetReplaceNonRegisteredSQTCommandsPerAnimEntity + params.AverageFetchCommandsPerAnimEntity;
    if (averageSQTs < 2.0f)
        averageSQTs = 2.0f;
    unsigned int sqtsPerCharacter = (unsigned int)((numAnimEntities * averageSQTs + (numAnimEntities - 1)) / numAnimEntities);
    unsigned int maxReuse = params.MaxSetReplaceNonRegisteredSQTCommandsPerAnimEntity + params.MaxFetchCommandsPerAnimEntity;
    if (maxReuse < 2)
        maxReuse = 2;
#line 138
    if (averageSQTs * kMaxReuseBufferCmds <= maxReuse)
        XCORE_PRINT("Default", "ACS Warning:: - Average usage * max reuse opportunities does not meet maximum use case... possibility for error ACS with %d characters and %d bones.\n", numAnimEntities, skel->pImpl->GetNumBones());

    mDataBuff = new Data(mNumBonesInt, skel->pImpl->GetNumBones(), numAnimEntities, sqtsPerCharacter, (params.MaxTotalMatrixCommandsPerAnimEntity + 1) / 2,
                         params.MaxNBlendCommandsPerAnimEntity, mMode, params.MaxRegisteredSQTBuffers, params.MaxRegisteredMatrixBuffers);

    if (mMode != IMMEDIATE)
    {
        unsigned int cmdsPerCharacter = params.MaxNBlendCommandsPerAnimEntity + params.MaxTotalMatrixCommandsPerAnimEntity
                                      + params.MaxSetReplaceNonRegisteredSQTCommandsPerAnimEntity + params.MaxTotalSQTCommandsPerAnimEntity;
        mCommandSys = new cmdSys::CommandSystem(cmdsPerCharacter * numAnimEntities, cmdsPerCharacter);
        cmdSys::CommandBuffer *cmdBuff = mCommandSys->GetCmdBuffer();
        mRootList = (unsigned short *)Alloc(sizeof(unsigned short) * (mDataBuff->GetSQTBufferMaxSize() + numAnimEntities), "AnimCmdSys::RootList");

        // A saved command buffer (ExtractCmdBufferInfo): the numbers of commands, roots and
        // n-blends, then the commands, the roots (one per character) and the n-blend lists.
        mMaxCmdInfoSize += 3 * sizeof(unsigned int);
        mMaxCmdInfoSize += 2 * (cmdBuff->GetMaxNumCmds() * 4 + params.MaxNBlendCommandsPerAnimEntity * numAnimEntities * 20 + numAnimEntities);

        if (mMode == CMDBUFFER)
        {
            mJobHandlePool = (void **)Alloc(sizeof(void *) * kMaxJobHandles, "AnimCmdSys::Jobs");

            // One null job per reuse buffer command, and the one that ends the command set.
            mNullJobs.reserve(kMaxReuseBufferCmds + 1);
            mNullJobs.push_back(mJobScheduler->CreateJob());
            mLoadedJobCodePtrs.reserve(kMaxLoadedJobCodes);

            ReuseBufferOutputTableSize = (unsigned short *)Alloc(sizeof(unsigned short) * kMaxReuseBufferCmds, "AnimCmd::ReUseBufferOutputTable");
            ReuseBufferOutputTable = (SQTPtrPairs *)Alloc(sizeof(SQTPtrPairs) * kMaxReuseBufferCmds, "AnimCmd::ReUseBufferOutputTable");
            for (unsigned int i = 0; i < kMaxReuseBufferCmds; i++)
            {
                ReuseBufferOutputTable[i].ptrs = (eastl::pair<unsigned int, unsigned int> *)Alloc(sizeof(eastl::pair<unsigned int, unsigned int>) * mDataBuff->GetSQTBufferMaxSize(),
                                                                                                 "AnimCmd::ReUseBufferOutputTable");
            }
            mpReuseBufferJobCode = mJobScheduler->LoadJobCode((void *)&ACSreuseBuffer_job, "ACSreuseBuffer");

            mFetchEng = new FetchEngine(this, mFetchSysHandle, mFetchMode == FETCHBLEND, mJobScheduler, params.MaxFetchCommandsPerAnimEntity * numAnimEntities);
            mSqtProcEng = new SQTProcessEngine(this, mJobScheduler, (params.MaxTotalSQTCommandsPerAnimEntity - params.MaxFetchCommandsPerAnimEntity) * numAnimEntities);
            mSetDataEng = new SetDataEngine(this, mJobScheduler, params.MaxSetReplaceNonRegisteredSQTCommandsPerAnimEntity * numAnimEntities * 2);
            mPoseEng = new PoseEngine(this, mJobScheduler, params.MaxTotalMatrixCommandsPerAnimEntity * numAnimEntities);
        }

        mUsage = new UsageMonitor;
        mUsage->MaxFetches = params.MaxFetchCommandsPerAnimEntity * numAnimEntities;
        mUsage->MaxOtherMatrixCommands = (params.MaxTotalMatrixCommandsPerAnimEntity - params.MaxSetNonRegisteredMatrixCommandsPerAnimEntity) * numAnimEntities;
        mUsage->MaxSetMatrixCmds = params.MaxSetNonRegisteredMatrixCommandsPerAnimEntity * numAnimEntities;
        mUsage->MaxOtherSQTNodes = ((params.MaxTotalSQTCommandsPerAnimEntity - params.MaxFetchCommandsPerAnimEntity) - params.AverageSetReplaceNonRegisteredSQTCommandsPerAnimEntity) * numAnimEntities;
        mUsage->MaxSetReplaceSQTCmds = params.MaxSetReplaceNonRegisteredSQTCommandsPerAnimEntity * numAnimEntities * 2;
    }

    // Immediate mode works on one character at a time, in a matrix buffer of its own.
    if (params.mode == IMMEDIATE)
    {
        workBuffer = (xcore::XVectorPtr<rw::math::vpu::Matrix44> *)Alloc(sizeof(xcore::XVectorPtr<rw::math::vpu::Matrix44>), "AnimCmd::WorkBuffer");
        *workBuffer = XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<rw::math::vpu::Matrix44>(mDataBuff->GetNumBones(), "AnimCmd::WorkBuffer");
        AllocationAccounting(sizeof(rw::math::vpu::Matrix44) * mDataBuff->GetNumBones(), true);
    }
}

/**
  \brief Frees what the constructor allocated, unloads the job codes and destroys the jobs.
*/
#line 238
AnimCommandSystemImpl::~AnimCommandSystemImpl()
{
    if (mMode != IMMEDIATE)
    {
        Free(mRootList, sizeof(unsigned short) * (mDataBuff->GetNumChars() + mDataBuff->GetSQTBufferMaxSize()), "AnimCmdSys::RootList");
        if (mMode == CMDBUFFER)
        {
            delete mFetchEng;
            delete mPoseEng;
            delete mSqtProcEng;
            delete mSetDataEng;

            for (unsigned int i = 0; i < mLoadedJobCodePtrs.size(); i++)
                mJobScheduler->UnLoadJobCode(mLoadedJobCodePtrs[i]);
            mLoadedJobCodePtrs.clear();

            for (unsigned int i = 0; i < mJobsAlloc; i++)
                mJobScheduler->DestroyJob(mJobHandlePool[i]);
            Free(mJobHandlePool, sizeof(void *) * kMaxJobHandles, "AnimCmdSys::Jobs");

            for (unsigned int i = 0; i < mNullJobs.size(); i++)
                mJobScheduler->DestroyJob(mNullJobs[i]);

            for (unsigned int i = 0; i < kMaxReuseBufferCmds; i++)
            {
                Free(ReuseBufferOutputTable[i].ptrs, sizeof(eastl::pair<unsigned int, unsigned int>) * mDataBuff->GetSQTBufferMaxSize(),
                     "AnimCmd::ReUseBufferOutputTable");
            }
            // Counted back with the size of a pointer per entry (the constructor counted a whole
            // SQTPtrPairs each).
            Free(ReuseBufferOutputTable, sizeof(SQTPtrPairs *) * kMaxReuseBufferCmds, "AnimCmd::ReUseBufferOutputTable");
            Free(ReuseBufferOutputTableSize, sizeof(unsigned short) * kMaxReuseBufferCmds, "AnimCmd::ReUseBufferOutputTable");
            mJobScheduler->UnLoadJobCode(mpReuseBufferJobCode);
        }
        delete mUsage;
        delete mCommandSys;
    }

    if (workBuffer != NULL)
    {
        XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).Free(*workBuffer);
        AllocationAccounting(sizeof(rw::math::vpu::Matrix44) * mDataBuff->GetNumBones(), false);
        Free(workBuffer, sizeof(xcore::XVectorPtr<rw::math::vpu::Matrix44>), "AnimCmd::WorkBuffer");
    }
    delete mDataBuff;
}

#line 295
unsigned int AnimCommandSystemImpl::GetOutput(int cid)
{
    return mCommandSys->GetOutputViaOutputTable(cid);
}

/**
  \brief Remembers a loaded job code (to unload it at the end) and takes numJobHandles new jobs of
         the job affinity from the scheduler into the job handle pool.
  \param pJobCode       The job code (NULL: nothing to remember).
  \param numJobHandles  Jobs to create.
  \return               The first of the new jobs in the pool.
*/
#line 306
void **AnimCommandSystemImpl::AddtoJobHandles(void *&pJobCode, unsigned int numJobHandles)
{
    if (pJobCode != NULL)
        mLoadedJobCodePtrs.push_back(pJobCode);

    XCORE_ASSERT_MSG(mJobsAlloc + numJobHandles < kMaxJobHandles, "ACS Internal Error:: Exceeded number of job handles- cannot allocate\n");
    for (unsigned int i = 0; i < numJobHandles; i++)
    {
        mJobHandlePool[mJobsAlloc++] = mJobScheduler->CreateJob();
        mJobScheduler->SetCategoryForJob(mJobHandlePool[mJobsAlloc - 1], mJobAffinity);
        XCORE_ASSERT_MSG(mJobHandlePool[mJobsAlloc - 1] != NULL, "ACS Internal Error: Could not add jobs to JobHandlePool %d\n", i);
    }
    return &mJobHandlePool[mJobsAlloc - numJobHandles];
}

/**
  \brief Loads the job code named codeBlock (one of the ACS job functions) and adds numJobHandles
         jobs for it to the job handle pool.
  \param codeBlock      The job's name.
  \param numJobHandles  Jobs to create.
  \param pJobCode       Receives the loaded job code (NULL for an unknown name).
  \return               The first of the new jobs.
*/
#line 324
void **AnimCommandSystemImpl::RequestJobHandles(const char *codeBlock, unsigned int numJobHandles, void *&pJobCode)
{
    XCORE_ASSERT_MSG(mJobsAlloc + numJobHandles < kMaxJobHandles, "ACS: Job Pool is full, cannot allocate requested jobs");
    if (strcmp(codeBlock, "ACSposeMatMult") == 0)
        pJobCode = mJobScheduler->LoadJobCode((void *)&ACSposeMatMult_job, codeBlock);
    else if (strcmp(codeBlock, "ACSpose") == 0)
        pJobCode = mJobScheduler->LoadJobCode((void *)&ACSpose_job, codeBlock);
    else if (strcmp(codeBlock, "ACSposeSQTtoLocal") == 0)
        pJobCode = mJobScheduler->LoadJobCode((void *)&ACSposeSQTToLocal_job, codeBlock);
    else if (strcmp(codeBlock, "ACSposeLocaltoGlobal") == 0)
        pJobCode = mJobScheduler->LoadJobCode((void *)&ACSposeLocalToGlobal_job, codeBlock);
    else if (strcmp(codeBlock, "ACSsqtBlend") == 0)
        pJobCode = mJobScheduler->LoadJobCode((void *)&ACSsqtBlend_job, codeBlock);
    else if (strcmp(codeBlock, "ACSsetData") == 0)
        pJobCode = mJobScheduler->LoadJobCode((void *)&ACSsetData_job, codeBlock);
    else
    {
#line 357
        XCORE_ASSERT_MSG(false, "job %s on xenon not defined \n", codeBlock);
        pJobCode = NULL;
    }
    return AddtoJobHandles(pJobCode, numJobHandles);
}

/**
  \brief Schedules the commands whose dependencies have all run, over and over until a pass
         schedules none (command buffer modes only).
*/
#line 369
void AnimCommandSystemImpl::Evaluate()
{
    XCORE_ASSERT_MSG(mMode != IMMEDIATE, "ACS Internal Error:: Cannot call evaluate in immediate mode!\n");
    if (mMode != IMMEDIATE)
    {
#line 375
        PROFILE_SCOPE(ACS_EVAL);
        unsigned int numNodes = mCommandSys->GetNumNodes();
        bool scheduled;
        do
        {
            scheduled = false;
            for (unsigned int nodeId = 0; nodeId < numNodes; nodeId++)
            {
                if (mCommandSys->GetDependents(nodeId) == 0)
                    scheduled = Schedule(nodeId) || scheduled;
            }
        }
        while (scheduled);
    }
}

/**
  \brief Schedules the command of node nodeId (all the commands it depends on are scheduled):
         gives it to its engine with the jobs it must wait for, and marks it executed. A parent
         extract data command is executed with it (its data pointer, or the buffer its callback
         gives, receives the command's output); a set data command of fixed data runs no job.
  \param nodeId  The node to schedule.
  \return        true if the node has a parent (whose count of dependencies went down).
*/
#line 399
bool AnimCommandSystemImpl::Schedule(int nodeId)
{
    XCORE_ASSERT_MSG(mMode != IMMEDIATE, "ACS Internal Error:: Cannot call evaluate in immediate mode!\n");
    XCORE_ASSERT_MSG(nodeId >= 0 && nodeId < mCommandSys->GetNumNodes(), "ACS Internal Error:: Scheduling an invalid nodeId - See Lisa\n");

    void *jobHandle = NULL;
    cmdSys::CommandGraph *cmdGraph = mCommandSys->GetCmdGraph();
    cmdSys::CommandBuffer *cmdBuff = mCommandSys->GetCmdBuffer();
    cmdSys::CommandNode *node = cmdGraph->GetCmdNodePtr(nodeId);
    Command *__restrict cmd = cmdBuff->GetCommandPtr(node->GetCmdIdx());
    // Prefetch the command (and, before the dispatch, the engines).
    __dcbt(0, cmd);
    __dcbt(128, cmd);

    cmdSys::CommandNode *parentNode = NULL;
    Command *parentCmd = NULL;
    int parentCmdId = -1;
    int parentId = node->GetParent();
    if (parentId >= 0)
    {
        parentNode = cmdGraph->GetCmdNodePtr(parentId);
        parentCmdId = parentNode->GetCmdIdx();
        parentCmd = cmdBuff->GetCommandPtr(parentCmdId);
    }

    // Reuse buffer commands, and every command after the first of them, also wait for the newest
    // null job.
    unsigned int numJobDependents = node->GetNumJobDependents();
    void **jobDependents = NULL;
    if (mNumNullJobs > 1 || cmd->GetType() == REUSEBUFFER)
    {
        node->AddJobDependent(mNullJobs[mNumNullJobs - 1]);
        numJobDependents++;
    }
    if (numJobDependents != 0)
        jobDependents = node->GetJobDependents();

    // A parent extract data command takes the command's output: into its data pointer, or into
    // the buffer its callback gives for that pointer.
    bool parentExtracts = parentCmd != NULL && parentCmd->GetType() == EXTRACTDATA;
    void *extraOutput = NULL;
    if (parentExtracts)
    {
        extraOutput = parentCmd->GetDataPtr();
        if (parentCmd->GetUseCallback() != 0)
        {
            if (parentCmd->GetDataType() == SQTID)
            {
                extraOutput = (void *)mExtractSQTCallback(mExtractSQTCallbackUserData, parentCmd->GetUseCallback(), (unsigned int)extraOutput);
            }
            else
            {
#line 458
                XCORE_ASSERT_MSG(parentCmd->GetDataType() == MATRIXID, "ACS Internal Error:: Data type is not Matrix as expected = %d\n", parentCmd->GetDataType());
                extraOutput = (void *)mExtractMatrixCallback(mExtractMatrixCallbackUserData, parentCmd->GetUseCallback(), (unsigned int)extraOutput);
            }
        }
    }

    __dcbt(0, mFetchEng);
    __dcbt(0, mPoseEng);
    __dcbt(0, mSqtProcEng);

    switch (cmd->GetType())
    {
    case FETCHPOSE:
    case FETCHTRAJ:
        jobHandle = mFetchEng->EnQueueCmd(cmd, &mSkel, mDataBuff, extraOutput, jobDependents, numJobDependents);
        break;

    case POSE:
    case POSEWITHMATMULT:
    case SQTTOLOCAL:
    case LOCALTOGLOBAL:
        jobHandle = mPoseEng->EnQueueCmd(cmd, &mSkel, mDataBuff, extraOutput, jobDependents, numJobDependents);
        break;

    case SETDATA:
        if (!cmd->GetFixedDataId())
        {
            // Dynamic data: the callback, if any, gives the data pointer.
            unsigned int data = (unsigned int)cmd->GetDataPtr();
            if (cmd->GetDataType() == SQTID)
            {
                if (cmd->GetUseCallback() != 0)
                    cmd->SetDataPtr((void *)mSetSQTCallback(mSetSQTCallbackUserData, cmd->GetUseCallback(), data));
                jobHandle = mSetDataEng->EnQueueCmd(cmd, &mSkel, mDataBuff, extraOutput, jobDependents, numJobDependents);
            }
            else
            {
                if (cmd->GetUseCallback() != 0)
                    cmd->SetDataPtr((void *)mSetMatrixCallback(mSetMatrixCallbackUserData, cmd->GetUseCallback(), data));
                jobHandle = mSetDataEng->EnQueueCmd(cmd, &mSkel, mDataBuff, extraOutput, jobDependents, numJobDependents);
            }
        }
        else
        {
            if (cmd->GetUseCallback() != 0)
            {
                // The callback gives the fixed buffer to use: it replaces the command's output
                // in the parent's input.
                unsigned int data = (unsigned int)cmd->GetDataPtr();
                unsigned int fixedId;
                if (cmd->GetDataType() == SQTID)
                {
                    fixedId = mSetSQTCallback(mSetSQTCallbackUserData, cmd->GetUseCallback(), data);
                    if (parentExtracts && extraOutput != NULL)
                        XMemCpy(extraOutput, mDataBuff->GetDataAtLoc(fixedId, FIXED).GetPtr(), sizeof(SQTDataInternal) * mDataBuff->GetExtNumBones());
                }
                else
                {
                    fixedId = mSetMatrixCallback(mSetMatrixCallbackUserData, cmd->GetUseCallback(), data);
                    if (parentExtracts && extraOutput != NULL)
                        XMemCpy(extraOutput, mDataBuff->GetMAtLoc(fixedId, FIXED).GetPtr(), sizeof(rw::math::vpu::Matrix44) * mDataBuff->GetExtNumBones());
                }

                if (parentCmd->GetInputId1() == cmd->GetOutput() && parentCmd->GetFixedInputId1())
                {
                    parentCmd->SetInputId1(fixedId);
                }
                else
                {
#line 542
                    XCORE_ASSERT_MSG(parentCmd->GetInputId2() == cmd->GetOutput(), "ACS Internal Error:: Neither parent input matches child output!\n");
                    parentCmd->SetInputId2(fixedId);
                }
            }
            else
            {
                // The output is the fixed buffer itself: a parent extracting it gets a copy now.
                unsigned int fixedId = cmd->GetOutput();
                if (parentExtracts && extraOutput != NULL)
                {
                    if (cmd->GetDataType() == SQTID)
                    {
                        XMemCpy(extraOutput, mDataBuff->GetDataAtLoc(fixedId, FIXED).GetPtr(), sizeof(SQTDataInternal) * mDataBuff->GetExtNumBones());
                    }
                    else
                    {
#line 555
                        XCORE_ASSERT_MSG(cmd->GetDataType() == MATRIXID, "ACS Internal Error:: Data type is not Matrix as expected = %d\n", cmd->GetDataType());
                        XMemCpy(extraOutput, mDataBuff->GetMAtLoc(fixedId, FIXED).GetPtr(), sizeof(rw::math::vpu::Matrix44) * mDataBuff->GetExtNumBones());
                    }
                }
            }

            // No job: the command is done when the first job it waits for is.
            if (numJobDependents != 0 && jobDependents[0] != NULL)
                jobHandle = jobDependents[0];
        }
        break;

    case EXTRACTDATA:
#line 568
        XCORE_ASSERT_MSG(false, "ACS Internal Error:: This extract sqt or matrix cmd should not be called, it should be piggybacked with whatever command comes before\n");
        break;

    case REUSEBUFFER:
        // A new segment: its null job (made when there is none to reuse) waits for the jobs of the
        // segment before it, then runs the reuse buffer job.
        mNumNullJobs++;
        if (mNumNullJobs > mNullJobs.size())
            mNullJobs.push_back(mJobScheduler->CreateJob());
        UpdateNullJobDependencies(mStartBuffSegmentId, nodeId, mNumNullJobs - 1, true);
        DispatchReuseBufferCmd(nodeId, cmd, extraOutput, jobDependents, numJobDependents);
        jobHandle = mNullJobs[mNumNullJobs - 1];
        break;

    default:
        jobHandle = mSqtProcEng->EnQueueCmd(cmd, &mSkel, mDataBuff, extraOutput, jobDependents, numJobDependents);
        break;
    }

    node->SetJobHandle(jobHandle);
    if (!parentExtracts)
    {
        // The parent waits for this command's job.
        if (parentCmdId >= 0)
            parentNode->AddJobDependent(jobHandle);
    }
    else
    {
        // The parent ran with this command: its parent waits for this command's job.
        parentNode->SetJobHandle(jobHandle);
        int grandParentId = parentNode->GetParent();
        if (grandParentId >= 0)
            cmdGraph->GetCmdNodePtr(grandParentId)->AddJobDependent(jobHandle);
        mCommandSys->MarkExecuted(parentId, grandParentId);
    }
    mCommandSys->MarkExecuted(nodeId, parentId);
    return parentId >= 0;
}

/**
  \brief Dispatches a reuse buffer command: the outputs of the nodes since the last root before
         it that are still needed after it (their parent is not in that range) are copied to the
         start of the SQT buffer, in order, by the reuse buffer job its null job runs. The
         engines' jobs are flushed and a new segment starts.
  \param nodeId         The command's node.
  \param pCmd           The command (not used).
  \param extraOutput    Not used.
  \param pJobHandles    Not used.
  \param numDepHandles  Not used.
  \return               NULL.
*/
#line 636
void *AnimCommandSystemImpl::DispatchReuseBufferCmd(int nodeId, Command *pCmd, void *extraOutput, void **pJobHandles, unsigned int numDepHandles)
{
    cmdSys::CommandGraph *cmdGraph = mCommandSys->GetCmdGraph();

    // The first root after the command, and the node of the root before it.
    int root;
    for (root = 0; root < (int)mNumRoots; root++)
    {
        if (mRootList[root] > cmdGraph->GetCmdIdx(nodeId))
            break;
    }
    int prevRoot = root - 1;
    int lastRootNodeId = (prevRoot >= 0) ? mCommandSys->GetNodeIdFromCmdId(mRootList[prevRoot]) : 0;

    // The k-th output still needed moves to SQT buffer k (fixed set data needs no copy, and
    // nothing before the segment start moves again).
    unsigned int numOutputs = 0;
    unsigned int numCopies = 0;
    for (unsigned int i = lastRootNodeId + 1; i < (unsigned int)nodeId; i++)
    {
        cmdSys::CommandNode *node = cmdGraph->GetCmdNodePtr(i);
        if (node->GetParent() < lastRootNodeId || node->GetParent() >= nodeId)
        {
            Command *cmd = mCommandSys->GetCmdBuffer()->GetCommandPtr(node->GetCmdIdx());
            bool fixedData = cmd->GetType() == SETDATA && cmd->GetFixedDataId();
            if (i > (unsigned int)mStartBuffSegmentId && !fixedData)
            {
                ReuseBufferOutputTable[mNumReuseBufferCmds].ptrs[numCopies].first = (unsigned int)mDataBuff->GetDataAtLoc(numOutputs, DYNAMIC).GetPtr();
                ReuseBufferOutputTable[mNumReuseBufferCmds].ptrs[numCopies].second = (unsigned int)mDataBuff->GetDataAtLoc(cmd->GetOutput(), DYNAMIC).GetPtr();
                numCopies++;
            }
            numOutputs++;
        }
    }

#line 693
    XCORE_ASSERT_MSG(numOutputs < (unsigned int)mDataBuff->GetSQTBufferMaxSize(), "ACS Internal Error:: num remapped outputs exceed sqt buff size - on eval, but not cmd creation!\n");
    XCORE_ASSERT_MSG(mNumReuseBufferCmds < kMaxReuseBufferCmds, "ACS Internal Error:: Exceed num reuse commands =%d on eval, but not cmd creation.\n", kMaxReuseBufferCmds);
    mStartBuffSegmentId = nodeId;
    ReuseBufferOutputTableSize[mNumReuseBufferCmds] = numCopies;
    if (numCopies != 0)
    {
        mJobScheduler->SetCodeForJob(mNullJobs[mNumNullJobs - 1], mpReuseBufferJobCode);
        mJobScheduler->SetParamForJob(mNullJobs[mNumNullJobs - 1], kReuseJobRecordsParam, (unsigned int)ReuseBufferOutputTable[mNumReuseBufferCmds].ptrs);
        mJobScheduler->SetParamForJob(mNullJobs[mNumNullJobs - 1], kReuseJobRecordCountParam, ReuseBufferOutputTableSize[mNumReuseBufferCmds]);
        mJobScheduler->SetParamForJob(mNullJobs[mNumNullJobs - 1], kReuseJobNumBonesParam, mSkel.pImpl->GetNumBones());
    }

    mFetchEng->Flush();
    mSetDataEng->Flush();
    mSqtProcEng->Flush();
    mPoseEng->Flush();
    mNumReuseBufferCmds++;
    return NULL;
}

/**
  \brief Makes null job nullJobId wait for the jobs of the nodes in [cmdnodeStart, cmdnodeEnd)
         whose results leave that range (no parent, or a parent outside it, or with a reuse
         buffer command the command at cmdnodeEnd); null job 0 also waits for the other null jobs.
*/
#line 721
void AnimCommandSystemImpl::UpdateNullJobDependencies(int cmdnodeStart, int cmdnodeEnd, unsigned int nullJobId, bool reUseBufferCmd)
{
    eastl::fixed_vector<void *, kMaxJobHandles> dependencies;
    cmdSys::CommandGraph *cmdGraph = mCommandSys->GetCmdGraph();

    for (int nodeId = cmdnodeStart; nodeId < cmdnodeEnd; nodeId++)
    {
        cmdSys::CommandNode *node = cmdGraph->GetCmdNodePtr(nodeId);
        int parentId = node->GetParent();
        if (parentId < 0 || parentId > cmdnodeEnd || parentId < cmdnodeStart || (reUseBufferCmd && parentId == cmdnodeEnd))
        {
            void *jobHandle = node->GetJobHandle();
            if (jobHandle != NULL)
            {
                bool found = false;
                // (The binary reads the elements without operator[]'s range check.)
                for (unsigned int i = 0; i < dependencies.size(); i++)
                {
                    if (dependencies.begin()[i] == jobHandle)
                    {
                        found = true;
                        break;
                    }
                }
                if (!found)
                {
                    dependencies.push_back(jobHandle);
                    mJobScheduler->SetCategoryForJob(mNullJobs[nullJobId], mJobAffinity);
                    mJobScheduler->SetDepForJob(mNullJobs[nullJobId], jobHandle);
                }
            }
        }
    }

    if (nullJobId == 0)
    {
        for (unsigned int i = 1; i < mNumNullJobs; i++)
        {
            mJobScheduler->SetCategoryForJob(mNullJobs[i], mJobAffinity);
            mJobScheduler->SetDepForJob(mNullJobs[0], mNullJobs[i]);
        }
    }
}

/**
  \brief Schedules the jobs still being filled by the engines and the null job that ends the
         command set (command buffer modes only).
*/
#line 776
void AnimCommandSystemImpl::Flush()
{
    PROFILE_FUNCTION();
    if (mMode != IMMEDIATE)
    {
        mFetchEng->Flush();
        mSetDataEng->Flush();
        mSqtProcEng->Flush();
        mPoseEng->Flush();
        UpdateNullJobDependencies(mStartBuffSegmentId, mCommandSys->GetNumNodes(), 0, false);
        mJobScheduler->SetCategoryForJob(mNullJobs[0], mJobAffinity);
        mJobScheduler->ScheduleTree(mNullJobs[0]);
    }
}

/**
  \brief Creates the animation command system (see AnimCommandSystemImpl) and prints its memory
         use and that of all of them.
*/
#line 800
AnimCommandSystem::AnimCommandSystem(Skeleton *skel, unsigned int numAnimEntities, IFetchFrame *fetchFrameSys, IJobScheduler *jobScheduler, ACSParams params)
{
    unsigned int memoryBefore = GetCurrMemory();
    pImpl = new AnimCommandSystemImpl(skel, numAnimEntities, fetchFrameSys, jobScheduler, params);
#line 808
    XCORE_PRINT("AnimCmd", "This AnimCommandSystem uses %d bytes of memory\n", GetCurrMemory() - memoryBefore);
    XCORE_PRINT("AnimCmd", "All AnimCommandSystems currently use %d bytes of memory\n", GetCurrMemory());
}

#line 814
AnimCommandSystem::~AnimCommandSystem()
{
    delete pImpl;
}

/**
  \brief Starts a block of commands: remembers the last node before it (the block is rolled back
         to it if a command of the block fails) and clears the error code.
*/
#line 824
void AnimCommandSystem::BeginCommands()
{
#line 828
    pImpl->mInCommands++;
    XCORE_ASSERT_MSG(pImpl->mInCommands == 1, "ACS Error:: Mismatched begin/end commands");
    pImpl->mBeginCommandsNodeId = (pImpl->mMode != IMMEDIATE && pImpl->mCommandSys->GetNumNodes() > 0) ? pImpl->mCommandSys->GetNumNodes() - 1 : 0;
    pImpl->mStartBuffSegmentId = pImpl->mBeginCommandsNodeId;
    pImpl->mErrorCode = 0;
}

/**
  \brief Ends a block of commands: the data buffers' use goes back to the block's start; after an
         error the block's commands are dropped.
  \return The block's error code (0: none).
*/
#line 840
unsigned int AnimCommandSystem::EndCommands()
{
    XCORE_ASSERT_MSG(pImpl->mInCommands == 1, "ACS Error:: Mismatched begin/end commands");
    if (pImpl->mMode != IMMEDIATE)
    {
        pImpl->mCommandSys->ClearInternalStacks();
        pImpl->mDataBuff->SetNumToCurrMax();
        if (pImpl->mErrorCode != 0)
            pImpl->mCommandSys->RewindCmdSysToNode(pImpl->mBeginCommandsNodeId);
    }
    else
    {
        pImpl->mDataBuff->CleanUpBufferTypeLists();
    }
    pImpl->mInCommands--;
    return pImpl->mErrorCode;
}

#line 864
void AnimCommandSystem::BeginCommandSet()
{
    XCORE_ASSERT_MSG(pImpl->mInCommandSet == 0, "ACS::Error:: Entering BeginCommandSet and already in BeginCommandSet\n");
    pImpl->mInCommandSet++;
    XCORE_ASSERT_MSG(pImpl->mInitiatedCommands <= 0, "ACS Error:: Additional BeginCommandSet:: Perhaps no sync on previous being/end commandset");
}

/**
  \brief Ends the command set: builds the root list, saves the command buffer if one was asked
         for (ExtractCmdBufferInfo) and, unless the mode does not evaluate, evaluates and flushes
         the commands.
*/
#line 871
void AnimCommandSystem::EndCommandSet()
{
    PROFILE_FUNCTION();
    XCORE_ASSERT_MSG(pImpl->mInCommandSet == 1, "ACS Error:: Mismatched begin/end commandset");
    if (pImpl->mMode != IMMEDIATE)
    {
        pImpl->mCommandSys->ClearInternalStacks();
        pImpl->mNumReuseBufferCmds = 0;
        pImpl->mStartBuffSegmentId = 0;
        pImpl->ConstructRootList();
        if (pImpl->mpBufferMemStore != 0)
            pImpl->ExtractCmdBufferInfo((char *)pImpl->mpBufferMemStore, pImpl->mpBufferMemSize);
        if (pImpl->mMode != CMDBUFFERNOEVAL)
        {
            pImpl->Evaluate();
            pImpl->OutputDataBufferUsage();
            pImpl->Flush();
        }
        pImpl->mUsage->ResetNums();
    }
    pImpl->mInCommandSet--;
    pImpl->mInitiatedCommands = (pImpl->mInitiatedCommands >= 0) ? pImpl->mInitiatedCommands + 1 : 1;
}

/**
  \brief Lists the command of each node without a parent (the last command of a tree).
*/
#line 910
void AnimCommandSystemImpl::ConstructRootList()
{
    XCORE_ASSERT_MSG(mMode != IMMEDIATE, "ACS Internal Error:: Constructing Root list in immediate mode - should not happen - See Lisa\n");
    unsigned short *__restrict rootList = mRootList;
    mNumRoots = 0;
    cmdSys::CommandGraph *cmdGraph = mCommandSys->GetCmdGraph();
    int numNodes = cmdGraph->GetNumNodes();
    for (int nodeId = 0; nodeId < numNodes; nodeId++)
    {
        if (cmdGraph->GetParent(nodeId) < 0)
        {
            *rootList++ = cmdGraph->GetCmdIdx(nodeId);
            mNumRoots++;
        }
    }
}

/**
  \brief Waits for the command set's jobs (command buffer mode) and gets ready for the next set.
*/
#line 932
void AnimCommandSystem::Sync()
{
    PROFILE_FUNCTION();
#line 936
    XCORE_ASSERT_MSG(!(pImpl->mInCommandSet != 0 || pImpl->mInCommands != 0), "ACS Error:: Syncing commands inside of command block or command set block\n");
    if (pImpl->mInitiatedCommands > 0 && pImpl->mMode == CMDBUFFER)
        pImpl->mJobScheduler->WaitForJob(pImpl->mNullJobs[0], pImpl->mJobAffinity);
    pImpl->ReInitForNewCommandSet();
    pImpl->mInitiatedCommands--;
}

/**
  \brief Clears the jobs, commands and data of the last command set.
*/
#line 950
void AnimCommandSystemImpl::ReInitForNewCommandSet()
{
    PROFILE_FUNCTION();
    if (mMode != IMMEDIATE)
    {
        if (mMode != CMDBUFFERNOEVAL)
        {
            mPoseEng->ReInitJobs();
            mSqtProcEng->ReInitJobs();
            mFetchEng->ReInitJobs();
            mSetDataEng->ReInitJobs();
            mStartBuffSegmentId = 0;
            mNumReuseBufferCmds = 0;
            for (unsigned int i = 0; i < mNullJobs.size(); i++)
                mJobScheduler->ClearJob(mNullJobs[i]);
            mNumNullJobs = 1;
        }
        mCommandSys->CleanUp();
        mNumRoots = 0;
    }
    mDataBuff->CleanUp();
}

#line 992
unsigned int AnimCommandSystem::GetMaxSizeOfCmdBufferInfo()
{
    return pImpl->mMaxCmdInfoSize;
}

/**
  \brief Asks EndCommandSet to save the next command set's command buffer.
  \param mem   Where to save it (GetMaxSizeOfCmdBufferInfo() bytes).
  \param size  Receives its size.
*/
#line 999
void AnimCommandSystem::ExtractCmdBufferInfo(unsigned int mem, unsigned int *size)
{
    XCORE_ASSERT_MSG(mem != 0, "ACS Error:: Extracting to NULL pointer!\n");
    XCORE_ASSERT_MSG(size != NULL, "ACS Error:: Extracing size to NULL pointer!\n");
    pImpl->mpBufferMemStore = mem;
    pImpl->mpBufferMemSize = size;
}

/**
  \brief Saves the command buffer to mem: the numbers of commands, roots and n-blends, each
         followed by its entries (n-blends: their SQT ids, then their coefficients).
  \param mem   Where to save it.
  \param size  Receives the number of bytes written.
*/
#line 1008
void AnimCommandSystemImpl::ExtractCmdBufferInfo(char *mem, unsigned int *size)
{
    XCORE_ASSERT_MSG(mem != NULL, "ACS Error:: Extracting to NULL pointer!\n");
    XCORE_ASSERT_MSG(mMode != IMMEDIATE, "ACS Error:: Command Buffer Extraction called in non-cmd buffer mode\n");
    unsigned int numCmds = mCommandSys->GetCmdBuffer()->GetNumCmds();
    unsigned int numRoots = mNumRoots;
    unsigned int numNBlends = mDataBuff->GetNumNBlends();
    unsigned int bytes = 0;
    unsigned int chunkSize;

    XMemCpy(mem, &numCmds, sizeof(numCmds));
    mem += sizeof(numCmds);
    bytes += sizeof(numCmds);
    chunkSize = numCmds * sizeof(Command);
    XMemCpy(mem, mCommandSys->GetCmdBuffer()->GetCommandList(), chunkSize);
    mem += chunkSize;
    bytes += chunkSize;

    XMemCpy(mem, &numRoots, sizeof(numRoots));
    mem += sizeof(numRoots);
    bytes += sizeof(numRoots);
    chunkSize = numRoots * sizeof(unsigned short);
    XMemCpy(mem, mRootList, chunkSize);
    mem += chunkSize;
    bytes += chunkSize;

    XMemCpy(mem, &numNBlends, sizeof(numNBlends));
    mem += sizeof(numNBlends);
    bytes += sizeof(numNBlends);
    for (unsigned int i = 0; i < numNBlends; i++)
    {
        XMemCpy(mem, mDataBuff->GetNBlendSQTIdsAtLoc(i).GetPtr(), sizeof(int) * kMaxNBlendDims);
        mem += sizeof(int) * kMaxNBlendDims;
        bytes += sizeof(int) * kMaxNBlendDims;
        XMemCpy(mem, mDataBuff->GetNBlendCoefsAtLoc(i).GetPtr(), sizeof(float) * kMaxNBlendDims);
        mem += sizeof(float) * kMaxNBlendDims;
        bytes += sizeof(float) * kMaxNBlendDims;
    }

    *size = bytes;
    mpBufferMemStore = 0;
}

/**
  \brief Loads a command buffer saved by ExtractCmdBufferInfo (command buffer modes only).
  \return true if it was loaded.
*/
#line 1068
bool AnimCommandSystem::LoadCmdBufferInfo(const char *buffer)
{
    XCORE_ASSERT_MSG(pImpl->mMode != IMMEDIATE, "ACS Error::Command Buffer Load called in non-cmd buffer mode\n");
    if (pImpl->mMode != IMMEDIATE)
        return pImpl->LoadCmdBufferInfo(buffer);
    return false;
}

/**
  \brief Loads NumRoots roots from *mem and moves *mem past them.
*/
#line 1079
void AnimCommandSystemImpl::LoadRootList(const char **mem, unsigned int NumRoots)
{
    XCORE_ASSERT_MSG(mMode != IMMEDIATE, "ACS Internal Error:: Loading Root list in immediate mode - should not happen - See Lisa\n");
    mNumRoots = NumRoots;
    XMemCpy(mRootList, *mem, sizeof(unsigned short) * NumRoots);
    *mem += sizeof(unsigned short) * NumRoots;
}

/**
  \brief Loads NumNBlends n-blend lists from *mem (each MaxDims SQT ids, then MaxDims
         coefficients, of which the first kMaxNBlendDims are used) and moves *mem past them.
*/
#line 1088
void AnimCommandSystemImpl::LoadNBlendList(const char **mem, unsigned int NumNBlends, unsigned int MaxDims)
{
    XCORE_ASSERT_MSG(mMode != IMMEDIATE, "ACS Internal Error:: This should never get called in immediate mode\n");
    for (unsigned int i = 0; i < NumNBlends; i++)
    {
        XMemCpy(mDataBuff->GetNBlendSQTIdsAtLoc(i).GetPtr(), *mem, sizeof(int) * kMaxNBlendDims);
        *mem += sizeof(int) * MaxDims;
        XMemCpy(mDataBuff->GetNBlendCoefsAtLoc(i).GetPtr(), *mem, sizeof(float) * kMaxNBlendDims);
        *mem += sizeof(float) * MaxDims;
    }
}

/**
  \brief Loads a command buffer saved by ExtractCmdBufferInfo (the commands, roots and n-blend
         lists), then rebuilds the command graph and the data buffers' use as recording the
         commands did.
  \param buffer  The saved command buffer.
  \return        true.
*/
#line 1106
bool AnimCommandSystemImpl::LoadCmdBufferInfo(const char *buffer)
{
    XCORE_ASSERT_MSG(mMode != IMMEDIATE, "ACS Internal Error::Command Buffer Load called in non-cmd buffer mode\n");
    mDataBuff->CleanUp();
    mCommandSys->CleanUp();
    mCommandSys->ClearInternalStacks();
    cmdSys::CommandBuffer *cmdBuff = mCommandSys->GetCmdBuffer();

    const char *mem = buffer;
    unsigned int numCmds;
    XMemCpy(&numCmds, mem, sizeof(numCmds));
    mem += sizeof(numCmds);
    mCommandSys->LoadCmdBuffer(mem, numCmds);
    mem += numCmds * sizeof(Command);

    unsigned int numRoots;
    XMemCpy(&numRoots, mem, sizeof(numRoots));
    mem += sizeof(numRoots);
    LoadRootList(&mem, numRoots);

    unsigned int numNBlends;
    XMemCpy(&numNBlends, mem, sizeof(numNBlends));
    mem += sizeof(numNBlends);
    LoadNBlendList(&mem, numNBlends, kMaxNBlendDims);
    mDataBuff->AddToNBlendCount(numNBlends);

    // Rebuild the graph as AddCurrentCmdAndUpdDependents built it: each command is the parent of
    // the nodes of the commands whose outputs it takes, and the node stack empties after each
    // root. The largest SQT and matrix outputs give the data buffers' use.
    unsigned int maxSQTOutput = 0;
    unsigned int maxMatrixOutput = 0;
    unsigned int rootIdx = 0;
    Command *cmd = cmdBuff->GetCommandList();
    cmdSys::CommandGraph *cmdGraph = mCommandSys->GetCmdGraph();
    cmdSys::CommandNode *node = cmdGraph->GetCmdNodePtr(0);
    __dcbt(0, cmd);
    __dcbt(0, node);
    for (unsigned int cid = 0; cid < numCmds; cid++)
    {
        switch (cmd->GetType())
        {
        case FETCHTRAJ:
            mUsage->NumFetches++;
            cmdGraph->MakeDependent(0, cid);
            break;

        case FETCHPOSE:
            mUsage->NumFetches++;
            cmdGraph->MakeDependent(0, cid);
            if (cmd->GetOutput() > maxSQTOutput)
                maxSQTOutput = cmd->GetOutput();
            break;

        case MIRROR:
        case REPLACESQT:
        case UNIFORMSCALESQT:
            mUsage->NumOtherSQTNodes++;
            cmdGraph->MakeDependent(1, cid);
            if (cmd->GetOutput() > maxSQTOutput)
                maxSQTOutput = cmd->GetOutput();
            break;

        case ADDSQT:
        case BLEND:
        case CHANNELBLEND:
            mUsage->NumOtherSQTNodes++;
            cmdGraph->MakeDependent(2, cid);
            if (cmd->GetOutput() > maxSQTOutput)
                maxSQTOutput = cmd->GetOutput();
            break;

        case NBLEND:
            // An n-blend's second input is its number of inputs.
            cmdGraph->MakeDependent(cmd->Bcmd.GetInputId2(), cid);
            if (cmd->GetOutput() > maxSQTOutput)
                maxSQTOutput = cmd->GetOutput();
            break;

        case SQTTOLOCAL:
        case LOCALTOGLOBAL:
        case POSE:
            mUsage->NumOtherMatrixCommands++;
            cmdGraph->MakeDependent(1, cid);
            if (cmd->GetOutput() > maxMatrixOutput)
                maxMatrixOutput = cmd->GetOutput();
            break;

        case POSEWITHMATMULT:
            mUsage->NumOtherMatrixCommands++;
            cmdGraph->MakeDependent(2, cid);
            if (cmd->GetOutput() > maxMatrixOutput)
                maxMatrixOutput = cmd->GetOutput();
            break;

        case EXTRACTDATA:
        case REUSEBUFFER:
            // These take the output of the command before them, if there is one.
            cmdGraph->MakeDependent(cmdGraph->GetStackTop() > 0 ? 1 : 0, cid);
            break;

        case SETDATA:
            cmdGraph->MakeDependent(0, cid);
            if (!cmd->GetFixedDataId())
            {
                if (cmd->GetDataType() == SQTID && cmd->GetOutput() > maxSQTOutput)
                {
                    maxSQTOutput = cmd->GetOutput();
                    mUsage->NumSetReplaceSQTCmds++;
                }
                else if (cmd->GetDataType() == MATRIXID && cmd->GetOutput() > maxMatrixOutput)
                {
                    maxMatrixOutput = cmd->GetOutput();
                    mUsage->NumSetMatrixCmds++;
                }
            }
            break;

        default:
#line 1223
            XCORE_ASSERT_MSG(false, "Command Buffer contains unknown command!\n");
            break;
        }

        if (cid == mRootList[rootIdx])
        {
            rootIdx++;
            mCommandSys->ClearInternalStacks();
        }
        __dcbt(128, cmd);
        __dcbt(128, node);
        cmd = cmdBuff->GetCommandPtr(cid + 1);
        node = cmdGraph->GetCmdNodePtr(cid);
    }

    mCommandSys->ClearInternalStacks();
    mDataBuff->AddToSQTCount(maxSQTOutput);
    mDataBuff->AddToMatrixCount(maxMatrixOutput);
    return true;
}

#line 1251
void AnimCommandSystem::OutputDataBufferUsage(bool enable)
{
    pImpl->mShowUsage = enable;
}

/**
  \brief With usage output on (OutputDataBufferUsage(true)): records the use of the command
         buffer, the fetch extract buffer and the SQT, matrix and n-blend buffers by this command
         set, and every 600 command sets prints their sizes, average use and high-water marks.
*/
#line 1256
void AnimCommandSystemImpl::OutputDataBufferUsage()
{
    if (mShowUsage)
    {
        if (mCommandSys->GetCmdBuffer()->GetNumCmds() > mUsage->HighWaterCmds)
            mUsage->HighWaterCmds = mCommandSys->GetCmdBuffer()->GetNumCmds();
        mUsage->TotalCmds += mCommandSys->GetCmdBuffer()->GetNumCmds();

        if (mFetchEng->GetCurrNumExtracts() > mUsage->HighWaterExtracts)
            mUsage->HighWaterExtracts = mFetchEng->GetCurrNumExtracts();
        mUsage->TotalExtracts += mFetchEng->GetCurrNumExtracts();

        if (mDataBuff->GetNumSQTs() > mUsage->HighWaterSQTs)
            mUsage->HighWaterSQTs = mDataBuff->GetNumSQTs();
        mUsage->TotalSQTs += mDataBuff->GetNumSQTs();

        if (mDataBuff->GetNumMats() > mUsage->HighWaterMats)
            mUsage->HighWaterMats = mDataBuff->GetNumMats();
        mUsage->TotalMats += mDataBuff->GetNumMats();

        if (mDataBuff->GetNumNBlends() > mUsage->HighWaterNBlends)
            mUsage->HighWaterNBlends = mDataBuff->GetNumNBlends();
        mUsage->TotalNBlends += mDataBuff->GetNumNBlends();

        if (++mUsage->counter > kUsageReportInterval)
        {
#line 1287
            XCORE_PRINT("AnimCmd", "\nCommand buffer Size=%d, Average Used slots=%f HighWater=%d\n", mCommandSys->GetCmdBuffer()->GetMaxNumCmds(), (float)mUsage->TotalCmds / (float)mUsage->counter, mUsage->HighWaterCmds);
#line 1290
            XCORE_PRINT("AnimCmd", "Fetch Extract buffer Size=%d, Average Used slots=%f HighWater=%d\n", mFetchEng->GetMaxNumExtracts(), (float)mUsage->TotalExtracts / (float)mUsage->counter, mUsage->HighWaterExtracts);
#line 1293
            XCORE_PRINT("AnimCmd", "SQTBuffer Size = %d, Average Used slots =%f HighWater=%d\n", mDataBuff->GetSQTBufferMaxSize(), (float)mUsage->TotalSQTs / (float)mUsage->counter, mUsage->HighWaterSQTs);
#line 1296
            XCORE_PRINT("AnimCmd", "MatrixBuffer Size = %d, Average Used slots =%f HighWater=%d\n", mDataBuff->GetMatrixBufferMaxSize(), (float)mUsage->TotalMats / (float)mUsage->counter, mUsage->HighWaterMats);
#line 1301
            XCORE_PRINT("AnimCmd", "NBlendBuffer Size = %d, Average Used slots =%f HighWater=%d\n\n", mDataBuff->GetNBlendBufferMaxSize(), (float)mUsage->TotalNBlends / (float)mUsage->counter, mUsage->HighWaterNBlends);
            mUsage->TotalCmds = 0;
            mUsage->TotalExtracts = 0;
            mUsage->TotalSQTs = 0;
            mUsage->TotalMats = 0;
            mUsage->TotalNBlends = 0;
            mUsage->counter = 0;
        }
    }
}

/**
  \brief Prints the command buffer after the commands were recorded: each command's inputs (where
         it has them), its output and the output the output table gives it.
*/
#line 1317
void AnimCommandSystemImpl::DebugOutputCmdOutputsAtCmdCreation()
{
    XCORE_PRINT("AnimCmd", "Command Buffer Mode=%d at End of command creation is:\n", mMode);
    for (unsigned int cmdId = 0; cmdId < mCommandSys->GetCmdBuffer()->GetNumCmds(); cmdId++)
    {
        Command *cmd = mCommandSys->GetCmdBuffer()->GetCommandPtr(cmdId);
        // Fetches have no inputs; the inputs of n-blends and local to global commands are not
        // printed.
        switch (cmd->GetType())
        {
        case FETCHTRAJ:
            XCORE_PRINT("AnimCmd", "FT: Inp,%d,%d::", cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case FETCHPOSE:
            XCORE_PRINT("AnimCmd", "FP: Inp,%d,%d::", cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case MIRROR:
            XCORE_PRINT("AnimCmd", "M: %d,%d,%d::", cmd->GetInputId1(), cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case REPLACESQT:
            XCORE_PRINT("AnimCmd", "RP: %d,%d,%d::", cmd->GetInputId1(), cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case UNIFORMSCALESQT:
            XCORE_PRINT("AnimCmd", "US: %d,%d,%d::", cmd->GetInputId1(), cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case ADDSQT:
            XCORE_PRINT("AnimCmd", "A: %d,%d,%d,%d::", cmd->GetInputId1(), cmd->GetInputId2(), cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case BLEND:
            XCORE_PRINT("AnimCmd", "B: %d,%d,%d,%d::", cmd->GetInputId1(), cmd->GetInputId2(), cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case CHANNELBLEND:
            XCORE_PRINT("AnimCmd", "CB: %d,%d,%d,%d::", cmd->GetInputId1(), cmd->GetInputId2(), cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case NBLEND:
            XCORE_PRINT("AnimCmd", "NB: Inp??%d,%d::", cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case SQTTOLOCAL:
            XCORE_PRINT("AnimCmd", "SL: %d,%d,%d::", cmd->GetInputId1(), cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case LOCALTOGLOBAL:
            XCORE_PRINT("AnimCmd", "LG: Inp??%d,%d::", cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case POSE:
            XCORE_PRINT("AnimCmd", "P: %d,%d,%d::", cmd->GetInputId1(), cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case POSEWITHMATMULT:
            XCORE_PRINT("AnimCmd", "PMM: %d,%d,%d::", cmd->GetInputId1(), cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case EXTRACTDATA:
            XCORE_PRINT("AnimCmd", "ED: %d,%d::", cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case REUSEBUFFER:
            XCORE_PRINT("AnimCmd", "RU: %d,%d::", cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
            break;
        case SETDATA:  // SQT or matrix data, fixed (F) or dynamic
            if (cmd->GetDataType() == SQTID)
            {
                if (cmd->GetFixedDataId())
                {
                    XCORE_PRINT("AnimCmd", "SDSQTF: Inp,%d,%d::", cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
                }
                else
                {
#line 1380
                    XCORE_PRINT("AnimCmd", "SDSQT: Inp,%d,%d::", cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
                }
            }
            else
            {
                if (cmd->GetFixedDataId())
                {
#line 1386
                    XCORE_PRINT("AnimCmd", "SDMATF: Inp,%d,%d::", cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
                }
                else
                {
#line 1389
                    XCORE_PRINT("AnimCmd", "SDMAT: Inp,%d,%d::", cmd->GetOutput(), mCommandSys->GetOutputViaOutputTable(cmdId));
                }
            }
            break;
        default:
            break;
        }
    }
#line 1396
    XCORE_PRINT("AnimCmd", " \n");
}

/**
  \brief Prints the command buffer at evaluation: each command's inputs (where it has them) and
         output.
*/
#line 1400
void AnimCommandSystemImpl::DebugOutputCmdOutputsAtCmdEval()
{
    XCORE_PRINT("AnimCmd", "Cmd List at Eval is: \n");
    for (unsigned int cmdId = 0; cmdId < mCommandSys->GetCmdBuffer()->GetNumCmds(); cmdId++)
    {
        Command *cmd = mCommandSys->GetCmdBuffer()->GetCommandPtr(cmdId);
        switch (cmd->GetType())
        {
        case FETCHTRAJ:
            XCORE_PRINT("AnimCmd", "FT: Inp,%d::", cmd->GetOutput());
            break;
        case FETCHPOSE:
            XCORE_PRINT("AnimCmd", "FP: Inp,%d::", cmd->GetOutput());
            break;
        case MIRROR:
            XCORE_PRINT("AnimCmd", "M: %d,%d::", cmd->GetInputId1(), cmd->GetOutput());
            break;
        case REPLACESQT:
            XCORE_PRINT("AnimCmd", "RP: %d,%d::", cmd->GetInputId1(), cmd->GetOutput());
            break;
        case UNIFORMSCALESQT:
            XCORE_PRINT("AnimCmd", "US: %d,%d::", cmd->GetInputId1(), cmd->GetOutput());
            break;
        case ADDSQT:
            XCORE_PRINT("AnimCmd", "A: %d,%d,%d::", cmd->GetInputId1(), cmd->GetInputId2(), cmd->GetOutput());
            break;
        case BLEND:
            XCORE_PRINT("AnimCmd", "B: %d,%d,%d::", cmd->GetInputId1(), cmd->GetInputId2(), cmd->GetOutput());
            break;
        case CHANNELBLEND:
            XCORE_PRINT("AnimCmd", "CB: %d,%d,%d::", cmd->GetInputId1(), cmd->GetInputId2(), cmd->GetOutput());
            break;
        case NBLEND:
            XCORE_PRINT("AnimCmd", "NB: Inp??%d::", cmd->GetOutput());
            break;
        case SQTTOLOCAL:
            XCORE_PRINT("AnimCmd", "SL: %d,%d::", cmd->GetInputId1(), cmd->GetOutput());
            break;
        case LOCALTOGLOBAL:
            XCORE_PRINT("AnimCmd", "LG: Inp??%d::", cmd->GetOutput());
            break;
        case POSE:
            XCORE_PRINT("AnimCmd", "P: %d,%d::", cmd->GetInputId1(), cmd->GetOutput());
            break;
        case POSEWITHMATMULT:
            XCORE_PRINT("AnimCmd", "PMM: %d,%d::", cmd->GetInputId1(), cmd->GetOutput());
            break;
        case EXTRACTDATA:
            XCORE_PRINT("AnimCmd", "ED: %d::", cmd->GetOutput());
            break;
        case REUSEBUFFER:
            XCORE_PRINT("AnimCmd", "RU: %d::", cmd->GetOutput());
            break;
        case SETDATA:
            XCORE_PRINT("AnimCmd", "SD: Inp,%d::", cmd->GetOutput());
            break;
        default:
            break;
        }
    }
    XCORE_PRINT("AnimCmd", " \n");
}

/**
  \brief The reuse buffer job: copies each record's SQT buffer (second) over the buffer it is
         reused from (first), unless they are the same.
  \param data        The records (pairs of SQT buffer addresses).
  \param numRecords  Number of records.
  \param numBones    Bones (SQTs) of a buffer.
*/
#line 1469
void ACSreuseBuffer_job(unsigned int spuID, void *data, unsigned int numRecords, unsigned int numBones)
{
    eastl::pair<unsigned int, unsigned int> *records = (eastl::pair<unsigned int, unsigned int> *)data;
    for (unsigned int i = 0; i < numRecords; i++)
    {
        if (records[i].first != records[i].second)
            XMemCpy((void *)records[i].first, (const void *)records[i].second, sizeof(SQTDataInternal) * numBones);
    }
}

} // namespace AnimCmdSys
