// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::SkeletonDrives: the drives of the skater's ragdoll skeleton.

#ifndef PHYSICS_SKELETON_PHYSICSSKELETONDRIVES_H
#define PHYSICS_SKELETON_PHYSICSSKELETONDRIVES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physicsbonedrives.h"
#include "physicsskeletondata.h"

namespace Sk8 {

class Entity;
namespace Physics {

class Island;
class SkeletonBody;

} // namespace Physics

class SyncLog;

} // namespace Sk8

namespace rw {
namespace physics {

class Assembly;
class AssemblyDefinition;

} // namespace physics
} // namespace rw

namespace Sk8 {
namespace Physics {

/// Drives of the skater's ragdoll skeleton (6416 bytes): one BoneDrives for each of the 24 bones, set up by InitDrives from
/// the SkeletonData and stepped by Update and UpdateRagdoll (BoneDrives::UpdateDrives on the pose in volumeBuffer; the
/// ragdoll strength comes from the animation attributes), plus two "hook" drives on a small assembly that InitHooks creates
/// to hold the hips and the skateboard: the HookSet and HookGet functions move them and set the hard and soft angular and
/// linear hip strengths. Release removes the hook drives and assembly again; GetSyncLog logs the hooks and bone drives.
class SkeletonDrives
{
    Sk8::Entity *mOwner;
    Island &mIsland;
    SkeletonBody *mSkeletonBody;
    SkeletonData &mSkeletonData;
    float m_RagdollStr;
    rw::physics::Drive *mHookDrives[2];
    rw::physics::DriveFrames mHooksDFrames[2];
    rw::physics::DriveDynamics mHooksDDynamics[2];
    rw::physics::Assembly *mHooksAssembly;
    rw::physics::AssemblyDefinition *mHooksAssemblyDefinition;
    BoneDrives mBoneDrives[24];
    bool mIKActive[24];
SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)  // MOD(offboard): private access for the off-board drive update (no members added)
public:
    SkeletonDrives(Sk8::Entity *owner, SkeletonData &skeletonData, SkeletonBody *skeletonBody);

    ~SkeletonDrives();

    void Release();

    void UpdateRagdoll(rw::math::vpu::Matrix44Affine *volumeBuffer, float strength);

    void Update(rw::math::vpu::Matrix44Affine *volumeBuffer);

    void HookSetHipsTransform(const rw::math::vpu::Matrix44Affine &mtx);

    void HookSetSkateboardTransform(const rw::math::vpu::Matrix44Affine &mtx);

    void HookSetAngularHardHips(float str);

    void HookSetLinearHardHips(float str);

    void HookSetAngularSoftHips(float str);

    void HookSetLinearSoftHips(float str);

    rw::math::vpu::Matrix44Affine HookGetHipsTransform();

    rw::math::vpu::Matrix44Affine HookGetSkateboardTransform();

    void SetDriveFrames(SkeletonData::PartIndex, BoneDrives::DriveType, const rw::math::vpu::Matrix44Affine &, const rw::math::vpu::Matrix44Affine &);

    void GetSyncLog(Sk8::SyncLog &log) const;

private:
    void InitDrives();

    void InitHooks();

    void Init();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SKELETON_PHYSICSSKELETONDRIVES_H
