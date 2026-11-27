// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AnimCore::Anim_Tools: the operations on bone transforms that the command engines run, on SQT
/// (scale, rotation, translation) arrays (animtoolsSQT.cpp) and on pose matrices (animtoolspose.cpp).

// Not emitted by the generator (declarations only; the PDB lists this header in the AnimCommandSystem
// module): recreated with the functions the engines call, as the binary's symbols declare them.

#ifndef SOURCE_ANIMLIB_CMN_ANIMTOOLS_H
#define SOURCE_ANIMLIB_CMN_ANIMTOOLS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "source/CmdLib/cmn/DataBuf.h"  // AnimCmdSys::TrajectoryUse

namespace rw {
namespace math {
namespace vpu {

class Matrix44;

} // namespace vpu
} // namespace math
} // namespace rw

namespace AnimCmdSys {

struct SQTDataInternal;

} // namespace AnimCmdSys

namespace AnimCore {
namespace Anim_Tools {

// animtoolsSQT.cpp
void Blend(int nbBones, AnimCmdSys::SQTDataInternal *srcA, AnimCmdSys::SQTDataInternal *srcB, float blendCoef, AnimCmdSys::SQTDataInternal *dst);
void NBlend(int nbBones, AnimCmdSys::SQTDataInternal **sqts, float *blendCoef, int nDim, AnimCmdSys::SQTDataInternal *dst);
void ChannelBlend(int nbBones, AnimCmdSys::SQTDataInternal *srcA, AnimCmdSys::SQTDataInternal *srcB, float coefmultiplier, bool ChannelFromFirstOperand, AnimCmdSys::SQTDataInternal *dst);
void Mirror(int nbBones, int *MirrorBoneList, AnimCmdSys::SQTDataInternal *sqt, AnimCmdSys::SQTDataInternal *sqtmirror, AnimCmdSys::TrajectoryUse TrajUse);
void AddSQT(int nbBones, AnimCmdSys::SQTDataInternal *srcA, AnimCmdSys::SQTDataInternal *srcB, AnimCmdSys::SQTDataInternal *dst, bool ChannelFromFirstOperand);
void ReplaceSQT(int nbBones, AnimCmdSys::SQTDataInternal *srcA, AnimCmdSys::SQTDataInternal *srcB, bool srcAFixed, unsigned int StartA, unsigned int StartB, unsigned int numSQTs, AnimCmdSys::SQTDataInternal *dst);
void UniformScaleSQT(int nbBones, int *ParentBoneList, int TrajNode, AnimCmdSys::SQTDataInternal *sqt, float ScaleFactor, bool scaleTrajectory, unsigned int scaleFromRootBoneId, AnimCmdSys::SQTDataInternal *sqtresult);

// animtoolspose.cpp
void SQTtoLocal(int numBones, rw::math::vpu::Matrix44 *M, AnimCmdSys::SQTDataInternal *sqt);
void LocaltoGlobal(int numBones, int *ParentBones, int TrajNode, const rw::math::vpu::Matrix44 *Min, rw::math::vpu::Matrix44 *Mout);
void Pose(int numBones, int *ParentBones, int TrajNode, rw::math::vpu::Matrix44 *GM, const AnimCmdSys::SQTDataInternal *sqt);
void PoseWithMatMult(int numBones, int *ParentBones, int TrajNode, rw::math::vpu::Matrix44 *GM, const AnimCmdSys::SQTDataInternal *sqt, rw::math::vpu::Matrix44 *MatMult, rw::math::vpu::Matrix44 *WorkBuffer);

} // namespace Anim_Tools
} // namespace AnimCore

#endif // SOURCE_ANIMLIB_CMN_ANIMTOOLS_H
