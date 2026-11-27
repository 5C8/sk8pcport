// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::Skeleton: the skater's physics skeleton (ragdoll body, drives, IK against the deck, landing and
/// skateboard adjustment, wipeout checks) driven each frame by the animation.

#include "physicsskeleton.h"

#include "physicsskeletonbody.h"
#include "physicsskeletoncollision.h"
#include "physicsskeletondrives.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "generated/attribsys/classes/anim_motion.h"
#include "generated/attribsys/classes/physics_feetik.h"
#include "generated/attribsys/classes/physics_jump.h"
#include "generated/attribsys/classes/physics_trajectory.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/physicsisland.h"
#include "physics/physicsworld.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/systems/grindairadjust.h"
#include "physics/systems/headtracking.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/systems/physicstrajectoryselector.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/jointframes.h"
#include "rw/physics/part.h"
#include "rw/physics/rigidbodymethods.h"
#include "scaffold/core/math/twoboneik.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "state/content/skaterphysattnames.h"
#include "util/globalattributecollection.h"

#include <xboxmath.h>

namespace Sk8 {

typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;
typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

namespace Physics {

/// The attribute collection "default" (Attrib::StringToKey("default")).
#define SKELETON_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

#line 61
static cVarBoolRef kDrawSkateboardError("Physics_Skeleton", "kDrawSkateboardError", "Draw SkateboardError", false, NULL);
static cVarBoolRef kDrawSkeletonCollisionWipeout("Physics_Skeleton", "kDrawSkeletonCollisionWipeout", "Draw Skeleton Collision Wipeout", false, NULL);
static cVarBoolRef kDrawContactInfo("Physics_Skeleton", "kDrawContactInfo", "Draw Contact Info", false, NULL);
static cVarBoolRef kDrawPreFeetIK("Physics_Skeleton_IK", "kDrawPreFeetIK", "Draw Pre FeetIK Info", false, NULL);
static cVarBoolRef kDrawPostFeetIK("Physics_Skeleton_IK", "kDrawPostFeetIK", "Draw Post FeetIK Info", false, NULL);
static cVarBoolRef kDrawFeetOnDeckIK("Physics_Skeleton_IK", "kDrawFeetOnDeckIK", "Draw Feet On Deck Info", false, NULL);
static cVarBoolRef kDrawCentreOfMass("Physics_Skeleton", "kDrawCentreOfMass", "Draw Centre Of Mass", false, NULL);
static cVarBoolRef kDrawSkeletonLegContacts("Physics_Skeleton", "kDrawSkeletonLegContacts", "Draw HookToHips", false, NULL);
static cVarBoolRef kUpdatePoseBuffer("Physics_Skeleton", "kUpdatePoseBuffer", "Update Pose Buffer", true, NULL);
static cVarBoolRef kAddSkateboardErrorToSkeleton("Physics_Skeleton", "kAddSkateboardErrorToSkeleton", "Add Skateboard Error", true, NULL);
static cVarBoolRef kShowDangerZone("Animation", "kShowDangerZone", "ShowDangerZone", false, NULL);
static cVarBoolRef kDrawPostPhysIK("Physics_Skeleton_IK", "kDrawPostPhysIK", "Draw Post Physics", false, NULL);

static cVarFloatRef kToeContactThreshold("Physics_Skeleton_IK", "kToeContactThreshold", "NormalY to abort push", 0.7f, 0.0, 1.0, NULL);

/**
  \brief Creates the skeleton: attributes, identity transforms, zeroed state, the head tracking and the
         deck dimensions the foot IK tests against. The body and drives are made by Init.
  \param physical         The skater's physics.
  \param processedPhysIn  This frame's processed physics input.
  \param reckoning        The skater's reckoning system.
  \param grindAirAdjust   The grind air adjustment system.
  \param hatType          The skater's hat (passed to the body).
  \param pOwner           The skater entity.
*/
// 0x82D9FEF0
#line 143
Skeleton::Skeleton(IPhysical *physical, const ProcessedPhysIn *processedPhysIn, Reckoning *reckoning, GrindAirAdjust *grindAirAdjust, Schema::eHatType hatType, Sk8::Actor *pOwner)
    : mProcessedPhysIn(processedPhysIn)
    , mAnimAttribs(SKELETON_COLLECTION_DEFAULT, 0)
    , mPhysicsAnimAttribs(SKELETON_COLLECTION_DEFAULT, 0)
    , mPhysicsSkeletonAttribs(SKELETON_COLLECTION_DEFAULT, 0)
    , mGrindAirAdjust(grindAirAdjust)
    , mOwner(pOwner)
    , mSkeletonBody(NULL)
    , mSkeletonDrives(NULL)
    , mPhysical(physical)
    , mAnimOutPhysIn(NULL)
    , mTimeDelta(0.0f)
    , mDoIK(true)
    , mSkateboardDontPush(false)
    , mTellAnimDontPushOrBrake(false)
    , mPhysicsWorld(TheSimulation::Get().GetPhysicsWorld())
    , mNumAnimBones(0)
    , mTrajNodeBoneId(0)
    , mSkateTransformAnim(rw::math::vpu::GetMatrix44Affine_Identity())
    , mHipsTransformAnim(rw::math::vpu::GetMatrix44Affine_Identity())
    , mAnimToBoardPos(rw::math::vpu::GetMatrix44Affine_Identity())
    , mAnimToWorldTransform(rw::math::vpu::GetMatrix44Affine_Identity())
    , mWorldToAnimTransform(rw::math::vpu::GetMatrix44Affine_Identity())
    , mTrajectoryTransform(rw::math::vpu::GetMatrix44Affine_Identity())
    , mTrajectoryTransformInverse(rw::math::vpu::GetMatrix44Affine_Identity())
    , mNextTrajectoryTransform(rw::math::vpu::GetMatrix44Affine_Identity())
    , mAnimBoardToPhysicsBoard(rw::math::vpu::GetMatrix44Affine_Identity())
    , mSkateboardMtx(rw::math::vpu::GetMatrix44Affine_Identity())
    , mInverseSkateboardMtx(rw::math::vpu::GetMatrix44Affine_Identity())
    , mAnimAngleMtx(rw::math::vpu::GetMatrix44Affine_Identity())
    , mPhysicsSkateboardMtx(rw::math::vpu::GetMatrix44Affine_Identity())
    , mSkateboardOffsetTransform(rw::math::vpu::GetMatrix44Affine_Identity())
    , mComToDeckWorld(0.0f, 0.0f, 0.0f)
    , mComToDeckWorldDelta(0.0f, 0.0f, 0.0f)
    , mPredictedBoardPos(0.0f, 0.0f, 0.0f)
    , mSkateboardVelocity(0.0f, 0.0f, 0.0f)
    , mCentreOfMass(0.0f, 0.0f, 0.0f)
    , mCentreOfMassPrev(0.0f, 0.0f, 0.0f)
    , mSkateboardPosLast(0.0f, 0.0f, 0.0f)
    , mCentreOfMassLocal(0.0f, 0.0f, 0.0f)
    , mSkateboardError(0.0f, 0.0f, 0.0f)
    , mDeckLocal(0.0f, 0.0f, 0.0f)
    , mHipsOffset(0.0f, 0.0f, 0.0f)
    , mLastFootLPosDeckSpace(0.0f, 0.0f, 0.0f)
    , mLastFootRPosDeckSpace(0.0f, 0.0f, 0.0f)
    , mHookToHips(0.0f, 0.0f, 0.0f)
    , mAddSkateboardErrorToSkeleton(false)
    , mSkateboardOffsetTransformJustSet(false)
    , mSkateboardOffsetTransformActiveCount(0.0f)
    , mSkateboardOffsetTransformYPosJustSet(false)
    , mSkateboardOffsetTransformYPosActiveCount(0.0f)
    , mPredictedBoardPosValid(false)
    , mUpdateHeading(true)
    , mPhysAnimState(FOLLOW_ANIMATION_DATA)
    , mReckoning(reckoning)
    , mHeadTracking(new (kMemCategory_Physics, "HeadTracking", EA::Allocator::MEM_PERM) HeadTracking())
    , mNeedAirCollision(false)
    , mJumpAdjustX(0.0f)
    , mJumpAdjustZ(0.0f)
    , mAnimDeckZYLast(0.0f)
    , mTeleportReset(false)
    , mUsePhysicsTruckTilt(true)
    , mWantRespawn(false)
#line 146
{
    mHatType = hatType;
    ResetIK();

    // The deck's box (middle) part and its ends, for the feet-on-deck tests.
#line 154
    mDeckBoxHalfWidth = TheGlobalAttributeCollection::Get().physicsdeck_default->DeckWidth() * 0.5f;
    mDeckBoxHalfLength = TheGlobalAttributeCollection::Get().physicsdeck_default->DeckMidLength() * 0.5f;
    mDeckTotalHalfLength = TheGlobalAttributeCollection::Get().physicsdeck_default->DeckFrontEndSize() + mDeckBoxHalfLength;
    const float angle = rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(TheGlobalAttributeCollection::Get().physicsdeck_default->DeckFrontEndAngle()));

