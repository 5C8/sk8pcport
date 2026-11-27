// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::SkeletonDrives: the bone drives of the skater's skeleton and the hip and skateboard hooks.

#include "physicsskeletondrives.h"

#include "physicsskeletonbody.h"
#include "physicsskeletoncollision.h"
#include "entity/Entity.h"
#include "generated/attribsys/classes/animation.h"
#include "generated/attribsys/classes/physics_animation.h"
#include "generated/attribsys/classes/physics_skeleton.h"
#include "physics/physicsisland.h"
#include "physics/physicsutility.h"
#include "rw/collision/box.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/physics/assembly.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/inertiautils.h"
#include "rw/physics/part.h"
#include "rw/physics/partdefinition.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/world.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/singletons/thexallocator.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"
#include "util/synclog.h"

namespace Sk8 {

typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Physics {

/// The number of hook drives: the hips hook and the skateboard hook.
enum { NUM_HOOKS = 2 };

/// The parts of the hooks assembly.
enum
{
    HOOK_HIPS = 0,
    HOOK_SKATEBOARD = 1,
};

/**
  \brief Creates the drives of a skeleton: the bone drives and the hooks.
  \param owner         The entity that owns the skeleton (its island simulates the drives).
  \param skeletonData  The skeleton data.
  \param skeletonBody  The skeleton body whose parts the drives join.
*/
// 0x82DAE270
#line 19
SkeletonDrives::SkeletonDrives(Sk8::Entity *owner, SkeletonData &skeletonData, SkeletonBody *skeletonBody)
    : mOwner(owner)
    , mIsland(owner->GetPhysicsIsland())
    , mSkeletonBody(skeletonBody)
    , mSkeletonData(skeletonData)
    , m_RagdollStr(0.0f)
{
    for (SkeletonData::PartIndex partIdx = SkeletonData::FIRST_PART_INDEX; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
        mIKActive[partIdx] = false;
    }

    Init();
}

/**
  \brief Sets up the bone drives and creates the hooks.
*/
// 0x82DA8948
#line 35
void SkeletonDrives::Init()
{
    InitDrives();
    InitHooks();
}

/**
  \brief Removes the hooks (the bone drives remove themselves).
*/
// 0x82DA5778
#line 43
SkeletonDrives::~SkeletonDrives()
{
    Release();
}

/**
  \brief Removes the hook drives and the hooks assembly from the world and frees the assembly, its
         volumes and its definition.
*/
// 0x82D9CB20
#line 48
void SkeletonDrives::Release()
{
    rw::physics::World *world = mIsland.GetRWPhysicsWorld();

    for (int hookIdx = 0; hookIdx < NUM_HOOKS; ++hookIdx)
    {
        world->Simulation().RemoveDrive(mHookDrives[hookIdx]);
    }

    world->RemoveAssembly(*mHooksAssembly);

    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
    allocator.Free(rw::Resource(mHooksAssembly));

    for (unsigned int partIdx = 0; partIdx < mHooksAssemblyDefinition->GetNumParts(); ++partIdx)
    {
        rw::collision::Volume *volume = mHooksAssemblyDefinition->PartDef(partIdx).GetVolume();
        volume->Release();
        allocator.Free(rw::Resource(volume));
    }

    allocator.Free(rw::Resource(mHooksAssemblyDefinition));
}

/**
  \brief Sets up the two drives of every part that has a parent: a LOCAL drive to its parent
         (ANGULAR_ANIM_FOLLOW) and a LOCAL_ROOT drive to the hips (NORMAL_ANIM_FOLLOW), both framed
         on the physics pose.
*/
// 0x82DA57E8
#line 79
void SkeletonDrives::InitDrives()
{
    rw::math::vpu::Matrix44Affine *poseBuffer = mSkeletonData.GetPhysicsPoseBuffer();

    for (SkeletonData::PartIndex partIdx = SkeletonData::FIRST_PART_INDEX; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
        const SkeletonData::PartIndex parentPartIdx = mSkeletonData.GetParentPartIndex(partIdx);

        if (parentPartIdx != SkeletonData::INVALID_PART_INDEX)
        {
            mBoneDrives[partIdx].SetUpDrive(&mIsland, &mSkeletonData, BoneDrives::LOCAL, BoneDrives::ANGULAR_ANIM_FOLLOW,
                                            parentPartIdx, partIdx, poseBuffer[parentPartIdx], poseBuffer[partIdx]);
            mBoneDrives[partIdx].SetUpDrive(&mIsland, &mSkeletonData, BoneDrives::LOCAL_ROOT, BoneDrives::NORMAL_ANIM_FOLLOW,
                                            SkeletonData::PART_HIPS, partIdx, poseBuffer[SkeletonData::PART_HIPS], poseBuffer[partIdx]);
        }
    }
}

/**
  \brief Creates the hooks: a static two-part assembly (small boxes) with a hard drive from its
         first part to the hips and from its second part to the skateboard root, then gives every
         part that has a parent its rigid body and creates its LOCAL and LOCAL_ROOT drives.
*/
// 0x82D9CD08
#line 131
void SkeletonDrives::InitHooks()
{
    rw::physics::World *world = mIsland.GetRWPhysicsWorld();
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);

    mHooksAssemblyDefinition = PhysicsUtility::CreateAssemblyDefinition(allocator, NUM_HOOKS, 0);

    for (int hookIdx = 0; hookIdx < NUM_HOOKS; ++hookIdx)
    {
        rw::physics::PartDefinition &partDef = mHooksAssemblyDefinition->PartDef(hookIdx);
        rw::collision::BoxVolume *box = PhysicsUtility::CreateCollisionBox(allocator, 0.1f, 0.1f, 0.1f);
        box->SetEnabled(false);
        partDef.SetVolume(box);
        rw::physics::ComputeMassProperties(partDef, 100.0f, 1.0f, NULL);

        mHooksDFrames[hookIdx].SetParentFrame(rw::math::vpu::GetMatrix44Affine_Identity());
        mHooksDFrames[hookIdx].SetChildFrame(rw::math::vpu::GetMatrix44Affine_Identity());
        mHooksDDynamics[hookIdx].LinearParams().SetHard(10.0f, 0.0f, 10.0f);
        mHooksDDynamics[hookIdx].AngularParams().SetHard(10.0f, 0.0f, 10.0f);
    }

    mHooksAssembly = PhysicsUtility::CreateAssembly(allocator, mHooksAssemblyDefinition);
    mHooksAssembly->SetGroup(GR_NO_COLLISION);
    world->InsertAssembly(*mHooksAssembly, rw::physics::STATIC_BODY);

    mHookDrives[HOOK_HIPS] = world->Simulation().AddDrive(mHooksAssembly->Part(HOOK_HIPS).GetBody(),
                                                         mSkeletonBody->GetAssembly()->Part(SkeletonData::PART_HIPS).GetBody(),
                                                         &mHooksDFrames[HOOK_HIPS], &mHooksDDynamics[HOOK_HIPS]);
    mHookDrives[HOOK_SKATEBOARD] = world->Simulation().AddDrive(mHooksAssembly->Part(HOOK_SKATEBOARD).GetBody(),
                                                               mSkeletonBody->GetAssembly()->Part(SkeletonData::PART_SKATEBOARD_ROOT).GetBody(),
                                                               &mHooksDFrames[HOOK_SKATEBOARD], &mHooksDDynamics[HOOK_SKATEBOARD]);

    for (SkeletonData::PartIndex partIdx = SkeletonData::FIRST_PART_INDEX; partIdx != SkeletonData::PART_HIPS; ++partIdx)
    {
        if (mSkeletonData.GetParentPartIndex(partIdx) != SkeletonData::INVALID_PART_INDEX)
        {
            mBoneDrives[partIdx].SetRigidBody(mSkeletonBody->GetPart(partIdx).GetBody(), &mIsland);
            mBoneDrives[partIdx].CreateDrive(BoneDrives::LOCAL, mSkeletonBody->GetPart(mSkeletonData.GetParentPartIndex(partIdx)).GetBody());
            mBoneDrives[partIdx].CreateDrive(BoneDrives::LOCAL_ROOT, mSkeletonBody->GetAssembly()->Part(SkeletonData::PART_HIPS).GetBody());
        }
    }
}

/**
  \brief Drives the skeleton as a ragdoll: every part but the root and the hips gets FULL_RAGDOLL
         drives towards the pose, their strengths blended from each part's ragdoll strengths by
         strength (none when the animation attributes turn the drives off).
  \param volumeBuffer  The animated volume transforms of the parts.
  \param strength      The ragdoll strength (0 to 1).
*/
// 0x82DAE3B0
#line 187
void SkeletonDrives::UpdateRagdoll(rw::math::vpu::Matrix44Affine *volumeBuffer, float strength)
{
    PROFILE_FUNCTION();

    const Attrib::Gen::animation &animAttribs = *TheGlobalAttributeCollection::Get().animation_default;



    if (animAttribs.Use_Physics())
    {

        const bool useDrives = animAttribs.Use_Drives();









        rw::math::vpu::Matrix44Affine invPoseBuffer[SkeletonData::NUM_PART_INDEX];
        for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LOOPSTART; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
        {
            invPoseBuffer[partIdx] = rw::math::vpu::Inverse(volumeBuffer[partIdx]);
        }





        float DisabledDriveStrengths[2] = { 0.0f, 0.0f };
        const Attrib::Gen::animation &strengthAttribs = *TheGlobalAttributeCollection::Get().animation_default;

        m_RagdollStr = strength;

        // The hips (the last part) keep their drives.

        for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LOOPSTART; partIdx != SkeletonData::PART_HIPS; ++partIdx)
        {
            mBoneDrives[partIdx].SetDriveFlags(BoneDrives::FULL_RAGDOLL);

            const SkeletonDriveData &driveData = mSkeletonBody->GetDriveData(partIdx);
            float ActiveDriveStrengths[2];
            ActiveDriveStrengths[0] = ((driveData.RagdollDriveStrengthStart - driveData.RagdollDriveStrength) * strength + driveData.RagdollDriveStrength) * strengthAttribs.DriveStrengthLocal();
            ActiveDriveStrengths[1] = driveData.RagdollDriveStrengthStart * strength * strengthAttribs.DriveStrengthRootLocal();








            const float *driveStrengths = useDrives ? ActiveDriveStrengths : DisabledDriveStrengths;

            XCORE_ASSERT(mSkeletonData.GetParentPartIndex(partIdx) != SkeletonData::INVALID_PART_INDEX);
            mBoneDrives[partIdx].UpdateDrives(volumeBuffer, invPoseBuffer, driveStrengths[0], driveStrengths[1]);
        }
    }
}

