// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AnimCmdSys::AnimCommandSystem: public interface of the animation command system, and the Skeleton it animates.

#ifndef ANIMCMD_ANIMCOMMANDSYSTEM_H
#define ANIMCMD_ANIMCOMMANDSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "user/acsuserinclude.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector4.h"

namespace rw {
namespace math {
namespace vpu {

class Matrix44Affine;

} // namespace vpu
} // namespace math
} // namespace rw

namespace AnimCmdSys {

class AnimCommandSystemImpl;
class SkelImpl;

/// The bone hierarchy the animation command system works on: bone count, the trajectory (root
/// motion) node and the parent of each bone.
class Skeleton
{
public:
    SkelImpl *pImpl;

    Skeleton(const Skeleton &skel);

    Skeleton(unsigned int nbBones, unsigned int trajNode, const int *parents);

    ~Skeleton();
};

/// A bone transform as the animation command system takes and returns it (48 bytes): scale,
/// rotation and translation, the user-side copy of the internal SQTDataInternal layout.
struct SQTExt
{
    rw::math::vpu::Vector4 mScale;
    rw::math::vpu::Quaternion mQuat;
    rw::math::vpu::Vector4 mTrans;
};

/// The animation command system: animation operations (fetch, blend, mirror, add, scale, pose) on
/// SQT (scale, quaternion, translation) data, issued as commands between BeginCommands and
/// EndCommands.
class AnimCommandSystem
{
    AnimCommandSystemImpl *pImpl;

public:
    AnimCommandSystem(Skeleton *skel, unsigned int numAnimEntities, IFetchFrame *fetchFrameSys, IJobScheduler *jobScheduler, ACSParams params);

    ~AnimCommandSystem();

    void RegisterExtractMatrixCallback(unsigned int (*callback)(unsigned int, unsigned char, unsigned int), unsigned int userdata);

    void RegisterExtractSQTCallback(unsigned int (*callback)(unsigned int, unsigned char, unsigned int), unsigned int userdata);

    void RegisterSetSQTCallback(unsigned int (*callback)(unsigned int, unsigned char, unsigned int), unsigned int userdata);

    void RegisterSetMatrixCallback(unsigned int (*callback)(unsigned int, unsigned char, unsigned int), unsigned int userdata);

    unsigned int RegisterFixedSQT(SQTExt *sqts);

    unsigned int RegisterFixedMatrix(rw::math::vpu::Matrix44Affine *mats);

    float QueryFetchTimeError();

    void BeginCommands();

    unsigned int EndCommands();

    void BeginCommandSet();

    void EndCommandSet();

    void Sync();

    unsigned int GetMaxSizeOfCmdBufferInfo();

    void ExtractCmdBufferInfo(unsigned int mem, unsigned int *size);

    bool LoadCmdBufferInfo(const char *buffer);

    void ExtractSQTViaCallback(void *ptr, unsigned char CallbackId);

    void ExtractMatrixViaCallback(void *ptr, unsigned char CallbackId);

    void SetSQTViaCallback(const void *ptr, unsigned char CallbackId);

    void SetMatrixViaCallback(const void *ptr, unsigned char CallbackId);

    void ExtractSQT(SQTExt *ptr);

    void ExtractMatrix(rw::math::vpu::Matrix44Affine *ptr);

    void SetSQT(const SQTExt *ptr);

    void SetSQTById(unsigned int Id);

    void SetSQTByIdViaCallback(const void *ptr, unsigned char CallbackId);

    void SetMatrix(const rw::math::vpu::Matrix44Affine *ptr);

    void SetMatrixById(unsigned int Id);

    void SetMatrixByIdViaCallback(const void *ptr, unsigned char CallbackId);

    void FetchPose(const unsigned int PoseGUID);

    void Fetch(const unsigned int AnimGUID, float prevTime, float currTime, unsigned int nbLoops, ACSFetchMode blendframes);

    void Blend(float blendcoef);

    void NBlend(float *blendCoef, unsigned int nDim);

    void ChannelBlend(float coefmultiplier, bool channelFromFirstOperand);

    void Mirror(TrajectoryUse MirrorTrajectoryUse);

    void AddSQT(bool ChannelFromFirstOperand);

    void UniformScale(float ScaleFactor, bool ScaleTrajectory, unsigned int ScaleFromRootBoneId);

    void SQTtoLocal();

    void LocaltoGlobal();

    void Pose();

    void PoseWithMatMult();

    void ReplaceSQT(const SQTExt *ptrtodata, unsigned int BoneOffset, unsigned int numSQTs);

    void ReplaceSQTViaSetCallback(const void *ptrtodata, unsigned int BoneOffset, unsigned int numSQTs, unsigned char UseCallbackId);

    void OutputDataBufferUsage(bool enable);
};

void ACSreuseBuffer_job(unsigned int spuID, void *data, unsigned int numRecords, unsigned int numBones);

} // namespace AnimCmdSys

#endif // ANIMCMD_ANIMCOMMANDSYSTEM_H
