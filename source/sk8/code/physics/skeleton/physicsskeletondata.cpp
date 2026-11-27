// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::SkeletonData: builds the physics skeleton's part, joint and bone maps and volume transforms.

#include "physicsskeletondata.h"

#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Builds the skeleton data from the animation hierarchy and the physics parameters: the
         animation bone of each part, the part parents and joints, the children of each part, the
         volume/bone transforms of each part and the physics pose of the current animation pose.
  \param hir   The animation hierarchy of the skater.
  \param pp    The physics parameters (one bone per part, with its collision volume placement).
  \param pose  The animation pose to start the physics pose from.
*/
// 0x82DA8D30
#line 15
void SkeletonData::Init(const Anim::HierarchyData *hir, const Anim::PhysicsParamData_ *pp, const Anim::PoseBufferExt<rw::math::vpu::Matrix44Affine> &pose)
{
    mHir = hir;
    mPhysicsParams = pp;

    // No animation bone has a part until the parts below claim theirs.





    mNumAnimBones = hir->GetNbBones();

    for (int boneId = 0; boneId < mNumAnimBones; ++boneId)
    {
        mPartFromBoneId[boneId] = INVALID_PART_INDEX;
    }

    // Each part takes the physics bone of the same index and the animation bone of that name.
    for (SkeletonData::PartIndex partIdx = FIRST_PART_INDEX; partIdx != NUM_PART_INDEX; ++partIdx)
    {
        mBoneHandles[partIdx] = mPhysicsParams->GetBoneWithIndex(partIdx);
        XCORE_ASSERT(mBoneHandles[partIdx]);

        mBoneIds[partIdx] = hir->GetBone(mBoneHandles[partIdx]->mBoneName);
        mPartFromBoneId[mBoneIds[partIdx]] = partIdx;
        mParentPartIdx[partIdx] = INVALID_PART_INDEX;
    }

    // A part whose bone has a physics ancestor hangs from that ancestor's part by the next joint.
    int jointIdx = 0;
    for (SkeletonData::PartIndex partIdx = FIRST_PART_INDEX; partIdx != NUM_PART_INDEX; ++partIdx)
    {
        const int parentBoneId = pp->GetParentID(hir, mBoneIds[partIdx]);

        if (parentBoneId != INVALID_BONE)
        {
            mParentPartIdx[partIdx] = mPartFromBoneId[parentBoneId];
            mPartJointIdx[partIdx] = jointIdx;
            mJointChild[jointIdx] = partIdx;
            mJointParent[jointIdx] = mParentPartIdx[partIdx];
            ++jointIdx;
        }
    }

    for (SkeletonData::PartIndex partIdx = FIRST_PART_INDEX; partIdx != NUM_PART_INDEX; ++partIdx)
    {
        int numChildren = 0;
        for (SkeletonData::PartIndex childIdx = FIRST_PART_INDEX; childIdx != NUM_PART_INDEX; ++childIdx)
        {
            if (mParentPartIdx[childIdx] == partIdx)
            {
                XCORE_ASSERT(numChildren < PhysBoneChildren::MAX_NUM_CHILDREN);
                mChildren[partIdx].childrenPartIdx[numChildren++] = childIdx;
            }
        }
        mChildren[partIdx].numChildren = numChildren;
    }
    // The collision volume of each part sits at the physics bone's orientation and position in the bone's space.
    for (SkeletonData::PartIndex partIdx = FIRST_PART_INDEX; partIdx != NUM_PART_INDEX; ++partIdx)
    {
        const Anim::PhysicsParamBoneData_ *hBone = GetBone(partIdx);
        XCORE_ASSERT(hBone);

        mBoneToVolume[partIdx] = rw::math::vpu::Matrix44Affine(hBone->mOrientation, hBone->mPosition);
        mVolumeToBone[partIdx] = rw::math::vpu::Inverse(mBoneToVolume[partIdx]);
    }

    for (int boneId = 0; boneId < mNumAnimBones; ++boneId)
    {
        mParentIdFromBoneId[boneId] = hir->mParents[boneId];
    }

    for (SkeletonData::PartIndex partIdx = FIRST_PART_INDEX; partIdx != NUM_PART_INDEX; ++partIdx)
    {
        mPhysicsPoseBuffer[partIdx] = pose[GetBoneId(partIdx)];
    }
}

/**
  \brief Destroys the skeleton data (nothing to free).
*/
// 0x82D8C2D0
#line 96
SkeletonData::~SkeletonData()
{
}

/**
  \brief Steps a part index to the next part (up to NUM_PART_INDEX, the end of a loop over the parts).
  \param val  The part index to step.
  \return     The stepped part index.
*/
// 0x82D8C2D8
#line 102
SkeletonData::PartIndex &operator++(SkeletonData::PartIndex &val)
{
    int valInt = val;
    ++valInt;
    XCORE_ASSERT(valInt <= SkeletonData::NUM_PART_INDEX);
    val = static_cast<SkeletonData::PartIndex>(valInt);
    return val;
}

/**
  \brief Steps a part index to the previous part (down to INVALID_PART_INDEX, the end of a reverse loop).
  \param val  The part index to step.
  \return     The stepped part index.
*/
// 0x82D8C350
#line 112
SkeletonData::PartIndex &operator--(SkeletonData::PartIndex &val)
{
    int valInt = val;
    --valInt;
    XCORE_ASSERT(valInt >= SkeletonData::INVALID_PART_INDEX);
    val = static_cast<SkeletonData::PartIndex>(valInt);
    return val;
}

} // namespace Physics
} // namespace Sk8
