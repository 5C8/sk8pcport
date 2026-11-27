// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::BoneDrives: the drives that pull a skeleton bone towards its animated pose.

#include "physicsbonedrives.h"

#include "physicsskeletondata.h"
#include "debug/debugoverlay.h"
#include "physics/physicsisland.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/world.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "util/synclog.h"

/// The spring and the strength of a soft (ragdoll) angular drive at full strength.
static const float kSoftDisp = 3600.0f;
static const float kSoftStrength = 100.0f;
namespace Sk8 {
namespace Debug { typedef SingletonHolder<DebugOverlay, DynamicMemorySingletonTypeTraits<DebugOverlay> > TheDebugOverlay; }
namespace Physics {
/// The damping of a soft drive: below critical damping (2 * sqrt(spring) = 120) by 57.6.
#line 20
static const float kSoftDamping = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(kSoftDisp)) * 2.0f - 57.6f;

/// The "local" and "root" animation_drives collections (LOCAL and LOCAL_ROOT drives).
#define ANIMATION_DRIVES_COLLECTION_LOCAL 0x00132D1E84F0BC32ull
#define ANIMATION_DRIVES_COLLECTION_ROOT 0x550B23128E0C3838ull

/// The maximum displacement and strength of a hard drive in STRONG_ANIM_FOLLOW mode.
#define STRONG_ANIM_FOLLOW_DISPLACEMENT 10.0f

#line 29
static cVarBoolRef kRigidRagdoll("Physics_Debug", "kRigidRagdoll", "RigidRagDoll", false, NULL);

Attrib::Gen::animation_drives BoneDrives::mAnimDriveAttribs[2];

/**
  \brief Creates the drives unset: no rigid body, part or island, both drives inactive with zero
         strength, and loads the drive attributes.
*/
// 0x82D9DB78
#line 34
BoneDrives::BoneDrives()
    : mRigidBody(NULL)
    , mPartId(-1)
    , mIsland(NULL)
{
    InitAttribs();

    for (unsigned int driveType = LOCAL; driveType < MAX_BONE_DRIVES; ++driveType)
    {
        mActive[driveType] = false;
        mParentRigidBodies[driveType] = NULL;
        mDrive[driveType] = NULL;
        mDriveFlags = NORMAL_ANIM_FOLLOW;
        mDriveStrength[driveType] = 0.0f;
    }
}

/**
  \brief Removes both drives from the simulation.
*/
// 0x82D93B10
#line 52
BoneDrives::~BoneDrives()
{
    for (int driveType = LOCAL; driveType < MAX_BONE_DRIVES; ++driveType)
    {
        RemoveDrive(static_cast<BoneDrives::DriveType>(driveType));
    }
}

/**
  \brief Points the drive attributes at the "local" and "root" animation_drives collections.
*/
// 0x82D93BC8
#line 61
void BoneDrives::InitAttribs()
{
    mAnimDriveAttribs[LOCAL].Change(ANIMATION_DRIVES_COLLECTION_LOCAL);
    mAnimDriveAttribs[LOCAL_ROOT].Change(ANIMATION_DRIVES_COLLECTION_ROOT);
}

/**
  \brief Moves the active drives' frames to the animated pose and re-enables them with the given
         strengths (the skateboard root part has no drives).
  \param posebuffer     The animated transforms of the parts.
  \param invPoseBuffer  Their inverses.
  \param localStrength  The strength of the LOCAL drive.
  \param rootStrength   The strength of the LOCAL_ROOT drive.
*/
// 0x82DA64B0
#line 68
void BoneDrives::UpdateDrives(rw::math::vpu::Matrix44Affine *posebuffer, rw::math::vpu::Matrix44Affine *invPoseBuffer, float localStrength, float rootStrength)
{
    if (mPartId != SkeletonData::PART_SKATEBOARD_ROOT)
    {
        const rw::math::vpu::Matrix44Affine childMtx = posebuffer[mPartId];
        const rw::math::vpu::Matrix44Affine invChildMtx = invPoseBuffer[mPartId];

        mDriveStrength[LOCAL] = localStrength;
        mDriveStrength[LOCAL_ROOT] = rootStrength;

        if (mActive[LOCAL])
        {
            const rw::math::vpu::Matrix44Affine invParent = invPoseBuffer[mDriveParentId[LOCAL]];
            SetDriveFrames(LOCAL, childMtx, invChildMtx, invParent);
            EnableDrive(LOCAL, localStrength);
        }

        if (mActive[LOCAL_ROOT])
        {
            const rw::math::vpu::Matrix44Affine invParent = invPoseBuffer[mDriveParentId[LOCAL_ROOT]];
            SetDriveFrames(LOCAL_ROOT, childMtx, invChildMtx, invParent);
            EnableDrive(LOCAL_ROOT, rootStrength);
        }
    }
}

/**
  \brief Sets a drive's dynamics for the current DriveFlags mode.
  \param driveType  The drive.
  \param strength   The strength (used by the ragdoll modes).
*/
// 0x82D9DC80
#line 95
void BoneDrives::EnableDrive(BoneDrives::DriveType driveType, float strength)
{
    switch (mDriveFlags)
    {
        case NORMAL_ANIM_FOLLOW:
            EnableDrive_NormalAnimFollow(driveType);
            break;

        case STRONG_ANIM_FOLLOW:
            EnableDrive_StrongAnimFollow(driveType);
            break;

        case ANGULAR_ANIM_FOLLOW:
            EnableDrive_AngularAnimFollow(driveType, strength);
            break;

        case PARTIAL_RAGDOLL:
            EnableDrive_PartialRagdoll(driveType, strength);
            break;

        case FULL_RAGDOLL:
            EnableDrive_FullRagdoll(driveType, strength);
            break;
    }
}

/**
  \brief Hard angular and linear drives with the attributes' displacements and strengths.
  \param driveType  The drive.
*/
// 0x82D93C90
#line 124
void BoneDrives::EnableDrive_NormalAnimFollow(BoneDrives::DriveType driveType)
{
    const Attrib::Gen::animation_drives &attribs = mAnimDriveAttribs[driveType];
    const float angularDisp = attribs.AngularDispMin();
    const float angularStrength = attribs.AngularStrMin();
    const float linearDisp = attribs.LinearDispMin();
    const float linearStrength = attribs.LinearStrMin();

    mDDynamics[driveType].AngularParams().SetHard(angularDisp, 0.0f, angularStrength);
    mDDynamics[driveType].LinearParams().SetHard(linearDisp, 0.0f, linearStrength);
}

/**
  \brief Hard angular and linear drives with a fixed large displacement and strength.
  \param driveType  The drive.
*/
// 0x82D93D18
#line 140
void BoneDrives::EnableDrive_StrongAnimFollow(BoneDrives::DriveType driveType)
{
    mDDynamics[driveType].AngularParams().SetHard(STRONG_ANIM_FOLLOW_DISPLACEMENT, 0.0f, STRONG_ANIM_FOLLOW_DISPLACEMENT);
    mDDynamics[driveType].LinearParams().SetHard(STRONG_ANIM_FOLLOW_DISPLACEMENT, 0.0f, STRONG_ANIM_FOLLOW_DISPLACEMENT);
}

/**
  \brief A hard angular drive with the attributes' displacement and strength; the linear drive does nothing.
  \param driveType  The drive.
  \param strength   Unused.
*/
// 0x82D93D78
#line 149
void BoneDrives::EnableDrive_AngularAnimFollow(BoneDrives::DriveType driveType, float strength)
{
    const Attrib::Gen::animation_drives &attribs = mAnimDriveAttribs[driveType];

    mDDynamics[driveType].AngularParams().SetHard(attribs.AngularDispMin(), 0.0f, attribs.AngularStrMin());
    mDDynamics[driveType].LinearParams().SetHard(0.0f, 0.0f, 0.0f);
}

/**
  \brief A soft angular drive scaled by the strength; the linear drive is a soft drive that does nothing.
  \param driveType  The drive.
  \param strength   The strength (0 to 1).
*/
// 0x82D93DF0
#line 162
void BoneDrives::EnableDrive_PartialRagdoll(BoneDrives::DriveType driveType, float strength)
{
    mDDynamics[driveType].AngularParams().SetSoft(strength * kSoftDisp, kSoftDamping, strength * kSoftStrength);
    mDDynamics[driveType].LinearParams().SetSoft(0.0f, 0.0f, 0.0f);
}

/**
  \brief With kRigidRagdoll, a hard angular drive from the attributes (the linear drive is left as
         it is); otherwise a soft angular drive scaled by the strength, and above half strength a
         soft linear drive too.
  \param driveType  The drive.
  \param strength   The strength (0 to 1).
*/
// 0x82D93E70
#line 171
void BoneDrives::EnableDrive_FullRagdoll(BoneDrives::DriveType driveType, float strength)
{
    if (kRigidRagdoll)
    {
        const Attrib::Gen::animation_drives &attribs = mAnimDriveAttribs[driveType];
        mDDynamics[driveType].AngularParams().SetHard(attribs.AngularDispMin(), 0.0f, attribs.AngularStrMin());
    }
    else
    {
        mDDynamics[driveType].AngularParams().SetSoft(strength * kSoftDisp, kSoftDamping, strength * kSoftStrength);

        if (strength > 0.5f)
        {
            mDDynamics[driveType].LinearParams().SetSoft(strength * 1800.0f, kSoftDamping, strength * kSoftStrength);
        }
        else
        {
            mDDynamics[driveType].LinearParams().SetSoft(0.0f, 0.0f, 0.0f);
        }
    }
}

/**
  \brief Deactivates a drive and sets its dynamics to hard drives that do nothing.
  \param type  The drive.
*/
// 0x82D93FA8
#line 202
void BoneDrives::DisableDrive(BoneDrives::DriveType type)
{
    mActive[type] = false;
    mDDynamics[type].AngularParams().SetHard(0.0f, 0.0f, 0.0f);
    mDDynamics[type].LinearParams().SetHard(0.0f, 0.0f, 0.0f);
}

/**
  \brief Activates a drive between a part and its parent: its frames from the child bone's
         position in both bodies' spaces, and its dynamics at full strength.
  \param island         The island that simulates the drive.
  \param sd             The skeleton data.
  \param driveType      The drive.
  \param driveFlags     The DriveFlags mode.
  \param driveParentId  The parent part.
  \param partId         The child part.
  \param parentMtx      The parent body's transform.
  \param childMtx       The child body's transform.
*/
// 0x82D9DEA8
#line 219
void BoneDrives::SetUpDrive(Island *island, SkeletonData *sd, BoneDrives::DriveType driveType, unsigned int driveFlags, int driveParentId, int partId, const rw::math::vpu::Matrix44Affine &parentMtx, const rw::math::vpu::Matrix44Affine &childMtx)
{
    mIsland = island;
    mSkeletonData = sd;
    mPartId = partId;
    mDriveParentId[driveType] = driveParentId;
    mActive[driveType] = true;
    mDriveFlags = driveFlags;

    const rw::math::vpu::Matrix44Affine invChildMtx = rw::math::vpu::Inverse(childMtx);
    const rw::math::vpu::Matrix44Affine invParent = rw::math::vpu::Inverse(parentMtx);

    SetDriveFrames(driveType, childMtx, invChildMtx, invParent);
    EnableDrive(driveType, 1.0f);
}

/**
  \brief Adds a drive between a parent rigid body and this bone's rigid body to the simulation
         (replacing the drive there was).
  \param driveType        The drive.
  \param parentRigidBody  The parent's rigid body.
*/
// 0x82D94010
#line 264
void BoneDrives::CreateDrive(BoneDrives::DriveType driveType, rw::physics::RigidBody *parentRigidBody)
{
    XCORE_ASSERT(mIsland);

    // A drive already in the simulation is replaced.
    if (mDrive[driveType] != NULL)
    {
        RemoveDrive(driveType);
    }

    // The drive's child end is this bone's rigid body.
    XCORE_ASSERT(mRigidBody);
    mParentRigidBodies[driveType] = parentRigidBody;
    mDrive[driveType] = mIsland->GetRWPhysicsWorld()->Simulation().AddDrive(parentRigidBody, mRigidBody, &mDFrames[driveType], &mDDynamics[driveType]);
}

/**
  \brief Removes a drive from the simulation and deactivates it.
  \param driveType  The drive.
*/
// 0x82D8D068
#line 286
void BoneDrives::RemoveDrive(BoneDrives::DriveType driveType)
{
    if (mDrive[driveType] != NULL)
    {
        XCORE_ASSERT(mIsland);
        mIsland->GetRWPhysicsWorld()->Simulation().RemoveDrive(mDrive[driveType]);
    }

    mDrive[driveType] = NULL;
    mParentRigidBodies[driveType] = NULL;
    mActive[driveType] = false;
}

/**
  \brief Draws both drives' state (active, mode, strength) as shadowed text.
  \param x  The text position.
  \param y  The text position.
*/
// 0x82D9DF68
#line 302
void BoneDrives::DebugDisplay(int x, int y)
{
    Debug::TheDebugOverlay::Get().DrawText2D(x + 1, y + 1, xcore::tRGBA::kBlack, true,
                                             "LOCAL: active(%d) flag(%d) str(%f)|| ROOT: active(%d) flag(%d) str(%f)",
                                             mActive[LOCAL], mDriveFlags, mDriveStrength[LOCAL],
                                             mActive[LOCAL_ROOT], mDriveFlags, mDriveStrength[LOCAL_ROOT]);
    Debug::TheDebugOverlay::Get().DrawText2D(x, y, xcore::tRGBA::kGreen, true,
                                             "LOCAL: active(%d) flag(%d) str(%f)|| ROOT: active(%d) flag(%d) str(%f)",
                                             mActive[LOCAL], mDriveFlags, mDriveStrength[LOCAL],
                                             mActive[LOCAL_ROOT], mDriveFlags, mDriveStrength[LOCAL_ROOT]);
}

/// Logs a value: its bytes into the checksum and a value token with the given name.
#define BONEDRIVES_SYNC_NAMED(name, value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, name, value))

/**
  \brief Logs the drives for network synchronization checks: the part, and for each drive in use
         its frames, parent part, active flag and mode.
  \param log  The sync log.
*/
// 0x82D9E0D8
#line 328
void BoneDrives::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "BoneDrive", TableSyncToken::PUSH));

    BONEDRIVES_SYNC_NAMED("mPartId", mPartId);

    for (unsigned int driveType = LOCAL; driveType < MAX_BONE_DRIVES; ++driveType)
    {
        const bool usingDrive = mDrive[driveType] != NULL;
        BONEDRIVES_SYNC_NAMED("UsingDrive", usingDrive);

        if (usingDrive)
        {
            const rw::physics::DriveFrames &frames = mDFrames[driveType];
            BONEDRIVES_SYNC_NAMED("Frame::ChildPos", frames.GetChildPosition());
            BONEDRIVES_SYNC_NAMED("Frame::ChildRot", frames.GetChildOrientation());
            BONEDRIVES_SYNC_NAMED("Frame::ParentPos", frames.GetParentPosition());
            BONEDRIVES_SYNC_NAMED("Frame::Parent", frames.GetParentOrientation());
            BONEDRIVES_SYNC_NAMED("mDriveParentId", mDriveParentId[driveType]);
            BONEDRIVES_SYNC_NAMED("mActive", mActive[driveType]);
            BONEDRIVES_SYNC_NAMED("mDriveFlags", mDriveFlags);
        }
    }

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef BONEDRIVES_SYNC_NAMED

} // namespace Physics
} // namespace Sk8