    // Slope of the deck's kicked-up ends, the angle kept clear of 0 and 90 degrees.
#line 160
    mDeckEndSlope = rw::math::vpu::Tan(rw::math::vpu::VecFloat(rw::math::Clamp(angle, 0.01f, rw::math::HALF_PI - 0.01f)));
#line 165
}

/**
  \brief Destroys the drives, the body and the head tracking.
*/
// 0x82DA9368
#line 167
Skeleton::~Skeleton()
{
    delete mSkeletonDrives;
    delete mSkeletonBody;
    delete mHeadTracking;
}

/**
  \brief The owner's controller input.
  \return  The skater's InputSK8.
*/
// 0x82D8C710
#line 176
Sk8::Input::InputSK8 *Skeleton::GetInput()
{
    return mOwner->GetInput();
}

/**
  \brief Rebuilds the body and the drives (attribute reload), resets the skeleton and the IK.
*/
// 0x82DB8388
#line 186
void Skeleton::Reload()
{
    delete mSkeletonDrives;
    delete mSkeletonBody;

    mSkeletonBody = new (kMemCategory_Physics, "SkeletonBody", EA::Allocator::MEM_PERM) SkeletonBody(mOwner, mSkeletonData, mSkeletonState, mHatType);
    mSkeletonDrives = new (kMemCategory_Physics, "SkeletonDrives", EA::Allocator::MEM_PERM) SkeletonDrives(mOwner, mSkeletonData, mSkeletonBody);

    ResetSkeleton();
    for (int i = 0; i < NUM_IK_PARTS; ++i)
    {
        mIKEnabled[i] = false;
        mIKBlendValue[i] = 0.0f;
    }
    mDoIK = true;
}

/**
  \brief Sets the skeleton up for a character: the skeleton data from the hierarchy and physics parameters,
         the skateboard and head bones, the body and the drives, the pose buffers, the IK bones and parts,
         then the transforms (Set), masses and physics records.
  \param hir   The animation hierarchy.
  \param pp    The physics parameters (one bone per physics part).
  \param pose  The initial pose.
*/
// 0x82DB84F0
#line 208
void Skeleton::Init(const Anim::HierarchyData *hir, const Anim::PhysicsParamData_ *pp, const Anim::PoseBufferExt<rw::math::vpu::Matrix44Affine> &pose)
{
    mSkeletonData.Init(hir, pp, pose);

    mNumAnimBones = hir->GetNbBones();
    mTrajNodeBoneId = 0;

#line 214
    mTruckBackIdx = hir->GetBone(Util::FastString<30>("Truck_Back"));
    mTruckFrontIdx = hir->GetBone(Util::FastString<30>("Truck_Front"));
    mWheelFrontLeftIdx = hir->GetBone(Util::FastString<30>("Left_WheelFront"));
    mWheelFrontRightIdx = hir->GetBone(Util::FastString<30>("Right_WheelFront"));
    mWheelBackLeftIdx = hir->GetBone(Util::FastString<30>("Left_WheelBack"));
    mWheelBackRightIdx = hir->GetBone(Util::FastString<30>("Right_WheelBack"));
    mHeadIdx = hir->GetBone(Util::FastString<30>("Head"));
    mHeadParentIdx = hir->GetParent(mHeadIdx);

    XCORE_ASSERT(SkeletonData::NUM_PHYSICS_BONES == pp->GetNbBones());

    mSkeletonBody = new (kMemCategory_Physics, "SkeletonBody", EA::Allocator::MEM_PERM) SkeletonBody(mOwner, mSkeletonData, mSkeletonState, mHatType);
    mSkeletonDrives = new (kMemCategory_Physics, "SkeletonDrives", EA::Allocator::MEM_PERM) SkeletonDrives(mOwner, mSkeletonData, mSkeletonBody);

#line 230
    for (int bone = 0; bone < SkeletonData::NUM_PHYSICS_BONES; ++bone)
    {
        mAnimPoseBuffer[bone] = rw::math::vpu::GetMatrix44Affine_Identity();
        mAnimVolumesPoseBuffer[bone] = rw::math::vpu::GetMatrix44Affine_Identity();
    }

    // The IK limbs: the bones the physics moves and the animation bones they reach for.
    mIKBoneIds[IK_BONE_FOOT_LEFT] = mSkeletonData.GetBoneId(SkeletonData::PART_LEFTTOEBASE);
    mIKBoneIds[IK_BONE_FOOT_RIGHT] = mSkeletonData.GetBoneId(SkeletonData::PART_RIGHTTOEBASE);
    mIKBoneIds[IK_BONE_HAND_LEFT] = mSkeletonData.GetBoneId(SkeletonData::PART_LEFTHAND);
    mIKBoneIds[IK_BONE_HAND_RIGHT] = mSkeletonData.GetBoneId(SkeletonData::PART_RIGHTHAND);

    mIKTargetBoneIds[IK_BONE_FOOT_LEFT] = hir->GetBone(Util::FastString<30>("LeftToeBase_Reparented"));
    mIKTargetBoneIds[IK_BONE_FOOT_RIGHT] = hir->GetBone(Util::FastString<30>("RightToeBase_Reparented"));
    mIKTargetBoneIds[IK_BONE_HAND_LEFT] = hir->GetBone(Util::FastString<30>("LeftHand_Reparented"));
    mIKTargetBoneIds[IK_BONE_HAND_RIGHT] = hir->GetBone(Util::FastString<30>("RightHand_Reparented"));

    mIKPartIdx[IK_BONE_FOOT_LEFT] = SkeletonData::PART_LEFTTOEBASE;
    mIKPartIdx[IK_BONE_FOOT_RIGHT] = SkeletonData::PART_RIGHTTOEBASE;
    mIKPartIdx[IK_BONE_HAND_LEFT] = SkeletonData::PART_LEFTHAND;
    mIKPartIdx[IK_BONE_HAND_RIGHT] = SkeletonData::PART_RIGHTHAND;

    // The feet bend at the ankle (two-bone IK); the hands have no IK parent.
    mIKPartParentIdx[IK_BONE_FOOT_LEFT] = SkeletonData::PART_LEFTFOOT;
    mIKPartParentIdx[IK_BONE_FOOT_RIGHT] = SkeletonData::PART_RIGHTFOOT;
    mIKPartParentIdx[IK_BONE_HAND_LEFT] = SkeletonData::INVALID_PART_INDEX;
    mIKPartParentIdx[IK_BONE_HAND_RIGHT] = SkeletonData::INVALID_PART_INDEX;

#line 257
    Set(hir);

    mSkeletonState.InitializeMasses();
    // Twice, so the previous record matches the current one.
    mSkeletonState.UpdatePhysicsRecord(mSkeletonBody->GetAssembly(), mProcessedPhysIn->mUpVector);
    mSkeletonState.UpdatePhysicsRecord(mSkeletonBody->GetAssembly(), mProcessedPhysIn->mUpVector);

    for (int i = 0; i < NUM_IK_PARTS; ++i)
    {
        mIKEnabled[i] = false;
        mIKBlendValue[i] = 0.0f;
    }
    mDoIK = true;
}

#line 268
static cVarBoolRef kWipeoutOnCollision("Physics_ATEST", "kWipeoutOnCollision", "Wipeout On COllision", false, NULL);

/**
  \brief After the physics step: resets the skeleton on bad data (asking for a respawn), measures the
         skateboard's position error against the prediction, records the physics state and lets the
         body react to the ground and the system velocity.
  \param dt  The frame time.
*/
// 0x82DA9440
#line 276
void Skeleton::UpdatePostPhysics(float dt)
{
    if (mSkeletonBody->IsBadData())
    {
#line 279
        XCORE_PRINT("Physics", "Requesting teleport because of bad data\n");
        ResetSkeleton();
        for (int i = 0; i < NUM_IK_PARTS; ++i)
        {
            mIKEnabled[i] = false;
            mIKBlendValue[i] = 0.0f;
        }
        mDoIK = true;
        mWantRespawn = true;
    }

    mSkateboardError = mPhysical->GetSkateboard()->GetSkateboardBody()->GetPosition(SkateboardBody::DECK).GetW() - mPredictedBoardPos;

    if (kDrawSkateboardError)
    {
        PhysicsUtility::DebugDrawVector("skateboard pos error", mSkateboardError, 700, 600, 1);
    }

    UpdatePhysicsRecords();

    // In the air the body follows the hips; otherwise the skateboard.
    rw::math::vpu::Vector3 systemVelocity;
    if (mProcessedPhysIn->mPhysicsState == PHYSICS_STATE_KNOWN_AIR)
    {
        systemVelocity = mSkeletonState.GetPartVelocity(SkeletonData::PART_HIPS);
    }
    else
    {
        systemVelocity = mSkateboardVelocity;
    }

    mSkeletonBody->UpdatePostPhysics(dt, mProcessedPhysIn->mGroundPosAllStates, mReckoning->GetGroundNormal(), systemVelocity, mProcessedPhysIn->mAnimationDangerZone, mProcessedPhysIn->mIsAIPathFollowing);

    UpdateRecords(dt);
}

/**
  \brief After the wipeout check: applies the skateboard error, the post-physics foot IK (on the
         ground, or in the air while the board touches something) and hand IK (in the air with the
         board touching), the head tracking, and updates the pose buffer.
  \param dt                The frame time.
  \param wipeOutStarting   Whether a wipeout starts this frame.
*/
// 0x82DAEBD8
#line 324
void Skeleton::UpdatePostPhysics_PostWipeoutCheck(float dt, bool wipeOutStarting)
{
    if (!wipeOutStarting && !mProcessedPhysIn->mIsWipingOut)
    {
        UseSkateboardError();
    }

    const ePhysicsState physicsState = mProcessedPhysIn->mPhysicsState;
    const bool inAir = (physicsState == PHYSICS_STATE_KNOWN_AIR) || (physicsState == PHYSICS_STATE_PHYSICS_AIR);
    const bool skateboardColliding = mPhysical->GetSkateboard()->GetSkateboardBody()->GetNumberOfPartsColliding() > 0;
    if (mProcessedPhysIn->mCurrentPhysicsState != PHYSICS_STATE_TELEPORTING)
    {
        if ((!inAir || skateboardColliding) SK8_MOD_offboard(&& !::Mods::OffBoard::NoPostPhysicsFootIK(*mProcessedPhysIn)))  // MOD(offboard) H56: no post-physics foot IK off board (retail 0x82BD83E0) nor in a mount's air
        {
            DoPostPhysicsFootIK(wipeOutStarting);
        }
        if (inAir && skateboardColliding)
        {
            DoPostPhysicsHandIK();
        }
    }

    rw::math::vpu::Matrix44Affine headTransform = mAnimOutPhysIn->poseBuffer[mHeadIdx];
    mHeadTracking->Update(mWorldToAnimTransform, headTransform);
    mAnimOutPhysIn->poseBuffer[mHeadIdx] = headTransform;
    const rw::math::vpu::Matrix44Affine headParentInverse = rw::math::vpu::Inverse(mAnimOutPhysIn->poseBuffer[mHeadParentIdx]);
    mAnimOutPhysIn->localPoseBuffer[mHeadIdx] = rw::math::vpu::Mult(mAnimOutPhysIn->poseBuffer[mHeadIdx], headParentInverse);

    if (kUpdatePoseBuffer)
    {
        UpdatePoseBuffer();
    }

    // The head's world transform is computed and never used (shipped code, kept).
    const rw::math::vpu::Matrix44Affine headToWorld = rw::math::vpu::Mult(mAnimOutPhysIn->poseBuffer[mHeadIdx], mAnimToWorldTransform);
}

/**
  \brief Post-physics hand IK: moves each hand that is on the deck back to where it was on the deck
         (the deck moved during the physics step), bending the arm after it.
*/
// 0x82DA9658
#line 449
void Skeleton::DoPostPhysicsHandIK()
{
    const rw::math::vpu::Matrix44Affine deckTransform = mPhysical->GetSkateboard()->GetSkateboardBody()->GetPosition(SkateboardBody::DECK);

    for (unsigned int i = IK_BONE_HAND_LEFT; i <= IK_BONE_HAND_RIGHT; ++i)
    {
        const int textY = 300 + i * 20;
        if (mIKPartOnDeck[i])
        {
            const rw::math::vpu::Matrix44Affine boneTransform = GetPartTransform(mIKPartIdx[i]);
            mIKPartToWorld[i] = rw::math::vpu::Mult(mIKPartToDeck[i], deckTransform);
            XCORE_ASSERT(mIKPartParentIdx[i] == SkeletonData::INVALID_PART_INDEX);

            const rw::math::vpu::Vector3 delta = mIKPartToWorld[i].GetW() - boneTransform.GetW();

            DoTwoBoneIk_PostPhysics(mIKPartIdx[i], delta);

            SetPartTransform(mIKPartToWorld[i], mIKPartIdx[i]);

            if (kDrawPostPhysIK)
            {
                Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

                overlay.DrawText2D(400, textY - 60, xcore::tRGBA::kGreen, false, "Hand IK");

                PhysicsUtility::DebugDrawVector("delta", delta, 400, textY, 1);
            }
        }
    }
}

/**
  \brief Post-physics foot IK (not while wiping out, past its first frames): unless the deck is close
         to upside down, puts each foot on the deck back where it was on the deck (bending the leg),
         and pushes a foot off the deck that has gone into it.
  \param wipeoutStarting  Whether a wipeout starts this frame (feet are then only pushed out of the deck).
*/
// 0x82DA99A0
#line 485
void Skeleton::DoPostPhysicsFootIK(bool wipeoutStarting)
{
    // Wipeouts: only on their first frames, before the body falls away from the board.

    if (!mProcessedPhysIn->mIsWipingOut || mProcessedPhysIn->mStateTimer <= 0.04f)
    {
        const rw::math::vpu::Matrix44Affine deckTransform = mPhysical->GetSkateboard()->GetSkateboardBody()->GetPosition(SkateboardBody::DECK);

        // The deck's up axis in animation space; no foot IK on a board too far from upright.
        const rw::math::vpu::Vector3 deckUpAnim = rw::math::vpu::TransformVector(deckTransform.GetY(), mWorldToAnimTransform);

        if (!(deckUpAnim.GetY() < rw::math::vpu::VecFloat(TheGlobalAttributeCollection::Get().physics_animation_default->PostIKMinYAxisVal())))
        {
            for (unsigned int i = IK_BONE_FOOT_LEFT; i <= IK_BONE_FOOT_RIGHT; ++i)
            {
                const int textY = 240 + i * 20;
                if (mIKPartOnDeck[i] && !wipeoutStarting)
                {
                    const rw::math::vpu::Matrix44Affine parentTransform = GetPartTransform(mIKPartParentIdx[i]);

                    mIKPartToWorld[i] = rw::math::vpu::Mult(mIKPartToDeck[i], deckTransform);








                    XCORE_ASSERT(mIKPartParentIdx[i] != SkeletonData::INVALID_PART_INDEX);

                    mIKParentToWorld[i] = rw::math::vpu::Mult(mIKParentToDeck[i], deckTransform);

                    const rw::math::vpu::Vector3 delta = mIKParentToWorld[i].GetW() - parentTransform.GetW();

                    DoTwoBoneIk_PostPhysics(mIKPartParentIdx[i], delta);

                    SetPartTransform(mIKPartToWorld[i], mIKPartIdx[i]);
                    SetPartTransform(mIKParentToWorld[i], mIKPartParentIdx[i]);

                    if (kDrawPostPhysIK)
                    {
                        Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

                        overlay.DrawText2D(400, textY, xcore::tRGBA::kGreen, false, "Normal IK");

                        PhysicsUtility::DebugDrawVector("delta", delta, 400, textY + 60, 1);
                    }
                }
                else
                {
                    rw::math::vpu::Matrix44Affine partTransform = GetPartTransform(mIKPartIdx[i]);
                    const rw::math::vpu::Vector3 parentPos = GetPartTransform(mIKPartParentIdx[i]).GetW();

                    // Only a foot whose sole faces the deck can have gone into it.
                    rw::math::vpu::Vector3 newPos(0.0f, 0.0f, 0.0f);
                    const rw::math::vpu::VecFloat facing = rw::math::vpu::Dot(partTransform.GetY(), deckTransform.GetY());

                    if (facing > 0.0f && DoesBoneIntersectDeck(deckTransform, partTransform.GetW(), parentPos, mIKPartPos[i], wipeoutStarting, newPos))
                    {
                        const rw::math::vpu::Vector3 delta = newPos - partTransform.GetW();







                        XCORE_ASSERT(mIKPartParentIdx[i] != SkeletonData::INVALID_PART_INDEX);

                        DoTwoBoneIk_PostPhysics(mIKPartParentIdx[i], delta);

                        partTransform.SetW(newPos);
                        SetPartTransform(partTransform, mIKPartIdx[i]);

                        partTransform = GetPartTransform(mIKPartParentIdx[i]);
                        partTransform.SetW(partTransform.GetW() + delta);
                        SetPartTransform(partTransform, mIKPartParentIdx[i]);

                        if (kDrawPostPhysIK)
                        {
                            Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

                            overlay.DrawText2D(400, textY, xcore::tRGBA::kRed, false, "Bone Intersect IK");

                            PhysicsUtility::DebugDrawVector("delta", delta, 400, textY + 60, 1);
                        }
                    }
                    else
                    {
                        if (kDrawPostPhysIK)
                        {
                            Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

                            overlay.DrawText2D(400, textY, xcore::tRGBA::kGreen, false, "Bone doesn't intersect deck");
                        }
                    }
                }
            }
        }
    }
}

/**
  \brief Tests whether a foot bone has gone into the deck: the bone (and the middle of it and its
         parent bone, for the deck's length and width) must be over the padded deck and below the
         foot height above it (raised along the kicked-up ends). If so, newPos is the IK target on the
         deck at that height, in world space.
  \param deckTransform      The deck's world transform.
  \param bonePos            The bone's world position.
  \param boneParentPos      The parent bone's world position.
  \param targetInDeckSpace  Where the foot was on the deck (deck space).
  \param wipeOutStarting    Whether a wipeout starts this frame (another foot height then).
  \param newPos             Receives the bone's new world position when it intersects.
  \return                   Whether the bone intersects the deck.
*/
// 0x82D95A60
#line 594
bool Skeleton::DoesBoneIntersectDeck(const rw::math::vpu::Matrix44Affine &deckTransform, const rw::math::vpu::Vector3 &bonePos, const rw::math::vpu::Vector3 &boneParentPos, const rw::math::vpu::Vector3 &targetInDeckSpace, bool wipeOutStarting, rw::math::vpu::Vector3 &newPos)
{
    const rw::math::vpu::Matrix44Affine invDeck = rw::math::vpu::Inverse(deckTransform);

    // In deck space: the bone, and the middle of the bone and its parent at the bone's height.
    const rw::math::vpu::Vector3 boneInDeck = rw::math::vpu::TransformPoint(bonePos, invDeck);
    const rw::math::vpu::Vector3 parentInDeck = rw::math::vpu::TransformPoint(boneParentPos, invDeck);
    rw::math::vpu::Vector3 testPos = (boneInDeck + parentInDeck) * rw::math::vpu::VecFloat(0.5f);
    testPos.Y() = boneInDeck.GetY();

    const rw::math::vpu::Vector3 deckExtents = rw::math::vpu::Vector3(mDeckBoxHalfWidth, 0.0f, mDeckTotalHalfLength) + mPhysicsSkeletonAttribs.PostIKPadding();

    const rw::math::vpu::VecFloat testX = rw::math::vpu::Min(rw::math::vpu::Abs(boneInDeck.GetX()), rw::math::vpu::Abs(testPos.GetX()));
    const rw::math::vpu::VecFloat testZ = rw::math::vpu::Min(rw::math::vpu::Abs(boneInDeck.GetZ()), rw::math::vpu::Abs(testPos.GetZ()));

    if (static_cast<float>(testX) < static_cast<float>(deckExtents.GetX()) && static_cast<float>(testZ) < static_cast<float>(deckExtents.GetZ()))
    {
        // How high above the deck the foot stands.
        float footHeight;
        if (wipeOutStarting)
        {
            footHeight = TheGlobalAttributeCollection::Get().animation_default->FeetRelativeHeightWipeout();
        }
        else
        {
            footHeight = TheGlobalAttributeCollection::Get().animation_default->FeetRelativeHeightOnDeck();
        }

        // Over the kicked-up ends the deck rises with its end slope.
        if (static_cast<float>(testZ) > mDeckBoxHalfLength)
        {
            footHeight += rw::math::Min(static_cast<float>(testZ) - mDeckBoxHalfLength, mDeckTotalHalfLength - mDeckBoxHalfLength) * mDeckEndSlope;
        }

        if (footHeight > static_cast<float>(testPos.GetY()))
        {
            newPos = targetInDeckSpace;
            newPos.Y() = footHeight;
            newPos = rw::math::vpu::TransformPoint(newPos, deckTransform);

            if (kDrawPostFeetIK)
            {
                Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
                overlay.DrawSphere(newPos, 0.1f, xcore::tRGBA(1.0f, 0.0f, 0.0f, 0.7f), xcore::tRGBA(1.0f, 0.5f, 0.5f, 0.7f), 1);
            }

            return true;
        }

        if (kDrawPostFeetIK)
        {
            Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
            overlay.DrawSphere(bonePos, 0.1f, xcore::tRGBA(0.5f, 0.5f, 1.0f, 0.7f), xcore::tRGBA(1.0f, 0.0f, 0.0f, 0.7f), 1);
        }
    }
    else
    {
        if (kDrawPostFeetIK)
        {
            Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
            overlay.DrawSphere(bonePos, 0.1f, xcore::tRGBA(0.5f, 1.0f, 0.5f, 0.7f), xcore::tRGBA(1.0f, 0.0f, 0.0f, 0.7f), 1);
        }
    }

    return false;
}

/**
  \brief Pre-physics two-bone IK on the animation pose: moves the part by delta, solving its parent
         and grandparent (e.g. foot, leg, upper leg), and rotates the two parent volumes to match.
  \param partIdx  The part to move (its parent and grandparent bend).
  \param delta    How far to move the part (animation space).
*/
// 0x82DA0808
#line 687
void Skeleton::DoTwoBoneIk_PrePhysics(SkeletonData::PartIndex partIdx, const rw::math::vpu::Vector3 &delta)
{
    const SkeletonData::PartIndex parentIdx = mSkeletonData.GetParentPartIndex(partIdx);
    const SkeletonData::PartIndex grandParentIdx = mSkeletonData.GetParentPartIndex(parentIdx);

    // The three joints: A the root of the chain, B the middle joint, C the end; B' and C' solved.
    const rw::math::vpu::Vector3 jointA = mAnimPoseBuffer[grandParentIdx].GetW();
    const rw::math::vpu::Vector3 jointB = mAnimPoseBuffer[parentIdx].GetW();
    const rw::math::vpu::Vector3 jointC = mAnimPoseBuffer[partIdx].GetW();
    rw::math::vpu::Vector3 jointBNew(0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector3 jointCNew = jointC + delta;

    const Math::TwoBoneIKresult result = Math::TwoBoneIKSolve(jointA, jointB, jointC, &jointBNew, &jointCNew, TheGlobalAttributeCollection::Get().physics_animation_default->IKMinAngle(), TheGlobalAttributeCollection::Get().physics_animation_default->IKMaxAngle(), true, 2);

    if (result == Math::invalid)
    {
#line 705
        XCORE_PRINT("Physics", "IK invalid delta = %f, %f, %f\n", static_cast<float>(delta.GetX()), static_cast<float>(delta.GetY()), static_cast<float>(delta.GetZ()));
    }
    else
    {
        if (result != Math::reachable)
        {
#line 714
            XCORE_PRINT("Physics", "IK not reachable delta = %f, %f, %f\n", static_cast<float>(delta.GetX()), static_cast<float>(delta.GetY()), static_cast<float>(delta.GetZ()));
        }

        const rw::math::vpu::Matrix44Affine rotationA = CalculateMatrixFromLine(jointA, jointB, jointA, jointBNew);
        const rw::math::vpu::Matrix44Affine rotationB = CalculateMatrixFromLine(jointC, jointB, jointCNew, jointBNew);

        mAnimVolumesPoseBuffer[grandParentIdx] *= rotationA;
        mAnimVolumesPoseBuffer[parentIdx] *= rotationB;

        if (kDrawPreFeetIK)
        {
            Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

            const rw::math::vpu::Vector3 worldA = rw::math::vpu::TransformPoint(jointA, mAnimToWorldTransform);
            const rw::math::vpu::Vector3 worldB = rw::math::vpu::TransformPoint(jointB, mAnimToWorldTransform);
            const rw::math::vpu::Vector3 worldC = rw::math::vpu::TransformPoint(jointC, mAnimToWorldTransform);
            const rw::math::vpu::Vector3 worldBNew = rw::math::vpu::TransformPoint(jointBNew, mAnimToWorldTransform);
            const rw::math::vpu::Vector3 worldCNew = rw::math::vpu::TransformPoint(jointCNew, mAnimToWorldTransform);

            overlay.DrawSphere(worldA, 0.02f, xcore::tRGBA::kBlue, xcore::tRGBA::kBlack, 3);
            overlay.DrawSphere(worldB, 0.02f, xcore::tRGBA::kBlue, xcore::tRGBA::kBlack, 3);
            overlay.DrawSphere(worldC, 0.02f, xcore::tRGBA::kBlue, xcore::tRGBA::kBlack, 3);
            overlay.DrawSphere(worldBNew, 0.03f, xcore::tRGBA::kRed, xcore::tRGBA::kBlack, 3);
            overlay.DrawSphere(worldCNew, 0.03f, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 3);

            overlay.DrawLine3D(worldA, worldB, 1, xcore::tRGBA::kBlack, 3);
            overlay.DrawLine3D(worldB, worldC, 1, xcore::tRGBA::kBlack, 3);

            // The solved lines are drawn from the animation-space joints, not the world ones (shipped code, kept).
            overlay.DrawLine3D(jointA, jointBNew, 1, xcore::tRGBA::kRed, 3);
            overlay.DrawLine3D(jointCNew, jointBNew, 1, xcore::tRGBA::kRed, 3);

            PhysicsUtility::DebugDrawVector("vBNew", jointBNew, 600, 600, 1);
            overlay.DrawText2D(600, 640, xcore::tRGBA::kYellow, false, "IK delta (%f)", static_cast<float>(rw::math::vpu::Magnitude(delta)));
        }
    }
}

/**
  \brief Post-physics two-bone IK on the simulated parts: moves the part by delta, solving its parent
         and grandparent, and rotates those two parts to match (when the target is reachable).
  \param partIdx  The part to move (its parent and grandparent bend).
  \param delta    How far to move the part (world space).
*/
// 0x82DA6720
#line 772
void Skeleton::DoTwoBoneIk_PostPhysics(SkeletonData::PartIndex partIdx, const rw::math::vpu::Vector3 &delta)
{
    const SkeletonData::PartIndex parentIdx = mSkeletonData.GetParentPartIndex(partIdx);
    const SkeletonData::PartIndex grandParentIdx = mSkeletonData.GetParentPartIndex(parentIdx);

    const rw::math::vpu::Vector3 jointC = GetBonePos(partIdx);
    const rw::math::vpu::Vector3 jointB = GetBonePos(parentIdx);
    const rw::math::vpu::Vector3 jointA = GetBonePos(grandParentIdx);

    rw::math::vpu::Vector3 jointBNew(0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector3 jointCNew = jointC + delta;

    const Math::TwoBoneIKresult result = Math::TwoBoneIKSolve(jointA, jointB, jointC, &jointBNew, &jointCNew, 0.0f, 180.0f, false, 1);

    if (kDrawPostFeetIK)
    {
        Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

        overlay.DrawSphere(jointA, 0.05f, xcore::tRGBA::kBlack, xcore::tRGBA::kBlack, 30);
        overlay.DrawSphere(jointB, 0.05f, xcore::tRGBA::kBlack, xcore::tRGBA::kBlack, 30);
        overlay.DrawSphere(jointC, 0.05f, xcore::tRGBA::kBlack, xcore::tRGBA::kBlack, 30);

        overlay.DrawLine3D(jointA, jointB, 1, xcore::tRGBA::kBlack, 30);
        overlay.DrawLine3D(jointB, jointC, 1, xcore::tRGBA::kBlack, 30);

        overlay.DrawSphere(jointCNew, 0.03f, xcore::tRGBA::kOrange, xcore::tRGBA::kTransparent, 30);
    }

    if (result == Math::reachable)
    {
        const rw::math::vpu::Matrix44Affine rotationA = CalculateMatrixFromLine(jointA, jointB, jointA, jointBNew);
        const rw::math::vpu::Matrix44Affine rotationB = CalculateMatrixFromLine(jointC, jointB, jointCNew, jointBNew);

        rw::math::vpu::Matrix44Affine parentTransform = GetPartTransform(parentIdx);
        rw::math::vpu::Matrix44Affine grandParentTransform = GetPartTransform(grandParentIdx);

        parentTransform = rw::math::vpu::Mult(parentTransform, rotationB);
        grandParentTransform = rw::math::vpu::Mult(grandParentTransform, rotationA);

        SetPartTransform(parentTransform, parentIdx);
        SetPartTransform(grandParentTransform, grandParentIdx);

        if (kDrawPostFeetIK)
        {
            Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

            overlay.DrawSphere(jointBNew, 0.03f, xcore::tRGBA::kOrange, xcore::tRGBA::kBlack, 30);

            overlay.DrawLine3D(jointA, jointBNew, 1, xcore::tRGBA::kOrange, 30);
            overlay.DrawLine3D(jointCNew, jointBNew, 1, xcore::tRGBA::kOrange, 30);

            const float deltaLength = rw::math::vpu::Magnitude(delta);
            overlay.DrawText2DPersistent(601, 641, xcore::tRGBA::kBlack, false, 30, "Feet Through Deck (%f)!!!", deltaLength);
            overlay.DrawText2DPersistent(600, 640, xcore::tRGBA::kYellow, false, 30, "Feet Through Deck (%f)!!!", deltaLength);
        }
    }
}

/**
  \brief The world position of a part's bone (the part transform moved from the volume to the bone).
  \param partIdx  The part.
  \return         The bone's world position.
*/
// 0x82D95F30
#line 845
rw::math::vpu::Vector3 Skeleton::GetBonePos(SkeletonData::PartIndex partIdx)
{
    const rw::math::vpu::Matrix44Affine partTransform = mSkeletonState.GetPartTransform(partIdx);
    const rw::math::vpu::Matrix44Affine boneTransform = rw::math::vpu::Mult(mSkeletonData.GetVolumeToBoneTransform(partIdx), partTransform);

    return boneTransform.GetW();
}

/**
  \brief The transform that turns the line a-b into the line aNew-bNew: moves a to the origin, rotates
         the line's direction onto the new one, then moves to aNew (identity for a negligible angle).
  \param a     The line's start.
  \param b     The line's end.
  \param aNew  The new start.
  \param bNew  The new end.
  \return      The transform.
*/
// 0x82D96020
#line 861
rw::math::vpu::Matrix44Affine Skeleton::CalculateMatrixFromLine(const rw::math::vpu::Vector3 &a, const rw::math::vpu::Vector3 &b, const rw::math::vpu::Vector3 &aNew, const rw::math::vpu::Vector3 &bNew)
{
    const rw::math::vpu::Matrix44Affine toOrigin = rw::math::vpu::Matrix44AffineFromTranslation(-a);
    const rw::math::vpu::Matrix44Affine fromOrigin = rw::math::vpu::Matrix44AffineFromTranslation(aNew);

    const rw::math::vpu::Vector3 direction = Math::NormalizeSafe(b - a);
    const rw::math::vpu::Vector3 newDirection = Math::NormalizeSafe(bNew - aNew);
    rw::math::vpu::Vector3 axis = rw::math::vpu::Cross(direction, newDirection);
    const float angle = rw::math::vpu::ASin(rw::math::vpu::Magnitude(axis));
    axis = Math::NormalizeSafe(axis);

    if (rw::math::Abs(angle) > 0.001f)
    {
        const rw::math::vpu::Matrix44Affine rotation = rw::math::vpu::Matrix44AffineFromAxisRotationAngle(axis, rw::math::vpu::VecFloat(angle));
        const rw::math::vpu::Matrix44Affine transform = rw::math::vpu::Mult(rw::math::vpu::Mult(toOrigin, rotation), fromOrigin);

        return transform;
    }

    return rw::math::vpu::GetMatrix44Affine_Identity();
}

/**
  \brief Whether the contact forces on the body (head, torso, legs, feet) or on the arms are big
         enough to wipe the skater out.
  \param maxContactForce      The largest allowed contact force on the body.
  \param maxContactForceArms  The largest allowed contact force on the arms.
  \return                     Whether either is exceeded.
*/
// 0x82D96370
#line 908
bool Skeleton::CheckForCollisionForceWipeout(float maxContactForce, float maxContactForceArms)
{
    SkeletonCollision &collision = mSkeletonBody->GetCollisionInfo();
    const float contactForce = rw::math::Max(rw::math::Max(rw::math::Max(collision.GetContactForce(SKELETON_COLLISION_HEAD), collision.GetContactForce(SKELETON_COLLISION_TORSO)), rw::math::Max(collision.GetContactForce(SKELETON_COLLISION_RIGHTLEG), collision.GetContactForce(SKELETON_COLLISION_LEFTLEG))), rw::math::Max(collision.GetContactForce(SKELETON_COLLISION_RIGHTFOOT), collision.GetContactForce(SKELETON_COLLISION_LEFTFOOT)));
    const float armContactForce = rw::math::Max(collision.GetContactForce(SKELETON_COLLISION_LEFTARM), collision.GetContactForce(SKELETON_COLLISION_RIGHTARM));
    if (kDrawSkeletonCollisionWipeout)
    {
        Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        overlay.DrawText2D(600, 240, xcore::tRGBA::kYellow, false, "contact force = (%f)!!!", contactForce);
        overlay.DrawText2D(600, 260, xcore::tRGBA::kYellow, false, "arm con force = (%f)!!!", armContactForce);
    }

    return (contactForce > maxContactForce) || (armContactForce > maxContactForceArms);
}

/**
  \brief Whether a collision wipes the skater out: any skeleton collision when kWipeoutOnCollision is
         set, or the hips pushed further than maxDisp from the hook.
  \param maxDisp  The largest allowed hook to hips displacement.
  \return         Whether to wipe out.
*/
// 0x82D96528
#line 924
bool Skeleton::CheckForCollisionWipeout(float maxDisp)
{
    if (kDrawSkeletonCollisionWipeout)
    {
        PhysicsUtility::DebugDrawVector("mHookToHips", mHookToHips, 300, 385, 1);
        TheDebugOverlay::Get().DrawText2D(300, 260, xcore::tRGBA::kRed, true, "Skeleton in collision %d", mSkeletonBody->GetCollisionInfo().IsSkeletonInCollision());
    }

    if (kWipeoutOnCollision)
    {
        if (mSkeletonBody->GetCollisionInfo().IsSkeletonInCollision())
        {
            return true;
        }
    }

    const float hookToHipsSquared = rw::math::vpu::MagnitudeSquared(mHookToHips);
    const float maxDispSquared = maxDisp * maxDisp;

    if (hookToHipsSquared > maxDispSquared)
    {
        return true;
    }

    return false;
}

/**
  \brief Whether the skeleton has been squashed: its largest part displacement exceeds the limit.
  \param maxDisplacement  The largest allowed displacement.
  \return                 Whether to wipe out.
*/
// 0x82D966A8
#line 980
bool Skeleton::CheckForSquashedWipeout(float maxDisplacement)
{
    if (kDrawSkeletonCollisionWipeout)
    {
        TheDebugOverlay::Get().DrawText2D(300, 272, xcore::tRGBA::kRed, true, "mMaxDisplacement(%f) > maxDisplacement(%f)", mMaxDisplacement, maxDisplacement);
    }

    return mMaxDisplacement > maxDisplacement;
}

/**
  \brief Debug: prints a bone's animation transform on screen, in a grid of four columns.
  \param boneName  The bone's name.
  \param reset     Start again at the first grid cell.
*/
// 0x82DAF678
#line 992
void Skeleton::PrintBone(const char *boneName, bool reset)
{
    if (reset)
    {
        mPrintBoneCursor = 0;
    }

    const int cursor = mPrintBoneCursor++;
    const int x = 300 + (cursor % 4) * 200;
    const int y = (cursor / 4 + 2) * 120;
    const int boneId = mSkeletonData.GetHierarchy()->GetBone(Util::FastString<30>(boneName));
    const rw::math::vpu::Matrix44Affine temp = mAnimOutPhysIn->poseBuffer[boneId];

    TheDebugOverlay::Get().DrawText2D(x, y, xcore::tRGBA::kRed, true, "%s %d", boneName, boneId);

    TheDebugOverlay::Get().DrawText2D(x, y + 20, xcore::tRGBA::kRed, true, "%+.3f %+.3f %+.3f", static_cast<float>(temp.GetX().GetX()), static_cast<float>(temp.GetX().GetY()), static_cast<float>(temp.GetX().GetZ()));
    TheDebugOverlay::Get().DrawText2D(x, y + 40, xcore::tRGBA::kRed, true, "%+.3f %+.3f %+.3f", static_cast<float>(temp.GetY().GetX()), static_cast<float>(temp.GetY().GetY()), static_cast<float>(temp.GetY().GetZ()));
    TheDebugOverlay::Get().DrawText2D(x, y + 60, xcore::tRGBA::kRed, true, "%+.3f %+.3f %+.3f", static_cast<float>(temp.GetZ().GetX()), static_cast<float>(temp.GetZ().GetY()), static_cast<float>(temp.GetZ().GetZ()));
    TheDebugOverlay::Get().DrawText2D(x, y + 80, xcore::tRGBA::kRed, true, "%+.3f %+.3f %+.3f", static_cast<float>(temp.GetW().GetX()), static_cast<float>(temp.GetW().GetY()), static_cast<float>(temp.GetW().GetZ()));
}

/**
  \brief Debug: prints a matrix on screen, in a grid of four columns.
  \param m      The matrix.
  \param reset  Start again at the first grid cell.
*/
// 0x82D967C8
#line 1028
void Skeleton::PrintMatrix(const rw::math::vpu::Matrix44Affine &m, bool reset)
{
    if (reset)
    {
        mPrintBoneCursor = 0;
    }

    const int cursor = mPrintBoneCursor++;
    const int x = 300 + (cursor % 4) * 200;
    const int y = (cursor / 4 + 2) * 120;
    const rw::math::vpu::Matrix44Affine temp = m;

    TheDebugOverlay::Get().DrawText2D(x, y + 20, xcore::tRGBA::kRed, true, "%+.3f %+.3f %+.3f", static_cast<float>(temp.GetX().GetX()), static_cast<float>(temp.GetX().GetY()), static_cast<float>(temp.GetX().GetZ()));
    TheDebugOverlay::Get().DrawText2D(x, y + 40, xcore::tRGBA::kRed, true, "%+.3f %+.3f %+.3f", static_cast<float>(temp.GetY().GetX()), static_cast<float>(temp.GetY().GetY()), static_cast<float>(temp.GetY().GetZ()));
    TheDebugOverlay::Get().DrawText2D(x, y + 60, xcore::tRGBA::kRed, true, "%+.3f %+.3f %+.3f", static_cast<float>(temp.GetZ().GetX()), static_cast<float>(temp.GetZ().GetY()), static_cast<float>(temp.GetZ().GetZ()));
    TheDebugOverlay::Get().DrawText2D(x, y + 80, xcore::tRGBA::kRed, true, "%+.3f %+.3f %+.3f", static_cast<float>(temp.GetW().GetX()), static_cast<float>(temp.GetW().GetY()), static_cast<float>(temp.GetW().GetZ()));
}

/**
  \brief Takes this frame's animation: checks the pose, reads the skateboard velocity, processes the
         animation attributes, moves the trajectory, takes the IK targets' transforms, fills the
         animation and volume pose buffers, runs the grind air, landing and skateboard offset
         adjustments, records the animation and fills the skeleton's part of the processed input.
  \param input            The animation output for the physics (pose buffers, time step).
  \param processedPhysIn  The processed physics input to fill.
  \param animOut          The animation output (attributes).
*/
// 0x82DB3370
#line 1062
void Skeleton::ProcessData(AnimOutPhysIn *input, ProcessedPhysIn *processedPhysIn, AnimOut *animOut)
{
    for (SkeletonData::PartIndex part = SkeletonData::FIRST_PART_INDEX; part != SkeletonData::NUM_PART_INDEX; ++part)
    {
#line 1067
        XCORE_ASSERT_MSG(rw::math::vpu::IsValid(input->poseBuffer[mSkeletonData.GetBoneId(part)]), "Bad Animation Pose Buffer");
    }

    mAnimOutPhysIn = input;
    mTimeDelta = input->mTimeDelta;
    mSkateboardVelocity = mPhysical->GetSkateboard()->GetSkateboardBody()->GetVelocity();

    mSkeletonBody->GetAssembly()->Activate();

    {
#line 1081
        PROFILE_SCOPE(ProcessAnimAttributes);
        ProcessAnimAttributes(processedPhysIn, animOut);
    }

    mTrajectoryTransform = mNextTrajectoryTransform;
    mTrajectoryTransform = rw::math::vpu::Mult(mTrajectoryTransform, input->poseBuffer[mTrajNodeBoneId]);
    mNextTrajectoryTransform = mTrajectoryTransform;

    // The trajectory node's motion is not used: both trajectory transforms are reset (shipped code, kept).
    mTrajectoryTransform = rw::math::vpu::GetMatrix44Affine_Identity();
    mNextTrajectoryTransform = rw::math::vpu::GetMatrix44Affine_Identity();
    mTrajectoryTransformInverse = rw::math::vpu::Inverse(mTrajectoryTransform);

    // The IK target bones' transforms relative to the trajectory.
    const Anim::HierarchyData *hir = mSkeletonData.GetHierarchy();
    int boneId = hir->GetBone(Util::FastString<30>("RightToeBase_Reparented"));
    mRightFootR = rw::math::vpu::Mult(input->poseBuffer[boneId], mTrajectoryTransform);
    boneId = hir->GetBone(Util::FastString<30>("LeftToeBase_Reparented"));
    mLeftFootR = rw::math::vpu::Mult(input->poseBuffer[boneId], mTrajectoryTransform);
    boneId = hir->GetBone(Util::FastString<30>("RightHand_Reparented"));
    mRightHandR = rw::math::vpu::Mult(input->poseBuffer[boneId], mTrajectoryTransform);
    boneId = hir->GetBone(Util::FastString<30>("LeftHand_Reparented"));
    mLeftHandR = rw::math::vpu::Mult(input->poseBuffer[boneId], mTrajectoryTransform);

    // The animation pose of each part's bone, and of its volume.
    __dcbt(0, mAnimPoseBuffer);
    __dcbt(0, mAnimVolumesPoseBuffer);
    for (SkeletonData::PartIndex part = SkeletonData::FIRST_PART_INDEX; part != SkeletonData::NUM_PART_INDEX; ++part)
    {
        __dcbt(128, &mAnimPoseBuffer[part]);
        __dcbt(128, &mAnimVolumesPoseBuffer[part]);
        mAnimPoseBuffer[part] = input->poseBuffer[mSkeletonData.GetBoneId(part)];
        mAnimVolumesPoseBuffer[part] = rw::math::vpu::Mult(mSkeletonData.GetBoneToVolumeTransform(part), mAnimPoseBuffer[part]);
    }

    CalculateIKTargetTransforms(input->poseBuffer);

    UpdateGrindAirAdjust();
    UpdateLandingAdjust();

    UpdateSkateboardOffsetTransform();

    mSkeletonState.UpdateAnimRecord(mAnimVolumesPoseBuffer, mAnimToBoardPos);

    mHipsTransformAnim = mAnimVolumesPoseBuffer[SkeletonData::PART_HIPS];
    mSkateTransformAnim = mAnimVolumesPoseBuffer[SkeletonData::PART_SKATEBOARD_ROOT];

    // How fast the animated deck's nose rises or falls.
    const float deckZY = mSkateTransformAnim.GetZ().GetY();
    processedPhysIn->mAnimDeckZYDelta = deckZY - mAnimDeckZYLast;
    mAnimDeckZYLast = deckZY;
    processedPhysIn->mIsNoseLifting = mSkateTransformAnim.GetZ().GetY() > 0.0f;
    processedPhysIn->mIsTailLifting = !processedPhysIn->mIsNoseLifting;

    processedPhysIn->mIsSkeletonInCollision = mSkeletonBody->GetCollisionInfo().IsSkeletonInCollision();
    if (mSkeletonBody->GetCollisionInfo().IsSkeletonInCollision())
    {
        processedPhysIn->mCollisionHookToHips = mHookToHips;
    }

    processedPhysIn->mComToDeck = mSkeletonState.GetComToDeckWorld();
    processedPhysIn->mComToDeckDelta = mSkeletonState.GetComToDeckWorldDelta();

    if (mTeleportReset)
    {
        mTeleportReset = false;
        mPredictedBoardPosValid = false;
        SetUpNormal();
        EnableIK();
        SetAngularHookHard(1.0f);
        SetLinearHookHard(1.0f);
    }
}

/**
  \brief Raises the IK targets by the wipeout feet offset (physics_skeleton WipeoutFeetOffset).
*/
// 0x82D8FBA8
#line 1177
void Skeleton::UpdateWipeoutAdjust()
{
    const float feetOffset = mPhysicsSkeletonAttribs.WipeoutFeetOffset();
    for (int i = 0; i < NUM_IK_PARTS; ++i)
    {
        mIKTargetTransform[i].GetW().Y() = mIKTargetTransform[i].GetW().GetY() + feetOffset;
    }
}

#line 1189
static cVarFloatRef kLandingAdjustFramesToBlendAwayOffset("Physics_Skeleton", "kLandingAdjustFramesToBlendAwayOffset", "Frames to blend away offset", 15.0, 1.0, 30.0, NULL);
static cVarBoolRef kDebugLandingAdjust("Physics_Skeleton", "kDebugLandingAdjust", "Show Landing Adjust Debug", false, NULL);
static cVarFloatRef kLandingAdjustFirstFrameHack("Physics_Skeleton", "kLandingAdjustFirstFrameHack", "Landing Adjust first frame hack", 0.015f, 0.0, 1.0, NULL);

/**
  \brief Eases the skeleton's height onto what it lands on. A landing (from the air onto the ground
         playing a landing, into a manual, onto a grind, into a coffin) starts the adjustment: a
         spring and damper (per landing type) takes the skeleton's height above the deck to the
         desired one, a coffin bounce follows its height graph instead. The difference to the
         animation's height becomes the skateboard's vertical offset, blended by the type's blend
         graph, until the landing is over.
*/
// 0x82D96B18
#line 1193
void Skeleton::UpdateLandingAdjust()
{
    const float maxVel = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustMaxVel();

    const eFilteredPhysicsState lastState = mLandingAdjustData.mLastPhysicsFilteredState;
    const bool landedOnGround = (lastState == FILTERED_PHYSICS_STATE_AIR) && (mProcessedPhysIn->mFilteredPhysicsState == FILTERED_PHYSICS_STATE_GROUND);

    const bool landedPlayingLanding = landedOnGround && mProcessedPhysIn->mIsPlayingLanding;

    const bool landedInManual = landedOnGround && (mProcessedPhysIn->mBalance != 0.0f);

    const bool landedOnGrind = (lastState == FILTERED_PHYSICS_STATE_AIR) && (mProcessedPhysIn->mFilteredPhysicsState == FILTERED_PHYSICS_STATE_GRIND);

    const bool landedInCoffin = mProcessedPhysIn->mIsInCoffin && (landedOnGrind || landedOnGround);
    const bool leftCoffin = mProcessedPhysIn->mIsGenerallyDoingCoffin && !mProcessedPhysIn->mIsInCoffin;

    if (leftCoffin)
    {
        mLandingAdjustData.mDoLandingAdjust = false;
    }

    const float comVel = rw::math::vpu::Dot(mProcessedPhysIn->mCentreOfMassVelocity, mProcessedPhysIn->mUpVector);
    if (kDebugLandingAdjust)
    {
        const char *lastStateName;
        if (lastState == FILTERED_PHYSICS_STATE_AIR)
        {
            lastStateName = "AIR";
        }
        else if (lastState == FILTERED_PHYSICS_STATE_GRIND)
        {
            lastStateName = "GRIND";
        }
        else if (lastState == FILTERED_PHYSICS_STATE_GROUND)
        {
            lastStateName = "GROUND";
        }
        else
        {
            lastStateName = "Something Else";
        }
        TheDebugOverlay::Get().DrawText2D(700, 220, xcore::tRGBA::kRed, true, "Last Filtered: %s", lastStateName);

        const eFilteredPhysicsState state = mProcessedPhysIn->mFilteredPhysicsState;
        const char *stateName;
        if (state == FILTERED_PHYSICS_STATE_AIR)
        {
            stateName = "AIR";
        }
        else if (state == FILTERED_PHYSICS_STATE_GRIND)
        {
            stateName = "GRIND";
        }
        else if (state == FILTERED_PHYSICS_STATE_GROUND)
        {
            stateName = "GROUND";
        }
        else
        {
            stateName = "Something Else";
        }
        TheDebugOverlay::Get().DrawText2D(700, 240, xcore::tRGBA::kRed, true, "Filtered: %s", stateName);
        TheDebugOverlay::Get().DrawText2D(700, 260, xcore::tRGBA::kRed, true, "Vel %f", comVel);
    }

    bool firstGroundFrame = false;
    if (!leftCoffin && !mLandingAdjustData.mDoLandingAdjust && (landedPlayingLanding || landedInCoffin || landedInManual || landedOnGrind))
    {
        // A landing: start from the skeleton's current height and (clamped) falling speed.
        mLandingAdjustData.mTime = 0.0f;
        mLandingAdjustData.mDoLandingAdjust = true;
        if (landedInCoffin)
        {
            mLandingAdjustData.mType = LandingAdjustData::COFFIN;
        }
        else
        {
            mLandingAdjustData.mType = landedInManual ? LandingAdjustData::MANUAL : (landedPlayingLanding ? LandingAdjustData::GROUND : LandingAdjustData::GRIND);
        }

        const float landingVel = (landedOnGrind || landedInCoffin) ? mLandingAdjustData.mSecondLastComVel : comVel;

        firstGroundFrame = (mLandingAdjustData.mType == LandingAdjustData::GROUND);

        mLandingAdjustData.mYVel = rw::math::Clamp(landingVel, -maxVel, 0.0f);
        mLandingAdjustData.mLastAnimPos = rw::math::MAX_FLOAT;
        mLandingAdjustData.mYPos = rw::math::vpu::Dot(mSkeletonState.GetCentreOfMass() - mSkeletonState.GetPartPosition(SkeletonData::PART_SKATEBOARD_ROOT), mProcessedPhysIn->mUpVector);

        if (kDebugLandingAdjust)
        {
            TheDebugOverlay::Get().DrawText2D(700, 300, xcore::tRGBA::kRed, true, "Clamped Vel %f", mLandingAdjustData.mYVel);
            TheDebugOverlay::Get().DrawText2D(700, 320, xcore::tRGBA::kRed, true, "Pos %f", mLandingAdjustData.mYPos);
        }
    }

    if (mLandingAdjustData.mDoLandingAdjust)
    {
        // The animation's height of the centre of mass above the deck.
        const rw::math::vpu::VecFloat animPos = mSkeletonState.GetCentreOfMassAnim().GetY() - mAnimVolumesPoseBuffer[SkeletonData::PART_SKATEBOARD_ROOT].GetW().GetY();

        const float coffinBounceTime = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustCoffinBounceTime();
#line 1265
        XCORE_ASSERT(coffinBounceTime != 0.0f);

        // Per landing type: the spring (k1) and damping (k2) towards the desired height, how much of
        // the offset is applied (blend), whether the landing is over and whether the skeleton may
        // move up (only a ground landing is held at or below the deck's speed).
        float blend = 0.0f;
        bool landingOver = false;
        float k1 = 0.0f;
        bool allowRising = true;
        float k2 = 0.0f;

        switch (mLandingAdjustData.mType)
        {
            case LandingAdjustData::GROUND:
                allowRising = false;
                k1 = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustGroundK1();
                blend = 1.0f;
                k2 = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustGroundK2();
                landingOver = (mProcessedPhysIn->mFilteredPhysicsState != FILTERED_PHYSICS_STATE_GROUND) || !mProcessedPhysIn->mIsPlayingLanding;
                break;

            case LandingAdjustData::COFFIN:
                k1 = 0.0f;
                k2 = 0.0f;
                blend = 1.0f;
                landingOver = (mProcessedPhysIn->mFilteredPhysicsState != FILTERED_PHYSICS_STATE_GROUND) || (mLandingAdjustData.mTime > coffinBounceTime) || !mProcessedPhysIn->mIsInCoffin;
                break;

            case LandingAdjustData::MANUAL:
                k1 = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustManualK1();
                k2 = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustManualK2();
                blend = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustManualBlend().Evaluate(mLandingAdjustData.mTime);
                landingOver = (mProcessedPhysIn->mFilteredPhysicsState != FILTERED_PHYSICS_STATE_GROUND);
                break;

            case LandingAdjustData::GRIND:
                k1 = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustGrindK1();
                k2 = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustGrindK2();
                blend = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustGrindBlend().Evaluate(mLandingAdjustData.mTime);
                landingOver = (mProcessedPhysIn->mFilteredPhysicsState != FILTERED_PHYSICS_STATE_GRIND);
                break;
        }

        const float animHeight = animPos;
        float newYPos;
        if (mLandingAdjustData.mType == LandingAdjustData::COFFIN)
        {
            // A coffin bounce: the height graph, scaled by the landing speed.
            const Attrib::Gen::physics_animation &attribs = *TheGlobalAttributeCollection::Get().physics_animation_default;
            const float bounceScale = rw::math::Clamp(rw::math::Abs(mLandingAdjustData.mYVel) / attribs.LandingAdjustCoffinBounceMaxVel(), 0.0f, 1.0f);
            const float bounceHeight = attribs.LandingAdjustCoffinBounceHeight().Evaluate(mLandingAdjustData.mTime / coffinBounceTime) * bounceScale;
            newYPos = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustCoffinBounceBaseHeight() + bounceHeight;
        }
        else
        {
            float desiredCom = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustDesiredCom();

            if (mLandingAdjustData.mType == LandingAdjustData::GRIND)
            {
                // After a while on a grind, move towards the animation's height at a limited speed.
                if (mLandingAdjustData.mTime > TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustGrindStartUsingAnimTargetAfterTime())
                {
                    const float speed = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustGrindBlendTowardsAnimTargetSpeed();
                    desiredCom = rw::math::Clamp(animHeight, mLandingAdjustData.mDesiredComForGrind - speed, mLandingAdjustData.mDesiredComForGrind + speed);
                }
                mLandingAdjustData.mDesiredComForGrind = desiredCom;
            }

            // Spring and damper towards the desired height; the velocity stays within -maxVel and
            // (unless rising is allowed) 0.
            const float error = mLandingAdjustData.mYPos - desiredCom;
            const float lastYVel = mLandingAdjustData.mYVel;
            const float maxRisingVel = allowRising ? maxVel : 0.0f;
            const float accel = -(mLandingAdjustData.mYVel * k2) - -(error * k1);
            mLandingAdjustData.mYVel = rw::math::Clamp(accel * kUpdateTime + mLandingAdjustData.mYVel, -maxVel, maxRisingVel);

            newYPos = (mLandingAdjustData.mYVel + lastYVel) * 0.5f * kUpdateTime + error + desiredCom;

            if (kDebugLandingAdjust)
            {
                const char *typeName;
                if (mLandingAdjustData.mType == LandingAdjustData::GROUND)
                {
                    typeName = "GROUND";
                }
                else if (mLandingAdjustData.mType == LandingAdjustData::MANUAL)
                {
                    typeName = "MANUAL";
                }
                else if (mLandingAdjustData.mType == LandingAdjustData::COFFIN)
                {
                    typeName = "COFFIN";
                }
                else
                {
                    typeName = "GRIND";
                }
                // The type name is passed as the format (shipped code, kept).
                TheDebugOverlay::Get().DrawText2D(700, 360, xcore::tRGBA::kRed, true, typeName);
                TheDebugOverlay::Get().DrawText2D(700, 380, xcore::tRGBA::kRed, true, "Adjusted Vel %f", mLandingAdjustData.mYVel);
                TheDebugOverlay::Get().DrawText2D(700, 400, xcore::tRGBA::kRed, true, "Adjusted Pos %f (%f)", newYPos, mLandingAdjustData.mYPos);
            }

            newYPos = rw::math::Max(newYPos, TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustMinYPos());
        }

        mLandingAdjustData.mYPos = newYPos;
        float offset = animHeight - newYPos;
        if (firstGroundFrame)
        {
            // The first frame of a ground landing already takes some of the falling speed.
            offset = rw::math::Max(rw::math::Clamp(kLandingAdjustFirstFrameHack * mLandingAdjustData.mYVel, -0.1f, 0.0f) + offset, 0.0f);
        }

        if (kDebugLandingAdjust)
        {
            TheDebugOverlay::Get().DrawText2D(700, 420, xcore::tRGBA::kRed, true, "%f - %f = %f", mLandingAdjustData.mYPos, animHeight, offset);
            TheDebugOverlay::Get().DrawText2D(700, 440, xcore::tRGBA::kRed, true, "blendFactor: %f", blend);
        }

        // A ground landing is over once the skeleton rises out of its compression.
        const bool compressionOver = (mLandingAdjustData.mType == LandingAdjustData::GROUND) && (mLandingAdjustData.mTime > TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustGroundMinCompressionTime());
        const bool rising = (mLandingAdjustData.mLastAnimPos < animHeight) && (offset > 0.0f);
        if (compressionOver && rising)
        {
            landingOver = true;
        }

        if (mLandingAdjustData.mTime > 1.5f)
        {
            landingOver = true;
        }

        if ((!landingOver && blend >= 0.05f) || mProcessedPhysIn->mPrepareJump)
        {
            float framesToBlendAway;
            if (mLandingAdjustData.mType == LandingAdjustData::COFFIN)
            {
                framesToBlendAway = TheGlobalAttributeCollection::Get().physics_animation_default->LandingAdjustCoffinBounceFramesToBlendAway();
            }
            else
            {
                framesToBlendAway = kLandingAdjustFramesToBlendAwayOffset;
            }

            if (mProcessedPhysIn->mPrepareJump)
            {
                mLandingAdjustData.mDoLandingAdjust = false;
                framesToBlendAway = 6.0f;
            }

            SetSkateboardOffsetY(offset * blend, framesToBlendAway);
        }
        else
        {
            mLandingAdjustData.mDoLandingAdjust = false;
        }

        mLandingAdjustData.mTime = mLandingAdjustData.mTime + kUpdateTime;
        mLandingAdjustData.mLastAnimPos = animHeight;
    }

    mLandingAdjustData.mSecondLastComVel = comVel;
    mLandingAdjustData.mLastPhysicsFilteredState = mProcessedPhysIn->mFilteredPhysicsState;
}

/**
  \brief Makes the hips hook's linear drive hard.
  \param str  The strength (1 = displacement and strength 10).
*/
// 0x82D97B60
#line 1425
void Skeleton::SetLinearHookHard(float str)
{
    mSkeletonDrives->HookSetLinearHardHips(str);
}

/**
  \brief Makes the hips hook's angular drive hard.
  \param str  The strength (1 = displacement and strength 10).
*/
// 0x82D97BA0
#line 1430
void Skeleton::SetAngularHookHard(float str)
{
    mSkeletonDrives->HookSetAngularHardHips(str);
}

/**
  \brief Makes the hips hook's linear drive soft.
  \param str  The strength (0..1).
*/
// 0x82DA1078
#line 1435
void Skeleton::SetLinearHookSoft(float str)
{
    mSkeletonDrives->HookSetLinearSoftHips(str);
}

/**
  \brief Makes the hips hook's angular drive soft.
  \param str  The strength (0..1).
*/
// 0x82DA1088
#line 1440
void Skeleton::SetAngularHookSoft(float str)
{
    mSkeletonDrives->HookSetAngularSoftHips(str);
}

/**
  \brief Sets the velocity of the hips part.
  \param vel  The velocity.
*/
// 0x82D8FC20
#line 1445
void Skeleton::SetHipsVelocity(const rw::math::vpu::Vector3 &vel)
{
    mSkeletonBody->SetPartVelocity(SkeletonData::PART_HIPS, vel);
}

/**
  \brief A part's volume transform from an animation pose: its bone's transform moved to the volume,
         relative to the trajectory.
  \param posebuffer  The animation pose (by bone).
  \param partIndex   The part.
  \return            The volume transform.
*/
// 0x82D8FCB8
#line 1453
rw::math::vpu::Matrix44Affine Skeleton::GetVolumeMtx(rw::math::vpu::Matrix44Affine *posebuffer, SkeletonData::PartIndex partIndex)
{
    const rw::math::vpu::Matrix44Affine boneMtx = posebuffer[mSkeletonData.GetBoneId(partIndex)];

    rw::math::vpu::Matrix44Affine volumeMtx = mSkeletonData.GetBoneToVolumeTransform(partIndex);
    volumeMtx = rw::math::vpu::Mult(volumeMtx, boneMtx);
    volumeMtx = rw::math::vpu::Mult(volumeMtx, mTrajectoryTransform);

    return volumeMtx;
}

/**
  \brief A part's bone transform from its volume transform (the inverse of GetVolumeMtx).
  \param volMtx     The volume transform.
  \param partIndex  The part.
  \return           The bone transform.
*/
// 0x82D8FE70
#line 1467
rw::math::vpu::Matrix44Affine Skeleton::GetBoneMtxFromVolMtx(const rw::math::vpu::Matrix44Affine &volMtx, SkeletonData::PartIndex partIndex)
{
    const rw::math::vpu::Matrix44Affine boneMtx = rw::math::vpu::Mult(mSkeletonData.GetVolumeToBoneTransform(partIndex), volMtx);

    return rw::math::vpu::Mult(boneMtx, mTrajectoryTransformInverse);
}

/**
  \brief A part's volume transform from another bone of an animation pose (an IK target bone).
  \param posebuffer    The animation pose (by bone).
  \param targetBoneID  The bone to take the transform from.
  \param partIndex     The part whose volume offset is used.
  \return              The volume transform.
*/
// 0x82D8FF08
#line 1481
rw::math::vpu::Matrix44Affine Skeleton::GetTargetVolumeMtx(rw::math::vpu::Matrix44Affine *posebuffer, int targetBoneID, SkeletonData::PartIndex partIndex)
{
    const rw::math::vpu::Matrix44Affine boneMtx = posebuffer[targetBoneID];

    rw::math::vpu::Matrix44Affine volumeMtx = mSkeletonData.GetBoneToVolumeTransform(partIndex);
    volumeMtx = rw::math::vpu::Mult(volumeMtx, boneMtx);
    volumeMtx = rw::math::vpu::Mult(volumeMtx, mTrajectoryTransform);

    return volumeMtx;
}

/**
  \brief A part's volume transform from a pose buffer indexed by part.
  \param posebuffer  The pose (by part).
  \param partIndex   The part.
  \return            The volume transform.
*/
// 0x82D90080
#line 1495
rw::math::vpu::Matrix44Affine Skeleton::GetVolumeMtxFromPhysicsBuffer(rw::math::vpu::Matrix44Affine *posebuffer, SkeletonData::PartIndex partIndex)
{
    const rw::math::vpu::Matrix44Affine boneMtx = posebuffer[partIndex];

    rw::math::vpu::Matrix44Affine volumeMtx = mSkeletonData.GetBoneToVolumeTransform(partIndex);
    volumeMtx = rw::math::vpu::Mult(volumeMtx, boneMtx);
    volumeMtx = rw::math::vpu::Mult(volumeMtx, mTrajectoryTransform);

    return volumeMtx;
}

/**
  \brief A bone's transform relative to the trajectory.
  \param posebuffer  The animation pose (by bone).
  \param boneID      The bone.
  \return            The transform.
*/
// 0x82D901F0
#line 1512
rw::math::vpu::Matrix44Affine Skeleton::GetBoneMtx(rw::math::vpu::Matrix44Affine *posebuffer, int boneID)
{
    const rw::math::vpu::Matrix44Affine globalBoneTransform = posebuffer[boneID];

    return rw::math::vpu::Mult(globalBoneTransform, mTrajectoryTransform);
}

/**
  \brief Fills the animation pose buffer (by part) and the volume pose buffer from an animation pose.
  \param posebuffer  The animation pose (by bone).
*/
// 0x82D90290
#line 1524
void Skeleton::CalculateVolumeMtxs(rw::math::vpu::Matrix44Affine *posebuffer)
{
    __dcbt(0, mAnimPoseBuffer);
    __dcbt(0, mAnimVolumesPoseBuffer);

    for (SkeletonData::PartIndex part = SkeletonData::FIRST_PART_INDEX; part != SkeletonData::NUM_PART_INDEX; ++part)
    {
        __dcbt(128, &mAnimPoseBuffer[part]);
        __dcbt(128, &mAnimVolumesPoseBuffer[part]);
        mAnimPoseBuffer[part] = posebuffer[mSkeletonData.GetBoneId(part)];
        mAnimVolumesPoseBuffer[part] = rw::math::vpu::Mult(mSkeletonData.GetBoneToVolumeTransform(part), mAnimPoseBuffer[part]);
    }
}

/**
  \brief The IK targets: each IK part's volume transform at its target bone.
  \param posebuffer  The animation pose (by bone).
*/
// 0x82D904B0
#line 1545
void Skeleton::CalculateIKTargetTransforms(rw::math::vpu::Matrix44Affine *posebuffer)
{
    for (int i = 0; i < NUM_IK_PARTS; ++i)
    {
        mIKTargetTransform[i] = GetTargetVolumeMtx(posebuffer, mIKTargetBoneIds[i], mIKPartIdx[i]);
    }
}

/**
  \brief A part's volume transform this frame (from the volume pose buffer).
  \param partIdx  The part.
  \return         The volume transform.
*/
// 0x82D8C730
#line 1558
rw::math::vpu::Matrix44Affine Skeleton::GetPrecalculatedVolumeMtx(SkeletonData::PartIndex partIdx)
{
    return mAnimVolumesPoseBuffer[partIdx];
}

/**
  \brief Puts the parts at the physics parameters' pose, and the hips and skateboard hooks at the hips
         and skateboard parts, relative to the skateboard's position.
  \param hir  The animation hierarchy (unused).
*/
// 0x82DA6E28
#line 1564
void Skeleton::Set(const Anim::HierarchyData *hir)
{
    rw::math::vpu::Matrix44Affine *physicsPoseBuffer = mSkeletonData.GetPhysicsPoseBuffer();

    for (SkeletonData::PartIndex part = SkeletonData::FIRST_PART_INDEX; part != SkeletonData::NUM_PART_INDEX; ++part)
    {
        mSkeletonBody->GetPart(part).SetTransform(GetVolumeMtxFromPhysicsBuffer(physicsPoseBuffer, part));
    }

    rw::math::vpu::Matrix44Affine hipsMtx = GetVolumeMtxFromPhysicsBuffer(physicsPoseBuffer, SkeletonData::PART_HIPS);
    rw::math::vpu::Matrix44Affine skateboardMtx = GetVolumeMtxFromPhysicsBuffer(physicsPoseBuffer, SkeletonData::PART_SKATEBOARD_ROOT);

    // The hooks relative to the skateboard's position.
    const rw::math::vpu::Matrix44Affine toSkateboard = rw::math::vpu::Matrix44AffineFromTranslation(-skateboardMtx.GetW());
    hipsMtx = rw::math::vpu::Mult(hipsMtx, toSkateboard);
    skateboardMtx = rw::math::vpu::Mult(skateboardMtx, toSkateboard);

    mSkeletonDrives->HookSetHipsTransform(hipsMtx);
    mSkeletonDrives->HookSetSkateboardTransform(skateboardMtx);
}

/**
  \brief Records the animation's volume pose.
*/
// 0x82DA1098
#line 1614
void Skeleton::UpdateAnimRecords()
{
    mSkeletonState.UpdateAnimRecord(mAnimVolumesPoseBuffer, mAnimToBoardPos);
}

/**
  \brief Puts the skeleton's skateboard part at the physical deck, records the physics state and
         takes the centre of mass and the deck into animation space.
*/
// 0x82DA71B8
#line 1633
void Skeleton::UpdatePhysicsRecords()
{
    const rw::math::vpu::Matrix44Affine boardTransform = mPhysical->GetSkateboard()->GetSkateboardBody()->GetPosition(SkateboardBody::DECK);

    mSkeletonBody->SetSkateboardTransform(boardTransform);

    mSkeletonState.UpdatePhysicsRecord(mSkeletonBody->GetAssembly(), mProcessedPhysIn->mUpVector);

    mCentreOfMassLocal = rw::math::vpu::TransformPoint(mCentreOfMass, mWorldToAnimTransform);
    mDeckLocal = rw::math::vpu::TransformPoint(boardTransform.GetW(), mWorldToAnimTransform);
}

/**
  \brief After the physics step: the errors against the animation, the centre of mass (and its
         previous value, reset on a teleport) and the hook to hips offset.
  \param dt  The frame time.
*/
// 0x82DA7320
#line 1655
void Skeleton::UpdateRecords(float dt)
{
    mSkeletonState.CalculateErrors(mAnimToWorldTransform, mAnimVolumesPoseBuffer);

    mCentreOfMassPrev = mCentreOfMass;
    mCentreOfMass = mSkeletonState.GetCentreOfMass();

    if (mProcessedPhysIn->mJustTeleported)
    {
        mCentreOfMassPrev = mCentreOfMass;
    }

    // CalculateHookToHipsAir does the same as CalculateHookToHips.
    if (mProcessedPhysIn->mIsOnGround)
    {
        CalculateHookToHips();
    }
    else
    {
        CalculateHookToHipsAir();
    }
}

#line 1676
static Util::FastString<30> kPushContactName("push_contact");
static Util::FastString<30> kBrakeContactName("brake_contact");
static Util::FastString<30> kRightHandGrabName("right_hand_grab");
static Util::FastString<30> kRightHandName("righthand");
static Util::FastString<30> kLeftHandName("left_hand_grab");
// The animation attribute that starts a jump is "jump" (physicsskeleton.cpp's string pool in the sk82 / sk83 zd
// images: push_contact, brake_contact, right_hand_grab, left_hand_grab, righthand, jump; "DANGERZONE!" next to it
// is ProcessAnimAttributes' overlay text). The decomp had "DANGERZONE!", which matches no attribute: the jump
// never started (no Toolkit_CalcGroundJump, the animation alone threw the board) and static init asserted.
static Util::FastString<30> kJumpName("jump");

/**
  \brief Reads this frame's animation attributes into the processed physics input and the animation
         output: contacts (pushing, braking, hand grabs), the grind name and facing, coffins, landing,
         balance, spin, turning, flips, grabs, wipeouts, reverts, jumps (strength and adjustment from
         the left stick), the danger zone, then the stick and button states.
  \param processedPhysIn  The processed physics input to fill.
  \param animOut          The animation output to fill.
*/
// 0x82DB0488
#line 1684
void Skeleton::ProcessAnimAttributes(ProcessedPhysIn *processedPhysIn, AnimOut *animOut)
{
    Sk8::Debug::DebugOverlayScope scope(this, Sk8::Debug::DebugOverlayScope::ET_Default);
    Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    const float timeDelta = mTimeDelta;
    float minJump = 0.0f;
    bool startRevert = false;
    float trickHeight = 0.0f;
    float revertDir = 1.0f;

    const Sk8::Skater::AnimOutPhysInAtts &attributes = mAnimOutPhysIn->attributes;
    for (Sk8::Skater::AnimOutPhysInAtts::const_iterator it = attributes.begin(), itEnd = attributes.end(); it != itEnd; ++it)
    {
        const Util::FastString<30> name = it->GetName();
        const char type = it->GetType();

        if (type == Anim::AnimTree::ATT_CONTACT)
        {
            const Anim::ContactAttr contact = it->AsContact();
            if (it->GetFlags() & 0xC)
            {
                processedPhysIn->mContactBoneID = mSkeletonData.GetHierarchy()->GetBone(contact.mBoneInContact);

                if (name == kPushContactName)
                {
                    // A push: which foot pushes, whether it is on the ground or leaving it, and the
                    // speed of the trajectory node.
                    processedPhysIn->mIsGenerallyPushing = true;
                    processedPhysIn->mIsGenerallyPushingRightFoot = (processedPhysIn->mContactBoneID == mSkeletonData.GetBoneId(SkeletonData::PART_RIGHTTOEBASE));
                    const bool physicallyPushing = (contact.mInContact == 1.0f);
                    processedPhysIn->mIsPhysicallyPushing = physicallyPushing;
                    processedPhysIn->mIsLeavingPush = (contact.mInContact == -1.0f);

                    const float invTimeDelta = 1.0f / timeDelta;
                    const float pushSpeed = rw::math::vpu::Magnitude(mAnimOutPhysIn->poseBuffer[mTrajNodeBoneId].GetW()) * invTimeDelta;
                    if (physicallyPushing)
                    {
                        processedPhysIn->mAnimPushSpeed = pushSpeed;
                    }
                    else
                    {
                        processedPhysIn->mAnimPushSpeed = 0.0f;
                    }
                }
                else if (name == kBrakeContactName)
                {
                    processedPhysIn->mIsGenerallyBraking = true;
                    processedPhysIn->mIsFootBraking = (contact.mInContact == 1.0f);
                    processedPhysIn->mIsLeavingBrake = (contact.mInContact == -1.0f);
                }
                else if (name == kRightHandGrabName || name == kLeftHandName)
                {
                    if (contact.mBoneInContact == kRightHandName)
                    {
                        processedPhysIn->mIsRightGrabbing = true;
                    }
                    else
                    {
                        processedPhysIn->mIsLeftGrabbing = true;
                    }
                }
            }
        }

        if (type == Anim::AnimTree::ATT_REAL)
        {
            if (name == Sk8::SlideBoardAtt || name == Sk8::SlideNoseAtt || name == Sk8::SlideTailAtt || name == Sk8::Grind5050Att || name == Sk8::Grind5_OAtt || name == Sk8::GrindNoseAtt)
            {
                animOut->mAnimGrindName = name;
            }
            else if (it->GetName() == Sk8::GrindFacingForwardsAtt)
            {
                animOut->mGrindFacingForwards = true;
            }
            else if (it->GetName() == Sk8::GrindFacingBackwardsAtt)
            {
                animOut->mGrindFacingForwards = false;
            }
            else if (it->GetName() == Sk8::NoInputAtt)
            {
                animOut->mNoInputAtt = true;
                processedPhysIn->mIsNoInput = true;
            }
            else if (it->GetName() == Sk8::ExitGrindAtt)
            {
                processedPhysIn->mExitIfInGrind = true;
            }
            else if (it->GetName() == Sk8::NewAutoPumpAtt)
            {
                animOut->mNewAutoPumpAtt = true;
            }
            else if (it->GetName() == Sk8::EnteringCoffinAtt)
            {
                processedPhysIn->mIsEnteringCoffin = true;
                processedPhysIn->mIsGenerallyDoingCoffin = true;
            }
            else if (it->GetName() == Sk8::InCoffinAtt)
            {
                processedPhysIn->mIsInCoffin = true;
                processedPhysIn->mIsGenerallyDoingCoffin = true;
            }
            else if (it->GetName() == Sk8::LeavingCoffinAtt)
            {
                processedPhysIn->mIsLeavingCoffin = true;
                processedPhysIn->mIsGenerallyDoingCoffin = true;
            }
            else if (it->GetName() == Sk8::PlayingLandingAtt)
            {
                processedPhysIn->mIsPlayingLanding = true;
            }
            else if (it->GetName() == Sk8::BalanceAtt)
            {
                processedPhysIn->mBalance = -it->AsReal();
            }
            else if (it->GetName() == Sk8::SpinAtt)
            {
                processedPhysIn->mSpin = -it->AsReal();
            }
            else if (it->GetName() == Sk8::KickTurnAtt)
            {
                animOut->mIsKickturning = true;
            }
            else if (it->GetName() == Sk8::AnticipatingAtt)
            {
                animOut->mIsAnticipating = true;
            }
            else if (it->GetName() == Sk8::BodySpinAtt)
            {
                processedPhysIn->mBodySpin = -it->AsReal();
            }
            else if (it->GetName() == Sk8::ManualBrakeAtt)
            {
                processedPhysIn->mIsManualBraking = true;
            }
            else if (it->GetName() == Sk8::BrakeAtt)
            {
                processedPhysIn->mFootBrake = it->AsReal();
            }
            else if (it->GetName() == Sk8::TurnAtt)
            {
                processedPhysIn->mTurn = -it->AsReal();
            }
            else if (it->GetName() == Sk8::RawTurnAtt)
            {
                processedPhysIn->mRawTurn = -it->AsReal();
            }
            else if (it->GetName() == Sk8::HardTurnAtt)
            {
                processedPhysIn->mHardTurn = -it->AsReal();
            }
            else if (it->GetName() == Sk8::SlideAtt)
            {
                processedPhysIn->mSlide = -it->AsReal();
            }
            else if (it->GetName() == Sk8::FrontFlipAtt)
            {
                processedPhysIn->mFrontFlip = true;
            }
            else if (it->GetName() == Sk8::BackFlipAtt)
            {
                processedPhysIn->mBackFlip = true;
            }
            else if (it->GetName() == Sk8::GrabbingAtt)
            {
                processedPhysIn->mIsGrabbing = true;
            }
            else if (it->GetName() == Sk8::WantsLeftAirGrabAtt || it->GetName() == Sk8::WantsRightAirGrabAtt)
            {
                processedPhysIn->mWantsAirGrab = true;
            }
            else if (it->GetName() == Sk8::FlipTrickAtt)
            {
                processedPhysIn->mIsFlipTrick = true;
            }
            else if (it->GetName() == Sk8::WipeOutRecoverAtt)
            {
                processedPhysIn->mWipeoutRecoverRequest = true;
            }
            else if (it->GetName() == Sk8::RevertAtt)
            {
                startRevert = true;
            }
            else if (it->GetName() == Sk8::RevertDirAtt)
            {
                revertDir = it->AsReal();
            }
            else if (it->GetName() == Sk8::WipeoutAtt)
            {
                processedPhysIn->mIsWipingOut = true;
            }
            else if (it->GetName() == Sk8::MinJumpAtt)
            {
                minJump = it->AsReal();
            }
            else if (it->GetName() == Sk8::TrickHeightAtt)
            {
                trickHeight = it->AsReal();
            }
            else if (it->GetName() == Sk8::PrepareJumpAtt)
            {
                // Preparing to jump: the left stick adjusts the jump.
                processedPhysIn->mPrepareJump = true;
                Sk8::Input::InputSK8 *input = GetInput();
                if (input != NULL)
                {
                    mJumpAdjustX = rw::math::Clamp(input->getGP_LStickXValue(), -1.0f, 1.0f);
                    mJumpAdjustZ = rw::math::Clamp(input->getGP_LStickYValue(), -1.0f, 1.0f);
                }
            }
            else if (it->GetName() == kJumpName)
            {
                processedPhysIn->mStartJump = true;
            }
            else if (it->GetName() == Sk8::DangerZoneAtt)
            {
                processedPhysIn->mAnimationDangerZone = true;
                if (kShowDangerZone)
                {
                    overlay.DrawText2D(600, 500, xcore::tRGBA::kRed, false, "DANGERZONE!");
                }
            }
            else if (it->GetName() == Sk8::LateTrickAtt)
            {
                processedPhysIn->mLateTrick = true;
            }
            else if (it->GetName() == Sk8::NoDangerZoneAtt)
            {
                processedPhysIn->mNoDangerZone = true;
            }
            else if (it->GetName() == Sk8::ChristAirAtt)
            {
                processedPhysIn->mIsDoingChristAir = true;
            }
        }
    }

    if (startRevert)
    {
        processedPhysIn->mStartRevert = revertDir;
    }

    if (processedPhysIn->mStartJump)
    {
        // The jump's strength: the trick height, clamped to the jump's range if the jumping motion says so.
        if (TheGlobalAttributeCollection::Get().anim_motion_jumping->clamp_jump())
        {
            if (trickHeight <= TheGlobalAttributeCollection::Get().anim_motion_jumping->clamp_low_inclusive())
            {
                processedPhysIn->mJumpStrength = minJump;
            }
            else if (trickHeight >= TheGlobalAttributeCollection::Get().anim_motion_jumping->clamp_high_inclusive())
            {
                processedPhysIn->mJumpStrength = 1.0f;
            }
            else
            {
                processedPhysIn->mJumpStrength = trickHeight;
            }
        }
        else
        {
            processedPhysIn->mJumpStrength = trickHeight;
        }
    }

    if (TheGlobalAttributeCollection::Get().physics_jump_default->AdjustOnPrepare())
    {
        // The adjustment taken while preparing the jump.
        processedPhysIn->mJumpAdjustX = mJumpAdjustX;
        processedPhysIn->mJumpAdjustZ = mJumpAdjustZ;
    }
    else
    {
        Sk8::Input::InputSK8 *input = GetInput();
        if (input != NULL)
        {
            processedPhysIn->mJumpAdjustX = rw::math::Clamp(input->getGP_LStickXValue(), -1.0f, 1.0f);
            processedPhysIn->mJumpAdjustZ = rw::math::Clamp(input->getGP_RStickYValue(), -1.0f, 1.0f);
        }
    }

    Sk8::Input::InputSK8 *input = GetInput();
    if (input != NULL)
    {
        processedPhysIn->mLeftAnalogLR = input->getLeftAnalogStickLRValue();
        processedPhysIn->mLeftAnalogUD = input->getLeftAnalogStickUDValue();
        processedPhysIn->mRightAnalogLR = input->getRightAnalogStickLRValue();
        processedPhysIn->mRightAnalogUD = input->getRightAnalogStickUDValue();
        processedPhysIn->mLeftAnalogStickButtonHeld = input->getLeftAnalogStickButtonHeldState();
        processedPhysIn->mRightAnalogStickButtonHeld = input->getRightAnalogStickButtonHeldState();
        processedPhysIn->mTopFaceButtonPressed = input->getTopFaceButtonPressedState();
        processedPhysIn->mTopLeftShoulderHeld = input->getTopLeftShoulderHeldState();
        processedPhysIn->mDPadLeftPressed = input->getDPadLPressedState();
        processedPhysIn->mDPadRightPressed = input->getDPadRPressedState();
    }

    if (mAnimOutPhysIn->mLivingWorldImpulseActive)
    {
        processedPhysIn->mIsWipingOut = true;
    }
}

/**
  \brief The world position of the physics part of an animation bone.
  \param boneId  The animation bone.
  \return        The part's position.
*/
// 0x82D90560
#line 2026
rw::math::vpu::Vector3 Skeleton::GetPhysBonePos(int boneId)
{
    const SkeletonData::PartIndex partIndex = mSkeletonData.GetPartFromBoneId(boneId);

    return mSkeletonBody->GetPart(partIndex).GetTransform().GetW();
}

/**
  \brief The skater's heading: the forward axis of the animation's heading.
  \return  The heading.
*/
// 0x82D8C780
#line 2035
rw::math::vpu::Vector3 Skeleton::GetHeading()
{
    return mAnimAngleMtx.GetZ();
}

/**
  \brief Whether the skateboard follows the animation rather than the physics: when forced, or when
         the animated deck is steep enough (and the physics is not forced).
  \return  Whether the skateboard is animated.
*/
// 0x82D97BE0
#line 2041
bool Skeleton::IsSkateboardAnimated()
{
    if (mPhysAnimState == FORCE_ANIM_SKATEBOARD)
    {
        return true;
    }

    if (static_cast<float>(rw::math::vpu::Abs(mAnimVolumesPoseBuffer[SkeletonData::PART_SKATEBOARD_ROOT].GetZ().GetY())) <= mPhysicsAnimAttribs.MaxDeckZAxisYForAnimatedDeck())
    {
        return false;
    }

    return mPhysAnimState != FORCE_PHYSICS_SKATEBOARD;
}

/**
  \brief The update shared by the skeleton states: hooks (resetting the skeleton when they jump),
         IK, drives, the animation's gravity removal and its switch to no physics.
*/
// 0x82DAEEC0
#line 2053
void Skeleton::GeneralUpdate()
{
    if (!UpdateHookPositions())
    {
        ResetSkeleton();
    }

    if (mProcessedPhysIn->mCurrentPhysicsState != PHYSICS_STATE_TELEPORTING)
    {
        UpdateIK();
    }

    mSkeletonDrives->Update(mAnimVolumesPoseBuffer);

    if (mAnimAttribs.RemoveGravity())
    {
        // Undo this frame's gravity on the body.
        mSkeletonBody->AddDisplacement(rw::math::vpu::Vector3(0.0f, -mProcessedPhysIn->mGravity, 0.0f) * mProcessedPhysIn->mTimeDelta);
    }

    if (!mAnimAttribs.Use_Drives() && mAnimAttribs.Use_Physics())
    {
        ResetSkeleton();
    }
}

/**
  \brief Applies the grind air adjustment: the skateboard offset turns the animation about the
         skateboard by the adjustment's grind direction and heading angles and moves it by its offset.
*/
// 0x82D97C78
#line 2087
void Skeleton::UpdateGrindAirAdjust()
{
    const GrindAirAdjustOut adjust = mGrindAirAdjust->UpdateGrindAdjust(mAnimToWorldTransform);

    if (adjust.mAdjustmentRequired)
    {
        const rw::math::vpu::Vector3 offset = rw::math::vpu::TransformVector(adjust.mOffset, mWorldToAnimTransform);
        const rw::math::vpu::Matrix44Affine headingRotation = rw::math::vpu::Matrix44AffineFromYRotationAngle(adjust.mOrientationEuler.GetY());

        // The rotation about the grind direction (world space), taken into animation space.
        rw::math::vpu::Matrix44Affine grindRotation = rw::math::vpu::Mult(rw::math::vpu::Mult(mAnimToWorldTransform, rw::math::vpu::Matrix44AffineFromAxisRotationAngle(adjust.mGrindDirection, adjust.mOrientationEuler.GetX())), mWorldToAnimTransform);
        grindRotation.SetW(rw::math::vpu::GetVector3_Zero());

        // About the skateboard, then moved by the offset.
        const rw::math::vpu::Vector3 skateboardPos = mAnimVolumesPoseBuffer[SkeletonData::PART_SKATEBOARD_ROOT].GetW();
        const rw::math::vpu::Matrix44Affine toSkateboard = rw::math::vpu::Matrix44AffineFromTranslation(-skateboardPos);
        const rw::math::vpu::Matrix44Affine fromSkateboard = rw::math::vpu::Matrix44AffineFromTranslation(offset + skateboardPos);
        const rw::math::vpu::Matrix44Affine adjustTransform = rw::math::vpu::Mult(rw::math::vpu::Mult(rw::math::vpu::Mult(toSkateboard, grindRotation), headingRotation), fromSkateboard);

        SetSkateboardOffsetTransform(adjustTransform);
        SetSkateboardOffsetY(adjustTransform.GetW().GetY(), kLandingAdjustFramesToBlendAwayOffset);
    }
}

/**
  \brief Sets the skateboard offset's height, blended away over the given frames.
  \param yOffset                  The height offset.
  \param framesToBlendAwayOffset  The frames to blend it away over.
*/
// 0x82D8C798
#line 2123
void Skeleton::SetSkateboardOffsetY(float yOffset, float framesToBlendAwayOffset)
{
    mSkateboardOffsetTransform.GetW().SetY(yOffset);
    mSkateboardOffsetTransformYPosJustSet = true;
    mSkateboardOffsetTransformYPosActiveCount = framesToBlendAwayOffset;
}

/**
  \brief Sets the skateboard offset transform, blended away over kLandingAdjustFramesToBlendAwayOffset frames.
  \param adjust  The offset transform (animation space).
*/
// 0x82D90610
#line 2131
void Skeleton::SetSkateboardOffsetTransform(const rw::math::vpu::Matrix44Affine &adjust)
{
    mSkateboardOffsetTransform = adjust;
    mSkateboardOffsetTransformJustSet = true;
    mSkateboardOffsetTransformActiveCount = kLandingAdjustFramesToBlendAwayOffset;
}

/**
  \brief Blends the skateboard offset away (the transform and its height separately, each over its
         frame count, squared) and applies it to the skateboard's animation volume and the IK targets.
*/
// 0x82D90678
#line 2138
void Skeleton::UpdateSkateboardOffsetTransform()
{
    bool offsetActive = false;
    if (mSkateboardOffsetTransformActiveCount > 0.0f)
    {
        offsetActive = true;
        if (!mSkateboardOffsetTransformJustSet)
        {
            const float frac = (mSkateboardOffsetTransformActiveCount - 1.0f) / mSkateboardOffsetTransformActiveCount;
            const float blend = frac * frac;

            // The rotation blends towards identity; the position too, but for its height.
            mSkateboardOffsetTransform.SetX(mSkateboardOffsetTransform.GetX() * blend + rw::math::vpu::GetVector3_XAxis() * (1.0f - blend));
            mSkateboardOffsetTransform.SetY(mSkateboardOffsetTransform.GetY() * blend + rw::math::vpu::GetVector3_YAxis() * (1.0f - blend));
            mSkateboardOffsetTransform.SetZ(mSkateboardOffsetTransform.GetZ() * blend + rw::math::vpu::GetVector3_ZAxis() * (1.0f - blend));
            rw::math::vpu::Vector3 position = mSkateboardOffsetTransform.GetW() * blend;
            position.Y() = mSkateboardOffsetTransform.GetW().GetY();
            mSkateboardOffsetTransform = rw::math::vpu::OrthoNormalize(mSkateboardOffsetTransform);
            mSkateboardOffsetTransform.SetW(position);

            mSkateboardOffsetTransformActiveCount = mSkateboardOffsetTransformActiveCount - 1.0f;
        }
    }

    if (mSkateboardOffsetTransformYPosActiveCount > 0.0f)
    {
        offsetActive = true;
        if (!mSkateboardOffsetTransformYPosJustSet)
        {
            const float frac = (mSkateboardOffsetTransformYPosActiveCount - 1.0f) / mSkateboardOffsetTransformYPosActiveCount;
            const float height = mSkateboardOffsetTransform.GetW().GetY() * (frac * frac);
            mSkateboardOffsetTransform.GetW().SetY(height);

            mSkateboardOffsetTransformYPosActiveCount = mSkateboardOffsetTransformYPosActiveCount - 1.0f;
        }
    }

    if (offsetActive)
    {
        mAnimVolumesPoseBuffer[SkeletonData::PART_SKATEBOARD_ROOT] *= mSkateboardOffsetTransform;

        for (int i = 0; i < NUM_IK_PARTS; ++i)
        {
            mIKTargetTransform[i] = rw::math::vpu::Mult(mIKTargetTransform[i], mSkateboardOffsetTransform);
        }
    }

    mSkateboardOffsetTransformJustSet = false;
    mSkateboardOffsetTransformYPosJustSet = false;
}

/**
  \brief Test offset of the skateboard (physics_skeleton TestAnimOrientOffset, TestAnimPosOffset):
         turns the animation about the skateboard and moves it.
*/
// 0x82D97F40
#line 2204
void Skeleton::UpdateSkateboardOffset()
{
    const rw::math::vpu::Vector3 posOffset = mPhysicsSkeletonAttribs.TestAnimPosOffset();
    const rw::math::vpu::Vector3 orientOffset = mPhysicsSkeletonAttribs.TestAnimOrientOffset();

    const rw::math::vpu::Matrix44Affine yRotation = rw::math::vpu::Matrix44AffineFromYRotationAngle(orientOffset.GetY());
    const rw::math::vpu::Matrix44Affine xRotation = rw::math::vpu::Matrix44AffineFromXRotationAngle(orientOffset.GetX());

    const rw::math::vpu::Vector3 skateboardPos = mAnimVolumesPoseBuffer[SkeletonData::PART_SKATEBOARD_ROOT].GetW();
    const rw::math::vpu::Matrix44Affine toSkateboard = rw::math::vpu::Matrix44AffineFromTranslation(-skateboardPos);
    const rw::math::vpu::Matrix44Affine fromSkateboard = rw::math::vpu::Matrix44AffineFromTranslation(posOffset + skateboardPos);
    const rw::math::vpu::Matrix44Affine offsetTransform = rw::math::vpu::Mult(rw::math::vpu::Mult(rw::math::vpu::Mult(toSkateboard, xRotation), yRotation), fromSkateboard);

    mAnimVolumesPoseBuffer[SkeletonData::PART_SKATEBOARD_ROOT] = rw::math::vpu::Mult(mAnimVolumesPoseBuffer[SkeletonData::PART_SKATEBOARD_ROOT], offsetTransform);

    for (int i = 0; i < NUM_IK_PARTS; ++i)
    {
        mIKTargetTransform[i] = rw::math::vpu::Mult(mIKTargetTransform[i], offsetTransform);
    }
}

/**
  \brief Debug draws: the skeleton's display and the body's.
*/
// 0x82DAF010
#line 2242
void Skeleton::DebugDraw()
{
    UpdateDebugDisplay();

    mSkeletonBody->DebugDraw();
}

/**
  \brief Debug: draws a footprint (a circle on the ground) under each foot in contact, raised a
         little more each time so successive prints do not overlap.
*/
// 0x82DAA100
#line 2252
void Skeleton::DebugDrawFootPrints()
{
    static float heightHack = 0.0f;

    Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    const Sk8::Skater::AnimOutPhysInAtts &attributes = mAnimOutPhysIn->attributes;
    for (Sk8::Skater::AnimOutPhysInAtts::const_iterator it = attributes.begin(), itEnd = attributes.end(); it != itEnd; ++it)
    {
        if (it->GetType() == Anim::AnimTree::ATT_CONTACT && (it->GetFlags() & 4) && it->AsContact().mInContact == 1.0f)
        {
            heightHack += 0.0005f;
            if (heightHack > 0.05f)
            {
                heightHack = 0.0f;
            }

            rw::math::vpu::Matrix44Affine footMtx = GetVolumeMtx(mAnimOutPhysIn->poseBuffer, mSkeletonData.GetPartFromBoneId(mSkeletonData.GetHierarchy()->GetBone(it->AsContact().mBoneInContact)));
            footMtx *= mAnimToWorldTransform;

            // The ground under the foot, else above it.
            const rw::math::vpu::Vector3 up(0.0f, 1.0f, 0.0f);
            const rw::math::vpu::Vector3 footPos = footMtx.GetW();
            rw::math::vpu::Vector3 testEnd = footPos + up * -1.0f;
            rw::collision::VolumeLineSegIntersectResult *result = mPhysicsWorld.LineCollisionTest(footPos, testEnd, 0.0f);
            if (result == NULL)
            {
                testEnd = footPos + up;
                result = mPhysicsWorld.LineCollisionTest(footPos, testEnd, 0.0f);
            }

            if (result != NULL)
            {
                const rw::math::vpu::Vector3 side(1.0f, 0.0f, 0.0f);
                const rw::math::vpu::Vector3 normal = rw::math::vpu::Normalize(result->normal);
                const rw::math::vpu::Vector3 forward = rw::math::vpu::Normalize(rw::math::vpu::Cross(normal, side));
                const rw::math::vpu::Vector3 right = rw::math::vpu::Normalize(rw::math::vpu::Cross(normal, forward));
                const rw::math::vpu::Matrix44Affine printMtx(right, normal, forward, result->position + normal * (heightHack + 0.001f));
                overlay.DrawCircle(printMtx, 0.05f, 100, xcore::tRGBA::kGray, xcore::tRGBA(0.3f, 0.3f, 0.6f, 1.0f), 200);
            }
        }
    }
}

/**
  \brief Update for an animated skateboard: the root transforms (no heading update), the skateboard's
         orientation from the animation at the predicted position, the board animation, the general
         update and the trajectory reset.
  \param processedPhysIn  The processed physics input (skateboard orientation).
  \param bUseFastBlend    Blend the board into the animation quickly.
*/
// 0x82DAF058
#line 2309
void Skeleton::UpdateAnimatedSkateboard(ProcessedPhysIn *processedPhysIn, bool bUseFastBlend)
{
    mUpdateHeading = false;
    UpdateRootTransforms(mTimeDelta);

    processedPhysIn->mSkateboardOrientation = rw::math::vpu::Mult(rw::math::vpu::Mult(mAnimVolumesPoseBuffer[SkeletonData::PART_SKATEBOARD_ROOT], mAnimToBoardPos), rw::math::vpu::Matrix44AffineFromTranslation(mPredictedBoardPos));
    processedPhysIn->mSkateboardOrientationValid = true;

    mPhysicsSkateboardMtx = mPhysical->GetSkateboard()->ApplyBoardAnimation(bUseFastBlend);

    GeneralUpdate();

    mNextTrajectoryTransform = rw::math::vpu::GetMatrix44Affine_Identity();
}

/**
  \brief Update for a physical skateboard on the ground: the root transforms (heading updated), the
         animation's skateboard orientation (marked not valid), the physical deck, the general update
         and the trajectory reset.
  \param processedPhysIn  The processed physics input (skateboard orientation).
*/
// 0x82DAF280
#line 2333
void Skeleton::UpdateGroundSkateboard(ProcessedPhysIn *processedPhysIn)
{
    mUpdateHeading = true;
    UpdateRootTransforms(mTimeDelta);

    processedPhysIn->mSkateboardOrientation = rw::math::vpu::Mult(rw::math::vpu::Mult(mAnimVolumesPoseBuffer[SkeletonData::PART_SKATEBOARD_ROOT], mAnimToBoardPos), rw::math::vpu::Matrix44AffineFromTranslation(mPredictedBoardPos));
    processedPhysIn->mSkateboardOrientationValid = false;

    mPhysicsSkateboardMtx = mPhysical->GetSkateboard()->GetSkateboardBody()->GetPosition(SkateboardBody::DECK);

    GeneralUpdate();

    mNextTrajectoryTransform = rw::math::vpu::GetMatrix44Affine_Identity();
}

/**
  \brief The animation's centre of mass to deck offset (world space).
  \return  The offset.
*/
// 0x82D90AF0
#line 2353
rw::math::vpu::Vector3 Skeleton::GetCOMToDeckWorld()
{
    return mSkeletonState.GetComToDeckWorld();
}

/**
  \brief The change of the animation's centre of mass to deck offset this frame.
  \return  The change.
*/
// 0x82D90B08
#line 2358
rw::math::vpu::Vector3 Skeleton::GetCOMToDeckWorldDelta()
{
    return mSkeletonState.GetComToDeckWorldDelta();
}

/**
  \brief Update while wiping out: the root transforms (no heading update), the hooks, on the first
         frame one last IK pass with the wipeout feet offset (then IK off), the ragdoll drives at the
         cubed drive strength and the trajectory reset.
  \param processedPhysIn  The processed physics input.
  \param driveStrength    The ragdoll drive strength (cubed).
*/
// 0x82DAF4B0
#line 2368
void Skeleton::UpdateWipeout(ProcessedPhysIn *processedPhysIn, float driveStrength)
{
    mUpdateHeading = false;
    SK8_MOD_offboard(if (!::Mods::OffBoard::WipeoutRootFromBody(*this, mTimeDelta))) UpdateRootTransforms(mTimeDelta);  // MOD(offboard) H52: a wipeout begun off board follows the body (retail)

    UpdateHookPositions();

    if (mProcessedPhysIn->mStateTimer == 0.0f)
    {
        mDoIK = true;
        UpdateWipeoutAdjust();
        mIKBlendValue[IK_BONE_FOOT_RIGHT] = 1.0f;
        mIKBlendValue[IK_BONE_FOOT_LEFT] = 1.0f;
        UpdateIK();
        for (int i = 0; i < NUM_IK_PARTS; ++i)
        {
            mIKEnabled[i] = false;
            mIKBlendValue[i] = 0.0f;
        }
        mDoIK = false;
    }

    mSkeletonDrives->UpdateRagdoll(mAnimVolumesPoseBuffer, driveStrength * driveStrength * driveStrength);

    mNextTrajectoryTransform = rw::math::vpu::GetMatrix44Affine_Identity();
}

/**
  \brief The root transforms: the physical deck (and its inverse), the predicted board position, the
         animation's heading (when updated) and the animation to world transforms.
  \param dt  The frame time.
*/
// 0x82D98220
#line 2400
void Skeleton::UpdateRootTransforms(float dt)
{
    // Computed and never used (shipped code, kept).
    const rw::math::vpu::Matrix44Affine invSkateRootTransform = rw::math::vpu::Inverse(mSkateTransformAnim);

    mSkateboardPosLast = mSkateboardMtx.GetW();
    mSkateboardMtx = mPhysical->GetSkateboard()->GetSkateboardBody()->GetPosition(SkateboardBody::DECK);
    mInverseSkateboardMtx = rw::math::vpu::Inverse(mSkateboardMtx);

    if (!mPredictedBoardPosValid)
    {
        mPredictedBoardPos = mSkateboardMtx.GetW() + mPhysical->GetSkateboard()->GetSkateboardBody()->GetVelocity() * dt;
    }
    mPredictedBoardPosValid = false;

    if (mUpdateHeading)
    {
        // The animated deck's angle about the up axis.
        rw::math::vpu::Vector3 animForward = mSkateTransformAnim.GetZ();
        animForward.SetY(0.0f);
        rw::math::vpu::Vector3 forward(0.0f, 0.0f, 1.0f);
        forward.SetY(0.0f);
        const float angle = Math::AngleBetweenVectors(animForward, forward, rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f));
        mAnimAngleMtx = rw::math::vpu::Matrix44AffineFromYRotationAngle(rw::math::vpu::VecFloat(angle));
    }

    mAnimToBoardPos = rw::math::vpu::Mult(rw::math::vpu::Mult(rw::math::vpu::Matrix44AffineFromTranslation(-mSkateTransformAnim.GetW()), mAnimAngleMtx), mReckoning->GetTransform());
    mAnimToWorldTransform = rw::math::vpu::Mult(mAnimToBoardPos, rw::math::vpu::Matrix44AffineFromTranslation(mPredictedBoardPos));
    mWorldToAnimTransform = rw::math::vpu::Inverse(mAnimToWorldTransform);
}

/**
  \brief Moves the hips and skateboard hooks to the animation's hips and skateboard (world space).
  \return  False when the skeleton must be reset: after a teleport, or when the hips hook jumped more
           than a metre.
*/
// 0x82DA73C8
#line 2443
bool Skeleton::UpdateHookPositions()
{
    const rw::math::vpu::Matrix44Affine hipsWorld = rw::math::vpu::Mult(mHipsTransformAnim, mAnimToWorldTransform);
    const rw::math::vpu::Matrix44Affine skateboardWorld = rw::math::vpu::Mult(mSkateTransformAnim, mAnimToWorldTransform);

    mAnimBoardToPhysicsBoard = rw::math::vpu::Mult(skateboardWorld, mInverseSkateboardMtx);

    const rw::math::vpu::Vector3 hookMove = mSkeletonDrives->HookGetHipsTransform().GetW() - hipsWorld.GetW();

    mSkeletonDrives->HookSetHipsTransform(hipsWorld);
    mSkeletonDrives->HookSetSkateboardTransform(skateboardWorld);

    if (mProcessedPhysIn->mJustTeleported == true)
    {
#line 2463
        XCORE_PRINT("Physics", "Resetting Skeleton after teleport\n");
        return false;
    }

    if (rw::math::vpu::MagnitudeSquared(hookMove) > 1.0f)
    {
#line 2468
        XCORE_PRINT("Physics", "Resetting Skeleton because hook was over 1 metre away\n");
        return false;
    }

    return true;
}

/**
  \brief Moves the hips and skateboard hooks and the predicted board position by an offset.
  \param offset  The offset.
*/
// 0x82DA75F8
#line 2481
void Skeleton::AddOffsetToHooks(rw::math::vpu::Vector3 offset)
{
    rw::math::vpu::Matrix44Affine hookTransform = mSkeletonDrives->HookGetHipsTransform();
    hookTransform.SetW(hookTransform.GetW() + offset);
    mSkeletonDrives->HookSetHipsTransform(hookTransform);

    hookTransform = mSkeletonDrives->HookGetSkateboardTransform();
    hookTransform.SetW(hookTransform.GetW() + offset);
    mSkeletonDrives->HookSetSkateboardTransform(hookTransform);

    mPredictedBoardPos = mPredictedBoardPos + offset;
}

/**
  \brief Fills the skeleton's physics output: the animated deck's yaw and pitch, the root transform,
         the push and brake requests, the centre of mass and its velocity, the look directions and
         positions of the feet, head and hips (checked for NaNs), the hips velocity, the lean and twist
         of the hips and shoulders, the feet on deck, the audio collision info, the hand grabs, the
         feet IK compression and a teleport request.
  \param physOut_outArg  The physics output.
*/
// 0x82DA7700
#line 2504
void Skeleton::FillPhysOut(PhysOut *physOut_outArg)
{
    // The animated deck's forward axis gives its yaw and pitch (reversed when the board is flipped).
    const rw::math::vpu::Vector3 deckForward = mSkeletonState.GetLastAnimVolumeTransform(SkeletonData::PART_SKATEBOARD_ROOT).GetZ();
    rw::math::vpu::VecFloat deckForwardX;
    rw::math::vpu::VecFloat deckForwardZ;
    if (mAnimOutPhysIn->mBoardIsFlipped)
    {
        deckForwardZ = -deckForward.GetZ();
        deckForwardX = -deckForward.GetX();
    }
    else
    {
        deckForwardZ = deckForward.GetZ();
        deckForwardX = deckForward.GetX();
    }
    physOut_outArg->GetSkeleton()->SetSkeletonDeckYaw(rw::math::vpu::ATan2(deckForwardX, deckForwardZ));
    physOut_outArg->GetSkeleton()->SetSkeletonDeckPitch(rw::math::vpu::Dot(mAnimOutPhysIn->mBoardIsFlipped ? -deckForward : deckForward, rw::math::vpu::GetVector3_YAxis()));

#line 2515
    XCORE_ASSERT_MSG(!IsAnyNaN(mAnimToWorldTransform.GetX()), "mAnimToWorldTransform.X Is Nan\n");
    XCORE_ASSERT_MSG(!IsAnyNaN(mAnimToWorldTransform.GetY()), "mAnimToWorldTransform.Y Is Nan\n");
    XCORE_ASSERT_MSG(!IsAnyNaN(mAnimToWorldTransform.GetZ()), "mAnimToWorldTransform.X Is Nan\n");
    XCORE_ASSERT_MSG(!IsAnyNaN(mAnimToWorldTransform.GetW()), "mAnimToWorldTransform.WIs Nan\n");

    physOut_outArg->GetSkeleton()->SetSkeletonRootMatrix(mAnimToWorldTransform);
    physOut_outArg->GetSkeleton()->SetSkateboardDontPush(mSkateboardDontPush);
    physOut_outArg->GetSkeleton()->SetTellAnimDontPushOrBrake(mTellAnimDontPushOrBrake);

    physOut_outArg->GetSystemReckoning()->SetCentreOfMass(mCentreOfMass);
    physOut_outArg->GetSystemReckoning()->SetCentreOfMassVelocity((mCentreOfMass - mCentreOfMassPrev) / mProcessedPhysIn->mTimeDelta);

#line 2528
    physOut_outArg->GetSkeleton()->SetSkeletonFootRightLook(GetPartTransform(SkeletonData::PART_RIGHTTOEBASE).GetX());
    physOut_outArg->GetSkeleton()->SetSkeletonFootLeftLook(GetPartTransform(SkeletonData::PART_LEFTTOEBASE).GetX());
    physOut_outArg->GetSkeleton()->SetSkeletonHeadLook(GetPartTransform(SkeletonData::PART_NECK1).GetY());
    physOut_outArg->GetSkeleton()->SetSkeletonHeadPos(GetPartTransform(SkeletonData::PART_NECK1).GetW());
    physOut_outArg->GetSkeleton()->SetSkeletonHipsLook(GetPartTransform(SkeletonData::PART_HIPS).GetX());
    physOut_outArg->GetSkeleton()->SetSkeletonHipsPos(GetPartTransform(SkeletonData::PART_HIPS).GetW());
    physOut_outArg->GetSkeleton()->SetSkeletonFootLeftPos(GetPartTransform(SkeletonData::PART_LEFTTOEBASE).GetW());
    physOut_outArg->GetSkeleton()->SetSkeletonFootRightPos(GetPartTransform(SkeletonData::PART_RIGHTTOEBASE).GetW());
    physOut_outArg->GetSkeleton()->SetSkeletonHipsVel(mSkeletonState.GetPartVelocity(SkeletonData::PART_HIPS));
    physOut_outArg->GetSkeleton()->SetSkeletonTorsoAngularVel(mSkeletonBody->GetAssembly()->Part(SkeletonData::PART_HIPS).GetBody()->GetAngularVelocity());
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHeadLook).GetX()), "SkeletonHeadLook.X Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHeadLook).GetY()), "SkeletonHeadLook.Y Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHeadLook).GetZ()), "SkeletonHeadLook.Z Is Nan\n");

    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHeadPos).GetX()), "SkeletonHeadPos.X Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHeadPos).GetY()), "SkeletonHeadPos.Y Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHeadPos).GetZ()), "SkeletonHeadPos.Z Is Nan\n");

    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHipsLook).GetX()), "SkeletonHipsLook.X Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHipsLook).GetY()), "SkeletonHipsLook.Y Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHipsLook).GetZ()), "SkeletonHipsLook.Z Is Nan\n");

    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHipsPos).GetX()), "SkeletonHipsPos.X Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHipsPos).GetY()), "SkeletonHipsPos.Y Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHipsPos).GetZ()), "SkeletonHipsPos.Z Is Nan\n");

    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonFootLeftPos).GetX()), "SkeletonFootLeftPos.X Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonFootLeftPos).GetY()), "SkeletonFootLeftPos.Y Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonFootLeftPos).GetZ()), "SkeletonFootLeftPos.Z Is Nan\n");

    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonFootRightPos).GetX()), "SkeletonFootRightPos.X Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonFootRightPos).GetY()), "SkeletonFootRightPos.Y Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonFootRightPos).GetZ()), "SkeletonFootRightPos.Z Is Nan\n");

    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHipsVel).GetX()), "SkeletonHipsVel.X Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHipsVel).GetY()), "SkeletonHipsVel.Y Is Nan\n");
    XCORE_ASSERT_MSG(!rw::math::vpu::IsNaN(GetPhysOutVar(physOut_outArg, Skeleton, SkeletonHipsVel).GetZ()), "SkeletonHipsVel.Z Is Nan\n");

    // The hips' lean from the ground normal, and their twist about their side axis (in [-PI, PI]).
    const rw::math::vpu::Matrix44Affine hipsTransform = GetPartTransform(SkeletonData::PART_HIPS);
    const rw::math::vpu::Vector3 groundNormal = mReckoning->GetGroundNormal();
    physOut_outArg->GetSkeleton()->SetSkeletonLean(Math::AngleBetweenVectors(hipsTransform.GetX(), groundNormal));

    const rw::math::vpu::Vector3 groundNormalAcrossHips = mReckoning->GetGroundNormal() - hipsTransform.GetX() * rw::math::vpu::Dot(mReckoning->GetGroundNormal(), hipsTransform.GetX());
    const float hipsTwist = Math::AngleBetweenVectors(groundNormalAcrossHips, hipsTransform.GetY(), hipsTransform.GetX());
    physOut_outArg->GetSkeleton()->SetSkeletonTwist(rw::math::vpu::NormalizeAngle(rw::math::vpu::VecFloat(hipsTwist + rw::math::PI)));

    // The shoulders' twist from the body's forward axis about the up vector.
    const rw::math::vpu::Vector3 shoulderLine = Math::NormalizeSafe(GetPartTransform(SkeletonData::PART_RIGHTSHOULDER).GetW() - GetPartTransform(SkeletonData::PART_LEFTSHOULDER).GetW());
    const float shoulderTwist = Math::AngleBetweenVectors(mProcessedPhysIn->mBodyZAxis, shoulderLine, mReckoning->GetUpVector());
    physOut_outArg->GetSkeleton()->SetShoulderTwist(rw::math::vpu::NormalizeAngle(rw::math::vpu::VecFloat(shoulderTwist)));

    physOut_outArg->GetCollision()->SetIsSkeletonInContact(mSkeletonBody->GetCollisionInfo().IsSkeletonInCollision());

    FillPhysOut_FeetDeckInteraction(physOut_outArg);
    FillPhysOut_AudioCollisionInfo(physOut_outArg);
    FillPhysOut_HandGrabInfo(physOut_outArg);

    // The feet IK compression: from the smaller foot contact offset, below the compression threshold.
    float compression = 0.0f;
    const float contactOffset = rw::math::Min(mIKContactOffset[IK_BONE_FOOT_LEFT], mIKContactOffset[IK_BONE_FOOT_RIGHT]);
    const Attrib::Gen::physics_skeleton &skeletonAttribs = *TheGlobalAttributeCollection::Get().physics_skeleton_default;
    if (contactOffset < skeletonAttribs.IKStartCompressionThresh())
    {
        compression = skeletonAttribs.IKOffsetToCompression().Evaluate(contactOffset);
    }
    physOut_outArg->GetSkeleton()->SetFeetIKCompression(compression);

    if (mWantRespawn)
    {
        physOut_outArg->GetState()->SetPhysicsRequestedTeleport(true);
        mWantRespawn = false;
    }
}

