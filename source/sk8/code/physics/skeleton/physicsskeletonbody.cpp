// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::SkeletonBody: the skater's physics skeleton assembly (parts, volumes, joints, masses, culling tables, hat).

#include "physicsskeletonbody.h"

#include "physicsskeletoncollision.h"
#include "physicsskeletonstate.h"
#include "command/commandmanager.h"
#include "debug/debugoverlay.h"
#include "entity/Entity.h"
#include "generated/attribsys/classes/animation.h"
#include "generated/attribsys/classes/physics_animation.h"
#include "generated/attribsys/classes/physics_wipeout.h"
#include "physics/physicsinventory.h"
#include "physics/physicsisland.h"
#include "rw/collision/aggregatevolume.h"
#include "rw/collision/box.h"
#include "rw/collision/capsule.h"
#include "rw/collision/cylinder.h"
#include "rw/collision/mappedarray.h"
#include "rw/collision/sphere.h"
#include "rw/core/bittable/bittable.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/physics/assembly.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/inertiautils.h"
#include "rw/physics/jointframes.h"
#include "rw/physics/jointlimits.h"
#include "rw/physics/part.h"
#include "rw/physics/partdefinition.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/world.h"
#include "scaffold/singletons/thexallocator.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "util/globalattributecollection.h"

#include <xboxmath.h>

namespace Sk8 {

typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;
typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

namespace Physics {

/// The attribute collection "default" (Attrib::StringToKey("default")).
#define SKELETONBODY_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull
/// The physics_hat collections "frontbrimonly" and "fullbrim" (Attrib::StringToKey).
#define SKELETONBODY_HAT_COLLECTION_FRONTBRIMONLY 0x3E30B6A373A58559ull
#define SKELETONBODY_HAT_COLLECTION_FULLBRIM 0x2D6431310B6E1662ull

/// SkeletonBoneData::VolumeType: the collision volume of a bone.
enum
{
    BONE_VOLUME_BOX = 0,
    BONE_VOLUME_SPHERE = 1,
    BONE_VOLUME_CAPSULE = 2,
};

/// The joints of the skeleton: one per part but the skateboard root and the hips.
enum { NUM_SKELETON_JOINTS = 22 };

/// animation InertiaMultiplyType: how the debug inertia factor is applied.
enum
{
    INERTIA_MULTIPLY_TENSOR = 1,
    INERTIA_MULTIPLY_TENSOR2 = 2,
};

#line 35
static cVarBoolRef kEnableHatCollision("Physics_Skeleton_Hat", "kEnableHatCollision", "Enable Hat Collision", true, NULL);

static Util::FastString<60> kCullingTableNormal;
static Util::FastString<60> kCullingTableRagdoll("cullTableRagdoll");

/**
  \brief Creates the skeleton: the attributes (the hat's from its type), the collision info, the
         part, volume and joint setup (Init) and the command receiver registration.
  \param pOwner         The skater entity.
  \param skeletonData   The skeleton's bone data.
  \param skeletonState  The skeleton's recorded state.
  \param hatType        The skater's hat.
*/
// 0x82DB7EB0
#line 61
SkeletonBody::SkeletonBody(Sk8::Entity *pOwner, SkeletonData &skeletonData, SkeletonState &skeletonState, Schema::eHatType hatType)
    : Body("Skeleton")
    , mAttribs(SKELETONBODY_COLLECTION_DEFAULT, 0)
    , mBoneAttribs(SKELETONBODY_COLLECTION_DEFAULT, 0)
    , mDriveAttribs(SKELETONBODY_COLLECTION_DEFAULT, 0)
    , mJointAttribs(SKELETONBODY_COLLECTION_DEFAULT, 0)
    , mPhysicsAnimAttribs(SKELETONBODY_COLLECTION_DEFAULT, 0)
    , mAttrib_myHat(hatType == Schema::eHatType_FrontBrimOnly ? SKELETONBODY_HAT_COLLECTION_FRONTBRIMONLY : SKELETONBODY_HAT_COLLECTION_FULLBRIM, 0)
    , mHatType(hatType)
    , mHatAggregate(NULL)
    , mHatPresent(false)
    , mLastEnableHatCollision(false)
    , mSkeletonCollision(new (kMemCategory_Physics, "SkeletonCollision", EA::Allocator::MEM_PERM) SkeletonCollision(skeletonState, this))
    , mSkeletonState(skeletonState)
    , mSkeletonData(skeletonData)
    , mInitialised(false)
    , mOwner(pOwner)
    , mSkateboardPart(0)
    , mIsRagDoll(false)
    , mCollideWithWorldOnly(false)
#line 62
{
    for (int joint = 0; joint < NUM_SKELETON_JOINTS; ++joint)
    {
        mMaxPhysTwist[joint] = 0.0f;
        mMaxPhysSwing[joint] = 0.0f;
    }

    PersistOnReset();
    RegisterOwnerEntity(pOwner);
    InitAttribData();

    Init(skeletonState);

    TheSimulation::Get().GetCommandManager().RegisterReceiver(this);
}

/**
  \brief Unregisters the command receiver, takes the assembly out of the island and frees the hat
         volume and the collision info.
*/
// 0x82DA4920
#line 81
SkeletonBody::~SkeletonBody()
{
    TheSimulation::Get().GetCommandManager().UnregisterReceiver(this);

    // The culling tables belong to the inventory references, not to the definition.
    GetAssemblyDefinition()->SetCullingTable(NULL);
    RemoveFromIsland();

    FreeHatVolume();

    delete mSkeletonCollision;
    TheDebugOverlay::Get().DestroyBlock(this);
}

/**
  \brief Draws the collision volumes of the parts and the hat, coloured by the drive strength (red
         when the collision drives are weakest).
*/
// 0x82D91060
#line 97
void SkeletonBody::UpdateRenderObjects()
{
    Sk8::Debug::DebugOverlayScope scope(this, Sk8::Debug::DebugOverlayScope::ET_Default);

    const float driveStrength = mSkeletonCollision->GetGeneralDriveStrength();
    const xcore::tRGBA colour(1.0f, driveStrength, driveStrength, 0.7f);

    for (SkeletonData::PartIndex partIdx = SkeletonData::FIRST_PART_INDEX; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
        const rw::math::vpu::Matrix44Affine transform = GetAssembly()->Part(partIdx).GetTransform();
        mDebugObjects[partIdx].Draw(transform, colour);
    }

    if (mHatPresent && kEnableHatCollision)
    {
        const rw::math::vpu::Matrix44Affine transform = GetAssembly()->Part(SkeletonData::PART_NECK1).GetTransform();
        mDebugHat.Draw(transform, colour);
    }
}

/**
  \brief Moves the skateboard root part.
  \param mtx  The skateboard's transform.
*/
// 0x82DA4B88
#line 123
void SkeletonBody::SetSkateboardTransform(const rw::math::vpu::Matrix44Affine &mtx)
{
    GetAssembly()->Part(mSkateboardPart).SetTransform(mtx);
}

/**
  \brief Builds the assembly: one part per bone with its collision volume (box, sphere or capsule
         sized from the bone, the hat on the neck, a small sphere for the skateboard root), masses
         and inertias for the animated and the ragdoll setups, the joints and culling tables; then
         adds it to the owner's island and registers every part as a contact spy target.
  \param skeletonState  The skeleton state (receives the part volumes as masses).
*/
// 0x82DB7388
#line 131
void SkeletonBody::Init(SkeletonState &skeletonState)
{
#line 134
    XCORE_ASSERT(!mInitialised);
    mInitialised = true;

    const float capsuleRadiusScalar = mBoneAttribs.CapsuleRadiusScalar();
#line 139
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);

    rw::collision::Volume *volume = NULL;
    SetAssemblyDefinition(PhysicsUtility::CreateAssemblyDefinition(allocator, SkeletonData::NUM_PHYSICS_BONES, TheGlobalAttributeCollection::Get().physics_animation_default->UseJoints() ? NUM_SKELETON_JOINTS : 0));

    const float ragDollInvMassFactor = TheGlobalAttributeCollection::Get().physics_wipeout_default->RagdollInvMassFactor();
#line 156
    XCORE_ASSERT(ragDollInvMassFactor > 0.0f);