/**
  \brief Drives the skeleton towards the pose: the hips hook hard, and every part but the root and
         the hips with NORMAL_ANIM_FOLLOW drives at the attribute strengths, or, while a collision
         weakens the drives, PARTIAL_RAGDOLL drives blended towards each part's collision strengths.
  \param volumeBuffer  The animated volume transforms of the parts.
*/
// 0x82DAE6D0
#line 252
void SkeletonDrives::Update(rw::math::vpu::Matrix44Affine *volumeBuffer)
{
    PROFILE_FUNCTION();




    if (TheGlobalAttributeCollection::Get().animation_default->Use_Physics())
    {
        rw::math::vpu::Matrix44Affine invPoseBuffer[SkeletonData::NUM_PART_INDEX];
        for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LOOPSTART; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
        {
            invPoseBuffer[partIdx] = rw::math::vpu::Inverse(volumeBuffer[partIdx]);
        }












        SkeletonCollision &collision = mSkeletonBody->GetCollisionInfo();
        float DisabledDriveStrengths[2] = { 0.0f, 0.0f };
        const Attrib::Gen::animation &animAttribs = *TheGlobalAttributeCollection::Get().animation_default;
        float ActiveDriveStrengths[2] = { animAttribs.DriveStrengthLocal(), animAttribs.DriveStrengthRootLocal() };
        const float *driveStrengths = animAttribs.Use_Drives() ? ActiveDriveStrengths : DisabledDriveStrengths;
        if (collision.IsSkeletonInCollision())
        {
            HookSetLinearHardHips(1.0f);
            // Binary quirk, kept: both branches set the same hard hips drive.
        }
        else
        {
            HookSetLinearHardHips(1.0f);
        }

        // Prefetch the bone drives as the loops walk them.

        BoneDrives *boneDrives = &mBoneDrives[SkeletonData::PART_LOOPSTART];
        __dcbt(0, boneDrives);
        const float generalDriveStrength = collision.GetGeneralDriveStrength();




        if (generalDriveStrength < 1.0f)
        {
            for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LOOPSTART; partIdx != SkeletonData::PART_HIPS; ++partIdx)
            {
                __dcbt(128, boneDrives);
                boneDrives->SetDriveFlags(BoneDrives::PARTIAL_RAGDOLL);
                const SkeletonDriveData &driveData = mSkeletonBody->GetDriveData(partIdx);
                const float localStrength = ((1.0f - driveData.CollisionDriveStrength) * generalDriveStrength + driveData.CollisionDriveStrength) * ActiveDriveStrengths[0];
                const float rootStrength = ((1.0f - driveData.CollisionDriveStrengthRoot) * generalDriveStrength + driveData.CollisionDriveStrengthRoot) * ActiveDriveStrengths[1];


                XCORE_ASSERT(mSkeletonData.GetParentPartIndex(partIdx) != SkeletonData::INVALID_PART_INDEX);
                boneDrives->UpdateDrives(volumeBuffer, invPoseBuffer, localStrength, rootStrength);
                ++boneDrives;
            }
        }
        else
        {
            for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LOOPSTART; partIdx != SkeletonData::PART_HIPS; ++partIdx)
            {
                __dcbt(128, boneDrives);
                boneDrives->SetDriveFlags(BoneDrives::NORMAL_ANIM_FOLLOW);
                XCORE_ASSERT(mSkeletonData.GetParentPartIndex(partIdx) != SkeletonData::INVALID_PART_INDEX);
                boneDrives->UpdateDrives(volumeBuffer, invPoseBuffer, driveStrengths[0], driveStrengths[1]);
                ++boneDrives;
            }
        }



        if (TheGlobalAttributeCollection::Get().physics_skeleton_default->ShowDriveInfo())
        {

            for (SkeletonData::PartIndex partIdx = SkeletonData::FIRST_PART_INDEX; partIdx != SkeletonData::NUM_PART_INDEX; ++partIdx)
            {
                mBoneDrives[partIdx].DebugDisplay(300, 240 + partIdx * 14);
            }
        }
    }
}

