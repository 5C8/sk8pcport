// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The anim tools' pose functions: a pose (scale/rotation/translation per bone) to local and global
/// bone matrices, through the VMX implementations of vmxposeops.h.

#include "source/animlib/cmn/animtools.h"
#include "source/animlib/xbox360/vmxposeops.h"

namespace AnimCore {
namespace Anim_Tools {

/**
  \brief Converts a pose to local bone matrices.
  \param numBones  Number of bones.
  \param M         Receives one matrix per bone (numBones rounded up to a multiple of four).
  \param sqt       The pose.
*/
// 0x8378F2B8
void SQTtoLocal(int numBones, rw::math::vpu::Matrix44 *M, AnimCmdSys::SQTDataInternal *sqt)
{
    ConvertPoseToLocalMatrices(numBones, M, sqt);
}

/**
  \brief Converts local bone matrices to global ones through the bone hierarchy.
  \param numBones     Number of bones.
  \param ParentBones  Parent of each bone; -1 for a root.
  \param TrajNode     The trajectory bone.
  \param Min          One local matrix per bone.
  \param Mout         Receives one global matrix per bone.
*/
// 0x8378F840
void LocaltoGlobal(int numBones, int *ParentBones, int TrajNode, const rw::math::vpu::Matrix44 *Min, rw::math::vpu::Matrix44 *Mout)
{
    PoseLocalToGlobal(numBones, ParentBones, TrajNode, Min, Mout, NULL, NULL);
}

/**
  \brief Converts a pose to global bone matrices.
  \param numBones     Number of bones.
  \param ParentBones  Parent of each bone; -1 for a root.
  \param TrajNode     The trajectory bone.
  \param GM           Receives one global matrix per bone (numBones rounded up to a multiple of four).
  \param sqt          The pose.
*/
// 0x8378F998
void Pose(int numBones, int *ParentBones, int TrajNode, rw::math::vpu::Matrix44 *GM, const AnimCmdSys::SQTDataInternal *sqt)
{
    ConvertPoseToGlobal(numBones, ParentBones, TrajNode, GM, sqt, NULL, NULL);
}

/**
  \brief Converts a pose to global bone matrices and premultiplies each by a matrix of its own.
  \param numBones     Number of bones.
  \param ParentBones  Parent of each bone; -1 for a root.
  \param TrajNode     The trajectory bone.
  \param GM           Receives one global matrix per bone.
  \param sqt          The pose.
  \param MatMult      One matrix per bone to premultiply the global matrices with, or NULL.
  \param WorkBuffer   Matrices for the intermediate results, or NULL to use GM.
*/
// 0x83790068
void PoseWithMatMult(int numBones, int *ParentBones, int TrajNode, rw::math::vpu::Matrix44 *GM, const AnimCmdSys::SQTDataInternal *sqt, rw::math::vpu::Matrix44 *MatMult, rw::math::vpu::Matrix44 *WorkBuffer)
{
    ConvertPoseToGlobal(numBones, ParentBones, TrajNode, GM, sqt, WorkBuffer, MatMult);
}

} // namespace Anim_Tools
} // namespace AnimCore
