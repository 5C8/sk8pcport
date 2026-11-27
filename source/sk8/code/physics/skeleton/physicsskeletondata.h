// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::SkeletonData: the physics parts of the skater skeleton and their bones, parents, joints and volumes.

#ifndef PHYSICS_SKELETON_PHYSICSSKELETONDATA_H
#define PHYSICS_SKELETON_PHYSICSSKELETONDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physicsskeletonbonedata.h"
#include "anim/posebufferext.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/impl/assert.h"

namespace Anim {

struct HierarchyData;
struct PhysicsParamBoneData_;
struct PhysicsParamData_;

} // namespace Anim

namespace Sk8 {
namespace Physics {

/// An animation bone id that names no bone (-1 in the binary's compares; the original definition
/// is not in the PDB).
enum { INVALID_BONE = -1 };

/**
  \brief The fixed data of the physics skeleton: the 24 physics parts of the skater (the
         skateboard root and 23 body bones), each with its animation bone, parent part, joint,
         collision volume transforms and physics parameters, and the maps between parts, joints
         and animation bones. Init builds it from the animation hierarchy and the physics
         parameter data.
*/
class SkeletonData
{
public:
    enum PartIndex
    {
        INVALID_PART_INDEX = -1,
        FIRST_PART_INDEX = 0,
        PART_SKATEBOARD_ROOT = 0,
        PART_NECK1 = 1,
        PART_LOOPSTART = 1,
        PART_NECK = 2,
        PART_LEFTHAND = 3,
        PART_LEFTFOREARM = 4,
        PART_LEFTARM = 5,
        PART_LEFTSHOULDER = 6,
        PART_RIGHTHAND = 7,
        PART_RIGHTFOREARM = 8,
        PART_RIGHTARM = 9,
        PART_RIGHTSHOULDER = 10,
        PART_SPINE3 = 11,
        PART_SPINE2 = 12,
        PART_SPINE1 = 13,
        PART_SPINE = 14,
        PART_LEFTTOEBASE = 15,
        PART_LEFTFOOT = 16,
        PART_LEFTLEG = 17,
        PART_LEFTUPLEG = 18,
        PART_RIGHTTOEBASE = 19,
        PART_RIGHTFOOT = 20,
        PART_RIGHTLEG = 21,
        PART_RIGHTUPLEG = 22,
        PART_HIPS = 23,
        LAST_PART_INDEX = 23,
        NUM_PART_INDEX = 24,
        NUM_PHYSICS_BONES = 24,
    };

    enum
    {
        MAX_NUM_ANIM_BONES = 100,
    };

    /// The child parts of a part (at most three: the spine's top has the neck and both shoulders).
    struct PhysBoneChildren
    {
        enum
        {
            MAX_NUM_CHILDREN = 3,
        };

        int numChildren;
        int childrenPartIdx[MAX_NUM_CHILDREN];
    };

private:
    const Anim::PhysicsParamData_ *mPhysicsParams;
    const Anim::HierarchyData *mHir;
    const Anim::PhysicsParamBoneData_ *mBoneHandles[NUM_PART_INDEX];
    rw::math::vpu::Matrix44Affine mPhysicsPoseBuffer[NUM_PART_INDEX];
    rw::math::vpu::Matrix44Affine mVolumeToBone[NUM_PART_INDEX];
    rw::math::vpu::Matrix44Affine mBoneToVolume[NUM_PART_INDEX];
    int mBoneIds[NUM_PART_INDEX];
    SkeletonData::PartIndex mParentPartIdx[NUM_PART_INDEX];
    int mPartJointIdx[NUM_PART_INDEX];
    SkeletonData::PartIndex mRootPartIdx[2];
    SkeletonData::PhysBoneChildren mChildren[NUM_PART_INDEX];
    SkeletonData::PartIndex mPartFromBoneId[MAX_NUM_ANIM_BONES];
    int mParentIdFromBoneId[MAX_NUM_ANIM_BONES];
    int mNumAnimBones;
    SkeletonData::PartIndex mJointChild[SkeletonJointData::NUM_SKELETON_JOINTS];
    SkeletonData::PartIndex mJointParent[SkeletonJointData::NUM_SKELETON_JOINTS];

public:
    // 0x82D8E120
    SkeletonData()
    {
    }

    ~SkeletonData();

    void Init(const Anim::HierarchyData *hir, const Anim::PhysicsParamData_ *pp, const Anim::PoseBufferExt<rw::math::vpu::Matrix44Affine> &pose);

    // The members asserting a valid part are defined below the class, on the lines of the
    // original header.
    int GetBoneId(SkeletonData::PartIndex partIndex) const;

    int GetParentBoneId(SkeletonData::PartIndex partIndex) const;

    int GetParentBoneIdFromChildBoneId(int) const;

    rw::math::vpu::Matrix44Affine &GetVolumeToBoneTransform(SkeletonData::PartIndex partIndex);

    rw::math::vpu::Matrix44Affine &GetBoneToVolumeTransform(SkeletonData::PartIndex partIndex);

    SkeletonData::PartIndex GetParentPartIndex(SkeletonData::PartIndex partIndex) const;

    int GetJointIndex(SkeletonData::PartIndex partIndex) const;

    const SkeletonData::PhysBoneChildren &GetChildren(SkeletonData::PartIndex) const;

    SkeletonData::PartIndex GetPartFromBoneId(int boneId) const;

    int GetNumAnimBones() const;