/**
  \brief Whether each hand on the deck is close enough to it to be grabbing it (within the deck's
         box, padded by physics_skeleton HandGrabDeckDist).
  \param physOut_outArg  The physics output.
*/
// 0x82D98758
#line 2618
void Skeleton::FillPhysOut_HandGrabInfo(PhysOut *physOut_outArg)
{
    const rw::math::vpu::Vector3 leftHand = mIKPartToDeck[IK_BONE_HAND_LEFT].GetW();
    const rw::math::vpu::Vector3 rightHand = mIKPartToDeck[IK_BONE_HAND_RIGHT].GetW();

    const rw::math::vpu::Vector3 grabExtents = rw::math::vpu::Vector3(mDeckBoxHalfWidth, 0.0f, mDeckTotalHalfLength) + TheGlobalAttributeCollection::Get().physics_skeleton_default->HandGrabDeckDist();

    const bool leftGrabbing = (leftHand.GetY() < grabExtents.GetY()) && (leftHand.GetY() > -grabExtents.GetY())
        && (leftHand.GetX() < grabExtents.GetX()) && (leftHand.GetX() > -grabExtents.GetX())
        && (leftHand.GetZ() < grabExtents.GetZ()) && (leftHand.GetZ() > -grabExtents.GetZ());

    const bool rightGrabbing = (rightHand.GetY() < grabExtents.GetY()) && (rightHand.GetY() > -grabExtents.GetY())
        && (rightHand.GetX() < grabExtents.GetX()) && (rightHand.GetX() > -grabExtents.GetX())
        && (rightHand.GetZ() < grabExtents.GetZ()) && (rightHand.GetZ() > -grabExtents.GetZ());

    physOut_outArg->GetSkeleton()->SetIsGrabbingLeft(leftGrabbing);
    physOut_outArg->GetSkeleton()->SetIsGrabbingRight(rightGrabbing);
}

