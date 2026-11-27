// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AnimCmdSys::AnimCommandSystemImpl (behind AnimCommandSystem), SkelImpl and UsageMonitor.

#ifndef SOURCE_CMDLIB_CMN_ANIMCOMMANDSYSTEMIMPL_H
#define SOURCE_CMDLIB_CMN_ANIMCOMMANDSYSTEMIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animcmd/animcommandsystem.h"
#include "user/acsuserinclude.h"

#include <xtl.h>

namespace cmdSys { class CommandSystem; }

namespace AnimCmdSys {

class Command;
class FetchEngine;
class PoseEngine;
class SQTProcessEngine;
class SetDataEngine;

/// The data behind Skeleton (its pImpl): bone count, trajectory node and the bone list, two ints
/// per bone from the vector allocator (GetParent reads the first mNbBones).
class SkelImpl
{
    xcore::XVectorPtr<int> mParents;
    unsigned int mNbBones;
    unsigned int mTrajNode;

public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::SkelImpl")

    SkelImpl(unsigned int nbBones, unsigned int trajNode, const int *parents)
        : mNbBones(nbBones), mTrajNode(trajNode)
    {
        XCORE_ASSERT_MSG(nbBones != 0, "ACS Error:: Cannot have skeleton with zero bones!\n");
        mParents = XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<int>(2 * mNbBones, "AnimCmd::SkelBoneList");
        AllocationAccounting(2 * sizeof(int) * mNbBones, true);
        XMemCpy(mParents.GetPtr(), parents, 2 * sizeof(int) * mNbBones);
    }

    // A copy with its own bone list.
    SkelImpl(const SkelImpl &skel)
        : mNbBones(skel.mNbBones), mTrajNode(skel.mTrajNode)
    {
        mParents = XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<int>(2 * mNbBones, "AnimCmd::SkelBoneList");
        AllocationAccounting(2 * sizeof(int) * mNbBones, true);
        XMemCpy(mParents.GetPtr(), skel.mParents.GetPtr(), 2 * sizeof(int) * mNbBones);
    }

    ~SkelImpl()
    {
        XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).Free(mParents);
        AllocationAccounting(2 * sizeof(int) * mNbBones, false);
    }

    int GetNumBones() const { return mNbBones; }
    int GetTrajectoryNode() const { return mTrajNode; }
    int GetParent(int bone) const { return mParents[bone]; }
    int GetMirror(int) const;
    int *GetAllParents() const { return mParents.GetPtr(); }
};

/// Usage statistics of the command system's buffers: high-water marks and totals (extracts, SQTs,
/// matrices, n-blends, commands) and per-frame counts of the command kinds (ResetNums clears
/// those).
class UsageMonitor
{
public:
    unsigned short HighWaterExtracts;
    unsigned short HighWaterSQTs;
    unsigned short HighWaterMats;
    unsigned short HighWaterNBlends;
    unsigned short HighWaterCmds;
    unsigned short TotalCmds;
    unsigned short TotalExtracts;
    unsigned short TotalSQTs;
    unsigned short TotalMats;
    unsigned short TotalNBlends;
    unsigned short counter;
    unsigned short MaxFetches;
    unsigned short MaxSetReplaceSQTCmds;
    unsigned short MaxOtherSQTNodes;
    unsigned short MaxSetMatrixCmds;
    unsigned short MaxOtherMatrixCommands;
    unsigned short NumFetches;
    unsigned short NumSetReplaceSQTCmds;
    unsigned short NumOtherSQTNodes;
    unsigned short NumSetMatrixCmds;
    unsigned short NumOtherMatrixCommands;

    ACS_CLASS_ALLOCATOR("AnimCmdSys::UsageMonitor")

    UsageMonitor()
        : HighWaterExtracts(0),
          HighWaterSQTs(0),
          HighWaterMats(0),
          HighWaterNBlends(0),
          HighWaterCmds(0),
          TotalCmds(0),
          TotalExtracts(0),
          TotalSQTs(0),
          TotalMats(0),
          TotalNBlends(0),
          counter(0),
          MaxFetches(0),
          MaxSetReplaceSQTCmds(0),
          MaxOtherSQTNodes(0),
          MaxSetMatrixCmds(0),
          MaxOtherMatrixCommands(0),
          NumFetches(0),
          NumSetReplaceSQTCmds(0),
          NumOtherSQTNodes(0),
          NumSetMatrixCmds(0),
          NumOtherMatrixCommands(0)
    {
    }

    ~UsageMonitor()
    {
    }

    void ResetNums()
    {
        NumFetches = 0;
        NumSetReplaceSQTCmds = 0;
        NumOtherSQTNodes = 0;
        NumSetMatrixCmds = 0;
        NumOtherMatrixCommands = 0;
    }
};

/// The animation command system (AnimCommandSystem's pImpl): the skeleton, the data buffers and
/// command graph, the fetch/SQT/pose/set-data engines, the job handles given to the
/// IJobScheduler, the data callbacks and the reuse-buffer tables.
class AnimCommandSystemImpl
{
    // AnimCommandSystem (the public interface) calls the protected Evaluate, Flush,
    // ConstructRootList, ExtractCmdBufferInfo, OutputDataBufferUsage and ReInitForNewCommandSet.
    friend class AnimCommandSystem;

