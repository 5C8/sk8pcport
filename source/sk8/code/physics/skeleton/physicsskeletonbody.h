// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SkeletonBody: the skater's physics skeleton (parts, joints, drives, collision setups).

#ifndef PHYSICS_SKELETON_PHYSICSSKELETONBODY_H
#define PHYSICS_SKELETON_PHYSICSSKELETONBODY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physicsskeletondata.h"
#include "physicsskeletonbonedata.h"
#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xvector.h"
#include "EASTL/map.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xless.h"
#include "assman/assetid.h"
#include "pegasus/pegasus.h"
#include "rw/core/resource/resourcetarget.h"
#include "scaffold/util/StringPool.h"
#include "pegasus/raindata.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/containers/xstring.h"
#include "recipes/hat_types.h"
#include "recipes/recipedefs.h"
#include "generated/attribsys/classes/physics_animation.h"
#include "generated/attribsys/classes/physics_hat.h"
#include "generated/attribsys/classes/physics_skeleton.h"
#include "generated/attribsys/classes/physics_skeleton_bones.h"
#include "generated/attribsys/classes/physics_skeleton_drives.h"
#include "generated/attribsys/classes/physics_skeleton_joints.h"
#include "physics/physicsbody.h"
#include "interfaces/icommandreceiver.h"
#include "physics/physicsutility.h"
#include "rw/collision/simplemappedarray.h"
#include "rw/physics/assembly.h"
#include "util/Inventory.h"

namespace Sk8 {

class Command;
class Entity;
namespace Physics {

class SkeletonCollision;
class SkeletonState;

} // namespace Physics

class SyncLog;

} // namespace Sk8

namespace rw {
namespace collision {

class Volume;

} // namespace collision

namespace physics {

class Part;
class RigidBody;

} // namespace physics
} // namespace rw

namespace Sk8 {
namespace Physics {

/// The skater's physics skeleton: one rigid body part per bone (24) in an assembly, their collision volumes,
/// joints, drives and masses for the animated and the ragdoll setups, and the optional hat.
class SkeletonBody : public Body, private Sk8::ICommandReceiver
{
public:
    enum
    {
        AGGREGATE_HAT = 0,
        AGGREGATE_HEAD = 1,
        NUM_HAT_HEAD_VOLUMES = 2,
    };

private: SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)  // MOD(offboard): private access for the mod (no members added)
    Attrib::Gen::physics_skeleton mAttribs;
    Attrib::Gen::physics_skeleton_bones mBoneAttribs;
    Attrib::Gen::physics_skeleton_drives mDriveAttribs;
    Attrib::Gen::physics_skeleton_joints mJointAttribs;
    Attrib::Gen::physics_animation mPhysicsAnimAttribs;
    Attrib::Gen::physics_hat mAttrib_myHat;
    Schema::eHatType mHatType;
    rw::collision::SimpleMappedArray *mHatAggregate;
    bool mHatPresent;
    bool mLastEnableHatCollision;
    SkeletonCollision *mSkeletonCollision;
    SkeletonState &mSkeletonState;
    SkeletonData &mSkeletonData;
    SkeletonBoneData mSkeletonBoneData[24];
    SkeletonDriveData mSkeletonDriveData[24];
    SkeletonJointData mSkeletonJointData[22];
    float mInverseMassAnimated[24];
    float mInverseMassRagdoll[24];
    rw::math::vpu::Vector3 mInverseInertiaAnimated[24];
    rw::math::vpu::Vector3 mInverseInertiaRagdoll[24];
    bool mInitialised;
    const Sk8::Entity *mOwner;
    Sk8::Inventory::Ref<rw::BitTable> mCullingTableNormal;
    Sk8::Inventory::Ref<rw::BitTable> mCullingTableRagDoll;
    rw::physics::Material mMaterialNormal;
    rw::physics::Material mMaterialRagdoll;
    rw::physics::Material mMaterialRagdollHead;
    int mSkateboardPart;
    rw::collision::Volume *mVolumes[24];
    PhysicsUtility::PhysicsDebugObject mDebugObjects[24];
    PhysicsUtility::PhysicsDebugObject mDebugHat;
    float mMaxPhysTwist[22];
    float mMaxPhysSwing[22];
    bool mIsRagDoll;
    bool mCollideWithWorldOnly;

public:
    SkeletonBody(Sk8::Entity *pOwner, SkeletonData &skeletonData, SkeletonState &skeletonState, Schema::eHatType hatType);