/**
  \brief The feet relative to the deck: their velocities in deck space and whether each is on the
         deck (within its box, padded by physics_skeleton FootOnDeckPadding).
  \param physOut_outArg  The physics output.
*/
// 0x82DA10B0
#line 2652
void Skeleton::FillPhysOut_FeetDeckInteraction(PhysOut *physOut_outArg)
{
    bool rightFootOnDeck = false;

    const rw::math::vpu::Vector3 deckExtents = rw::math::vpu::Vector3(mDeckBoxHalfWidth, 0.0f, mDeckTotalHalfLength) + mPhysicsSkeletonAttribs.FootOnDeckPadding();
    const rw::math::vpu::Matrix44Affine InvDeckMtx = rw::math::vpu::Inverse(GetPartTransform(SkeletonData::PART_SKATEBOARD_ROOT));

    const rw::math::vpu::Vector3 leftFoot = rw::math::vpu::TransformPoint(GetPartTransform(SkeletonData::PART_LEFTTOEBASE).GetW(), InvDeckMtx);
    const rw::math::vpu::Vector3 rightFoot = rw::math::vpu::TransformPoint(GetPartTransform(SkeletonData::PART_RIGHTTOEBASE).GetW(), InvDeckMtx);

    const rw::math::vpu::Vector3 leftFootVel = (leftFoot - mLastFootLPosDeckSpace) / mProcessedPhysIn->mTimeDelta;
    const rw::math::vpu::Vector3 rightFootVel = (rightFoot - mLastFootRPosDeckSpace) / mProcessedPhysIn->mTimeDelta;
    mLastFootLPosDeckSpace = leftFoot;
    mLastFootRPosDeckSpace = rightFoot;
    physOut_outArg->GetSkeleton()->SetSkeletonFootLVelDeckSpace(leftFootVel);
    physOut_outArg->GetSkeleton()->SetSkeletonFootRVelDeckSpace(rightFootVel);

    const bool leftFootOnDeck = (rw::math::Abs(static_cast<float>(leftFoot.GetX())) < static_cast<float>(deckExtents.GetX()))
        && (rw::math::Abs(static_cast<float>(leftFoot.GetY())) < static_cast<float>(deckExtents.GetY()))
        && (rw::math::Abs(static_cast<float>(leftFoot.GetZ())) < static_cast<float>(deckExtents.GetZ()));

    if (rw::math::Abs(static_cast<float>(rightFoot.GetX())) < static_cast<float>(deckExtents.GetX())
        && rw::math::Abs(static_cast<float>(rightFoot.GetY())) < static_cast<float>(deckExtents.GetY())
        && rw::math::Abs(static_cast<float>(rightFoot.GetZ())) < static_cast<float>(deckExtents.GetZ()))
    {
        rightFootOnDeck = true;
    }

    physOut_outArg->GetSkeleton()->SetIsLeftFootOnDeck(leftFootOnDeck);
    physOut_outArg->GetSkeleton()->SetIsRightFootOnDeck(rightFootOnDeck);

    if (kDrawContactInfo)
    {
        TheDebugOverlay::Get().DrawText2D(600, 400, xcore::tRGBA::kWhite, false, "left(%d) right(%d)", leftFootOnDeck, rightFootOnDeck);
        TheDebugOverlay::Get().DrawText2D(601, 401, xcore::tRGBA::kBlack, false, "left(%d) right(%d)", leftFootOnDeck, rightFootOnDeck);

        TheDebugOverlay::Get().DrawText2D(600, 420, xcore::tRGBA::kWhite, false, "left(%1.2f, %1.2f, %1.2f)", static_cast<float>(leftFootVel.GetX()), static_cast<float>(leftFootVel.GetY()), static_cast<float>(leftFootVel.GetZ()));
        TheDebugOverlay::Get().DrawText2D(600, 432, xcore::tRGBA::kWhite, false, "right(%1.2f, %1.2f, %1.2f)", static_cast<float>(rightFootVel.GetX()), static_cast<float>(rightFootVel.GetY()), static_cast<float>(rightFootVel.GetZ()));
    }
}

