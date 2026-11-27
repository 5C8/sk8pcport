// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Physics skeleton bone, drive and joint settings.

#ifndef PHYSICS_SKELETON_PHYSICSSKELETONBONEDATA_H
#define PHYSICS_SKELETON_PHYSICSSKELETONBONEDATA_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Physics {

/// Per-bone settings of the physics skeleton: mass factors (normal and ragdoll), collision, root drive and the
/// bone's collision volume.
struct SkeletonBoneData
{
    float MassFactor;
    float RagdollMassFactor;
    bool HasCollision;
    bool UseRootDrive;
    unsigned int VolumeType;
    float VolumeScalar;
    unsigned int NumParents;

    // 0x82D8DBB8
    SkeletonBoneData()
    {
        Reset();
    }

    // 0x82D8B788
    void Reset()
    {
        MassFactor = 1.0f;
        HasCollision = false;
        RagdollMassFactor = 1.0f;
        UseRootDrive = false;
        VolumeScalar = 0.0f;
    }
};

/// Per-bone drive strengths of the physics skeleton (ragdoll and collision) and its collision priority.
struct SkeletonDriveData
{
    float RagdollDriveStrength;
    float RagdollDriveStrengthStart;
    float CollisionDriveStrength;
    float CollisionDriveStrengthRoot;
    bool CollisionCompliant;
    float CollisionPriority;

    // 0x82D8DBF0
    SkeletonDriveData()
    {
        Reset();
    }

    // 0x82D8B7C0
    void Reset()
    {
        RagdollDriveStrength = 0.0f;
        CollisionCompliant = false;
        RagdollDriveStrengthStart = 0.0f;
        CollisionDriveStrength = 0.0f;
        CollisionDriveStrengthRoot = 0.0f;
        CollisionPriority = 0.0f;
    }
};

/// Per-joint limits of the physics skeleton (swing and twist, animated and ragdoll), and the joint numbering.
struct SkeletonJointData
{
    enum JointIndex
    {
        JOINT_FIRST_PART_INDEX = 0,
        JOINT_NECK_NECK1 = 0,
        JOINT_SPINE3_NECK = 1,
        JOINT_LEFT_FOREARM_HAND = 2,
        JOINT_LEFT_ARM_FOREARM = 3,
        JOINT_LEFT_SHOULDER_ARM = 4,
        JOINT_SPINE3_LEFT_SHOULDER = 5,
        JOINT_RIGHT_FOREARM_HAND = 6,
        JOINT_RIGHT_ARM_FOREARM = 7,
        JOINT_RIGHT_SHOULDER_ARM = 8,
        JOINT_SPINE3_RIGHT_SHOULDER = 9,
        JOINT_SPINE2_SPINE3 = 10,
        JOINT_SPINE1_SPINE2 = 11,
        JOINT_SPINE_SPINE1 = 12,
        JOINT_HIPS_SPINE = 13,
        JOINT_LEFT_FOOT_TOE_BASE = 14,
        JOINT_LEFT_LEG_FOOT = 15,
        JOINT_LEFT_UPLEG_LEG = 16,
        JOINT_HIPS_LEFT_LEG = 17,
        JOINT_RIGHT_FOOT_TOE_BASE = 18,
        JOINT_RIGHT_LEG_FOOT = 19,
        JOINT_RIGHT_UPLEG_LEG = 20,
        JOINT_HIPS_RIGHT_LEG = 21,
        NUM_SKELETON_JOINTS = 22,
    };

    bool BallJoint;
    float SwingAngle;
    float TwistAngle;
    float SwingRagdoll;
    float TwistRagdoll;

    // 0x82D8DC28
    SkeletonJointData()
    {
        Reset();
    }

    // 0x82D8B7F8
    void Reset()
    {
        SwingAngle = 0.0f;
        BallJoint = true;
        TwistAngle = 0.0f;
        SwingRagdoll = 0.0f;
        TwistRagdoll = 0.0f;
    }
};

SkeletonJointData::JointIndex &operator++(SkeletonJointData::JointIndex &val);

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SKELETON_PHYSICSSKELETONBONEDATA_H