    for (SkeletonData::PartIndex partIdx = SkeletonData::FIRST_PART_INDEX; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
        float boneVolume = 0.0f;
        float mass = 0.0f;

        if (partIdx == SkeletonData::PART_NECK1 && mHatType != Schema::eHatType_None)
        {
            // The neck carries the head and the hat as one aggregate volume.
            volume = CreateHatVolume(skeletonState, SkeletonData::PART_NECK1, mass);
        }
        else if (mSkeletonData.GetBoneId(partIdx) != mSkeletonData.GetBoneId(SkeletonData::PART_SKATEBOARD_ROOT))
        {
            const SkeletonBoneData &boneData = mSkeletonBoneData[partIdx];
            switch (boneData.VolumeType)
            {
            case BONE_VOLUME_BOX:
            {
                const rw::math::vpu::Vector3 size = mSkeletonData.GetBone(partIdx)->mSize;
                const rw::math::vpu::Vector3 halfSize = size * (boneData.VolumeScalar * 0.5f);
                mDebugObjects[partIdx].SetBox(halfSize);
                boneVolume = size.GetX() * size.GetY() * size.GetZ();
                volume = PhysicsUtility::CreateCollisionBox(allocator, halfSize.GetX(), halfSize.GetY(), halfSize.GetZ());
                break;
            }

            case BONE_VOLUME_SPHERE:
            {
                const rw::math::vpu::Vector3 size = mSkeletonData.GetBone(partIdx)->mSize;
                const rw::math::vpu::Vector3 halfSize = size * 0.5f;
                const float radius = rw::math::fpu::Max(static_cast<float>(halfSize.GetX()), static_cast<float>(halfSize.GetY())) * boneData.VolumeScalar;
                mDebugObjects[partIdx].SetSphere(radius);
                boneVolume = size.GetX() * size.GetY() * size.GetZ();
                volume = PhysicsUtility::CreateCollisionSphere(allocator, radius);
                break;
            }

            case BONE_VOLUME_CAPSULE:
            {
                // The capsule's length is the bone's height less the two end caps.
                const rw::math::vpu::Vector3 size = mSkeletonData.GetBone(partIdx)->mSize;
                const float capsuleRadius = size.GetX() * capsuleRadiusScalar * 0.5f;
                const float radius = boneData.VolumeScalar * capsuleRadius;
                boneVolume = size.GetX() * size.GetY() * size.GetZ();
                const float halfLength = rw::math::fpu::Max(static_cast<float>(size.GetZ() * 0.5f - capsuleRadius), 0.0f);
                const float lengthScalar = TheGlobalAttributeCollection::Get().physics_skeleton_default->CapsuleLengthScalar() * boneData.VolumeScalar;
                mDebugObjects[partIdx].SetCapsule(lengthScalar * halfLength, radius);
                volume = PhysicsUtility::CreateCollisionCapsule(allocator, radius, lengthScalar * halfLength);
                break;
            }

            default:
#line 229
                XCORE_ASSERT(0);
                break;
            }

#line 233
            skeletonState.SetMass(partIdx, boneVolume);
            mass = mAttribs.MassOfSkeleton() * boneVolume;
        }
        else
        {
            // The skateboard root: a tiny, almost massless sphere that never collides.
            mSkateboardPart = partIdx;
            mass = 0.001f;
            mDebugObjects[partIdx].SetSphere(0.04f);
            volume = PhysicsUtility::CreateCollisionSphere(allocator, 0.04f);
#line 251
            volume->SetEnabled(false);
            skeletonState.SetMass(partIdx, 0.0f);
        }

#line 255
        mVolumes[partIdx] = volume;

        rw::physics::PartDefinition &partDef = GetAssemblyDefinition()->PartDef(partIdx);
        partDef.SetVolume(volume);
        // Shipped: the static friction is set to the dynamic one too.
        partDef.Material().SetFriction(mMaterialNormal.GetDynamicFriction(), mMaterialNormal.GetDynamicFriction());
        partDef.Material().SetRestitution(mMaterialNormal.GetRestitution());

#line 266
        XCORE_ASSERT(mass>0.0f);

        const SkeletonBoneData &boneData = mSkeletonBoneData[partIdx];
        const float ragdollMass = boneData.RagdollMassFactor * mass;
        mInverseMassRagdoll[partIdx] = ragDollInvMassFactor / ragdollMass;
        bool result = rw::physics::ComputeMassProperties(partDef, ragdollMass, 1.0f, NULL);
#line 274
        XCORE_ASSERT(result);
        mInverseInertiaRagdoll[partIdx] = partDef.Inertia().GetInverseInertia();

        const float animatedMass = boneData.MassFactor * mass;
        mInverseMassAnimated[partIdx] = 1.0f / animatedMass;
        result = rw::physics::ComputeMassProperties(partDef, animatedMass, 1.0f, NULL);
#line 286
        XCORE_ASSERT(result);

        if (partIdx == SkeletonData::PART_NECK1 && mHatPresent)
        {
            // The hat aggregate is already in the neck's frame.
            const rw::math::vpu::Matrix44Affine identity = rw::math::vpu::GetMatrix44Affine_Identity();
            partDef.SetInverseBodyLTM(&identity);
        }

#line 295
        const Attrib::Gen::animation animAttribs(SKELETONBODY_COLLECTION_DEFAULT, 0);
        if (animAttribs.InertiaMultiplyType() == INERTIA_MULTIPLY_TENSOR)
        {
            PhysicsUtility::DebugMultiplyInertiaTensor(partDef, animAttribs.InertiaMultFactor());
        }
        else if (animAttribs.InertiaMultiplyType() == INERTIA_MULTIPLY_TENSOR2)
        {
            PhysicsUtility::DebugMultiplyInertiaTensor2(partDef, animAttribs.InertiaMultFactor());
        }

        mInverseInertiaAnimated[partIdx] = partDef.Inertia().GetInverseInertia();
    }

#line 317
    InitJoints();

    CreateNormalCullingTable();
    CreateRagdollCullingTable();

    GetAssemblyDefinition()->SetCullingTable(mCullingTableNormal.Get());

    SetAssembly(PhysicsUtility::CreateAssembly(allocator, GetAssemblyDefinition()));
    // The parts never collide with each other; the culling tables decide what else they meet.
    GetAssembly()->SetGroup(GR_NO_COLLISION);

    mOwner->GetPhysicsIsland().AddBody(this, rw::physics::ACTIVE_BODY);

    GetIsland()->SyncCheckBody(this);

    unsigned int tag = 0;
    for (unsigned int partIdx = 0; partIdx < SkeletonData::NUM_PHYSICS_BONES; ++partIdx)
    {
        GetIsland()->RegisterSpyTarget(GetAssembly()->Part(partIdx).GetBody(), this, tag++);
    }

