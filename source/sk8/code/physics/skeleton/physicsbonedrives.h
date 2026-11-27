// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The drives that pull one skeleton bone's rigid body towards its animated pose (local and root drives).

#ifndef PHYSICS_SKELETON_PHYSICSBONEDRIVES_H
#define PHYSICS_SKELETON_PHYSICSBONEDRIVES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/animation_drives.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"
#include "rw/physics/drivedynamics.h"
#include "rw/physics/driveframes.h"

namespace Sk8 {
namespace Physics {

class Island;
class SkeletonData;

} // namespace Physics

class SyncLog;

} // namespace Sk8

namespace rw {
namespace math {
namespace vpu {

class Vector3;

} // namespace vpu
} // namespace math

namespace physics {

class Drive;
class RigidBody;

} // namespace physics
} // namespace rw

namespace Sk8 {
namespace Physics {

/// One bone's drives: a drive to its parent bone (LOCAL) and one to the root (LOCAL_ROOT), their frames
/// and dynamics (strength from the animation_drives attributes per DriveFlags mode), the rigid bodies
/// they join and the island that simulates them.
class BoneDrives
{
public:
    enum DriveFlags
    {
        NORMAL_ANIM_FOLLOW = 0,
        STRONG_ANIM_FOLLOW = 1,
        ANGULAR_ANIM_FOLLOW = 2,
        PARTIAL_RAGDOLL = 3,
        FULL_RAGDOLL = 4,
    };

    enum DriveType
    {
        LOCAL = 0,
        LOCAL_ROOT = 1,
        MAX_BONE_DRIVES = 2,
    };

private:
    static Attrib::Gen::animation_drives mAnimDriveAttribs[2];
    rw::physics::DriveFrames mDFrames[2];
    rw::physics::DriveDynamics mDDynamics[2];
    int mDriveParentId[2];
    bool mActive[2];
    unsigned int mDriveFlags;
    float mDriveStrength[2];
    rw::physics::RigidBody *mRigidBody;
    rw::physics::RigidBody *mParentRigidBodies[2];
    rw::physics::Drive *mDrive[2];
    SkeletonData *mSkeletonData;
    int mPartId;
    BoneDrives *mParent;
    Island *mIsland;

public:
    BoneDrives();

    ~BoneDrives();

    // 0x82D8C3F8
    void SetDriveFlags(unsigned int driveFlags)
    {
        mDriveFlags = driveFlags;
    }

    void EnableDrive(BoneDrives::DriveType driveType, float strength);

    void EnableDrive_NormalAnimFollow(BoneDrives::DriveType driveType);

    void EnableDrive_StrongAnimFollow(BoneDrives::DriveType driveType);

    void EnableDrive_AngularAnimFollow(BoneDrives::DriveType driveType, float strength);

    void EnableDrive_PartialRagdoll(BoneDrives::DriveType driveType, float strength);

    void EnableDrive_FullRagdoll(BoneDrives::DriveType driveType, float strength);

    void DisableDrive(BoneDrives::DriveType type);

    bool IsEnabled(BoneDrives::DriveType);

    void SetUpDrive(Island *island, SkeletonData *sd, BoneDrives::DriveType driveType, unsigned int driveFlags, int driveParentId, int partId, const rw::math::vpu::Matrix44Affine &parentMtx, const rw::math::vpu::Matrix44Affine &childMtx);

    // 0x82D8C408
    void SetRigidBody(rw::physics::RigidBody *rigidBody, Island *island)
    {
        mRigidBody = rigidBody;
        mIsland = island;
    }

    void CreateDrive(BoneDrives::DriveType driveType, rw::physics::RigidBody *parentRigidBody);

    void RemoveDrive(BoneDrives::DriveType driveType);

    void UpdateDrives(rw::math::vpu::Matrix44Affine *posebuffer, rw::math::vpu::Matrix44Affine *invPoseBuffer, float localStrength, float rootStrength);

    static void InitAttribs();

    /**
      \brief Sets a drive's frames: the child bone's position (without rotation) in the child's and in
             the parent's body space.
      \param driveType     The drive.
      \param childMtx      The child bone's transform.
      \param invChildMtx   The inverse of the child body's transform.
      \param invParentMtx  The inverse of the parent body's transform.
    */
    // 0x82D95988
    void SetDriveFrames(BoneDrives::DriveType driveType, const rw::math::vpu::Matrix44Affine &childMtx, const rw::math::vpu::Matrix44Affine &invChildMtx, const rw::math::vpu::Matrix44Affine &invParentMtx)
    {
        const rw::math::vpu::Matrix44Affine driveMtx = rw::math::vpu::Matrix44AffineFromTranslation(childMtx.wAxis);
        const rw::math::vpu::Matrix44Affine childFrame = rw::math::vpu::Mult(driveMtx, invChildMtx);
        const rw::math::vpu::Matrix44Affine parentFrame = rw::math::vpu::Mult(driveMtx, invParentMtx);
        mDFrames[driveType].SetChildFrame(childFrame);
        mDFrames[driveType].SetParentFrame(parentFrame);
    }

    void DebugDisplay(int x, int y);

    void GetSyncLog(Sk8::SyncLog &log) const;
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SKELETON_PHYSICSBONEDRIVES_H