/**
  \brief The skeleton's collisions for the audio output.
  \param physOut_outArg  The physics output.
*/
// 0x82D98A60
#line 2720
void Skeleton::FillPhysOut_AudioCollisionInfo(PhysOut *physOut_outArg)
{
    mSkeletonBody->GetCollisionInfo().FillPhysOut_AudioCollisionInfo(physOut_outArg);
}

/**
  \brief Whether the skeleton collided this frame.
  \return  Whether it is in collision.
*/
// 0x82D8C8D8
#line 2727
bool Skeleton::IsSkeletonInCollision()
{
    return mSkeletonBody->GetCollisionInfo().IsSkeletonInCollision();
}

/**
  \brief The displacement the collisions push the hips by (CalculateHookToHips).
  \return  The displacement.
*/
// 0x82D8C8F0
#line 2733
rw::math::vpu::Vector3 Skeleton::GetHookToHips()
{
    return mHookToHips;
}

/**
  \brief The hook to hips displacement in the air: as on the ground.
*/
// 0x82DA16C0
#line 2740
void Skeleton::CalculateHookToHipsAir()
{
    CalculateHookToHips();
}

/**
  \brief The displacement of the skeleton from the animation: mMaxDisplacement is the largest part
         error (hips, legs, feet, neck), mHookToHips the largest of their displacements along the
         ground normal (from the collisions).
*/
// 0x82D98A70
#line 2777
void Skeleton::CalculateHookToHips()
{
    rw::math::vpu::Vector3 hipsError = mSkeletonState.GetTranslationError(SkeletonData::PART_HIPS);
    rw::math::vpu::Vector3 leftLegError = mSkeletonState.GetTranslationError(SkeletonData::PART_LEFTLEG);
    rw::math::vpu::Vector3 leftUpLegError = mSkeletonState.GetTranslationError(SkeletonData::PART_LEFTUPLEG);
    rw::math::vpu::Vector3 leftFootError = mSkeletonState.GetTranslationError(SkeletonData::PART_LEFTFOOT);
    rw::math::vpu::Vector3 rightLegError = mSkeletonState.GetTranslationError(SkeletonData::PART_RIGHTLEG);
    rw::math::vpu::Vector3 rightUpLegError = mSkeletonState.GetTranslationError(SkeletonData::PART_RIGHTUPLEG);
    rw::math::vpu::Vector3 rightFootError = mSkeletonState.GetTranslationError(SkeletonData::PART_RIGHTFOOT);
    rw::math::vpu::Vector3 neckError = mSkeletonState.GetTranslationError(SkeletonData::PART_NECK1);

    // The longest error.
    rw::math::vpu::Vector3 maxError = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(hipsError), rw::math::vpu::MagnitudeSquared(leftLegError)), hipsError, leftLegError);
    maxError = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(leftUpLegError), rw::math::vpu::MagnitudeSquared(maxError)), leftUpLegError, maxError);
    maxError = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(leftFootError), rw::math::vpu::MagnitudeSquared(maxError)), leftFootError, maxError);
    maxError = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(rightLegError), rw::math::vpu::MagnitudeSquared(maxError)), rightLegError, maxError);
    maxError = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(rightUpLegError), rw::math::vpu::MagnitudeSquared(maxError)), rightUpLegError, maxError);
    maxError = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(rightFootError), rw::math::vpu::MagnitudeSquared(maxError)), rightFootError, maxError);
    maxError = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(neckError), rw::math::vpu::MagnitudeSquared(maxError)), neckError, maxError);

    mMaxDisplacement = rw::math::vpu::Magnitude(maxError);

    if (kDrawSkeletonLegContacts)
    {
        const rw::math::vpu::Vector3 hipsPos = mSkeletonState.GetPartPosition(SkeletonData::PART_HIPS);
        const rw::math::vpu::Vector3 leftLegPos = mSkeletonState.GetPartPosition(SkeletonData::PART_LEFTLEG);
        const rw::math::vpu::Vector3 leftUpLegPos = mSkeletonState.GetPartPosition(SkeletonData::PART_LEFTUPLEG);
        const rw::math::vpu::Vector3 leftFootPos = mSkeletonState.GetPartPosition(SkeletonData::PART_LEFTFOOT);
        const rw::math::vpu::Vector3 rightLegPos = mSkeletonState.GetPartPosition(SkeletonData::PART_RIGHTLEG);
        const rw::math::vpu::Vector3 rightUpLegPos = mSkeletonState.GetPartPosition(SkeletonData::PART_RIGHTUPLEG);
        const rw::math::vpu::Vector3 rightFootPos = mSkeletonState.GetPartPosition(SkeletonData::PART_RIGHTFOOT);
        const rw::math::vpu::Vector3 neckPos = mSkeletonState.GetPartPosition(SkeletonData::PART_NECK1);

        Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        overlay.DrawArrow(hipsPos, hipsPos + hipsError * 200.0f, xcore::tRGBA::kOrange, xcore::tRGBA::kBlack, 1);
        overlay.DrawArrow(leftLegPos, leftLegPos + leftLegError * 200.0f, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, 1);
        overlay.DrawArrow(leftUpLegPos, leftUpLegPos + leftUpLegError * 200.0f, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, 1);
        overlay.DrawArrow(leftFootPos, leftFootPos + leftFootError * 200.0f, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, 1);
        overlay.DrawArrow(rightLegPos, rightLegPos + rightLegError * 200.0f, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, 1);
        overlay.DrawArrow(rightUpLegPos, rightUpLegPos + rightUpLegError * 200.0f, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, 1);
        overlay.DrawArrow(rightFootPos, rightFootPos + rightFootError * 200.0f, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, 1);
        overlay.DrawArrow(neckPos, neckPos + neckError * 200.0f, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, 1);
    }

    // The errors along the ground normal (what the collisions pushed), and the longest of them.
    SkeletonCollision &collision = mSkeletonBody->GetCollisionInfo();
    const rw::math::vpu::Vector3 groundNormal = mReckoning->GetGroundNormal();
    hipsError = collision.CalculateNormalDisplacement(hipsError, groundNormal);
    leftLegError = collision.CalculateNormalDisplacement(leftLegError, groundNormal);
    leftUpLegError = collision.CalculateNormalDisplacement(leftUpLegError, groundNormal);
    leftFootError = collision.CalculateNormalDisplacement(leftFootError, groundNormal);
    rightLegError = collision.CalculateNormalDisplacement(rightLegError, groundNormal);
    rightUpLegError = collision.CalculateNormalDisplacement(rightUpLegError, groundNormal);
    rightFootError = collision.CalculateNormalDisplacement(rightFootError, groundNormal);
    neckError = collision.CalculateNormalDisplacement(neckError, groundNormal);

    rw::math::vpu::Vector3 requiredDisplacement = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(leftLegError), rw::math::vpu::MagnitudeSquared(hipsError)), leftLegError, hipsError);
    requiredDisplacement = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(leftUpLegError), rw::math::vpu::MagnitudeSquared(requiredDisplacement)), leftUpLegError, requiredDisplacement);
    requiredDisplacement = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(leftFootError), rw::math::vpu::MagnitudeSquared(requiredDisplacement)), leftFootError, requiredDisplacement);
    requiredDisplacement = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(rightLegError), rw::math::vpu::MagnitudeSquared(requiredDisplacement)), rightLegError, requiredDisplacement);
    requiredDisplacement = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(rightUpLegError), rw::math::vpu::MagnitudeSquared(requiredDisplacement)), rightUpLegError, requiredDisplacement);
    requiredDisplacement = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(rightFootError), rw::math::vpu::MagnitudeSquared(requiredDisplacement)), rightFootError, requiredDisplacement);
    requiredDisplacement = rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(rw::math::vpu::MagnitudeSquared(neckError), rw::math::vpu::MagnitudeSquared(requiredDisplacement)), neckError, requiredDisplacement);

    if (kDrawSkeletonLegContacts)
    {
        PhysicsUtility::DebugDrawVector("hipsDisp", hipsError, 300, 300, 1);
        PhysicsUtility::DebugDrawVector("reqdDisp", requiredDisplacement, 300, 400, 1);
    }

    mHookToHips = requiredDisplacement;
}