    SetUpNormal();
}

/**
  \brief Lets the parts collide with the world only (not with other skaters and objects).
*/
// 0x82D91288
#line 346
void SkeletonBody::CollideWithWorldOnly()
{
    mCollideWithWorldOnly = true;
    GetAssembly()->SetGroup(GR_SKELETON_COLLIDE_WITH_WORLD_ONLY);
}

/**
  \brief Restores the collision group of the current setup (animated or ragdoll).
*/
// 0x82D912A8
#line 353
void SkeletonBody::CollideNormally()
{
    mCollideWithWorldOnly = false;
    unsigned int group = GR_SKELETON;
    if (mIsRagDoll)
        group = GR_SKELETON_RAGDOLL;
    GetAssembly()->SetGroup(group);
}

/**
  \brief Builds the volume of the neck part when the skater wears a hat: an aggregate of the hat (a
         cylinder placed by the hat attributes, enabled by kEnableHatCollision) and the head (a
         sphere sized from the bone), with the neck's mass from the head's volume.
  \param skeletonState  The skeleton state (receives the part volume as its mass).
  \param partIndex      The neck part.
  \param mass           Receives the part's mass.
  \return The aggregate volume.
*/
// 0x82DA4BD8
#line 373
rw::collision::Volume *SkeletonBody::CreateHatVolume(SkeletonState &skeletonState, SkeletonData::PartIndex partIndex, float &mass)
{
    mHatPresent = true;
    mLastEnableHatCollision = kEnableHatCollision;

    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
    const rw::ResourceDescriptor aggregateDescriptor = rw::collision::SimpleMappedArray::GetResourceDescriptor(NUM_HAT_HEAD_VOLUMES);
    const rw::Resource aggregateResource = allocator.Allocate(aggregateDescriptor);
    mHatAggregate = rw::collision::SimpleMappedArray::Initialize(aggregateResource, NUM_HAT_HEAD_VOLUMES);

    // The hat: a cylinder of the hat's radius and thickness, offset and turned from the neck.
#line 393
    const float hatRadius = mAttrib_myHat.Radius();
    const float hatHalfHeight = mAttrib_myHat.Thickness() * 0.5f;
    rw::collision::CylinderVolume *hatVolume = rw::collision::CylinderVolume::Initialize(rw::Resource(mHatAggregate->GetVolume(AGGREGATE_HAT)), hatRadius, hatHalfHeight, 0.0f);
    rw::math::vpu::Matrix44Affine temp = rw::math::vpu::Matrix44AffineFromEulerXYZ(mAttrib_myHat.OrientationOffset());
#line 403
    temp.SetW(mAttrib_myHat.PosOffset());
    *hatVolume->GetRelativeTransform() = temp;
    mDebugHat.SetCylinder(hatHalfHeight, hatRadius);
    mDebugHat.SetOffset(*hatVolume->GetRelativeTransform());
    hatVolume->SetEnabled(kEnableHatCollision);

    // The head: a sphere like a sphere bone's.
#line 410
    const rw::math::vpu::Vector3 size = mSkeletonData.GetBone(partIndex)->mSize;
    mass = size.GetX() * size.GetY() * size.GetZ();
    skeletonState.SetMass(partIndex, mass);
#line 422
    mass = mAttribs.MassOfSkeleton() * mass;
    const rw::math::vpu::Vector3 halfSize = size * 0.5f;
    const float headRadius = rw::math::fpu::Max(static_cast<float>(halfSize.GetX()), static_cast<float>(halfSize.GetY())) * mSkeletonBoneData[partIndex].VolumeScalar;
    mDebugObjects[partIndex].SetSphere(headRadius);
    rw::collision::SphereVolume *headVolume = rw::collision::SphereVolume::Initialize(rw::Resource(mHatAggregate->GetVolume(AGGREGATE_HEAD)), headRadius);
#line 427
    headVolume->SetEnabled(true);
    *headVolume->GetRelativeTransform() = rw::math::vpu::GetMatrix44Affine_Identity();
    mDebugObjects[partIndex].SetSphere(headRadius);

#line 434
    mHatAggregate->Update();

#line 437
    rw::collision::AggregateVolume *aggregateVolume = rw::collision::AggregateVolume::Initialize(allocator.Allocate(rw::collision::AggregateVolume::GetResourceDescriptor(mHatAggregate)), mHatAggregate);
#line 443
    *aggregateVolume->GetRelativeTransform() = rw::math::vpu::GetMatrix44Affine_Identity();

    return aggregateVolume;
}

/**
  \brief Releases and frees the hat aggregate, if there is one.
*/
// 0x82D9AE18
#line 450
void SkeletonBody::FreeHatVolume()
{
    if (mHatAggregate != NULL)
    {
        mHatAggregate->Release();
        rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
        allocator.Free(rw::Resource(mHatAggregate));
    }
}

/**
  \brief Sets the swing and twist limits of every joint for the animated skeleton: the joint data's
         angles scaled by the bone's limits, at least 0.01 radians.
*/
// 0x82D912E0
#line 460
void SkeletonBody::SetNormalJointLimits()
{
    unsigned int jointIdx = 0;
    for (SkeletonData::PartIndex partIdx = SkeletonData::FIRST_PART_INDEX; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
#line 469
        const Anim::PhysicsParamBoneData_ *bone = mSkeletonData.GetBone(partIdx);

        // Only parts with a parent bone have a joint.
        if (mSkeletonData.GetParentBoneId(partIdx) != INVALID_BONE)
        {
#line 477
            const float swingAngle = rw::math::fpu::Max(mSkeletonJointData[jointIdx].SwingAngle * bone->mSwingLimit, 0.01f);
            const float twistAngle = rw::math::fpu::Max(bone->mTwistLimit * mSkeletonJointData[jointIdx].TwistAngle, 0.01f);
            GetAssemblyDefinition()->JointLimits(jointIdx).SetSwingAngle(swingAngle);
            GetAssemblyDefinition()->JointLimits(jointIdx).SetTwistAngle(twistAngle);
            ++jointIdx;
        }
    }
}

/**
  \brief Sets the swing and twist limits of every joint for the ragdoll: the joint data's ragdoll
         angles scaled by the joint attributes' ragdoll scalars and the bone's limits, at least 0.01
         radians.
*/
// 0x82D914B8
#line 487
void SkeletonBody::SetRagdollJointLimits()
{
    unsigned int jointIdx = 0;
    for (SkeletonData::PartIndex partIdx = SkeletonData::FIRST_PART_INDEX; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
#line 495
        const Anim::PhysicsParamBoneData_ *bone = mSkeletonData.GetBone(partIdx);

        if (mSkeletonData.GetParentBoneId(partIdx) != INVALID_BONE)
        {
#line 500
            const Attrib::Gen::physics_skeleton_joints &jointAttribs = mJointAttribs;
#line 503
            const float swingAngle = rw::math::fpu::Max(mSkeletonJointData[jointIdx].SwingRagdoll * jointAttribs.SwingRagdollScalar() * bone->mSwingLimit, 0.01f);
            const float twistAngle = rw::math::fpu::Max(jointAttribs.TwistRagdollScalar() * bone->mTwistLimit * mSkeletonJointData[jointIdx].TwistRagdoll, 0.01f);
            GetAssemblyDefinition()->JointLimits(jointIdx).SetSwingAngle(swingAngle);
            GetAssemblyDefinition()->JointLimits(jointIdx).SetTwistAngle(twistAngle);
            ++jointIdx;
        }
    }
}

/**
  \brief Builds one joint per part that has a parent bone: the joint frames in the child's and the
         parent's volume spaces (from the bind pose and the bones' joint, parent and volume
         orientations) and the swing and twist limits from the joint data and attributes. The
         joints are only written to the assembly definition when the physics_animation attributes
         use joints.
*/
// 0x82D9AF00
#line 517
void SkeletonBody::InitJoints()
{
#line 526
    unsigned int jointIdx = 0;
    rw::math::vpu::Matrix44Affine *poseBuffer = mSkeletonData.GetPhysicsPoseBuffer();
    SkeletonData::PartIndex partIdx = SkeletonData::FIRST_PART_INDEX;

#line 530
    while (partIdx != SkeletonData::NUM_PART_INDEX)
    {
        const Anim::PhysicsParamBoneData_ *currentBone = mSkeletonData.GetBone(partIdx);
        XCORE_ASSERT(currentBone);

        const int parentBoneID = mSkeletonData.GetParentBoneId(partIdx);

        if (parentBoneID != INVALID_BONE)
        {
            // The joint sits at the child bone's origin.
            const Anim::PhysicsParamBoneData_ *parentBone = mSkeletonData.GetParentBone(partIdx);
            XCORE_ASSERT(parentBone);

            const SkeletonData::PartIndex parentPartIdx = mSkeletonData.GetParentPartIndex(partIdx);

            // The child bone in its parent's space, from the bind pose.
            const rw::math::vpu::Matrix44Affine &globalChild = poseBuffer[partIdx];
            rw::math::vpu::Matrix44Affine globalParent = poseBuffer[parentPartIdx];

            const rw::math::vpu::Matrix44Affine CHBoneToPABone = globalChild * rw::math::vpu::Inverse(globalParent);

            // The same rotation as the bone data stores it (the parent orientation, no translation).
            const rw::math::vpu::Matrix44Affine CHBoneToPABone_Orient = rw::math::vpu::Inverse(rw::math::vpu::Matrix44AffineFromQuaternion(currentBone->GetParentOrientation()));

            // Both bones' collision volumes.
            const rw::math::vpu::Matrix44Affine CHVolToCHBone(currentBone->GetVolumeOrientation(), currentBone->GetVolumePosition());
            const rw::math::vpu::Matrix44Affine CHBoneToCHVol = rw::math::vpu::Inverse(CHVolToCHBone);


            const rw::math::vpu::Matrix44Affine PAVolToPABone(parentBone->GetVolumeOrientation(), parentBone->GetVolumePosition());
            const rw::math::vpu::Matrix44Affine PABoneToPAVol = rw::math::vpu::Inverse(PAVolToPABone);


            const rw::math::vpu::Matrix44Affine CHBoneToPAVol = CHBoneToPABone * PABoneToPAVol;
            const rw::math::vpu::Matrix44Affine CHBoneToPAVol_Orient = CHBoneToPABone_Orient * PABoneToPAVol;

            // The joint's own frame in the child bone.
            const rw::math::vpu::Matrix44Affine JointToCHBone = rw::math::vpu::Matrix44AffineFromQuaternion(currentBone->GetJointOrientation());

            // The parent frame takes its orientation from the bone data, its position from the pose.
            const rw::math::vpu::Matrix44Affine JointToPAVol_Orient = JointToCHBone * CHBoneToPAVol_Orient;
            const rw::math::vpu::Matrix44Affine JointToPAVol = JointToCHBone * CHBoneToPAVol;
            rw::physics::JointFrames jointFrames;
            const rw::math::vpu::Matrix44Affine JointToCHVol = JointToCHBone * CHBoneToCHVol;
            const rw::math::vpu::Matrix33 jframe = rw::math::vpu::GetMatrix33_Identity();
            jointFrames.SetParentAngularFrame(rw::math::vpu::QuaternionFromMatrix44Affine(JointToPAVol_Orient, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT)));
            jointFrames.SetParentPosition(JointToPAVol.GetW());
            jointFrames.SetChildAngularFrame(rw::math::vpu::QuaternionFromMatrix44Affine(JointToCHVol, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT)));
            jointFrames.SetChildPosition(JointToCHVol.GetW());
            jointFrames.SetParentLinearFrame(jframe);

            rw::physics::JointLimits jointLimits;

            jointLimits.SetPositionLimit(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f));
            jointLimits.SetDisplacementLimit(mAttribs.DisplacementLimit());

#line 597
            if (!mJointAttribs.UseJoints() || mSkeletonJointData[jointIdx].BallJoint)
            {
                jointLimits.SetSwingType(rw::physics::SWING_FREE);
                jointLimits.SetTwistType(rw::physics::TWIST_FREE);
            }
            else
            {
                jointLimits.SetSwingType(rw::physics::SWING_CONE);
                jointLimits.SetTwistType(rw::physics::TWIST_ARC);

                const float swingAngle = currentBone->GetSwingLimit() * mSkeletonJointData[jointIdx].SwingAngle;
                float twistAngle = mSkeletonJointData[jointIdx].TwistAngle * currentBone->GetTwistLimit();
                twistAngle = rw::math::fpu::Max(twistAngle, RWP_JOINTLIMITS_MIN_SWING_ANGLE);

#line 611
                jointLimits.SetSwingAngle(rw::math::fpu::Max(swingAngle, RWP_JOINTLIMITS_MIN_SWING_ANGLE));
                jointLimits.SetTwistAngle(twistAngle);
            }

