// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The animation command system's pose engine: queues the pose commands (SQT to local, local to
/// global, SQT to global, SQT to global with a matrix multiply) into jobs (the ACSpose*_job
/// functions).

#ifndef SOURCE_CMDLIB_CMN_POSEENGINE_POSEENGINE_H
#define SOURCE_CMDLIB_CMN_POSEENGINE_POSEENGINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "source/CmdLib/cmn/PoseEngine/posealljobcommon.h"
#include "source/CmdLib/cmn/PoseEngine/poselocaltoglobalcommon.h"
#include "source/CmdLib/cmn/PoseEngine/posematmultcommon.h"
#include "source/CmdLib/cmn/PoseEngine/posesqttolocalcommon.h"
#include "source/CmdLib/cmn/DataBuf.h"

namespace AnimCmdSys {

class AnimCommandSystemImpl;
class Command;
class IJobScheduler;
class JobPool;
class Skeleton;

/// The engine that runs the pose commands: each kind has its job pool (mSQTtoLocal,
/// mLocaltoGlobal, mPose, mPoseWithMatMult) and its job and op data (PoseJobData, the op data of
/// the job being filled at the Curr*JobCmdOffset entries). Everything but the allocator is in
/// poseEngine.cpp.
class PoseEngine : public Engine
{
    AnimCommandSystemImpl *mAcs;
    unsigned int mMaxPoseOps;
    IJobScheduler *mJobScheduler;
    JobPool *mSQTtoLocal;
    JobPool *mLocaltoGlobal;
    JobPool *mPose;
    JobPool *mPoseWithMatMult;
    unsigned int mMaxDepJobs;
    ACSJobCategory mJobCategory;
    PoseJobData *mpSQTtoLocalJobData;
    unsigned short mMaxSQTtoLocalJobs;
    poseSQTtoLocal::SQTtoLocalOpData *mpSQTtoLocalCmdData;
    unsigned short mCurrSQTtoLocalJobCmdOffset;
    unsigned short mCurrSQTtoLocalCmdOffset;
    PoseJobData *mpLocaltoGlobalJobData;
    unsigned short mMaxLocaltoGlobalJobs;
    poseLocaltoGlobal::LocaltoGlobalOpData *mpLocaltoGlobalCmdData;
    unsigned short mCurrLocaltoGlobalJobCmdOffset;
    unsigned short mCurrLocaltoGlobalCmdOffset;
    PoseJobData *mpSQTtoGlobalJobData;
    unsigned short mMaxSQTtoGlobalJobs;
    poseSQTtoGlobal::SQTtoGlobalOpData *mpSQTtoGlobalCmdData;
    unsigned short mCurrSQTtoGlobalJobCmdOffset;
    unsigned short mCurrSQTtoGlobalCmdOffset;
    PoseJobData *mpSQTtoGlobalMatMultJobData;
    unsigned short mMaxSQTtoGlobalMatMultJobs;
    poseSQTtoGlobalMatMult::SQTtoGlobalMatMultOpData *mpSQTtoGlobalMatMultCmdData;
    unsigned short mCurrSQTtoGlobalMatMultJobCmdOffset;
    unsigned short mCurrSQTtoGlobalMatMultCmdOffset;
    xcore::XVectorPtr<rw::math::vpu::Matrix44> *workBuffer;

public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::PoseEngine")

    PoseEngine(AnimCommandSystemImpl *impl, IJobScheduler *JobScheduler, unsigned int MaxPoseOps);

    ~PoseEngine();

    void *EnQueueCmd(Command *__restrict cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep);

    void Flush();

    void SyncJobs();

    void ReInitJobs();

protected:
    void *SQTtoLocal(Command *cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep);

    void *LocaltoGlobal(Command *cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep);

    void *Pose(Command *cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep);

    void *PoseWithMatMult(Command *cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep);
};

void ACSposeSQTToLocal_job(unsigned int spuID, void *data, unsigned int dataSize, unsigned int extraparams);

void ACSposeLocalToGlobal_job(unsigned int spuID, void *data, unsigned int dataSize, unsigned int extraparams);

void ACSpose_job(unsigned int spuID, void *data, unsigned int dataSize, unsigned int extraparams);

void ACSposeMatMult_job(unsigned int spuID, void *data, unsigned int dataSize, unsigned int extraparams);

} // namespace AnimCmdSys

#endif // SOURCE_CMDLIB_CMN_POSEENGINE_POSEENGINE_H