/**
  \brief Whether the animated deck is steep enough for the skateboard to follow the animation.
  \return  Whether the skateboard is animating.
*/
// 0x82D90B20
#line 2863
bool Skeleton::IsSkateboardAnimating()
{
    return static_cast<float>(rw::math::vpu::Abs(mAnimVolumesPoseBuffer[SkeletonData::PART_SKATEBOARD_ROOT].GetZ().GetY())) > mPhysicsAnimAttribs.MaxDeckZAxisYForAnimatedDeck();
}

/**
  \brief Asks the owner to teleport somewhere appropriate.
*/
// 0x82D8C908
#line 2876
void Skeleton::TeleportSomewhereAppropriate()
{
    mOwner->TeleportSomewhereAppropriate();
}

/**
  \brief Puts every part at the animation's pose (world space), at rest, and resets the recorded state.
*/
// 0x82DA16C8
#line 2885
void Skeleton::ResetSkeleton()
{
#line 2886
    XCORE_PRINT("Physics", "FUNC: ResetSkeleton()\n");

    mAddSkateboardErrorToSkeleton = false;

    for (SkeletonData::PartIndex part = SkeletonData::FIRST_PART_INDEX; part != SkeletonData::NUM_PART_INDEX; ++part)
    {
        const rw::math::vpu::Matrix44Affine mtx = rw::math::vpu::Mult(mAnimVolumesPoseBuffer[part], mAnimToWorldTransform);

        rw::physics::Part &physicsPart = mSkeletonBody->GetPart(part);
        physicsPart.SetTransform(mtx);
        rw::physics::RigidBody *body = physicsPart.GetBody();
        if (body != NULL)
        {
            body->SetVelocity(rw::math::vpu::GetVector3_Zero());
            body->SetAngularVelocity(rw::math::vpu::GetVector3_Zero());
            body->ResetForces();
        }
    }

    mSkeletonState.Reset(mSkeletonBody->GetAssembly());
}

/**
  \brief Moves a part (the physics part and its record).
  \param transform  The part's new transform.
  \param partIdx    The part.
*/
// 0x82DA19A0
#line 2912
void Skeleton::SetPartTransform(const rw::math::vpu::Matrix44Affine &transform, SkeletonData::PartIndex partIdx)
{
    mSkeletonBody->GetPart(partIdx).SetTransform(transform);

    mSkeletonState.SetPartTransform(transform, partIdx);
}

/**
  \brief Scales the parts' velocities along a direction (SkeletonBody::ScaleVelocityAlongVector).
  \param dir          The direction.
  \param scalarLower  The scale of the velocity against the direction.
  \param scalarUpper  The scale of the velocity along the direction.
*/
// 0x82D99520
#line 2921
void Skeleton::ScaleVelocityAlongVector(const rw::math::vpu::Vector3 &dir, float scalarLower, float scalarUpper)
{
    mSkeletonBody->ScaleVelocityAlongVector(dir, scalarLower, scalarUpper);
}

/**
  \brief Clamps the parts' speeds.
  \param maxMagnitude  The largest speed.
*/
// 0x82D99530
#line 2926
void Skeleton::ClampVelocityMagnitude(rw::math::vpu::VecFloat maxMagnitude)
{
    mSkeletonBody->ClampVelocityMagnitude(maxMagnitude);
}

/**
  \brief Moves the physics skeleton by the skateboard's position error once requested: across the up
         vector fully, along it only downwards.
*/
// 0x82D99578
#line 2932
void Skeleton::UseSkateboardError()
{
    if (mAddSkateboardErrorToSkeleton)
    {
        const rw::math::vpu::Vector3 up = mProcessedPhysIn->mUpVector;
        const rw::math::vpu::VecFloat errorUp = rw::math::vpu::Dot(mSkateboardError, up);
        const rw::math::vpu::Vector3 newOffset = mSkateboardError - up * errorUp + up * rw::math::vpu::Min(rw::math::vpu::VecFloat(0.0f), errorUp);
        mSkeletonState.AddOffsetToPhysSkeleton(newOffset);
        mAddSkateboardErrorToSkeleton = false;
    }
}

/**
  \brief Writes the physics skeleton back into the animation's pose buffers: each part's bone
         (world to animation space), the local transforms (relative to the parent bones), the trucks'
         tilt (from the physical axles, or the trucks, clamped and scaled) and displacement (from the
         wheel compression), and the wheels' spin from the physical wheels.
*/
// 0x82DA1A38
#line 2958
void Skeleton::UpdatePoseBuffer()
{
    // The pose of the physics bones (animation space).
    for (SkeletonData::PartIndex part = SkeletonData::FIRST_PART_INDEX; part != SkeletonData::NUM_PART_INDEX; ++part)
    {
#line 2966
        const Anim::PhysicsParamBoneData_ *hBone = mSkeletonData.GetBone(part);
        XCORE_ASSERT(hBone);

        const rw::math::vpu::Matrix44Affine boneMtx = rw::math::vpu::Mult(mSkeletonData.GetVolumeToBoneTransform(part), mSkeletonState.GetPartTransform(part));

        mAnimOutPhysIn->poseBuffer[mSkeletonData.GetBoneId(part)] = rw::math::vpu::Mult(boneMtx, mWorldToAnimTransform);
    }

    // Computed and never used (shipped code, kept).
    const rw::math::vpu::Matrix44Affine deckTransform = mPhysical->GetSkateboard()->GetSkateboardBody()->GetPosition(SkateboardBody::DECK);

    // The local pose: each bone relative to its parent (a root keeps its pose).
    for (SkeletonData::PartIndex part = SkeletonData::LAST_PART_INDEX; part != SkeletonData::INVALID_PART_INDEX; --part)
    {
        const SkeletonData::PartIndex parentPart = mSkeletonData.GetParentPartIndex(part);
        if (parentPart != SkeletonData::INVALID_PART_INDEX)
        {
            const rw::math::vpu::Matrix44Affine parentInverse = rw::math::vpu::Inverse(mAnimOutPhysIn->poseBuffer[mSkeletonData.GetBoneId(parentPart)]);
            mAnimOutPhysIn->localPoseBuffer[mSkeletonData.GetBoneId(part)] = rw::math::vpu::Mult(mAnimOutPhysIn->poseBuffer[mSkeletonData.GetBoneId(part)], parentInverse);
        }
        else
        {
            mAnimOutPhysIn->localPoseBuffer[mSkeletonData.GetBoneId(part)] = mAnimOutPhysIn->poseBuffer[mSkeletonData.GetBoneId(part)];
        }
    }

    // The physical wheels relative to their trucks; their spin about the axle.
    const rw::math::vpu::Matrix44Affine frontTruckInverse = rw::math::vpu::Inverse(mPhysical->GetSkateboard()->GetSkateboardBody()->GetPartTransform(SkateboardBody::TRUCK_FRONT));
    const rw::math::vpu::Matrix44Affine backTruckInverse = rw::math::vpu::Inverse(mPhysical->GetSkateboard()->GetSkateboardBody()->GetPartTransform(SkateboardBody::TRUCK_BACK));

    const rw::math::vpu::Matrix44Affine wheel1 = mPhysical->GetSkateboard()->GetSkateboardBody()->GetPartTransform(SkateboardBody::WHEEL1);
    const rw::math::vpu::Matrix44Affine wheel2 = mPhysical->GetSkateboard()->GetSkateboardBody()->GetPartTransform(SkateboardBody::WHEEL2);
    const rw::math::vpu::Matrix44Affine wheel3 = mPhysical->GetSkateboard()->GetSkateboardBody()->GetPartTransform(SkateboardBody::WHEEL3);
    const rw::math::vpu::Matrix44Affine wheel4 = mPhysical->GetSkateboard()->GetSkateboardBody()->GetPartTransform(SkateboardBody::WHEEL4);

    rw::math::vpu::Matrix44Affine wheelFrontLeft = rw::math::vpu::Mult(wheel1, frontTruckInverse);
    rw::math::vpu::Matrix44Affine wheelFrontRight = rw::math::vpu::Mult(wheel2, frontTruckInverse);
    rw::math::vpu::Matrix44Affine wheelBackLeft = rw::math::vpu::Mult(wheel3, backTruckInverse);
    rw::math::vpu::Matrix44Affine wheelBackRight = rw::math::vpu::Mult(wheel4, backTruckInverse);

    const rw::math::vpu::Vector3 wheelFrontLeftUp = wheelFrontLeft.GetY();
    const rw::math::vpu::Vector3 wheelFrontRightUp = wheelFrontRight.GetY();
    const rw::math::vpu::Vector3 wheelBackLeftUp = wheelBackLeft.GetY();
    const rw::math::vpu::Vector3 wheelBackRightUp = wheelBackRight.GetY();

    wheelFrontLeft = rw::math::vpu::Matrix44AffineFromXRotationAngle(-Math::AngleBetweenVectors(wheelFrontLeftUp, rw::math::vpu::GetVector3_YAxis(), rw::math::vpu::GetVector3_ZAxis()));
    wheelFrontRight = rw::math::vpu::Matrix44AffineFromXRotationAngle(-Math::AngleBetweenVectors(wheelFrontRightUp, rw::math::vpu::GetVector3_YAxis(), rw::math::vpu::GetVector3_ZAxis()));
    wheelBackLeft = rw::math::vpu::Matrix44AffineFromXRotationAngle(-Math::AngleBetweenVectors(wheelBackLeftUp, rw::math::vpu::GetVector3_YAxis(), rw::math::vpu::GetVector3_ZAxis()));
    wheelBackRight = rw::math::vpu::Matrix44AffineFromXRotationAngle(-Math::AngleBetweenVectors(wheelBackRightUp, rw::math::vpu::GetVector3_YAxis(), rw::math::vpu::GetVector3_ZAxis()));

    // The trucks' tilt: the angle of each axle (deck space) about its truck.
    const rw::math::vpu::Vector3 xAxis = rw::math::vpu::GetVector3_XAxis();
    const rw::math::vpu::Vector3 negXAxis = -rw::math::vpu::GetVector3_XAxis();
    const rw::math::vpu::Vector3 backTruckSide = mPhysical->GetSkateboard()->GetSkateboardBody()->GetTruckDeckTransformBack().GetX();
    const rw::math::vpu::Vector3 frontTruckSide = mPhysical->GetSkateboard()->GetSkateboardBody()->GetTruckDeckTransformFront().GetX();
    rw::math::vpu::Vector3 backAxle;
    rw::math::vpu::Vector3 frontAxle;
    if (mUsePhysicsTruckTilt)
    {
        const rw::math::vpu::Matrix44Affine deckInverse = rw::math::vpu::Inverse(mAnimAttribs.Use_Physics() ? mSkeletonState.GetPartTransform(SkeletonData::PART_SKATEBOARD_ROOT) : rw::math::vpu::Mult(mAnimVolumesPoseBuffer[SkeletonData::PART_SKATEBOARD_ROOT], mAnimToWorldTransform));

        // A degenerate axle falls back to the other truck's axis (shipped code, kept).
        frontAxle = rw::math::vpu::TransformVector(Math::NormalizeSafe(wheel1.GetW() - wheel2.GetW()), deckInverse);
        if (rw::math::vpu::MagnitudeSquared(frontAxle) < 0.5f)
        {
#line 3075
            XCORE_ASSERT(0);
            frontAxle = mPhysical->GetSkateboard()->GetSkateboardBody()->GetTruckDeckTransformBack().GetZ();
        }

        backAxle = rw::math::vpu::TransformVector(Math::NormalizeSafe(wheel4.GetW() - wheel3.GetW()), deckInverse);
        if (rw::math::vpu::MagnitudeSquared(backAxle) < 0.5f)
        {
#line 3084
            XCORE_ASSERT(0);
            backAxle = -mPhysical->GetSkateboard()->GetSkateboardBody()->GetTruckDeckTransformFront().GetZ();
        }
    }
    else
    {
        backAxle = -mPhysical->GetSkateboard()->GetSkateboardBody()->GetTruckDeckTransformFront().GetZ();
        frontAxle = mPhysical->GetSkateboard()->GetSkateboardBody()->GetTruckDeckTransformBack().GetZ();
    }

    const Math::Angle backTilt(Math::AngleBetweenVectors(backAxle, negXAxis, backTruckSide));
    const Math::Angle frontTilt(Math::AngleBetweenVectors(frontAxle, xAxis, frontTruckSide));

    const Attrib::Gen::physics_skeleton &skeletonAttribs = *TheGlobalAttributeCollection::Get().physics_skeleton_default;
    const float maxTilt = skeletonAttribs.TruckTiltMaxAngle();
    const float backTiltAngle = rw::math::Clamp(backTilt.Radians() * skeletonAttribs.TruckTiltScalar(), -maxTilt, maxTilt);
    const float frontTiltAngle = rw::math::Clamp(-(frontTilt.Radians() * skeletonAttribs.TruckTiltScalar()), -maxTilt, maxTilt);
    const rw::math::vpu::Matrix44Affine backTruckRotation = rw::math::vpu::Matrix44AffineFromXRotationAngle(rw::math::vpu::VecFloat(backTiltAngle));
    const rw::math::vpu::Matrix44Affine frontTruckRotation = rw::math::vpu::Matrix44AffineFromXRotationAngle(rw::math::vpu::VecFloat(frontTiltAngle));

    if (TheGlobalAttributeCollection::Get().physics_skeleton_default->TruckDisplacementEnable())
    {
        // The trucks also move up by their wheels' compression.
        float frontCompression = mPhysical->GetSkateboard()->GetSkateboardBody()->GetAverageFrontWheelCompression();
        float backCompression = mPhysical->GetSkateboard()->GetSkateboardBody()->GetAverageBackWheelCompression();
        const float maxCompression = TheGlobalAttributeCollection::Get().physics_skeleton_default->TruckDisplacementMax();
        if (frontCompression < 0.001f)
        {
            frontCompression = 0.0f;
        }
        if (backCompression < 0.001f)
        {
            backCompression = 0.0f;
        }

        mAnimOutPhysIn->localPoseBuffer[mTruckFrontIdx] = rw::math::vpu::Mult(rw::math::vpu::Mult(frontTruckRotation, mAnimOutPhysIn->localPoseBuffer[mTruckFrontIdx]), rw::math::vpu::Matrix44AffineFromTranslation(rw::math::vpu::Vector3(0.0f, rw::math::Min(frontCompression, maxCompression), 0.0f)));
        mAnimOutPhysIn->localPoseBuffer[mTruckBackIdx] = rw::math::vpu::Mult(rw::math::vpu::Mult(backTruckRotation, mAnimOutPhysIn->localPoseBuffer[mTruckBackIdx]), rw::math::vpu::Matrix44AffineFromTranslation(rw::math::vpu::Vector3(0.0f, rw::math::Min(backCompression, maxCompression), 0.0f)));
    }
    else
    {
        mAnimOutPhysIn->localPoseBuffer[mTruckFrontIdx] = rw::math::vpu::Mult(frontTruckRotation, mAnimOutPhysIn->localPoseBuffer[mTruckFrontIdx]);
        mAnimOutPhysIn->localPoseBuffer[mTruckBackIdx] = rw::math::vpu::Mult(backTruckRotation, mAnimOutPhysIn->localPoseBuffer[mTruckBackIdx]);
    }

    mAnimOutPhysIn->localPoseBuffer[mWheelFrontLeftIdx] = rw::math::vpu::Mult(wheelFrontLeft, mAnimOutPhysIn->localPoseBuffer[mWheelFrontLeftIdx]);
    mAnimOutPhysIn->localPoseBuffer[mWheelFrontRightIdx] = rw::math::vpu::Mult(wheelFrontRight, mAnimOutPhysIn->localPoseBuffer[mWheelFrontRightIdx]);
    mAnimOutPhysIn->localPoseBuffer[mWheelBackLeftIdx] = rw::math::vpu::Mult(wheelBackLeft, mAnimOutPhysIn->localPoseBuffer[mWheelBackLeftIdx]);
    mAnimOutPhysIn->localPoseBuffer[mWheelBackRightIdx] = rw::math::vpu::Mult(wheelBackRight, mAnimOutPhysIn->localPoseBuffer[mWheelBackRightIdx]);
}