            // The attributes can free either axis for every joint.
#line 617
            if (mJointAttribs.EnforceSwingFree())
            {
                jointLimits.SetSwingType(rw::physics::SWING_FREE);
            }

            if (mJointAttribs.EnforceTwistFree())
            {
                jointLimits.SetTwistType(rw::physics::TWIST_FREE);
            }

            jointLimits.SetSwingDisplacementLimit(mAttribs.SwingDisplacementLimit());
            jointLimits.SetTwistDisplacementLimit(mAttribs.TwistDisplacementLimit());

            if (TheGlobalAttributeCollection::Get().physics_animation_default->UseJoints())
            {
                const SkeletonData::PartIndex parentPart = mSkeletonData.GetPartFromBoneId(parentBoneID);

                GetAssemblyDefinition()->JointedParts(jointIdx).SetParent(parentPart);
                GetAssemblyDefinition()->JointedParts(jointIdx).SetChild(partIdx);
                GetAssemblyDefinition()->BodySpaceJointFrames(jointIdx) = jointFrames;
                GetAssemblyDefinition()->JointLimits(jointIdx++) = jointLimits;
            }
        }
#line 639
        ++partIdx;
    }
#line 644
}

/**
  \brief Checks the skeleton for a blown-up simulation: hips moving faster than the attributes
         allow, or a part whose velocity, angular velocity or transform holds a NaN.
  \return Whether the data is bad (the reason is printed).
*/
// 0x82D9BD20
#line 647
bool SkeletonBody::IsBadData()
{
#line 650
    if (rw::math::vpu::MagnitudeSquared(GetPartVelocity(SkeletonData::PART_HIPS)) > mAttribs.MaxVelOfHipsBeforeRespawn())
    {
        XCORE_PRINT("Physics", "Hips velocity is too big!\n");
        return true;
    }

#line 656
    for (SkeletonData::PartIndex partIndex = SkeletonData::FIRST_PART_INDEX; partIndex != SkeletonData::NUM_PART_INDEX; ++partIndex)
    {
#line 658
        rw::physics::Part &part = GetPart(partIndex);

#line 661
        if (!rw::math::vpu::IsValid(part.GetBody()->GetVelocity()))
        {
            XCORE_PRINT("Physics", "Skeleton part %d Velocity is NAN\n", partIndex);
            return true;
        }

#line 667
        if (!rw::math::vpu::IsValid(part.GetBody()->GetAngularVelocity()))
        {
            XCORE_PRINT("Physics", "Skeleton part %d Velocity is NAN\n", partIndex);
            return true;
        }

#line 674
        if (!rw::math::vpu::IsValid(part.GetTransform()))
        {
            // (The message says X; the whole transform is checked.)
            XCORE_PRINT("Physics", "Skeleton part %d Transform is X NAN\n", partIndex);
            return true;
        }
    }

#line 681
    return false;
}

/**
  \brief After the physics step: lets the collision info process this step's contacts, and follows
         kEnableHatCollision changes on the hat volume.
  \param time            The step's time.
  \param groundPos       The ground point under the skater.
  \param groundNormal    The ground normal there.
  \param systemVelocity  The skater system's velocity.
  \param isDangerZone    Whether the skater is in a danger zone.
  \param isAISkater      Whether the skater is AI controlled.
*/
// 0x82DA50D0
#line 685
void SkeletonBody::UpdatePostPhysics(float time, const rw::math::vpu::Vector3 &groundPos, const rw::math::vpu::Vector3 &groundNormal, const rw::math::vpu::Vector3 &systemVelocity, bool isDangerZone, bool isAISkater)
{
#line 688
    eastl::fixed_vector<ContactInfo, 16, 1, eastl::allocator> &collisions = GetIsland()->GetCollisions(this);

#line 690
    mSkeletonCollision->Update(GetIsland()->GetRWPhysicsWorld()->Simulation(), collisions, groundPos, groundNormal, systemVelocity, time, mIsRagDoll, isDangerZone, isAISkater);

#line 693
    if (mHatPresent && kEnableHatCollision != mLastEnableHatCollision)
    {
        mHatAggregate->GetVolume(AGGREGATE_HAT)->SetEnabled(kEnableHatCollision);
        SetDirty();
    }
#line 698
    mLastEnableHatCollision = kEnableHatCollision;
}

/**
  \brief Switches to the ragdoll: ragdoll joint limits, culling table and collision group, every
         part (but the skateboard root) colliding with the ragdoll materials, masses and inertias
         (as the wipeout attributes ask), the angular drag, and the head material on the neck and
         hands.
*/
// 0x82D9C0F0
#line 703
void SkeletonBody::SetUpRagdoll()
{
#line 705
    SetRagdollJointLimits();

#line 707
    XCORE_SPAM("%s Going to ragdoll on frame %d\n", IsDeterministic() ? "Sim" : "Ghost", IsDeterministic() ? TheSimulation::Get().GetGameTick() : TheSimulation::Get().GetVisualGameTick());

#line 709
    GetAssembly()->SetCullingTable(mCullingTableRagDoll.Get());
    if (!mCollideWithWorldOnly)
    {
#line 712
        GetAssembly()->SetGroup(GR_SKELETON_RAGDOLL);
    }

#line 716
    if (TheGlobalAttributeCollection::Get().physics_wipeout_default->DoAngularDrag())
    {
#line 719
        SetAngularDrag(TheGlobalAttributeCollection::Get().physics_wipeout_default->AngularDrag(), -1);
    }

#line 722
    for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LOOPSTART; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
#line 724
        EnableCollision(partIdx);

#line 726
        GetAssembly()->Part(partIdx).SetMaterial(&mMaterialRagdoll);

#line 728
        if (TheGlobalAttributeCollection::Get().physics_wipeout_default->DoInverseMass())
            GetAssembly()->Part(partIdx).GetBody()->GetInertia()->SetInverseMass(mInverseMassRagdoll[partIdx]);
        if (TheGlobalAttributeCollection::Get().physics_wipeout_default->DoInverseInertia())
            GetAssembly()->Part(partIdx).GetBody()->GetInertia()->SetInverseInertia(mInverseInertiaRagdoll[partIdx]);
    }

    // The head and the hands get their own ragdoll material.