    virtual ~SkeletonBody();

    // 0x82DA4B70
    virtual void Update(float dt)
    {
    }

    bool IsBadData();

    void UpdatePostPhysics(float time, const rw::math::vpu::Vector3 &groundPos, const rw::math::vpu::Vector3 &groundNormal, const rw::math::vpu::Vector3 &systemVelocity, bool isDangerZone, bool isAISkater);

    void UpdateRenderObjects();

    // 0x82D096D0
    rw::physics::Part &GetPart(SkeletonData::PartIndex partIdx)
    {
#line 56
        XCORE_ASSERT((partIdx >= 0)&&(partIdx < SkeletonData::NUM_PHYSICS_BONES));
        return GetAssembly()->Part(partIdx);
    }

    void SetUpRagdoll();

    void SetUpNormal();

    void CollideWithWorldOnly();

    void CollideNormally();

    void TeleportReset();

    void SetUpNoCollision();

    void SetUpFullCollision();

    void SetUpNormalCollision(SkeletonData::PartIndex partIndex);

    void SetUpNormalCollision();

    // 0x82D8C288
    rw::collision::Volume *GetVolume(SkeletonData::PartIndex index)
    {
        return mVolumes[index];
    }

    rw::math::vpu::Vector3 GetPartAngularVelocity(SkeletonData::PartIndex index);

    // 0x82D8F108
    rw::math::vpu::Vector3 GetPartVelocity(SkeletonData::PartIndex index)
    {
        return GetAssembly()->Part(index).GetBody()->GetVelocity();
    }

    // 0x82D8F190
    void SetPartVelocity(SkeletonData::PartIndex index, const rw::math::vpu::Vector3 &vel)
    {
        GetAssembly()->Part(index).GetBody()->SetVelocity(vel);
    }

    void ScaleVelocityAlongVector(const rw::math::vpu::Vector3 &dir, float scalarLower, float scalarUpper);

    void ClampVelocityMagnitude(rw::math::vpu::VecFloat maxMagnitude);

    void SetSkateboardTransform(const rw::math::vpu::Matrix44Affine &mtx);

    void EnableCollision(SkeletonData::PartIndex index);

    void DisableCollision(SkeletonData::PartIndex index);

    void DisableCollisionWithWorld(SkeletonData::PartIndex index);

    // 0x82D8C2A0
    SkeletonCollision &GetCollisionInfo()
    {
        return *mSkeletonCollision;
    }

    void AddDisplacement(rw::math::vpu::Vector3 displacement);

    void ApplyDisplacementToPart(SkeletonData::PartIndex partIndex, rw::math::vpu::Vector3 displacement);

    SkeletonBoneData &GetBoneData(int);

    // 0x82D8C2B0
    SkeletonDriveData &GetDriveData(int index)
    {
        return mSkeletonDriveData[index];
    }

    void DebugDraw();

    void DebugAnimationCheck();

    void GetSyncLog(Sk8::SyncLog &log) const;

private:
    virtual void OnCommand(const Sk8::Command &command);

    virtual unsigned int GetReceiverID() const;

    void Init(SkeletonState &skeletonState);

    void InitAttribData();

    void InitJoints();

    void CreateNormalCullingTable();

    void CreateRagdollCullingTable();

    void SetRagdollJointLimits();

    void SetNormalJointLimits();

    rw::collision::Volume *CreateHatVolume(SkeletonState &skeletonState, SkeletonData::PartIndex partIndex, float &mass);

    void FreeHatVolume();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SKELETON_PHYSICSSKELETONBODY_H