#line 3179
static cVarBoolRef kShowAnimationSkeleton("Animation", "kShowAnimationSkeleton", "Show Animation Skeleton", false, NULL);
static cVarBoolRef kShowCollisionSkeleton("Animation", "kShowCollisionSkeleton", "Show Collision Skeleton", false, NULL);

/**
  \brief Draws the skeleton's debug display, as the animation attributes and console variables ask:
         foot prints, collision volumes, the two hooks, the centre of mass, the animation skeleton
         (coloured by each part's translation error, the IK blend values and the IK targets) and the
         physics skeleton (joint positions and the line to each parent's joint).
*/
// 0x82DAA620
#line 3181
void Skeleton::UpdateDebugDisplay()
{
    Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    if (mAnimAttribs.ShowFootPrints())
    {
        DebugDrawFootPrints();
    }

    if (mAnimAttribs.ShowCollisionVolumes() || kShowCollisionSkeleton)
    {
        mSkeletonBody->UpdateRenderObjects();
    }

    if (mAnimAttribs.ShowHooks())
    {
        const rw::math::vpu::Vector3 size(0.05f, 0.05f, 0.05f);
        overlay.DrawBox(mSkeletonDrives->HookGetHipsTransform(), size, xcore::tRGBA(0.5f, 0.0f, 0.0f, 1.0f), xcore::tRGBA::kRed, 2);
        overlay.DrawBox(mSkeletonDrives->HookGetSkateboardTransform(), size, xcore::tRGBA(0.5f, 0.0f, 0.0f, 1.0f), xcore::tRGBA::kRed, 2);
    }

    if (kDrawCentreOfMass || mAnimAttribs.ShowCentreOfMass())
    {
        // The centre of mass, its trail, a plumb line below it and the skateboard's trail.
        overlay.DrawSphere(mCentreOfMass, 0.01f, xcore::tRGBA::kTransparent, xcore::tRGBA(0.4f, 0.5f, 0.9f, 1.0f), 1);
        overlay.DrawSphere(mCentreOfMass, 0.005f, xcore::tRGBA::kTransparent, xcore::tRGBA::kRed, 120);
        overlay.DrawLine3D(mCentreOfMass, mCentreOfMassPrev, 20, xcore::tRGBA(1.0f, 0.6f, 0.0f, 1.0f), 180);
        overlay.DrawLine3D(mCentreOfMass, mCentreOfMass + rw::math::vpu::Vector3(0.0f, -2.0f, 0.0f), 20, xcore::tRGBA(1.0f, 0.6f, 0.0f, 1.0f), 1);
        overlay.DrawLine3D(mSkateboardMtx.GetW(), mSkateboardPosLast, 20, xcore::tRGBA(0.4f, 0.5f, 0.9f, 1.0f), 180);
    }

    if (mAnimAttribs.ShowAnimationSkeleton() || kShowAnimationSkeleton)
    {
        if (mPhysicsSkeletonAttribs.FeetIKDisplayBlendValues())
        {
            for (int i = 0; i < NUM_IK_PARTS; ++i)
            {
                TheDebugOverlay::Get().DrawText2D(600, 600 + i * 20, xcore::tRGBA::kRed, false, "(%d) on=%d blend=%f", i, mIKEnabled[i], mIKBlendValue[i]);
            }
        }

        // Each animated bone, with a line to its parent coloured by the part's translation error
        // (green: none; magenta: 2.5 cm and more).
        for (SkeletonData::PartIndex part = SkeletonData::FIRST_PART_INDEX; part != SkeletonData::NUM_PART_INDEX; ++part)
        {
            if (mSkeletonData.GetParentPartIndex(part) != SkeletonData::INVALID_PART_INDEX)
            {
                const float error = rw::math::vpu::Magnitude(mSkeletonState.GetTranslationError(part)) * 40.0f;
                const float errorColour = rw::math::Clamp(error, 0.0f, 1.0f);
                const xcore::tRGBA lineColour(errorColour, 0.5f, errorColour, 1.0f);
                const xcore::tRGBA boneColour(0.5f, 0.5f, 0.5f, 1.0f);
                const rw::math::vpu::Matrix44Affine boneWorld = rw::math::vpu::Mult(mAnimPoseBuffer[part], mAnimToWorldTransform);
                const rw::math::vpu::Matrix44Affine boneParentWorld = rw::math::vpu::Mult(mAnimPoseBuffer[mSkeletonData.GetParentPartIndex(part)], mAnimToWorldTransform);
                overlay.DrawLine3D(boneWorld.GetW(), boneParentWorld.GetW(), 3, lineColour, 1);
                overlay.DrawSphere(boneWorld.GetW(), 0.012f, boneColour, boneColour, 1);
            }
        }

        // The IK targets.
        overlay.DrawBox(rw::math::vpu::Mult(mLeftFootR, mAnimToWorldTransform), rw::math::vpu::Vector3(0.02f, 0.02f, 0.02f), xcore::tRGBA::kRed, xcore::tRGBA::kRed, 1);
        overlay.DrawBox(rw::math::vpu::Mult(mRightFootR, mAnimToWorldTransform), rw::math::vpu::Vector3(0.02f, 0.02f, 0.02f), xcore::tRGBA::kRed, xcore::tRGBA::kRed, 1);
        overlay.DrawBox(rw::math::vpu::Mult(mLeftHandR, mAnimToWorldTransform), rw::math::vpu::Vector3(0.02f, 0.02f, 0.02f), xcore::tRGBA::kRed, xcore::tRGBA::kRed, 1);
        overlay.DrawBox(rw::math::vpu::Mult(mRightHandR, mAnimToWorldTransform), rw::math::vpu::Vector3(0.02f, 0.02f, 0.02f), xcore::tRGBA::kRed, xcore::tRGBA::kRed, 1);
    }

    if (mAnimAttribs.ShowPhysicsSkeleton())
    {
        // Each physics part's joint, with a line to its parent's joint (to the parent's origin, in
        // white, when the parent is a root part).
        for (SkeletonData::PartIndex part = SkeletonData::FIRST_PART_INDEX; part != SkeletonData::NUM_PART_INDEX; ++part)
        {
            if (mSkeletonData.GetParentPartIndex(part) != SkeletonData::INVALID_PART_INDEX)
            {
                rw::math::vpu::Vector3 joint1Pos = mSkeletonBody->GetAssemblyDefinition()->BodySpaceJointFrames(mSkeletonData.GetJointIndex(part)).GetChildPosition();
                const rw::math::vpu::Matrix44Affine mtx = mSkeletonBody->GetPart(part).GetTransform();
                joint1Pos = rw::math::vpu::TransformPoint(joint1Pos, mtx);
                overlay.DrawSphere(joint1Pos, 0.02f, xcore::tRGBA(1.0f, 1.0f, 0.5f, 1.0f), xcore::tRGBA::kTransparent, 1);

                const rw::math::vpu::Matrix44Affine mtxParent = mSkeletonBody->GetPart(mSkeletonData.GetParentPartIndex(part)).GetTransform();
                xcore::tRGBA col(1.0f, 1.0f, 1.0f, 1.0f);
                rw::math::vpu::Vector3 joint2Pos;
                if (mSkeletonData.GetParentPartIndex(mSkeletonData.GetParentPartIndex(part)) != SkeletonData::INVALID_PART_INDEX)
                {
                    joint2Pos = mSkeletonBody->GetAssemblyDefinition()->BodySpaceJointFrames(mSkeletonData.GetJointIndex(mSkeletonData.GetParentPartIndex(part))).GetChildPosition();
                    col = xcore::tRGBA(1.0f, 1.0f, 0.4f, 1.0f);
                    joint2Pos = rw::math::vpu::TransformPoint(joint2Pos, mtxParent);
                }
                else
                {
                    col = xcore::tRGBA::kWhite;
                    joint2Pos = mtxParent.GetW();
                }
                overlay.DrawSphere(joint2Pos, 0.01f, xcore::tRGBA(0.5f, 0.5f, 0.5f, 1.0f), xcore::tRGBA::kTransparent, 1);
                overlay.DrawLine3D(joint1Pos, joint2Pos, 1, col, 1);
            }
        }
    }
}

#line 3311
static cVarBoolRef kEnableIKContactOffset("Physics_Skeleton", "kEnableIKContactOffset", "Enable IK Contact Offset", true, NULL);

/**
  \brief Runs the IK for this frame: which limbs use IK, their initial part transforms, the blend
         values, the blended transforms, the feet's contact offsets (when enabled) and the drive frames.
*/
// 0x82DA8660
#line 3312
void Skeleton::UpdateIK()
{
#line 3318
    IKUpdateStatus();
    IKCalculateInitialPartTransforms();
    IKUpdateBlendValues();

    IKBlendTransforms();
    if (kEnableIKContactOffset)
    {
        IKUpdateContact();
    }
    IKUpdateDriveFrames();
}

/**
  \brief Decides which limbs use IK: the feet always, each hand while it grabs the skateboard. A hand
         switches only once its blend value has reached zero.
*/
// 0x82D8C978
#line 3332
void Skeleton::IKUpdateStatus()
{
#line 3336
    mIKEnabled[IK_BONE_FOOT_LEFT] = mIKEnabled[IK_BONE_FOOT_RIGHT] = true;
    for (int i = IK_BONE_HAND_LEFT; i <= IK_BONE_HAND_RIGHT; ++i)
    {
        bool grabbing = (i == IK_BONE_HAND_LEFT && mProcessedPhysIn->mIsLeftGrabbing) || (i == IK_BONE_HAND_RIGHT && mProcessedPhysIn->mIsRightGrabbing);

        if (grabbing != mIKEnabled[i])
        {
            if (mIKBlendValue[i] == 0.0f)
            {
                mIKBlendValue[i] = 0.0f;
                mIKEnabled[i] = grabbing;
            }
        }
    }
}

/**
  \brief Turns the IK on.
*/
// 0x82D8CA40
#line 3352
void Skeleton::EnableIK()
{
    mDoIK = true;
}

/**
  \brief Turns the IK off: every limb disabled, every blend value zero.
*/
// 0x82D8CA50
#line 3359
void Skeleton::DisableIK()
{
    for (int i = 0; i < NUM_IK_PARTS; ++i)
    {
        mIKEnabled[i] = false;
        mIKBlendValue[i] = 0.0f;
    }

    mDoIK = false;
}

/**
  \brief Resets the IK state: blend values, enabled flags and contacts cleared, the IK transforms
         set to identity, positions and contact offsets to zero.
*/
// 0x82D99630
#line 3369
void Skeleton::ResetIK()
{
    for (unsigned int i = 0; i < NUM_IK_PARTS; ++i)
    {
        mIKBlendValue[i] = 0.0f;
        mIKEnabled[i] = false;
        mIKContactPosition[i] = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
        mIKContactValid[i] = WAITING;
    }

#line 3380
    eastl::fill(mIKParentToWorld, mIKParentToWorld + NUM_IK_PARTS, rw::math::vpu::GetMatrix44Affine_Identity());
    eastl::fill(mIKParentToDeck, mIKParentToDeck + NUM_IK_PARTS, rw::math::vpu::GetMatrix44Affine_Identity());
    eastl::fill(mIKPartToWorld, mIKPartToWorld + NUM_IK_PARTS, rw::math::vpu::GetMatrix44Affine_Identity());
    eastl::fill(mIKPartToDeck, mIKPartToDeck + NUM_IK_PARTS, rw::math::vpu::GetMatrix44Affine_Identity());
    eastl::fill(mIKPartPos, mIKPartPos + NUM_IK_PARTS, rw::math::vpu::GetVector3_Zero());
    eastl::fill(mIKContactTargetOffset, mIKContactTargetOffset + NUM_IK_PARTS, 0.0f);
    eastl::fill(mIKContactOffset, mIKContactOffset + NUM_IK_PARTS, 0.0f);
}

/**
  \brief Takes the starting transforms of each enabled IK limb from the animation: the part in world
         space, its IK target in deck space (and whether that target lies in the IK deck box), and its
         parent part in world and deck space.
*/
// 0x82D99870
#line 3391
void Skeleton::IKCalculateInitialPartTransforms()
{
    const rw::math::vpu::Matrix44Affine invBoardTransform = rw::math::vpu::Inverse(GetPrecalculatedVolumeMtx(SkeletonData::PART_SKATEBOARD_ROOT));

    // The deck's world transform is computed but never used (shipped code, kept).
#line 3396
    const rw::math::vpu::Matrix44Affine skateRootTransform = rw::math::vpu::Mult(GetPrecalculatedVolumeMtx(SkeletonData::PART_SKATEBOARD_ROOT), mAnimToWorldTransform);

    const rw::math::vpu::Vector3 BBoxHalfSize = TheGlobalAttributeCollection::Get().physics_feetiK_postphysicsik->IKBoneOnDeckBBox();

    const AABBoxTemplate<rw::math::vpu::Matrix44Affine, rw::math::vpu::Vector3, rw::collision::AABBoxMemoryDumpPolicy> deckBox(-BBoxHalfSize, BBoxHalfSize);

    if (kDrawFeetOnDeckIK)
    {
        PhysicsUtility::DebugDrawVector("bbox : ", BBoxHalfSize, 300, 480, 1);
    }

#line 3408
    for (int i = 0; i < NUM_IK_PARTS; ++i)
    {
        mIKPartOnDeck[i] = false;

        if (mIKEnabled[i])
        {
            const rw::math::vpu::Matrix44Affine animToeTransform = GetPrecalculatedVolumeMtx(mIKPartIdx[i]);

            mIKPartToWorld[i] = rw::math::vpu::Mult(animToeTransform, mAnimToWorldTransform);

            // The IK target in deck space, and whether it lies in the deck box.
            mIKPartToDeck[i] = rw::math::vpu::Mult(mIKTargetTransform[i], invBoardTransform);
            mIKPartPos[i] = mIKPartToDeck[i].GetW();

            mIKPartOnDeck[i] = deckBox.Contains(mIKPartPos[i]);

#line 3428
            if (kDrawFeetOnDeckIK)
            {
                PhysicsUtility::DebugDrawVector("ikpos: ", mIKPartPos[i], 300, 500 + i * 12, 1);

                if (mIKPartOnDeck[i])
                {
                    TheDebugOverlay::Get().DrawText2D(250, 500 + i * 12, xcore::tRGBA::kGreen, true, "ON");
                }
                else
                {
                    TheDebugOverlay::Get().DrawText2D(250, 500 + i * 12, xcore::tRGBA::kRed, true, "OFF");
                }
            }

#line 3443
            if (mIKPartParentIdx[i] != SkeletonData::INVALID_PART_INDEX)
            {
                // The parent relative to the part, carried along with it.
                const rw::math::vpu::Matrix44Affine parentToPart = rw::math::vpu::Mult(mAnimVolumesPoseBuffer[mIKPartParentIdx[i]], rw::math::vpu::Inverse(animToeTransform));

                mIKParentToDeck[i] = rw::math::vpu::Mult(parentToPart, mIKPartToDeck[i]);
                mIKParentToWorld[i] = rw::math::vpu::Mult(parentToPart, mIKPartToWorld[i]);
            }
        }
    }
}

/**
  \brief Moves each enabled limb's IK blend value towards its target, by at most FeetIKMaxBlendDelta
         a frame: the feet blend fully in except during a Christ air; a hand blends in while its IK
         target lies over the deck box padded by IKOnPadding, and out across IKOffPadding beyond it.
*/
// 0x82D90B80
#line 3462
void Skeleton::IKUpdateBlendValues()
{
    // The deck box (half sizes) and the boxes where the hand IK is fully on, and where it ends.
    const rw::math::vpu::Vector3 deckBox(mDeckBoxHalfWidth, 0.0f, mDeckTotalHalfLength);
    const rw::math::vpu::Vector3 offPadding = mPhysicsSkeletonAttribs.IKOffPadding();
    const rw::math::vpu::Vector3 onBox = deckBox + mPhysicsSkeletonAttribs.IKOnPadding();
    const rw::math::vpu::Vector3 offBox = onBox + offPadding;
    const float maxDelta = mPhysicsSkeletonAttribs.FeetIKMaxBlendDelta();

#line 3470
    for (unsigned int i = 0; i < NUM_IK_PARTS; ++i)
    {
        if (mIKEnabled[i])
        {
            if (i == IK_BONE_FOOT_LEFT || i == IK_BONE_FOOT_RIGHT)
            {
                // The feet.
                const float target = mProcessedPhysIn->mIsDoingChristAir ? 0.0f : 1.0f;
                mIKBlendValue[i] += rw::math::Clamp(target - mIKBlendValue[i], -maxDelta, maxDelta);
            }
            else
            {
                // The hands: the IK target's distance from the deck's centre lines.
#line 3483
                const float distX = rw::math::vpu::Abs(mIKPartPos[i].GetX());
                const float distY = rw::math::vpu::Abs(mIKPartPos[i].GetY());
                const float distZ = rw::math::vpu::Abs(mIKPartPos[i].GetZ());

#line 3491
                if (mIKBlendValue[i] > 0.0f || (distX < static_cast<float>(offBox.GetX()) && distY < static_cast<float>(offBox.GetY()) && distZ < static_cast<float>(offBox.GetZ())))
                {
                    // Fully on inside the on box, fading to zero across the off padding.
                    float target = 1.0f;
                    if (distX > static_cast<float>(onBox.GetX()))
                    {
                        target = 1.0f - (distX - static_cast<float>(onBox.GetX())) / static_cast<float>(offPadding.GetX());
                    }
#line 3504
                    if (distZ > static_cast<float>(onBox.GetZ()))
                    {
                        target = rw::math::Min(target, 1.0f - (distZ - static_cast<float>(onBox.GetZ())) / static_cast<float>(offPadding.GetZ()));
                    }
#line 3510
                    if (distY > static_cast<float>(onBox.GetY()))
                    {
                        target = rw::math::Min(1.0f - (distY - static_cast<float>(onBox.GetY())) / static_cast<float>(offPadding.GetY()), target);
                    }
#line 3516
                    target = rw::math::Clamp(target, 0.0f, 1.0f);

#line 3520
                    mIKBlendValue[i] += rw::math::Clamp(target - mIKBlendValue[i], -maxDelta, maxDelta);
                }
            }
        }
    }
}

/**
  \brief Keeps each blended-in foot's IK target above the deck: at least FeetRelativeHeightOnDeck over
         it, higher over the kicked-up ends (by the end slope); the parent part is raised as much.
*/
// 0x82D99FC8
#line 3537
void Skeleton::IKUpdateFeet()
{
    for (unsigned int i = IK_BONE_FOOT_LEFT; i <= IK_BONE_FOOT_RIGHT; ++i)
    {
        if (mIKEnabled[i] && mIKBlendValue[i] > 0.0f)
        {
#line 3546
            const float footY = mIKPartPos[i].GetY();
            const float distZ = rw::math::vpu::Abs(mIKPartPos[i].GetZ());
            const Attrib::Gen::animation *animAttribs = TheGlobalAttributeCollection::Get().animation_default;

            float footHeight = animAttribs->FeetRelativeHeightOnDeck();
            if (distZ > mDeckBoxHalfLength)
            {
                footHeight = rw::math::Min(mDeckTotalHalfLength - mDeckBoxHalfLength, distZ - mDeckBoxHalfLength) * mDeckEndSlope + animAttribs->FeetRelativeHeightOnDeck();
            }

#line 3553
            const float lift = (footHeight > footY) ? footHeight - footY : 0.0f;
            mIKPartToDeck[i].GetW().SetY(footY + lift);
            XCORE_ASSERT(mIKPartParentIdx[i] != SkeletonData::INVALID_PART_INDEX);
            mIKParentToDeck[i].GetW().Y() += lift;
        }
    }
}

/**
  \brief Blends each limb's part (and its parent) from its animated world transform towards its IK
         target by the limb's blend value: the targets, kept in deck space, are taken to world space
         by the physics deck's orientation at the animated deck's position; positions are blended
         linearly, orientations by a spherical blend of the orthonormalized transforms.
*/
// 0x82DA3750
#line 3569
void Skeleton::IKBlendTransforms()
{
    // The physics deck's orientation at the animated deck's position.
    const rw::math::vpu::Matrix44Affine skateRootTransform = GetPrecalculatedVolumeMtx(SkeletonData::PART_SKATEBOARD_ROOT);

    rw::math::vpu::Matrix44Affine skateboardMtx = mPhysicsSkateboardMtx;
    rw::math::vpu::VecFloat angle;
    skateboardMtx.SetW(rw::math::vpu::Mult(skateRootTransform, mAnimToWorldTransform).GetW());

#line 3577
    for (unsigned int i = 0; i < NUM_IK_PARTS; ++i)
    {
        if (mIKEnabled[i])
        {
            if (mIKBlendValue[i] > 0.0f)
            {
#line 3583
                rw::math::vpu::Matrix44Affine newToeWorld = rw::math::vpu::Mult(mIKPartToDeck[i], skateboardMtx);
                const rw::math::vpu::Vector3 pos = newToeWorld.GetW() * mIKBlendValue[i] + mIKPartToWorld[i].GetW() * (1.0f - mIKBlendValue[i]);
                rw::math::vpu::Matrix44Affine toeWorld = rw::math::vpu::OrthoNormalize(mIKPartToWorld[i]);
                newToeWorld = rw::math::vpu::OrthoNormalize(newToeWorld);
                toeWorld = rw::math::vpu::SLerp(toeWorld, newToeWorld, rw::math::vpu::VecFloat(mIKBlendValue[i]), angle);
                toeWorld.SetW(pos);
                mIKPartToWorld[i] = toeWorld;

                if (mIKPartParentIdx[i] != SkeletonData::INVALID_PART_INDEX)
                {
#line 3593
                    rw::math::vpu::Matrix44Affine newFootWorld = rw::math::vpu::Mult(mIKParentToDeck[i], skateboardMtx);
                    const rw::math::vpu::Vector3 parentPos = newFootWorld.GetW() * mIKBlendValue[i] + mIKParentToWorld[i].GetW() * (1.0f - mIKBlendValue[i]);
                    rw::math::vpu::Matrix44Affine footWorld = rw::math::vpu::OrthoNormalize(mIKParentToWorld[i]);
                    newFootWorld = rw::math::vpu::OrthoNormalize(newFootWorld);
                    footWorld = rw::math::vpu::SLerp(footWorld, newFootWorld, rw::math::vpu::VecFloat(mIKBlendValue[i]), angle);
                    footWorld.SetW(parentPos);
                    mIKParentToWorld[i] = footWorld;
                }
            }
        }
    }
}

#line 3606
static cVarBoolRef kDrawIKContactDebug("Physics_Skeleton", "kDrawIKContactDebug", "Draw Feet IK Contact Offset Debug", false, NULL);
static cVarFloatRef kMaxIKContactOffset("Physics_Skeleton", "kMaxIKContactOffset", "Max IK Contact Offset", 0.3f, 0.0, 1.0, NULL);