/**
  \brief Moves the hips hook.
  \param mtx  Its new transform.
*/
// 0x82DA59F0
#line 344
void SkeletonDrives::HookSetHipsTransform(const rw::math::vpu::Matrix44Affine &mtx)
{
    mHooksAssembly->Part(HOOK_HIPS).SetTransform(mtx);
}

/**
  \brief Moves the skateboard hook.
  \param mtx  Its new transform.
*/
// 0x82DA5A40
#line 349
void SkeletonDrives::HookSetSkateboardTransform(const rw::math::vpu::Matrix44Affine &mtx)
{
    mHooksAssembly->Part(HOOK_SKATEBOARD).SetTransform(mtx);
}

/**
  \brief The transform of the hips hook.
*/
// 0x82D932E0
#line 354
rw::math::vpu::Matrix44Affine SkeletonDrives::HookGetHipsTransform()
{
    return mHooksAssembly->Part(HOOK_HIPS).GetTransform();
}

/**
  \brief The transform of the skateboard hook.
*/
// 0x82D93340
#line 359
rw::math::vpu::Matrix44Affine SkeletonDrives::HookGetSkateboardTransform()
{
    return mHooksAssembly->Part(HOOK_SKATEBOARD).GetTransform();
}

/**
  \brief Makes the hips hook's linear drive a hard drive scaled by str.
  \param str  The strength (1 = displacement and strength 10).
*/
// 0x82D933A0
#line 364
void SkeletonDrives::HookSetLinearHardHips(float str)
{
    mHooksDDynamics[HOOK_HIPS].LinearParams().SetHard(str * 10.0f, 0.0f, str * 10.0f);
}