#line 735
    GetAssembly()->Part(SkeletonData::PART_NECK1).SetMaterial(&mMaterialRagdollHead);
    GetAssembly()->Part(SkeletonData::PART_LEFTHAND).SetMaterial(&mMaterialRagdollHead);
    GetAssembly()->Part(SkeletonData::PART_RIGHTHAND).SetMaterial(&mMaterialRagdollHead);

#line 740
    mIsRagDoll = true;
    SetDirty();
}

/**
  \brief Keeps every part out of the skater collision group (GR_SKATEBOARD on each volume).
*/
// 0x82D9C488
#line 746
void SkeletonBody::SetUpNoCollision()
{
#line 748
    DisableCollisionWithWorld(SkeletonData::PART_SKATEBOARD_ROOT);

#line 750
    for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LOOPSTART; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
        DisableCollisionWithWorld(partIdx);
    }
}

/**
  \brief Lets every part but the skateboard root collide.
*/
// 0x82D9C520
#line 759
void SkeletonBody::SetUpFullCollision()
{
#line 761
    DisableCollisionWithWorld(SkeletonData::PART_SKATEBOARD_ROOT);

#line 763
    for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LOOPSTART; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
        EnableCollision(partIdx);
    }
}

/**
  \brief Clears the ragdoll flag and the collision info after a teleport.
*/
// 0x82D918D8
#line 769
void SkeletonBody::TeleportReset()
{
    mIsRagDoll = false;
    mSkeletonCollision->Reset();
}

/**
  \brief Lets the parts whose bone data has collision collide (the skateboard root never does).
*/
// 0x82DA5248
#line 777
void SkeletonBody::SetUpNormalCollision()
{
#line 779
    DisableCollisionWithWorld(SkeletonData::PART_SKATEBOARD_ROOT);

#line 781
    for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LOOPSTART; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
        SetUpNormalCollision(partIdx);
    }
}

/**
  \brief Lets one part collide when its bone data has collision, else keeps it out of the
         skater collision group.
  \param partIndex  The part.
*/
// 0x82D9C5D0
#line 787
void SkeletonBody::SetUpNormalCollision(SkeletonData::PartIndex partIndex)
{
    if (mSkeletonBoneData[partIndex].HasCollision)
    {
        EnableCollision(partIndex);
    }
    else
    {
        DisableCollisionWithWorld(partIndex);
    }
}

/**
  \brief Switches to the animated skeleton: normal joint limits, culling table and collision
         group, the normal material, no angular drag, the animated masses and inertias, the drive
         data's collision compliance and priority, and the parts' collision (as the attributes
         enable it).
*/
// 0x82DA5338
#line 800
void SkeletonBody::SetUpNormal()
{
#line 802
    SetNormalJointLimits();

#line 804
    GetAssembly()->SetCullingTable(mCullingTableNormal.Get());
    if (!mCollideWithWorldOnly)
    {
#line 808
        GetAssembly()->SetGroup(GR_SKELETON);
    }

#line 812
    mSkeletonCollision->Reset();

#line 814
    for (SkeletonData::PartIndex partIdx = SkeletonData::FIRST_PART_INDEX; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
#line 816
        GetAssembly()->Part(partIdx).SetMaterial(&mMaterialNormal);
        GetAssembly()->Part(partIdx).GetBody()->GetInertia()->SetAngularDrag(0.0f);
        GetAssembly()->Part(partIdx).GetBody()->GetInertia()->SetInverseMass(mInverseMassAnimated[partIdx]);
        GetAssembly()->Part(partIdx).GetBody()->GetInertia()->SetInverseInertia(mInverseInertiaAnimated[partIdx]);

#line 821
        mSkeletonCollision->SetIsCompliant(partIdx, mSkeletonDriveData[partIdx].CollisionCompliant);
        mSkeletonCollision->SetPriority(partIdx, mSkeletonDriveData[partIdx].CollisionPriority);
    }

#line 825
    if (!mAttribs.EnableCollision())
    {
        SetUpNoCollision();
    }
    else
    {
        SetUpNormalCollision();
    }

#line 836
    mIsRagDoll = false;
    SetDirty();
}

/**
  \brief Moves every part by a displacement.
  \param displacement  The displacement.
*/
// 0x82DA88C0
#line 842
void SkeletonBody::AddDisplacement(rw::math::vpu::Vector3 displacement)
{
    for (SkeletonData::PartIndex partIdx = SkeletonData::FIRST_PART_INDEX; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
        ApplyDisplacementToPart(partIdx, displacement);
    }
}

/**
  \brief Scales the parts' velocity along a direction: the upper body (neck to spine) by one
         scalar, the legs (toes to hips) by another; the velocity across the direction is kept.
  \param dir          The direction (unit length).
  \param scalarLower  The scalar for the legs and hips.
  \param scalarUpper  The scalar for the upper body.
*/
// 0x82D918F8
#line 851
void SkeletonBody::ScaleVelocityAlongVector(const rw::math::vpu::Vector3 &dir, float scalarLower, float scalarUpper)
{
#line 855
    for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LOOPSTART; partIdx <= SkeletonData::PART_SPINE; ++partIdx)
    {
#line 857
        const rw::math::vpu::Vector3 velocity = GetPartVelocity(partIdx);

#line 859
        const rw::math::vpu::Vector3 velocityAlongDir = dir * rw::math::vpu::Dot(dir, velocity);

#line 866
        SetPartVelocity(partIdx, velocityAlongDir * scalarUpper + (velocity - velocityAlongDir));
    }

#line 869
    for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LEFTTOEBASE; partIdx <= SkeletonData::LAST_PART_INDEX; ++partIdx)
    {
#line 871
        const rw::math::vpu::Vector3 velocity = GetPartVelocity(partIdx);

#line 873
        const rw::math::vpu::Vector3 velocityAlongDir = dir * rw::math::vpu::Dot(dir, velocity);

#line 880
        SetPartVelocity(partIdx, velocityAlongDir * scalarLower + (velocity - velocityAlongDir));
    }
}

/**
  \brief Limits the speed of every part but the skateboard root.
  \param maxMagnitude  The highest speed allowed (positive).
*/
// 0x82D91C50
#line 886
void SkeletonBody::ClampVelocityMagnitude(rw::math::vpu::VecFloat maxMagnitude)
{
    XCORE_ASSERT(maxMagnitude > 0.0f);

#line 890
    const rw::math::vpu::VecFloat maxMagnitudeSquared = maxMagnitude * maxMagnitude;

#line 892
    for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LOOPSTART; partIdx <= SkeletonData::LAST_PART_INDEX; ++partIdx)
    {
#line 894
        const rw::math::vpu::Vector3 velocity = GetPartVelocity(partIdx);

#line 897
        if (rw::math::vpu::MagnitudeSquared(velocity) > maxMagnitudeSquared)
        {
#line 899
            const rw::math::vpu::VecFloat speed = rw::math::vpu::Magnitude(velocity);

#line 901
            SetPartVelocity(partIdx, velocity * (maxMagnitude / speed));
        }
    }
}

/**
  \brief The angular velocity of a part.
  \param index  The part.
  \return       Its rigid body's angular velocity.
*/
// 0x82D91EA0
#line 908
rw::math::vpu::Vector3 SkeletonBody::GetPartAngularVelocity(SkeletonData::PartIndex index)
{
    return GetAssembly()->Part(index).GetBody()->GetAngularVelocity();
}

/**
  \brief Moves one part by a displacement (a world-space impulse on its body).
  \param partIndex     The part.
  \param displacement  The displacement.
*/
// 0x82DA5510
#line 914
void SkeletonBody::ApplyDisplacementToPart(SkeletonData::PartIndex partIndex, rw::math::vpu::Vector3 displacement)
{
    GetAssembly()->Part(partIndex).GetBody()->AddImpulse(displacement, rw::physics::WORLD_SPACE);
}

/**
  \brief Lets a part collide (enabled, default collision group).
  \param index  The part.
*/
// 0x82D91F28
#line 920
void SkeletonBody::EnableCollision(SkeletonData::PartIndex index)
{
    SetDirty();
    mVolumes[index]->SetEnabled(true);
    mVolumes[index]->SetGroup(GR_DEFAULT);
}

/**
  \brief Stops a part colliding.
  \param index  The part.
*/
// 0x82D91FA0
#line 927
void SkeletonBody::DisableCollision(SkeletonData::PartIndex index)
{
    SetDirty();
    mVolumes[index]->SetEnabled(false);
}

/**
  \brief Moves a part's volume into the skateboard collision group.
  \param index  The part.
*/
// 0x82D92008
#line 933
void SkeletonBody::DisableCollisionWithWorld(SkeletonData::PartIndex index)
{
    SetDirty();
    mVolumes[index]->SetGroup(GR_SKATEBOARD);
}