    const Anim::PhysicsParamBoneData_ *GetBone(SkeletonData::PartIndex partIndex) const;

    const Anim::PhysicsParamBoneData_ *GetParentBone(SkeletonData::PartIndex partIndex) const;

    const Anim::PhysicsParamBoneData_ *GetBoneFromBoneId(unsigned int) const;

    int GetBoneIdFromBone(const Anim::PhysicsParamBoneData_ *&) const;

    const Anim::PhysicsParamData_ *GetPhysicsParams();

    // 0x82D8B9E0
    const Anim::HierarchyData *GetHierarchy()
    {
        return mHir;
    }

    // 0x82D8B9F0
    SkeletonData::PartIndex GetParentPartFromJoint(SkeletonJointData::JointIndex index) const
    {
        return mJointParent[index];
    }

    // 0x82D8BA08
    SkeletonData::PartIndex GetChildPartFromJoint(SkeletonJointData::JointIndex index) const
    {
        return mJointChild[index];
    }

    // 0x82D8BA20
    rw::math::vpu::Matrix44Affine *GetPhysicsPoseBuffer()
    {
        return mPhysicsPoseBuffer;
    }

    // (#line: on the line of the original header; the assert reports it.)
    // 0x82D8BA30
#line 117
    static SkeletonData::PartIndex PartIndexFromInt(int idx)
    {
        XCORE_ASSERT((idx>=FIRST_PART_INDEX) && (idx<=LAST_PART_INDEX));
        return static_cast<SkeletonData::PartIndex>(idx);
    }
};

SkeletonData::PartIndex &operator++(SkeletonData::PartIndex &val);

SkeletonData::PartIndex &operator--(SkeletonData::PartIndex &val);

// The inline members that assert a valid part (#line: on the lines of the original header, which
// defined them here, below the class; the asserts report them).

/// The animation bone id of a part.
#line 154
// 0x82D8BAA0
inline int SkeletonData::GetBoneId(SkeletonData::PartIndex partIndex) const
{
    XCORE_ASSERT(partIndex != SkeletonData::INVALID_PART_INDEX);
    return mBoneIds[partIndex];
}
// 0x82D8BB20
inline int SkeletonData::GetParentBoneId(SkeletonData::PartIndex partIndex) const
{
    XCORE_ASSERT(partIndex != SkeletonData::INVALID_PART_INDEX);
    const SkeletonData::PartIndex parentPartIndex = mParentPartIdx[partIndex];
    if (parentPartIndex == SkeletonData::INVALID_PART_INDEX)
    {
        // A root part has no parent bone.
        return INVALID_BONE;
    }
    return mBoneIds[parentPartIndex];
}

/**
  \brief The transforms between a part's collision volume and its animation bone, for reading
         and changing.
  \param partIndex  A valid part.
  \return           GetVolumeToBoneTransform: from the volume's space to the bone's;
                    GetBoneToVolumeTransform: the inverse.
*/

// 0x82D8BBC0
inline rw::math::vpu::Matrix44Affine &SkeletonData::GetVolumeToBoneTransform(SkeletonData::PartIndex partIndex)
{
    XCORE_ASSERT(partIndex != SkeletonData::INVALID_PART_INDEX);
    return mVolumeToBone[partIndex];
}
// 0x82D8BC40
inline rw::math::vpu::Matrix44Affine &SkeletonData::GetBoneToVolumeTransform(SkeletonData::PartIndex partIndex)
{
    XCORE_ASSERT(partIndex != SkeletonData::INVALID_PART_INDEX);
    return mBoneToVolume[partIndex];
}

// 0x82D8BCC0
inline SkeletonData::PartIndex SkeletonData::GetParentPartIndex(SkeletonData::PartIndex partIndex) const
{
    XCORE_ASSERT(partIndex != SkeletonData::INVALID_PART_INDEX);
    return mParentPartIdx[partIndex];
}
// 0x82D8BD40
inline int SkeletonData::GetJointIndex(SkeletonData::PartIndex partIndex) const
{
    XCORE_ASSERT(partIndex != SkeletonData::INVALID_PART_INDEX);
    return mPartJointIdx[partIndex];
}

/**
  \brief The physics part of an animation bone (mPartFromBoneId, filled by Init).
  \param boneId  An animation bone id, below the number of animation bones.
*/

// 0x82D8BDC0
inline SkeletonData::PartIndex SkeletonData::GetPartFromBoneId(int boneId) const
{
    XCORE_ASSERT(boneId<mNumAnimBones);
    XCORE_ASSERT(boneId != INVALID_BONE);
    return mPartFromBoneId[boneId];
}
// 0x82D8BE58
inline const Anim::PhysicsParamBoneData_ *SkeletonData::GetBone(SkeletonData::PartIndex partIndex) const
{
    XCORE_ASSERT(partIndex != SkeletonData::INVALID_PART_INDEX);
    return mBoneHandles[partIndex];
}

// 0x82D8BED8
inline const Anim::PhysicsParamBoneData_ *SkeletonData::GetParentBone(SkeletonData::PartIndex partIndex) const
{
    XCORE_ASSERT(partIndex != SkeletonData::INVALID_PART_INDEX);
    XCORE_ASSERT(mParentPartIdx[partIndex] != SkeletonData::INVALID_PART_INDEX);
    return mBoneHandles[mParentPartIdx[partIndex]];
}

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SKELETON_PHYSICSSKELETONDATA_H