    typedef unsigned char tNumJobHandlesSize;
public:
    Skeleton mSkel;
    unsigned int mNumBonesInt;
    Data *mDataBuff;
    cmdSys::CommandSystem *mCommandSys;
    IFetchFrame *mFetchSysHandle;
    xcore::XVectorPtr<SQTDataInternal> mNBlendSQTPtrs[5];
    int mInCommandSet;
    int mInCommands;
    int mInitiatedCommands;
    FetchEngine *mFetchEng;
    SQTProcessEngine *mSqtProcEng;
    PoseEngine *mPoseEng;
    SetDataEngine *mSetDataEng;
    unsigned short *mRootList;
    unsigned int mNumRoots;
    unsigned int mpBufferMemStore;
    unsigned int *mpBufferMemSize;
    unsigned int mMaxCmdInfoSize;
    ACSMode mMode;
    ACSFetchMode mFetchMode;
    unsigned int mErrorCode;
    int mBeginCommandsNodeId;
    unsigned int (*mExtractMatrixCallback)(unsigned int, unsigned char, unsigned int);
    unsigned int mExtractMatrixCallbackUserData;
    unsigned int (*mExtractSQTCallback)(unsigned int, unsigned char, unsigned int);
    unsigned int mExtractSQTCallbackUserData;
    unsigned int (*mSetSQTCallback)(unsigned int, unsigned char, unsigned int);
    unsigned int mSetSQTCallbackUserData;
    unsigned int (*mSetMatrixCallback)(unsigned int, unsigned char, unsigned int);
    unsigned int mSetMatrixCallbackUserData;
    IJobScheduler *mJobScheduler;
    void **mJobHandlePool;
    unsigned int mJobsAlloc;
    ACSJobCategory mJobAffinity;
    eastl::vector<void *,eastl::allocator> mLoadedJobCodePtrs;
    eastl::vector<void *,eastl::allocator> mNullJobs;
    unsigned char mNumNullJobs;
    int mStartBuffSegmentId;
    SQTPtrPairs *ReuseBufferOutputTable;
    unsigned short *ReuseBufferOutputTableSize;
    unsigned short mNumReuseBufferCmds;
    xcore::XVectorPtr<rw::math::vpu::Matrix44> *workBuffer;
    void *mpReuseBufferJobCode;
    UsageMonitor *mUsage;
    bool mShowUsage;

    ACS_CLASS_ALLOCATOR("AnimCmdSys::AnimImpl")

    AnimCommandSystemImpl(Skeleton *skel, unsigned int numAnimEntities, IFetchFrame *fetchFrameSys, IJobScheduler *jobScheduler, ACSParams params);

    ~AnimCommandSystemImpl();

    void ExtractData(DataTypes dId, void *pOut, unsigned char UseCallbackId);

    void SetData(DataTypes dId, const void *pIn, unsigned char UseCallbackId);

    void SetDataById(DataTypes dId, const void *Id, unsigned char UseCallbackId);

    void ReplaceSQT(const void *ptrtodata, unsigned int BoneOffset, unsigned int numSQTs, unsigned char UseCallbackId);

    // Registers fixed data with the data buffers (Data::RegisterFixedSQT/RegisterFixedMatrix).
    unsigned int RegisterFixedSQT(SQTExt *sqts) { return mDataBuff->RegisterFixedSQT(sqts); }
    unsigned int RegisterFixedMatrix(rw::math::vpu::Matrix44Affine *mats) { return mDataBuff->RegisterFixedMatrix(mats); }

    bool LoadCmdBufferInfo(const char *buffer);

    void **RequestJobHandles(const char *codeBlock, unsigned int numJobHandles, void *&pJobCode);

    void **AddtoJobHandles(void *&pJobCode, unsigned int numJobHandles);

protected:
    void OutputDataBufferUsage();

    void Evaluate();

    bool Schedule(int nodeId);

    void Flush();

    /**
      \brief The bone count rounded up to a multiple of 4, plus 4 (the size of the padded per-bone
             buffers).
    */
    unsigned int padNumBones()
    {
        int numBones = mSkel.pImpl->GetNumBones();
        int numQuads = numBones >> 2;
        if (numQuads * 4 < numBones)
            numQuads++;
        return (numQuads + 1) * 4;
    }

    void ConstructRootList();

    void LoadRootList(const char **mem, unsigned int NumRoots);

    void LoadNBlendList(const char **mem, unsigned int NumNBlends, unsigned int MaxDims);

    int GetNumRoots() { return mNumRoots; }

    unsigned short *GetRootList() { return mRootList; }

    void ExtractCmdBufferInfo(char *mem, unsigned int *size);

    void UpdateNullJobDependencies(int cmdnodeStart, int cmdnodeEnd, unsigned int nullJobId, bool reUseBufferCmd);

    unsigned int GetNextLoc(DataTypes dId);

    unsigned int GetOutput(int cid);

    void *DispatchReuseBufferCmd(int nodeId, Command *pCmd, void *extraOutput, void **pJobHandles, unsigned int numDepHandles);

    void ReInitForNewCommandSet();

    void DebugOutputCmdOutputsAtCmdCreation();

    void DebugOutputCmdOutputsAtCmdEval();

    bool CheckSQTBuffForNans(SQTDataInternal *, unsigned int);

    bool CheckMatBuffForNans(rw::math::vpu::Matrix44 *, unsigned int);
};

} // namespace AnimCmdSys

#endif // SOURCE_CMDLIB_CMN_ANIMCOMMANDSYSTEMIMPL_H