/**
  \brief Debug display (when the skeleton uses joints): the joints, and the animation's swing and
         twist against the joint limits.
*/
// 0x82DA5678
#line 939
void SkeletonBody::DebugDraw()
{
    if (TheGlobalAttributeCollection::Get().physics_animation_default->UseJoints())
    {
#line 944
        if (mAttribs.ShowJoints())
        {
#line 946
            for (int joint = 0; joint < NUM_SKELETON_JOINTS; ++joint)
            {
#line 948
                PhysicsUtility::DrawJoint(GetAssembly(), joint, 0.1f);
            }
        }

#line 952
        if (mAttribs.ShowJointInfo())
        {
#line 954
            DebugAnimationCheck();
        }
    }
#line 959
}

/**
  \brief Debug display: records the largest swing and twist the animation puts on each joint and
         prints them, white when they pass the joint limits (the limits in green), red when they
         stay below 85% of them (the limits in orange).
*/
// 0x82D9C690
#line 964
void SkeletonBody::DebugAnimationCheck()
{
#line 967
    int y = 280;
    for (SkeletonJointData::JointIndex joint = SkeletonJointData::JOINT_FIRST_PART_INDEX; joint != SkeletonJointData::NUM_SKELETON_JOINTS; ++joint, y += 10)
    {
        float swing = 0.0f;
        float twist = 0.0f;

#line 979
        PhysicsUtility::GetAnimSwingTwist(GetAssembly(), joint, mSkeletonState.GetLastAnimVolumeTransform(mSkeletonData.GetParentPartFromJoint(joint)), mSkeletonState.GetLastAnimVolumeTransform(mSkeletonData.GetChildPartFromJoint(joint)), swing, twist);

#line 984
        mMaxPhysTwist[joint] = rw::math::fpu::Max(mMaxPhysTwist[joint], fabsf(twist));
        mMaxPhysSwing[joint] = rw::math::fpu::Max(mMaxPhysSwing[joint], fabsf(swing));

#line 990
        xcore::tRGBA colour = xcore::tRGBA::kOrange;
        if (mMaxPhysTwist[joint] > mSkeletonJointData[joint].TwistAngle || mMaxPhysSwing[joint] > mSkeletonJointData[joint].SwingAngle)
        {
            // Past the limits.
            colour = xcore::tRGBA::kWhite;
            TheDebugOverlay::Get().DrawText2D(1150, y, xcore::tRGBA::kGreen, false, "(%1.2f, %1.2f)", mSkeletonJointData[joint].SwingAngle, mSkeletonJointData[joint].TwistAngle);
        }
        else if (mMaxPhysTwist[joint] < mSkeletonJointData[joint].TwistAngle * 0.85f || mMaxPhysSwing[joint] < mSkeletonJointData[joint].SwingAngle * 0.85f)
        {
            // Well inside the limits.
            colour = xcore::tRGBA::kRed;
            TheDebugOverlay::Get().DrawText2D(1150, y, xcore::tRGBA::kOrange, false, "(%1.2f, %1.2f)", mSkeletonJointData[joint].SwingAngle, mSkeletonJointData[joint].TwistAngle);
        }

#line 1003
        TheDebugOverlay::Get().DrawText2D(950, y, colour, false, "%d swing %1.2f twist %1.2f", joint, mMaxPhysSwing[joint], mMaxPhysTwist[joint]);
    }
}

/**
  \brief Reads the attributes into the materials (normal, ragdoll, ragdoll head), the per-part drive
         data (the ragdoll and collision strengths scaled by the ragdoll drive scalar) and bone
         data, and the per-joint data.
*/
// 0x82D92068
#line 1009
void SkeletonBody::InitAttribData()
{
    mMaterialNormal.SetRestitution(mAttribs.RestitutionNormal());
    mMaterialNormal.SetFriction(mAttribs.FrictionNormal(), mAttribs.FrictionNormal());
    mMaterialRagdoll.SetRestitution(mAttribs.RestitutionRagdoll());
    mMaterialRagdoll.SetFriction(mAttribs.FrictionRagdoll(), mAttribs.FrictionRagdoll());
    mMaterialRagdollHead.SetRestitution(mAttribs.RestitutionRagdollHead());
    mMaterialRagdollHead.SetFriction(mAttribs.FrictionRagdollHead(), mAttribs.FrictionRagdollHead());

    mSkeletonDriveData[SkeletonData::PART_NECK1] = mDriveAttribs.PART_NECK1();
    mSkeletonDriveData[SkeletonData::PART_NECK] = mDriveAttribs.PART_NECK();
    mSkeletonDriveData[SkeletonData::PART_LEFTHAND] = mDriveAttribs.PART_LEFTHAND();
    mSkeletonDriveData[SkeletonData::PART_LEFTFOREARM] = mDriveAttribs.PART_LEFTFOREARM();
    mSkeletonDriveData[SkeletonData::PART_LEFTARM] = mDriveAttribs.PART_LEFTARM();
    mSkeletonDriveData[SkeletonData::PART_LEFTSHOULDER] = mDriveAttribs.PART_LEFTSHOULDER();
    mSkeletonDriveData[SkeletonData::PART_RIGHTHAND] = mDriveAttribs.PART_RIGHTHAND();
    mSkeletonDriveData[SkeletonData::PART_RIGHTFOREARM] = mDriveAttribs.PART_RIGHTFOREARM();
    mSkeletonDriveData[SkeletonData::PART_RIGHTARM] = mDriveAttribs.PART_RIGHTARM();
    mSkeletonDriveData[SkeletonData::PART_RIGHTSHOULDER] = mDriveAttribs.PART_RIGHTSHOULDER();
    mSkeletonDriveData[SkeletonData::PART_SPINE3] = mDriveAttribs.PART_SPINE3();
    mSkeletonDriveData[SkeletonData::PART_SPINE2] = mDriveAttribs.PART_SPINE2();
    mSkeletonDriveData[SkeletonData::PART_SPINE1] = mDriveAttribs.PART_SPINE1();
    mSkeletonDriveData[SkeletonData::PART_SPINE] = mDriveAttribs.PART_SPINE();
    mSkeletonDriveData[SkeletonData::PART_LEFTTOEBASE] = mDriveAttribs.PART_LEFTTOEBASE();
    mSkeletonDriveData[SkeletonData::PART_LEFTFOOT] = mDriveAttribs.PART_LEFTFOOT();
    mSkeletonDriveData[SkeletonData::PART_LEFTLEG] = mDriveAttribs.PART_LEFTLEG();
    mSkeletonDriveData[SkeletonData::PART_LEFTUPLEG] = mDriveAttribs.PART_LEFTUPLEG();
    mSkeletonDriveData[SkeletonData::PART_RIGHTTOEBASE] = mDriveAttribs.PART_RIGHTTOEBASE();
    mSkeletonDriveData[SkeletonData::PART_RIGHTFOOT] = mDriveAttribs.PART_RIGHTFOOT();
    mSkeletonDriveData[SkeletonData::PART_RIGHTLEG] = mDriveAttribs.PART_RIGHTLEG();
    mSkeletonDriveData[SkeletonData::PART_RIGHTUPLEG] = mDriveAttribs.PART_RIGHTUPLEG();
    mSkeletonDriveData[SkeletonData::PART_HIPS] = mDriveAttribs.PART_HIPS();
#line 1043
    const float ragdollDriveScalar = mDriveAttribs.RagdollDriveScalar();
#line 1046
    for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LOOPSTART; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
        SkeletonDriveData &driveData = mSkeletonDriveData[partIdx];
#line 1051
        driveData.RagdollDriveStrength *= ragdollDriveScalar;
        driveData.RagdollDriveStrengthStart *= ragdollDriveScalar;
        driveData.CollisionDriveStrength *= ragdollDriveScalar;
        driveData.CollisionDriveStrengthRoot *= ragdollDriveScalar;
    }