/**
  \brief Updates the feet's contact offsets: a foot on the contact bone eases its offset towards the
         height of the deck contact its line test found (keeping it out of the deck), and stops the
         animation pushing or braking when it finds no contact or stays too far above it; the other
         feet ease their offsets back to zero. Then starts the next line test of each contact foot.
*/
// 0x82DA3CB0
#line 3608
void Skeleton::IKUpdateContact()
{
#line 3612
    const bool animInContact = mProcessedPhysIn->mIsPhysicallyPushing || mProcessedPhysIn->mIsFootBraking;

    mTellAnimDontPushOrBrake = false;
    for (int i = IK_BONE_FOOT_LEFT; i <= IK_BONE_FOOT_RIGHT; ++i)
    {
        if (!mIKEnabled[i] || mProcessedPhysIn->mContactBoneID != mIKBoneIds[i])
        {
            // Not the contact foot: no line test, the offset eases back to zero.
#line 3621
            mIKContactValid[i] = WAITING;
            IKBlendContactOffset(i, 0.0f);
            IKAddInContactOffset(i);
        }
        else
        {
#line 3626
            switch (mIKContactValid[i])
            {
            case WAITING:
                // No line test result yet: keep easing towards the last target.
#line 3631
                IKBlendContactOffset(i, mIKContactTargetOffset[i]);
                IKAddInContactOffset(i);
                if (kDrawIKContactDebug)
                {
                    TheDebugOverlay::Get().DrawText2D(500, 320, xcore::tRGBA::kRed, true, "Waiting For Contact");
                }
                break;

            case NOT_VALID:
#line 3640
                IKBlendContactOffset(i, mIKContactTargetOffset[i]);
                IKAddInContactOffset(i);
                if (animInContact)
                {
                    // Nothing under the foot to push or brake on.
                    mTellAnimDontPushOrBrake = true;
                    mSkateboardDontPush = true;
                }
#line 3648
                if (kDrawIKContactDebug)
                {
                    TheDebugOverlay::Get().DrawText2D(500, 320, xcore::tRGBA::kRed, true, "No Contact");
                    if (animInContact)
                    {
                        TheDebugOverlay::Get().DrawText2D(500, 340, xcore::tRGBA::kRed, true, "Aborting Push because no contact was found");
                    }
                }
                break;

            case VALID:
            {
                // The contact's height in deck space, above the foot's rest height.
#line 3661
                const float contactOffset = rw::math::vpu::TransformPoint(mIKContactPosition[i], mInverseSkateboardMtx).GetY() + 0.0825f;
                if (kDrawIKContactDebug)
                {
                    TheDebugOverlay::Get().DrawText2D(500, 320, xcore::tRGBA::kRed, true, "Valid Contact: %f", contactOffset);
                }
#line 3666
                if (contactOffset > kMaxIKContactOffset)
                {
                    // Too far to reach: keep the last target.
                    IKBlendContactOffset(i, mIKContactTargetOffset[i]);
                    IKAddInContactOffset(i);
#line 3671
                    if (animInContact || static_cast<rw::math::vpu::VecFloat>(mSkeletonBody->GetCollisionInfo().GetMostVerticalToeContactNormal().GetY()) > kToeContactThreshold)
                    {
                        mTellAnimDontPushOrBrake = true;
                        mSkateboardDontPush = true;
                    }
                }
                else
                {
#line 3679
                    const bool leavingPushOrBrake = mProcessedPhysIn->mIsLeavingPush || mProcessedPhysIn->mIsLeavingBrake;

                    if (!leavingPushOrBrake)
                    {
                        IKBlendContactOffset(i, contactOffset);
                    }
                    else
                    {
                        IKBlendContactOffset(i, 0.0f);
                    }

                    const float distToContact = IKGetDistToContact(i);
                    IKForceOffsetForPenetration(i, distToContact);
                    IKAddInContactOffset(i);

                    // A push or brake with the foot still well above the contact is aborted.
#line 3692
                    if (animInContact && distToContact > 0.03f && mIKContactOffset[i] < -0.01f)
                    {
                        mTellAnimDontPushOrBrake = true;
                        mSkateboardDontPush = true;
#line 3698
                        if (kDrawIKContactDebug)
                        {
                            TheDebugOverlay::Get().DrawText2D(500, 340, xcore::tRGBA::kRed, true, "Aborting Push because foot not close enough to ground: %f (%f)", distToContact, 0.03f);
                        }
                    }
                }
                break;
            }
            }

#line 3706
            mIKContactValid[i] = WAITING;
            IKContactLineTest(i);
        }

#line 3710
        if (kDrawIKContactDebug)
        {
            TheDebugOverlay::Get().DrawText2D(600, 400 + i * 20, xcore::tRGBA::kWhite, false, "%d offset: %f (%f)", i, mIKContactOffset[i], mIKContactTargetOffset[i]);
        }
    }
}

/**
  \brief Sets a foot's contact target offset (clamped to +-0.1) and moves its contact offset towards
         it by at most 0.015.
  \param ikBone     The foot.
  \param newTarget  The new target offset.
*/
// 0x82D8CA98
#line 3720
void Skeleton::IKBlendContactOffset(int ikBone, float newTarget)
{
#line 3724
    mIKContactTargetOffset[ikBone] = rw::math::Clamp(newTarget, -0.1f, 0.1f);
    mIKContactOffset[ikBone] += rw::math::Clamp(mIKContactTargetOffset[ikBone] - mIKContactOffset[ikBone], -0.015f, 0.015f);
}

/**
  \brief Raises a limb's part and its parent (world space) by the limb's contact offset along the
         skateboard's up axis, drawing the offsets and the contact when kDrawIKContactDebug is on.
  \param ikBone  The limb.
*/
// 0x82D9A1E0
#line 3729
void Skeleton::IKAddInContactOffset(int ikBone)
{
    if (kDrawIKContactDebug)
    {
        TheDebugOverlay::Get().DrawSphere(mIKPartToWorld[ikBone].GetW(), 0.015f, xcore::tRGBA::kWhite, xcore::tRGBA::kWhite, 1);

#line 3736
        TheDebugOverlay::Get().DrawSphere(mIKPartToWorld[ikBone].GetW() + rw::math::vpu::TransformVector(rw::math::vpu::Vector3(0.0f, mIKContactOffset[ikBone], 0.0f), mSkateboardMtx), 0.015f, xcore::tRGBA::kBlack, xcore::tRGBA::kBlack, 1);

#line 3739
        TheDebugOverlay::Get().DrawSphere(mIKPartToWorld[ikBone].GetW() + rw::math::vpu::TransformVector(rw::math::vpu::Vector3(0.0f, mIKContactTargetOffset[ikBone], 0.0f), mSkateboardMtx), 0.015f, xcore::tRGBA::kRed, xcore::tRGBA::kRed, 1);

        if (mIKContactValid[ikBone] == VALID)
        {
            TheDebugOverlay::Get().DrawSphere(mIKContactPosition[ikBone], 0.015f, xcore::tRGBA::kGreen, xcore::tRGBA::kGreen, 1);
        }
    }

#line 3745
    const rw::math::vpu::Vector3 offset = rw::math::vpu::TransformVector(rw::math::vpu::Vector3(0.0f, mIKContactOffset[ikBone], 0.0f), mSkateboardMtx);
    mIKPartToWorld[ikBone].GetW() += offset;
    mIKParentToWorld[ikBone].GetW() += offset;
}

/**
  \brief How far a foot (with its contact offset, less 0.025 for the sole) is above its valid
         contact, in deck space.
  \param ikBone  The foot; its contact must be VALID.
  \return        The height above the contact (negative: in it).
*/
// 0x82D90E88
#line 3750
float Skeleton::IKGetDistToContact(int ikBone)
{
    XCORE_ASSERT(mIKContactValid[ikBone] == VALID);

#line 3762
    const rw::math::vpu::Vector3 footPos = mIKPartToWorld[ikBone].GetW() + rw::math::vpu::TransformVector(rw::math::vpu::Vector3(0.0f, mIKContactOffset[ikBone], 0.0f), mSkateboardMtx);
    const float footHeight = rw::math::vpu::TransformPoint(footPos, mInverseSkateboardMtx).GetY() - 0.025f;
    const float contactHeight = rw::math::vpu::TransformPoint(mIKContactPosition[ikBone], mInverseSkateboardMtx).GetY();

    return footHeight - contactHeight;
}

#line 3769
static cVarFloatRef kMaxIKContactPenetrationOffset("Physics_Skeleton", "kMaxIKContactPenetrationOffset", "Max IK Contact Penetration Offset", 0.3f, 0.0, 1.0, NULL);

/**
  \brief Lifts a foot's contact offset out of a shallow penetration of its contact (deeper ones,
         beyond kMaxIKContactPenetrationOffset, are left alone).
  \param ikBone       The foot.
  \param penetration  Its distance to the contact (negative: penetrating).
*/
// 0x82D9A5E8
#line 3770
void Skeleton::IKForceOffsetForPenetration(int ikBone, float penetration)
{
    if (penetration < 0.0f && penetration > -kMaxIKContactPenetrationOffset)
    {
        mIKContactOffset[ikBone] -= penetration;

        if (kDrawIKContactDebug)
        {
            TheDebugOverlay::Get().DrawText2D(500, 340, xcore::tRGBA::kRed, true, "Fixing for penetration");
        }
    }
}

#line 3781
static cVarFloatRef kSidewaysOffset("Physics_Skeleton", "kSidewaysOffset", "Sideways Contact Offset", 0.28f, 0.05f, 0.5, NULL);
static cVarBoolRef kSidewaysOffsetDraw("Physics_Skeleton", "kSidewaysOffsetDraw", "Draw Sideways Contact Offset", false, NULL);

/**
  \brief Line-tests down from a foot for the surface it would stand on: the test point is the foot
         moved onto the board's side axis, kSidewaysOffset out to the foot's side; the line starts
         0.3 above it and is one unit long. Sets the foot's contact position and status.
  \param ikBone  The foot.
*/
// 0x82D9A6E0
#line 3784
void Skeleton::IKContactLineTest(int ikBone)
{
#line 3789
    const rw::math::vpu::Vector3 down = mProcessedPhysIn->mEffectiveTransform.GetY() * -1.0f;
    const rw::math::vpu::Vector3 &side = mProcessedPhysIn->mEffectiveTransform.GetX();
    const float sideSign = (ikBone == IK_BONE_FOOT_LEFT) ? 1.0f : -1.0f;

    // The foot relative to the board, its sideways part replaced by the fixed sideways offset.
#line 3796
    const rw::math::vpu::Vector3 footOffset = mIKPartToWorld[ikBone].GetW() - mProcessedPhysIn->mEffectiveTransform.GetW();
#line 3800
    const rw::math::vpu::Vector3 worldPosBone = footOffset - side * rw::math::vpu::Dot(footOffset, side) + side * (kSidewaysOffset * sideSign) + mProcessedPhysIn->mEffectiveTransform.GetW();

    if (kSidewaysOffsetDraw)
    {
        Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        overlay.DrawSphere(worldPosBone, 0.02f, xcore::tRGBA::kOrange, xcore::tRGBA::kBlack, 30);
    }

#line 3810
    const rw::math::vpu::Vector3 pos1 = worldPosBone - down * 0.3f;
    const rw::math::vpu::Vector3 pos2 = pos1 + down;
    const rw::collision::VolumeLineSegIntersectResult *result = mSkeletonBody->GetIsland()->LineCollisionTestCached(mSkeletonBody->GetAssembly(), pos1, pos2, 0.0f);
    if (result != NULL)
    {
        mIKContactPosition[ikBone] = result->position;
        mIKContactValid[ikBone] = VALID;
    }
    else
    {
        mIKContactValid[ikBone] = NOT_VALID;
    }
}

/**
  \brief Puts each enabled IK limb's blended part (and parent) transforms back into the animation
         volume pose and sets up the two-bone IK towards the moved bone.
*/
// 0x82DA4548
#line 3823
void Skeleton::IKUpdateDriveFrames()
{
    // The hips' world transform is computed but never used (shipped code, kept).
    const rw::math::vpu::Matrix44Affine hipsWorld = rw::math::vpu::Mult(mHipsTransformAnim, mAnimToWorldTransform);

#line 3830
    for (unsigned int i = 0; i < NUM_IK_PARTS; ++i)
    {
        if (mIKEnabled[i])
        {
            SkeletonData::PartIndex partIdx = mIKPartIdx[i];
            mAnimVolumesPoseBuffer[partIdx] = rw::math::vpu::Mult(mIKPartToWorld[i], mWorldToAnimTransform);
            if (mIKPartParentIdx[i] != SkeletonData::INVALID_PART_INDEX)
            {
                // The IK solves for the parent when the limb has one.
#line 3838
                partIdx = mIKPartParentIdx[i];
                mAnimVolumesPoseBuffer[partIdx] = rw::math::vpu::Mult(mIKParentToWorld[i], mWorldToAnimTransform);
            }

            // How far the IK moved the bone, in trajectory space.
#line 3843
            const rw::math::vpu::Vector3 bonePos = rw::math::vpu::TransformPoint(mSkeletonData.GetVolumeToBoneTransform(partIdx).GetW(), mAnimVolumesPoseBuffer[partIdx]);
#line 3847
            DoTwoBoneIk_PrePhysics(partIdx, rw::math::vpu::TransformPoint(bonePos, mTrajectoryTransformInverse) - mAnimPoseBuffer[partIdx].GetW());
        }
    }
}

/**
  \brief A part's world transform: the physics part's when the animation uses physics, else the
         animated volume's.
  \param partIndex  The part.
*/
// 0x82D9A998
#line 3861
rw::math::vpu::Matrix44Affine Skeleton::GetPartTransform(SkeletonData::PartIndex partIndex) const
{
    if (mAnimAttribs.Use_Physics())
    {
        return mSkeletonState.GetPartTransform(partIndex);
    }
    else
    {
        return rw::math::vpu::Mult(mAnimVolumesPoseBuffer[partIndex], mAnimToWorldTransform);
    }
}

/**
  \brief A physics part's velocity.
  \param partIndex  The part.
*/
// 0x82D9AA58
#line 3874
rw::math::vpu::Vector3 Skeleton::GetPartVelocity(SkeletonData::PartIndex partIndex) const
{
    return mSkeletonState.GetPartVelocity(partIndex);
}

/**
  \brief Makes the skeleton a ragdoll.
*/
// 0x82DA4890
#line 3880
void Skeleton::SetUpRagdoll()
{
    mSkeletonBody->SetUpRagdoll();
}

/**
  \brief Makes the skeleton follow the animation again.
*/
// 0x82DA86E0
#line 3885
void Skeleton::SetUpNormal()
{
    mSkeletonBody->SetUpNormal();
}

/**
  \brief Pushes the ragdoll by moving its upper spine.
  \param push  The displacement.
*/
// 0x82DA86F0
#line 3889
void Skeleton::PushRagdoll(rw::math::vpu::Vector3 push)
{
    mSkeletonBody->ApplyDisplacementToPart(SkeletonData::PART_SPINE2, push);
}

/**
  \brief Fills the launch information the trajectory selection starts from.
  \param launchInfo  The launch information to fill.
*/
// 0x82D9AA78
#line 3899
void Skeleton::GetLaunchInfo(TrajectoryLaunchInfo &launchInfo)
{
#line 3905
    launchInfo.boardPos = mProcessedPhysIn->mDeckTransform.GetW();
    launchInfo.comPos = mProcessedPhysIn->mCentreOfMass;
    launchInfo.comPosAnim = mCentreOfMassLocal;
    launchInfo.boardPosAnim = mDeckLocal;
    launchInfo.reckoningOrient = mReckoning->GetTransform();
    launchInfo.reckoningOrientInverse = mReckoning->GetInverseTransform();
    launchInfo.startVel = mProcessedPhysIn->mVelocity;
    launchInfo.velBeforeJump = mProcessedPhysIn->mPrepareJumpVel;
#line 3909
    launchInfo.timeDelta = mProcessedPhysIn->mTimeDelta;
    launchInfo.numTrajectories = mProcessedPhysIn->mConsiderMultipleTrajectores ? TheGlobalAttributeCollection::Get().physics_trajectory_default->NumTrajectories() : 1;
    launchInfo.coneAngleX = TheGlobalAttributeCollection::Get().physics_trajectory_default->ConeAngleX();
    launchInfo.coneAngleZ = TheGlobalAttributeCollection::Get().physics_trajectory_default->ConeAngleZ();
}

/**
  \brief Sets the position the head tracking looks at.
  \param target  The target position.
*/
// 0x82D8CB20
#line 3915
void Skeleton::StateSetHeadTrackingTarget(rw::math::vpu::Vector3 target)
{
    mHeadTracking->SetTarget(target);
}

/**
  \brief Resets the skeleton after a teleport: no ragdoll, collisions, head tracking and IK reset,
         the animation data followed again.
*/
// 0x82D9ACA8
#line 3920
void Skeleton::TeleportReset()
{
    mTeleportReset = true;
    mWantRespawn = false;
    mUsePhysicsTruckTilt = true;
    mAnimDeckZYLast = 0.0f;
#line 3926
    mSkeletonBody->TeleportReset();

    mPhysAnimState = FOLLOW_ANIMATION_DATA;
    mHeadTracking->Reset();
    ResetIK();
}

/**
  \brief Sets the linear drag of every part.
  \param linearDrag  The drag.
*/
// 0x82D8CB68
#line 3934
void Skeleton::SetLinearDrag(float linearDrag)
{
    mSkeletonBody->SetLinearDrag(linearDrag, -1);
}

/**
  \brief Lets the parts collide as on the ground.
*/
// 0x82DA8738
#line 3942
void Skeleton::SetUpGroundCollision()
{
    mSkeletonBody->SetUpNormalCollision();
}

/**
  \brief Starts the air collision: every part collides until UpdateAirCollision decides otherwise.
*/
// 0x82DA8748
#line 3946
void Skeleton::InitAirCollisionUpdate()
{
    mNeedAirCollision = true;
    mSkeletonBody->SetUpFullCollision();
}

/**
  \brief In the air, lets every part collide while in the animation's danger zone or rising, and the
         normal parts only otherwise (switching the setup only when that changes).
*/
// 0x82DA8768
#line 3953
void Skeleton::UpdateAirCollision()
{
#line 3956
    bool needAirCollision = mProcessedPhysIn->mAnimationDangerZone || mProcessedPhysIn->mVelocity.GetY() > 0.0f;

    if (needAirCollision != mNeedAirCollision)
    {
#line 3962
        mNeedAirCollision = needAirCollision;

        if (needAirCollision)
        {
            mSkeletonBody->SetUpFullCollision();
        }
        else
        {
            mSkeletonBody->SetUpNormalCollision();
        }
    }
}

/**
  \brief Lets every part collide.
*/
// 0x82DA48A0
#line 3980
void Skeleton::SetUpAirCollision()
{
    mSkeletonBody->SetUpFullCollision();
}

/**
  \brief Lets the skeleton collide with the world only.
*/
// 0x82D9AD30
#line 3985
void Skeleton::CollideWithWorldOnly()
{
    mSkeletonBody->CollideWithWorldOnly();
}

/**
  \brief Restores the skeleton's normal collision group.
*/
// 0x82D9AD58
#line 3990
void Skeleton::CollideNormally()
{
    mSkeletonBody->CollideNormally();
}

/**
  \brief Stops the feet (toes and feet) colliding with the world.
*/
// 0x82D9AD90
#line 3994
void Skeleton::DisableFeetCollision()
{
    mSkeletonBody->DisableCollisionWithWorld(SkeletonData::PART_RIGHTTOEBASE);
    mSkeletonBody->DisableCollisionWithWorld(SkeletonData::PART_LEFTTOEBASE);
    mSkeletonBody->DisableCollisionWithWorld(SkeletonData::PART_RIGHTFOOT);
    mSkeletonBody->DisableCollisionWithWorld(SkeletonData::PART_LEFTFOOT);
}

/**
  \brief Lets the feet (toes and feet) collide normally again.
*/
// 0x82DA48B0
#line 4002
void Skeleton::EnableFeetCollision()
{
    mSkeletonBody->SetUpNormalCollision(SkeletonData::PART_RIGHTTOEBASE);
    mSkeletonBody->SetUpNormalCollision(SkeletonData::PART_LEFTTOEBASE);
    mSkeletonBody->SetUpNormalCollision(SkeletonData::PART_RIGHTFOOT);
    mSkeletonBody->SetUpNormalCollision(SkeletonData::PART_LEFTFOOT);
}

/// Logs a member: its bytes into the checksum and a value token named after it.
#define SKELETON_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

/// Logs every element of a member array: its bytes into the checksum and an array token named after the array.
#define SKELETON_SYNC_ARRAY(array, count) \
    for (unsigned int index = 0; index < (count); ++index) \
    { \
        DoCRC(log, array[index]); \
        log.AddToken(MakeValueArrayToken(log, #array, array[index], index)); \
    }

/**
  \brief Logs the skeleton for network synchronization checks: its state, body and head tracking, the
         animation and deck transforms, the IK state and both animation pose buffers.
  \param log  The sync log.
*/
// 0x82DAB9E0
#line 4011
void Skeleton::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "Skeleton", TableSyncToken::PUSH));

    mSkeletonState.GetSyncLog(log);

    mSkeletonBody->GetSyncLog(log);
    mHeadTracking->GetSyncLog(log);

    SKELETON_SYNC_VALUE(mSkateTransformAnim);
    SKELETON_SYNC_VALUE(mHipsTransformAnim);
    SKELETON_SYNC_VALUE(mAnimToBoardPos);
    SKELETON_SYNC_VALUE(mAnimToWorldTransform);
    SKELETON_SYNC_VALUE(mWorldToAnimTransform);
    SKELETON_SYNC_VALUE(mTrajectoryTransform);
    SKELETON_SYNC_VALUE(mNextTrajectoryTransform);

    SKELETON_SYNC_VALUE(mAnimBoardToPhysicsBoard);
    SKELETON_SYNC_VALUE(mSkateboardMtx);
    SKELETON_SYNC_VALUE(mAnimAngleMtx);

    SKELETON_SYNC_VALUE(mComToDeckWorld);
    SKELETON_SYNC_VALUE(mComToDeckWorldDelta);
    SKELETON_SYNC_VALUE(mPredictedBoardPos);
    SKELETON_SYNC_VALUE(mSkateboardVelocity);
    SKELETON_SYNC_VALUE(mCentreOfMass);
    SKELETON_SYNC_VALUE(mCentreOfMassPrev);
    SKELETON_SYNC_VALUE(mSkateboardPosLast);
    SKELETON_SYNC_VALUE(mCentreOfMassLocal);
    SKELETON_SYNC_VALUE(mDeckLocal);
    SKELETON_SYNC_VALUE(mHipsOffset);

    SKELETON_SYNC_VALUE(mPredictedBoardPosValid);

    SKELETON_SYNC_VALUE(mUpdateHeading);

    SKELETON_SYNC_VALUE(mTruckBackIdx);
    SKELETON_SYNC_VALUE(mTruckFrontIdx);
    SKELETON_SYNC_VALUE(mWheelFrontLeftIdx);
    SKELETON_SYNC_VALUE(mWheelFrontRightIdx);
    SKELETON_SYNC_VALUE(mWheelBackLeftIdx);
    SKELETON_SYNC_VALUE(mWheelBackRightIdx);

    SKELETON_SYNC_VALUE(mJumpAdjustX);
    SKELETON_SYNC_VALUE(mJumpAdjustZ);

    SKELETON_SYNC_VALUE(mDeckBoxHalfWidth);
    SKELETON_SYNC_VALUE(mDeckBoxHalfLength);
    SKELETON_SYNC_VALUE(mDeckTotalHalfLength);
    SKELETON_SYNC_VALUE(mDeckEndSlope);

#line 4063
    SKELETON_SYNC_VALUE(mLeftFootR);
    SKELETON_SYNC_VALUE(mRightFootR);
    SKELETON_SYNC_VALUE(mLeftHandR);
    SKELETON_SYNC_VALUE(mRightHandR);

#line 4069
    SKELETON_SYNC_VALUE(mSkateboardOffsetTransformJustSet);
    SKELETON_SYNC_VALUE(mSkateboardOffsetTransformActiveCount);

    SKELETON_SYNC_VALUE(mLastFootLPosDeckSpace);
    SKELETON_SYNC_VALUE(mLastFootRPosDeckSpace);
    // The enums are logged as ints.
    DoCRC<int>(log, mPhysAnimState);
    log.AddToken(MakeValueToken<int>(log, "mPhysAnimState", mPhysAnimState));

#line 4077
    SKELETON_SYNC_VALUE(mDoIK);

    SKELETON_SYNC_VALUE(mTellAnimDontPushOrBrake);
    SKELETON_SYNC_VALUE(mSkateboardDontPush);

    SKELETON_SYNC_ARRAY(mIKBlendValue, NUM_IK_PARTS);
    SKELETON_SYNC_ARRAY(mIKEnabled, NUM_IK_PARTS);
    SKELETON_SYNC_ARRAY(mIKBoneIds, NUM_IK_PARTS);
    SKELETON_SYNC_ARRAY(mIKTargetBoneIds, NUM_IK_PARTS);
    SKELETON_SYNC_ARRAY(mIKTargetTransform, NUM_IK_PARTS);
    SKELETON_SYNC_ARRAY(mIKPartToWorld, NUM_IK_PARTS);
    SKELETON_SYNC_ARRAY(mIKPartToDeck, NUM_IK_PARTS);

    SKELETON_SYNC_ARRAY(mIKPartPos, NUM_IK_PARTS);
    SKELETON_SYNC_ARRAY(mIKParentToWorld, NUM_IK_PARTS);
    SKELETON_SYNC_ARRAY(mIKParentToDeck, NUM_IK_PARTS);
    SKELETON_SYNC_ARRAY(mIKContactPosition, NUM_IK_PARTS);

    for (unsigned int index = 0; index < NUM_IK_PARTS; ++index)
    {
        DoCRC(log, mIKContactValid[index]);
        log.AddToken(MakeValueArrayToken<int>(log, "mIKContactValid", mIKContactValid[index], index));
    }
#line 4097
    SKELETON_SYNC_ARRAY(mIKContactTargetOffset, NUM_IK_PARTS);
    SKELETON_SYNC_ARRAY(mIKContactOffset, NUM_IK_PARTS);

    SKELETON_SYNC_ARRAY(mAnimPoseBuffer, SkeletonData::NUM_PART_INDEX);
    SKELETON_SYNC_ARRAY(mAnimVolumesPoseBuffer, SkeletonData::NUM_PART_INDEX);

#line 4104
    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef SKELETON_SYNC_ARRAY
#undef SKELETON_SYNC_VALUE

} // namespace Physics
} // namespace Sk8