/**
  \brief Makes the hips hook's angular drive a hard drive scaled by str.
  \param str  The strength (1 = displacement and strength 10).
*/
// 0x82D933D8
#line 369
void SkeletonDrives::HookSetAngularHardHips(float str)
{
    mHooksDDynamics[HOOK_HIPS].AngularParams().SetHard(str * 10.0f, 0.0f, str * 10.0f);
}

/**
  \brief Makes the hips hook's angular drive a soft drive: the physics_animation hook spring and
         strength scaled by str (clamped to 0..1), damped below critical damping.
  \param str  The strength.
*/
// 0x82D9D3B8
#line 375
void SkeletonDrives::HookSetAngularSoftHips(float str)
{
    str = rw::math::fpu::Clamp(str, 0.0f, 1.0f);
    const Attrib::Gen::physics_animation &attribs = *TheGlobalAttributeCollection::Get().physics_animation_default;

    const float dsp = attribs.HookSoftDsp();

    mHooksDDynamics[HOOK_HIPS].AngularParams().SetSoft(dsp * str, rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(dsp)) * 2.0f - dsp * 0.016f, attribs.HookSoftStr() * str);
}

/**
  \brief Makes the hips hook's linear drive a soft drive: the physics_animation hook spring and
         strength scaled by str (clamped to 0..1), damped below critical damping.
  \param str  The strength.
*/
// 0x82D9D590
#line 386
void SkeletonDrives::HookSetLinearSoftHips(float str)
{
    str = rw::math::fpu::Clamp(str, 0.0f, 1.0f);
    const Attrib::Gen::physics_animation &attribs = *TheGlobalAttributeCollection::Get().physics_animation_default;

    const float dsp = attribs.HookSoftDsp();

    mHooksDDynamics[HOOK_HIPS].LinearParams().SetSoft(dsp * str, rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(dsp)) * 2.0f - dsp * 0.016f, attribs.HookSoftStr() * str);
}