#line 1054
    mSkeletonBoneData[SkeletonData::PART_SKATEBOARD_ROOT] = mBoneAttribs.PART_SKATEBOARD_ROOT();
    mSkeletonBoneData[SkeletonData::PART_NECK1] = mBoneAttribs.PART_NECK1();
    mSkeletonBoneData[SkeletonData::PART_NECK] = mBoneAttribs.PART_NECK();
    mSkeletonBoneData[SkeletonData::PART_LEFTHAND] = mBoneAttribs.PART_LEFTHAND();
    mSkeletonBoneData[SkeletonData::PART_LEFTFOREARM] = mBoneAttribs.PART_LEFTFOREARM();
    mSkeletonBoneData[SkeletonData::PART_LEFTARM] = mBoneAttribs.PART_LEFTARM();
    mSkeletonBoneData[SkeletonData::PART_LEFTSHOULDER] = mBoneAttribs.PART_LEFTSHOULDER();
    mSkeletonBoneData[SkeletonData::PART_RIGHTHAND] = mBoneAttribs.PART_RIGHTHAND();
    mSkeletonBoneData[SkeletonData::PART_RIGHTFOREARM] = mBoneAttribs.PART_RIGHTFOREARM();
    mSkeletonBoneData[SkeletonData::PART_RIGHTARM] = mBoneAttribs.PART_RIGHTARM();
    mSkeletonBoneData[SkeletonData::PART_RIGHTSHOULDER] = mBoneAttribs.PART_RIGHTSHOULDER();
    mSkeletonBoneData[SkeletonData::PART_SPINE3] = mBoneAttribs.PART_SPINE3();
    mSkeletonBoneData[SkeletonData::PART_SPINE2] = mBoneAttribs.PART_SPINE2();
    mSkeletonBoneData[SkeletonData::PART_SPINE1] = mBoneAttribs.PART_SPINE1();
    mSkeletonBoneData[SkeletonData::PART_SPINE] = mBoneAttribs.PART_SPINE();
    mSkeletonBoneData[SkeletonData::PART_LEFTTOEBASE] = mBoneAttribs.PART_LEFTTOEBASE();
    mSkeletonBoneData[SkeletonData::PART_LEFTFOOT] = mBoneAttribs.PART_LEFTFOOT();
    mSkeletonBoneData[SkeletonData::PART_LEFTLEG] = mBoneAttribs.PART_LEFTLEG();
    mSkeletonBoneData[SkeletonData::PART_LEFTUPLEG] = mBoneAttribs.PART_LEFTUPLEG();
    mSkeletonBoneData[SkeletonData::PART_RIGHTTOEBASE] = mBoneAttribs.PART_RIGHTTOEBASE();
    mSkeletonBoneData[SkeletonData::PART_RIGHTFOOT] = mBoneAttribs.PART_RIGHTFOOT();
    mSkeletonBoneData[SkeletonData::PART_RIGHTLEG] = mBoneAttribs.PART_RIGHTLEG();
    mSkeletonBoneData[SkeletonData::PART_RIGHTUPLEG] = mBoneAttribs.PART_RIGHTUPLEG();
    mSkeletonBoneData[SkeletonData::PART_HIPS] = mBoneAttribs.PART_HIPS();
#line 1081
    mSkeletonJointData[SkeletonJointData::JOINT_NECK_NECK1] = mJointAttribs.JOINT_NECK_NECK1();
    mSkeletonJointData[SkeletonJointData::JOINT_SPINE3_NECK] = mJointAttribs.JOINT_SPINE3_NECK();
    mSkeletonJointData[SkeletonJointData::JOINT_LEFT_FOREARM_HAND] = mJointAttribs.JOINT_LEFT_FOREARM_HAND();
    mSkeletonJointData[SkeletonJointData::JOINT_LEFT_ARM_FOREARM] = mJointAttribs.JOINT_LEFT_ARM_FOREARM();
    mSkeletonJointData[SkeletonJointData::JOINT_LEFT_SHOULDER_ARM] = mJointAttribs.JOINT_LEFT_SHOULDER_ARM();
    mSkeletonJointData[SkeletonJointData::JOINT_SPINE3_LEFT_SHOULDER] = mJointAttribs.JOINT_SPINE3_LEFT_SHOULDER();
    mSkeletonJointData[SkeletonJointData::JOINT_RIGHT_FOREARM_HAND] = mJointAttribs.JOINT_RIGHT_FOREARM_HAND();
    mSkeletonJointData[SkeletonJointData::JOINT_RIGHT_ARM_FOREARM] = mJointAttribs.JOINT_RIGHT_ARM_FOREARM();
    mSkeletonJointData[SkeletonJointData::JOINT_RIGHT_SHOULDER_ARM] = mJointAttribs.JOINT_RIGHT_SHOULDER_ARM();
    mSkeletonJointData[SkeletonJointData::JOINT_SPINE3_RIGHT_SHOULDER] = mJointAttribs.JOINT_SPINE3_RIGHT_SHOULDER();
    mSkeletonJointData[SkeletonJointData::JOINT_SPINE2_SPINE3] = mJointAttribs.JOINT_SPINE2_SPINE3();
    mSkeletonJointData[SkeletonJointData::JOINT_SPINE1_SPINE2] = mJointAttribs.JOINT_SPINE1_SPINE2();
    mSkeletonJointData[SkeletonJointData::JOINT_SPINE_SPINE1] = mJointAttribs.JOINT_SPINE_SPINE1();
    mSkeletonJointData[SkeletonJointData::JOINT_HIPS_SPINE] = mJointAttribs.JOINT_HIPS_SPINE();
    mSkeletonJointData[SkeletonJointData::JOINT_LEFT_FOOT_TOE_BASE] = mJointAttribs.JOINT_LEFT_FOOT_TOE_BASE();
    mSkeletonJointData[SkeletonJointData::JOINT_LEFT_LEG_FOOT] = mJointAttribs.JOINT_LEFT_LEG_FOOT();
    mSkeletonJointData[SkeletonJointData::JOINT_LEFT_UPLEG_LEG] = mJointAttribs.JOINT_LEFT_UPLEG_LEG();
    mSkeletonJointData[SkeletonJointData::JOINT_HIPS_LEFT_LEG] = mJointAttribs.JOINT_HIPS_LEFT_LEG();
    mSkeletonJointData[SkeletonJointData::JOINT_RIGHT_FOOT_TOE_BASE] = mJointAttribs.JOINT_RIGHT_FOOT_TOE_BASE();
    mSkeletonJointData[SkeletonJointData::JOINT_RIGHT_LEG_FOOT] = mJointAttribs.JOINT_RIGHT_LEG_FOOT();
    mSkeletonJointData[SkeletonJointData::JOINT_RIGHT_UPLEG_LEG] = mJointAttribs.JOINT_RIGHT_UPLEG_LEG();
    mSkeletonJointData[SkeletonJointData::JOINT_HIPS_RIGHT_LEG] = mJointAttribs.JOINT_HIPS_RIGHT_LEG();
}

/**
  \brief Logs the skeleton's island state and hat flags for sync checking.
  \param log  The sync log.
*/
// 0x82D92DF0
#define SKELETONBODY_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

#line 1105
void SkeletonBody::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "SkeletonBody", TableSyncToken::PUSH));
#line 1109
    log.AddToken(MakeTableToken(log, "Extreme", TableSyncToken::PUSH));
#line 1111
    GetIsland()->AppendSyncLog(this, log);
    GetIsland()->SyncCheckCache(log, GetAssembly());
#line 1114
    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
#line 1116
    SKELETONBODY_SYNC_VALUE(mHatPresent);
    SKELETONBODY_SYNC_VALUE(mLastEnableHatCollision);
#line 1119
    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef SKELETONBODY_SYNC_VALUE

/**
  \brief Applies a network contact command to the skeleton: one contact, or the list a remote
         skeleton sent.
  \param command  The command (Command_Contact or Command_SkeletonContacts).
*/
// 0x82D93180
#line 1123
void SkeletonBody::OnCommand(const Sk8::Command &command)
{
    switch (command.GetType())
    {
    case Command_Contact:
        {
#line 1130
            ContactData data;
            command.GetData(data);
#line 1134
            GetIsland()->AddNetworkContact(GetAssembly()->Part(data.mPartIndex).GetBody(), data.mPoint, data.mNormal);
        }
        break;
    case Command_SkeletonContacts:
        {
#line 1140
            SkeletonContactsData data;
            command.GetData(data);
            for (unsigned int contact = 0; contact < data.mCount; ++contact)
            {
                GetIsland()->AddNetworkContact(GetAssembly()->Part(data.mPartIndex[contact]).GetBody(), data.mPoint[contact], data.mNormal[contact]);
            }
        }
        break;
    default:
        XCORE_ASSERT(xFAIL);
        break;
    }
}

/// The command receiver ID: the first skeleton ID plus the owner's player ID.
// 0x82D8CB78
#line 1154
unsigned int SkeletonBody::GetReceiverID() const
{
    return CommandID_PhysicsSkeleton_0 + GetOwnerEntity()->GetPlayerID();
}

/**
  \brief Clears the bits of a pair of parts both ways (they do not collide).
  \param bitTable  The culling table.
  \param i         One part.
  \param j         The other part.
*/
// 0x82D93298
#line 1165
static void ClearBits(rw::BitTable *bitTable, int i, int j)
{
    bitTable->ClearBit(i, j);
    bitTable->ClearBit(j, i);
}

/**
  \brief Gets the animated skeleton's part culling table from the inventory, building it the first
         time: a set bit lets two parts collide; the forearms pass through the lower spine, the hips
         and the upper leg on their side.
*/
// 0x82DB6010
#line 1173
void SkeletonBody::CreateNormalCullingTable()
{
    Inventory &inventory = TheSimulation::Get().GetInventory();
    if (!inventory.FindResource(kCullingTableNormal, mCullingTableNormal))
    {
        const rw::ResourceDescriptor desc = rw::BitTable::GetResourceDescriptor(SkeletonData::NUM_PHYSICS_BONES, SkeletonData::NUM_PHYSICS_BONES);
        const rw::Resource resource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Allocate(desc);
        mCullingTableNormal = inventory.AddResource(rw::BitTable::Initialize(resource, SkeletonData::NUM_PHYSICS_BONES, SkeletonData::NUM_PHYSICS_BONES), kCullingTableNormal);
#line 1183
        // Every pair of parts collides...
        for (int i = 0; i < SkeletonData::NUM_PHYSICS_BONES; ++i)
            for (int j = 0; j < SkeletonData::NUM_PHYSICS_BONES; ++j)
                mCullingTableNormal->SetBit(i, j);

#line 1189
        // ...but the forearms never meet the spine and hips, nor the upper legs on their side.
        ClearBits(mCullingTableNormal.Get(), SkeletonData::PART_SPINE, SkeletonData::PART_LEFTFOREARM);
        ClearBits(mCullingTableNormal.Get(), SkeletonData::PART_SPINE, SkeletonData::PART_RIGHTFOREARM);
        ClearBits(mCullingTableNormal.Get(), SkeletonData::PART_HIPS, SkeletonData::PART_LEFTFOREARM);
        ClearBits(mCullingTableNormal.Get(), SkeletonData::PART_HIPS, SkeletonData::PART_RIGHTFOREARM);
        ClearBits(mCullingTableNormal.Get(), SkeletonData::PART_LEFTFOREARM, SkeletonData::PART_LEFTUPLEG);
        ClearBits(mCullingTableNormal.Get(), SkeletonData::PART_RIGHTFOREARM, SkeletonData::PART_RIGHTUPLEG);
    }
}

/**
  \brief Gets the ragdoll's part culling table from the inventory, building it the first time: a set
         bit lets two parts collide; neighbouring limbs, the hands and arms against the upper body,
         and the legs against each other and the arms pass through.
*/
// 0x82DB63C0
#line 1203
void SkeletonBody::CreateRagdollCullingTable()
{
#line 1207
    Inventory &inventory = TheSimulation::Get().GetInventory();
    if (!inventory.FindResource(kCullingTableRagdoll, mCullingTableRagDoll))
    {
        const rw::ResourceDescriptor desc = rw::BitTable::GetResourceDescriptor(SkeletonData::NUM_PHYSICS_BONES, SkeletonData::NUM_PHYSICS_BONES);
        const rw::Resource resource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Allocate(desc);
        mCullingTableRagDoll = inventory.AddResource(rw::BitTable::Initialize(resource, SkeletonData::NUM_PHYSICS_BONES, SkeletonData::NUM_PHYSICS_BONES), kCullingTableRagdoll);
#line 1215
        // Every pair of parts collides...
        for (int i = 0; i < SkeletonData::NUM_PHYSICS_BONES; ++i)
            for (int j = 0; j < SkeletonData::NUM_PHYSICS_BONES; ++j)
                mCullingTableRagDoll->SetBit(i, j);

#line 1222
        // ...but the neck and the top of the spine.
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_NECK1, SkeletonData::PART_SPINE3);
#line 1225
        // The feet and legs against each other.
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTFOOT, SkeletonData::PART_RIGHTFOOT);
#line 1228
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTFOOT, SkeletonData::PART_RIGHTLEG);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTFOOT, SkeletonData::PART_RIGHTUPLEG);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTFOOT, SkeletonData::PART_LEFTUPLEG);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTFOOT, SkeletonData::PART_LEFTLEG);
#line 1234
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTLEG, SkeletonData::PART_RIGHTLEG);
#line 1236
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTLEG, SkeletonData::PART_RIGHTUPLEG);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTLEG, SkeletonData::PART_LEFTUPLEG);
#line 1237
        // The legs against the hands and arms.
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTLEG, SkeletonData::PART_RIGHTHAND);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTLEG, SkeletonData::PART_LEFTHAND);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTLEG, SkeletonData::PART_RIGHTARM);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTLEG, SkeletonData::PART_LEFTARM);
#line 1244
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTUPLEG, SkeletonData::PART_RIGHTHAND);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTUPLEG, SkeletonData::PART_LEFTHAND);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTUPLEG, SkeletonData::PART_RIGHTARM);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTUPLEG, SkeletonData::PART_LEFTARM);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTUPLEG, SkeletonData::PART_RIGHTFOREARM);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTUPLEG, SkeletonData::PART_LEFTFOREARM);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTUPLEG, SkeletonData::PART_LEFTHAND);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTUPLEG, SkeletonData::PART_RIGHTHAND);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTUPLEG, SkeletonData::PART_RIGHTFOREARM);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTUPLEG, SkeletonData::PART_LEFTFOREARM);
#line 1256
        // The hands against each other, the arms, the neck and the spine.
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTHAND, SkeletonData::PART_RIGHTHAND);
#line 1259
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTHAND, SkeletonData::PART_RIGHTARM);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTHAND, SkeletonData::PART_LEFTARM);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTHAND, SkeletonData::PART_RIGHTFOREARM);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTHAND, SkeletonData::PART_LEFTFOREARM);
#line 1264
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTHAND, SkeletonData::PART_NECK1);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTHAND, SkeletonData::PART_NECK1);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTHAND, SkeletonData::PART_NECK);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTHAND, SkeletonData::PART_NECK);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTHAND, SkeletonData::PART_SPINE);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTHAND, SkeletonData::PART_SPINE);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTHAND, SkeletonData::PART_SPINE1);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTHAND, SkeletonData::PART_SPINE1);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTHAND, SkeletonData::PART_SPINE2);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTHAND, SkeletonData::PART_SPINE2);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTHAND, SkeletonData::PART_SPINE3);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTHAND, SkeletonData::PART_SPINE3);
#line 1279
        // The forearms against each other, the arms, the neck and the spine.
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTFOREARM, SkeletonData::PART_LEFTFOREARM);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTFOREARM, SkeletonData::PART_LEFTARM);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTFOREARM, SkeletonData::PART_RIGHTARM);
#line 1284
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTFOREARM, SkeletonData::PART_NECK1);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTFOREARM, SkeletonData::PART_NECK1);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTFOREARM, SkeletonData::PART_NECK);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTFOREARM, SkeletonData::PART_NECK);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTFOREARM, SkeletonData::PART_SPINE);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTFOREARM, SkeletonData::PART_SPINE);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTFOREARM, SkeletonData::PART_SPINE1);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTFOREARM, SkeletonData::PART_SPINE1);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTFOREARM, SkeletonData::PART_SPINE2);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTFOREARM, SkeletonData::PART_SPINE2);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTFOREARM, SkeletonData::PART_SPINE3);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTFOREARM, SkeletonData::PART_SPINE3);
#line 1297
        // The arms against each other, the neck and the spine.
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTARM, SkeletonData::PART_RIGHTARM);
#line 1300
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTARM, SkeletonData::PART_NECK1);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTARM, SkeletonData::PART_NECK1);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTARM, SkeletonData::PART_NECK);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTARM, SkeletonData::PART_NECK);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTARM, SkeletonData::PART_SPINE);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTARM, SkeletonData::PART_SPINE);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTARM, SkeletonData::PART_SPINE1);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTARM, SkeletonData::PART_SPINE1);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTARM, SkeletonData::PART_SPINE2);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTARM, SkeletonData::PART_SPINE2);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_LEFTARM, SkeletonData::PART_SPINE3);
        ClearBits(mCullingTableRagDoll.Get(), SkeletonData::PART_RIGHTARM, SkeletonData::PART_SPINE3);
    }
}

} // namespace Physics
} // namespace Sk8