/// Logs a value: its bytes into the checksum and a value token with the given name.
#define SKELETONDRIVES_SYNC_NAMED(name, value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, name, value))

/**
  \brief Logs the drives for network synchronization checks: the frames of the hooks in use, the
         ragdoll strength and every bone drive.
  \param log  The sync log.
*/
// 0x82DA5A90
#line 399
void SkeletonDrives::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "SkeletonDrives", TableSyncToken::PUSH));

    log.AddToken(MakeTableToken(log, "mHooksDFrames", TableSyncToken::PUSH));

    for (int hookIdx = 0; hookIdx < NUM_HOOKS; ++hookIdx)
    {
        if (mHookDrives[hookIdx] != NULL)
        {
            const rw::physics::DriveFrames &frames = mHooksDFrames[hookIdx];
            SKELETONDRIVES_SYNC_NAMED("Frame::ChildPos", frames.GetChildPosition());
            SKELETONDRIVES_SYNC_NAMED("Frame::ChildRot", frames.GetChildOrientation());
            SKELETONDRIVES_SYNC_NAMED("Frame::ParentPos", frames.GetParentPosition());
            SKELETONDRIVES_SYNC_NAMED("Frame::Parent", frames.GetParentOrientation());
        }
    }

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));

    SKELETONDRIVES_SYNC_NAMED("m_RagdollStr", m_RagdollStr);

    for (int partIdx = 0; partIdx < SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
        mBoneDrives[partIdx].GetSyncLog(log);
    }

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef SKELETONDRIVES_SYNC_NAMED

} // namespace Physics
} // namespace Sk8
