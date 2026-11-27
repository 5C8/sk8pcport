// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysicalPlayerHiLOD: creation of a skater's physics (board, skeleton, states and systems), the five
/// update stages, teleports, collision modes, the debug draw and the sync log.
#include "physicalplayer.h"

#include "physicsworld.h"
#include "privatephysdata.h"
#include "be/be_online.h"
#include "be/be_players.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/breadcrumbmanager.h"
#include "generated/attribsys/classes/physics_heading.h"
#include "generated/attribsys/classes/physics_reckoning.h"
#include "livingworld/livingworldmanager.h"
#include "net/NetUtil.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_intents.h"
#include "physics/output/data/physout_physics.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/output/data/physout_trick.h"
#include "physics/output/physicsoutput.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/skeleton/physicsskeletonbody.h"
#include "physics/states/followpath.h"
#include "physics/states/grind_5050.h"
#include "physics/states/grind_5_o.h"
#include "physics/states/grind_backslash.h"
#include "physics/states/grind_boardslide.h"
#include "physics/states/grind_tipslide.h"
#include "physics/states/groundanimation.h"
#include "physics/states/knownair.h"
#include "physics/states/nonspecific.h"
#include "physics/states/physicsair.h"
#include "physics/states/physicsground.h"
#include "physics/states/revertground.h"
#include "physics/states/sleeping.h"
#include "physics/states/slideground.h"
#include "physics/states/teleporting.h"
#include "physics/states/wipeoutground.h"
#include "physics/systems/grindairadjust.h"
#include "physics/systems/grindmanager.h"
#include "physics/systems/physicsdebug.h"
#include "physics/systems/physicspumping.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/systems/physicstrajectoryselector.h"
#include "physics/systems/physicswipeout.h"
#include "physics/systems/statechanger.h"
#include "physics/systems/surfacephysics.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/physics/part.h"
#include "sim/sim.h"
#include "util/globalattributecollection.h"

#include <xboxmath.h>

/// The "default" attribute collection key.
#define PHYSICS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

namespace Sk8 {
namespace Physics {

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

#line 87
static cVarFloatRef kLWTestRadius("Physics_Teleport", "kLWTestRadius", "LW Test Radius", 0.4f, 0.0, 2.0, NULL);
static cVarIntRef kMaxGrindIllegalFrames("Physics_States_StateChanger", "kMaxGrindIllegalFrames", "MaxGrindIllegalFrames", 20, 1, 240, NULL);
static cVarBoolRef kDrawCollisionStatusUpdate("Physics_Teleport", "kDrawCollisionStatusUpdate", "Draw Collision Status", false, NULL);
static cVarBoolRef kDrawVertTurningInput("Physics_Skateboard", "kDrawVertTurningInput", "Draw Vert Turning Input", false, NULL);

/**
  \brief Creates the skater's physics: the processed input, the physics output and its conditioners, every
         system, the skateboard and skeleton bodies and one instance of each physics state, then starts in
         the physics ground state and adds the player to the physics world's collection.
  \param owner    The skater actor.
  \param init     The animation (hierarchy, physics parameters, pose) and skateboard data.
  \param pos      The start transform.
  \param hatType  The hat the skeleton carries.
*/
// 0x82D40AF0
#line 125
PhysicalPlayerHiLOD::PhysicalPlayerHiLOD(Sk8::Actor *owner, const Init_IPhysical &init, const rw::math::vpu::Matrix44Affine &pos, Schema::eHatType hatType)
    : IPhysical(owner)
    , mOwner(owner)
    , mPrepareJumpVel(0.0f, 0.0f, 0.0f)
    , mGroundPos(0.0f, 0.0f, 0.0f)
    , mGroundPosAllStates(0.0f, 0.0f, 0.0f)
    , mGroundPosDelta(0.0f, 0.0f, 0.0f)
    , mGroundVelDamped(0.0f, 0.0f, 0.0f)
    , mConsiderMultipleTrajectories(true)
    , mAllowJump(true)
    , mJustTeleported(true)
    , mNoDangerZoneLast(false)
    , mDangerZoneLast(false)
    , mGrindIllegal(false)
    , mGrindStartIllegal(false)
    , mCollideWithWorldOnly(false)
    , mPushedRegular(false)
    , mPushedMongo(false)
    , mGroundStateCount(0)
    , mFramesSinceJump(100)
    , mFramesSinceJumpCorrect(1000)
    , mStateCount(0)
    , mUpdateCount(0)
    , mGrindIllegalCount(0)
    , mFramesSpinningTheSameWay(0)
    , mFramesSinceTeleport(0)
    , mTimeInState(0.0f)
    , mStateTimer(0.0f)
    , mTimeSinceLastInput(0.0f)
    , mTimeOnGround(0.0f)
    , mLastSpin(0.0f)
    , mPhysicsState(NULL)
    , mSkeleton(NULL)
#line 127
{
    XCORE_SPAM("Player created at (%f %f %f)\n", (float)pos.wAxis.GetX(), (float)pos.wAxis.GetY(), (float)pos.wAxis.GetZ());

    const bool isHuman = static_cast<const BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS))->GetPlayerType(mOwner->GetPlayerID()) == BE::PT_Human
                         || mOwner->GetPlayerID() == PLAYER_GHOST;

    mProcessedPhysIn = new (kMemCategory_Physics, "ProcessedPhysIn", EA::Allocator::MEM_PERM) ProcessedPhysIn;
    mPhysOut = new (kMemCategory_Physics, "PhysOut", EA::Allocator::MEM_PERM) PhysOut;
    mAnimOutPhysIn = NULL;

    mPhysOutConditioners = new (kMemCategory_Physics, "PhysOutConditioners", EA::Allocator::MEM_PERM) PhysOutConditioners(mPhysOut);
    mSurfacePhysics = new (kMemCategory_Physics, "SurfacePhysics", EA::Allocator::MEM_PERM) SurfacePhysics(mPhysOut, mProcessedPhysIn);
    mGrindAirAdjust = new (kMemCategory_Physics, "Grind Air Adjust", EA::Allocator::MEM_PERM) GrindAirAdjust(mPhysOut, mProcessedPhysIn);
    mReckoning = new (kMemCategory_Physics, "Reckoning", EA::Allocator::MEM_PERM) Reckoning(mProcessedPhysIn);
    mTrajectorySelector = new (kMemCategory_Physics, "TrajectorSelector", EA::Allocator::MEM_PERM) TrajectorySelector(owner, mProcessedPhysIn);
    mPumping = new (kMemCategory_Physics, "Pumping", EA::Allocator::MEM_PERM) Pumping;
    mAnimOut = new (kMemCategory_Physics, "AnimOut", EA::Allocator::MEM_PERM) AnimOut;
    mSkateboard = new (kMemCategory_Physics, "Skateboard", EA::Allocator::MEM_PERM) Skateboard(this, owner, mProcessedPhysIn, mReckoning, mPumping, pos);
    mPhysicsDebugSystem = new (kMemCategory_Physics, "PhysicsDebugSystem", EA::Allocator::MEM_PERM) PhysicsDebugSystem(owner, mProcessedPhysIn, mSkateboard);

    mSkateboard->GetSkateboardBody()->PersistOnReset();

    mSkeleton = new (kMemCategory_Physics, "Physics::Skeleton", EA::Allocator::MEM_PERM) Skeleton(this, mProcessedPhysIn, mReckoning, mGrindAirAdjust, hatType, owner);
    mStateChanger = new (kMemCategory_Physics, "PhysicalPlayerStateChanger", EA::Allocator::MEM_PERM) PhysicalPlayerStateChanger(mPhysOut, mProcessedPhysIn, mSkateboard, mSkeleton);

    mSkeleton->Init(init.animPhysicsData.hierarchyHandle, init.animPhysicsData.physicsParamHandle, init.animPhysicsData.pose);

    mWipeout = new (kMemCategory_Physics, "Physics::Wipeout", EA::Allocator::MEM_PERM) Wipeout(mTrajectorySelector, mSkateboard, mSkeleton, mReckoning, mProcessedPhysIn);
    mGrindManager = new (kMemCategory_Physics, "GrindManager", EA::Allocator::MEM_PERM) GrindManager(mProcessedPhysIn, mSkateboard, mWipeout, mStateChanger, mTrajectorySelector);




    GrindJumper *grindJumper = mGrindManager->GetGrindJumper();
    mPhysState_Sleeping = new (kMemCategory_Physics, "PhysState_Sleeping", EA::Allocator::MEM_PERM) PhysState_Sleeping(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector);
    mPhysState_PhysicsGround = new (kMemCategory_Physics, "PhysState_PhysicsGround", EA::Allocator::MEM_PERM) PhysState_PhysicsGround(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector, mPumping, isHuman);
    mPhysState_SlideGround = new (kMemCategory_Physics, "PhysState_SlideGround", EA::Allocator::MEM_PERM) PhysState_SlideGround(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector);
    mPhysState_RevertGround = new (kMemCategory_Physics, "PhysState_RevertGround", EA::Allocator::MEM_PERM) PhysState_RevertGround(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector, mPumping);
    mPhysState_GroundAnimation = new (kMemCategory_Physics, "PhysState_GroundAnimation", EA::Allocator::MEM_PERM) PhysState_GroundAnimation(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector);
    mPhysState_PhysicsAir = new (kMemCategory_Physics, "PhysState_PhysicsAir", EA::Allocator::MEM_PERM) PhysState_PhysicsAir(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector);
    mPhysState_KnownAir = new (kMemCategory_Physics, "PhysState_KnownAir", EA::Allocator::MEM_PERM) PhysState_KnownAir(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector, mGrindAirAdjust);
    mPhysState_Grind_Boardslide = new (kMemCategory_Physics, "PhysState_Grind_Boardslide", EA::Allocator::MEM_PERM) PhysState_Grind_Boardslide(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector, grindJumper);
    mPhysState_Grind_5050 = new (kMemCategory_Physics, "PhysState_Grind_5050", EA::Allocator::MEM_PERM) PhysState_Grind_5050(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector, grindJumper);
    mPhysState_Grind_Tipslide = new (kMemCategory_Physics, "PhysState_Grind_Tipslide", EA::Allocator::MEM_PERM) PhysState_Grind_Tipslide(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector, grindJumper);
    mPhysState_Grind_5_O = new (kMemCategory_Physics, "PhysState_Grind_5_O", EA::Allocator::MEM_PERM) PhysState_Grind_5_O(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector, grindJumper);
    mPhysState_Grind_Backslash = new (kMemCategory_Physics, "PhysState_Grind_Backslash", EA::Allocator::MEM_PERM) PhysState_Grind_Backslash(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector, grindJumper);
    mPhysState_WipeoutGround = new (kMemCategory_Physics, "PhysState_WipeoutGround", EA::Allocator::MEM_PERM) PhysState_WipeoutGround(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector);
    mPhysState_Nonspecific = new (kMemCategory_Physics, "PhysState_Nonspecific", EA::Allocator::MEM_PERM) PhysState_Nonspecific(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector, grindJumper);
    mPhysState_Teleporting = new (kMemCategory_Physics, "PhysState_Teleporting", EA::Allocator::MEM_PERM) PhysState_Teleporting(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector, mPhysOutConditioners);
    mPhysState_FollowPath = new (kMemCategory_Physics, "PhysState_FollowPath", EA::Allocator::MEM_PERM) PhysState_FollowPath(mProcessedPhysIn, mReckoning, mSkateboard, mSkeleton, mWipeout, mTrajectorySelector);

    mPhysicsState = mPhysState_Sleeping;

    SetPhysicsState(PHYSICS_STATE_PHYSICS_GROUND);
    SK8_MOD_offboard(Mods::OffBoard::OnPlayerCreated(*this);)  // MOD(offboard): the player's OffBoard side structure

    mWipeout->SetInvincibleTime(0.04f);
    mStateIntendedJumpVel = rw::math::vpu::GetVector3_Zero();
    if (!Sk8::TheSimulation::Get().IsNetworkGame())
    {
        CollideWithWorldOnly();
    }
    else
    {
        CollideNormally();
    }

    Sk8::PhysicalCollection &physicalCollection = Sk8::TheSimulation::Get().GetPhysicsWorld().GetPhysicalCollection();
    physicalCollection.push_back(this);
}

/**
  \brief Deletes the systems, the physics states and both bodies, and takes the player out of the physics
         world's collection.
*/
// 0x82D3CAC8
#line 199
PhysicalPlayerHiLOD::~PhysicalPlayerHiLOD()
{ SK8_MOD_offboard(Mods::OffBoard::OnPlayerDestroyed(*this);)  // MOD(offboard):
    delete mGrindManager; mGrindManager = NULL;
    delete mStateChanger; mStateChanger = NULL;

    delete mPhysState_Sleeping; mPhysState_Sleeping = NULL;
    delete mPhysState_PhysicsGround; mPhysState_PhysicsGround = NULL;
    delete mPhysState_SlideGround; mPhysState_SlideGround = NULL;
    delete mPhysState_RevertGround; mPhysState_RevertGround = NULL;
    delete mPhysState_GroundAnimation; mPhysState_GroundAnimation = NULL;
    delete mPhysState_PhysicsAir; mPhysState_PhysicsAir = NULL;
    delete mPhysState_KnownAir; mPhysState_KnownAir = NULL;
    delete mPhysState_Grind_Boardslide; mPhysState_Grind_Boardslide = NULL;
    delete mPhysState_Grind_5050; mPhysState_Grind_5050 = NULL;
    delete mPhysState_Grind_Tipslide; mPhysState_Grind_Tipslide = NULL;
    delete mPhysState_Grind_5_O; mPhysState_Grind_5_O = NULL;
    delete mPhysState_Grind_Backslash; mPhysState_Grind_Backslash = NULL;
    delete mPhysState_WipeoutGround; mPhysState_WipeoutGround = NULL;
    delete mPhysState_Nonspecific; mPhysState_Nonspecific = NULL;
    delete mPhysState_Teleporting; mPhysState_Teleporting = NULL;
    delete mPhysState_FollowPath; mPhysState_FollowPath = NULL;

    delete mSkeleton; mSkeleton = NULL;
    delete mSkateboard; mSkateboard = NULL;
    delete mWipeout; mWipeout = NULL;
    delete mAnimOut; mAnimOut = NULL;
    delete mPhysOutConditioners; mPhysOutConditioners = NULL;
    delete mPumping; mPumping = NULL;
    delete mTrajectorySelector; mTrajectorySelector = NULL;
    delete mPhysicsDebugSystem; mPhysicsDebugSystem = NULL;
    delete mReckoning; mReckoning = NULL;
    delete mGrindAirAdjust; mGrindAirAdjust = NULL;
    delete mSurfacePhysics; mSurfacePhysics = NULL;
    delete mPhysOut; mPhysOut = NULL;
    delete mProcessedPhysIn; mProcessedPhysIn = NULL;

    Sk8::PhysicalCollection &physicalCollection = Sk8::TheSimulation::Get().GetPhysicsWorld().GetPhysicalCollection();
    physicalCollection.erase(eastl::remove(physicalCollection.begin(), physicalCollection.end(), static_cast<IPhysical *>(this)), physicalCollection.end());
}

/**
  \brief The type of the current physics state.
*/
// 0x82D0CAF8
#line 241
ePhysicsState PhysicalPlayerHiLOD::GetPhysicsStateType() const
{
    return mPhysicsState->GetType();
}

/**
  \brief Takes the animation's output for this frame (read by Update1_ProcessInput).
*/
// 0x82D0CB18
#line 249
void PhysicalPlayerHiLOD::SetPhysUpdateData(AnimOutPhysIn *input)
{
    mAnimOutPhysIn = input;
}

#line 256
static cVarBoolRef kSpewJumpStuff("Physics_Jumping", "kSpewJumpStuff", "spew jump stuff", false, NULL);

/**
  \brief Update stage 1: turns the animation's output and the last physics output into this frame's processed
         input (braking pins, teleports, collision mode, transition input, ground time, AI input, contacts,
         ground position), runs the skeleton's input processing, the jump bookkeeping, the trajectory
         selector and the grind logic, then clears the physics output.
  \param physicalcollection  Every physical in the world (for the collision mode and vehicle checks).
*/
// 0x82D33180
#line 259
void PhysicalPlayerHiLOD::Update1_ProcessInput(Sk8::PhysicalCollection &physicalcollection)
{
    PROFILE_SCOPE(PhysicalPlayerHiLOD_Update1_ProcessInput);

    mProcessedPhysIn->Reset();









    // A force-braking skater standing still on four wheels gets pinned.
    if (mAnimOutPhysIn->mIsForceBraking && mStateCount > 5 && GetPhysOutVar(mPhysOut, SkateboardMotion, DeckSpeed) < 0.1f
        && GetPhysOutVar(mPhysOut, State, PhysicsState) == PHYSICS_STATE_PHYSICS_GROUND && GetPhysOutVar(mPhysOut, Collision, NumWheelsInContact) > 2)
    {
        mProcessedPhysIn->mApplyPinningOptimizations = true;
    }
    else
    {

        mProcessedPhysIn->mApplyPinningOptimizations = false;
    }


    ProcessAnimOut();

    CheckForTeleport();

    if (mCollideWithWorldOnly)
    {
        UpdateCollisionStatus(physicalcollection);
    }



    if (GetPhysOutVar(mPhysOut, Collision, SkeletonCollisionInfo).HasVehicleContact() && !GetPhysOutVar(mPhysOut, State, IsWipingOut))
    {
        CheckPlayerInsideVehicle(physicalcollection);
    }


    Sk8::Input::InputSK8 *input = mOwner->GetInput();

    if (input != NULL)
    {
        mProcessedPhysIn->mTransitionInput = rw::math::vpu::Clamp(input->getGP_LStickYValue(), -1.0f, 1.0f);
    }





    if (GetPhysOutVar(mPhysOut, State, PhysicsStateCategory) == PHYSICS_CATEGORY_GROUND)
    {
        mProcessedPhysIn->mIsOnGround = true;

        ++mGroundStateCount;
        mTimeOnGround += mProcessedPhysIn->mTimeDelta;
        mConsiderMultipleTrajectories = mGroundStateCount > 6;
    }
    else
    {

        mTimeOnGround = 0.0f;
        mGroundStateCount = 0;
    }

    mProcessedPhysIn->mTimeOnGround = mTimeOnGround;

    mSurfacePhysics->Update();

    if (mAnimOutPhysIn->mAIPhysicsInputActive)
    {
        mProcessedPhysIn->mIsAIPathFollowing = true;
        mProcessedPhysIn->mAIPhysicsInput = mAnimOutPhysIn->mAIPhysicsInput;

        if (mProcessedPhysIn->mAIPhysicsInput.mValidTrajectory)
        {
            // Remember the last valid trajectory the AI gave.
            mAITrajectoryData = mAnimOutPhysIn->mAIPhysicsInput;
        }
        else
        {
            // No trajectory this frame: keep following the last one.
            mProcessedPhysIn->mAIPhysicsInput.mTrajectory = mAITrajectoryData.mTrajectory;
            mProcessedPhysIn->mAIPhysicsInput.mTrajectoryOffset = mAITrajectoryData.mTrajectoryOffset;
            mProcessedPhysIn->mAIPhysicsInput.mTrajectoryEntersGrind = mAITrajectoryData.mTrajectoryEntersGrind;
            mProcessedPhysIn->mAIPhysicsInput.mValidTrajectory = true;
        }
    }

    {
        PROFILE_SCOPE(PhysicalPlayerHiLOD_Update1_ProcessInput_Assignements);

        mProcessedPhysIn->mConsiderMultipleTrajectores = mConsiderMultipleTrajectories;

        mProcessedPhysIn->mIsWipingOut = mProcessedPhysIn->mLivingWorldImpulseActive; // as in the binary

        mProcessedPhysIn->mJustTeleported = mJustTeleported;

        mFramesSinceTeleport = mJustTeleported ? 0 : mFramesSinceTeleport + 1;
        mProcessedPhysIn->mFramesSinceTeleport = mFramesSinceTeleport;
        mJustTeleported = false;

        mProcessedPhysIn->mStateCount = mStateCount;
        mProcessedPhysIn->mStateTimer = mStateTimer;
        mProcessedPhysIn->mUpdateCount = mUpdateCount;
        mProcessedPhysIn->mIsWeightForwards = mAnimOutPhysIn->mIsWeightForwards;
        mProcessedPhysIn->mPreventManualRespawn = mAnimOutPhysIn->mPreventManualRespawn;
        mProcessedPhysIn->mPhysicsState = GetPhysOutVar(mPhysOut, State, PhysicsState);
        mProcessedPhysIn->mCurrentPhysicsState = mProcessedPhysIn->mPhysicsState;
        mProcessedPhysIn->mPhysicsCategory = GetPhysOutVar(mPhysOut, State, PhysicsStateCategory);
        mProcessedPhysIn->mIsTeleportFinished = GetPhysOutVar(mPhysOut, State, IsTeleportFinished);
        mProcessedPhysIn->mTeleportExitState = GetPhysOutVar(mPhysOut, State, TeleportExitState);
        mProcessedPhysIn->mIsReverting = GetPhysOutVar(mPhysOut, State, IsReverting);
        mProcessedPhysIn->mPhysicsRequestedTeleport = GetPhysOutVar(mPhysOut, State, PhysicsRequestedTeleport);
        mProcessedPhysIn->mGrindType = GetPhysOutVar(mPhysOut, Grinds, GrindType);
        mProcessedPhysIn->mGrindSubstate = GetPhysOutVar(mPhysOut, Grinds, GrindSubstate);







        mProcessedPhysIn->mVelocity = GetPhysOutVar(mPhysOut, SkateboardMotion, DeckVelocity);
        mProcessedPhysIn->mSurfaceVelocity = GetPhysOutVar(mPhysOut, SkateboardMotion, SkateboardSurfaceVelocity);
        mProcessedPhysIn->mDeckToSurfaceVelocityAngle = GetPhysOutVar(mPhysOut, SkateboardMotion, SkateboardSurfaceVelAngle);
        mProcessedPhysIn->mZSpeed = GetPhysOutVar(mPhysOut, SkateboardMotion, SkateboardZSpeed);
        mProcessedPhysIn->mSurfaceSpeed = GetPhysOutVar(mPhysOut, SkateboardMotion, SkateboardSurfaceSpeed);
        mProcessedPhysIn->mDeckSpeed = GetPhysOutVar(mPhysOut, SkateboardMotion, DeckSpeed);
        mProcessedPhysIn->mDeckAngularVelocity = GetPhysOutVar(mPhysOut, SkateboardMotion, DeckAngularVelocity);
        mProcessedPhysIn->mEmpericalDeckAcceleration = GetPhysOutVar(mPhysOut, SkateboardMotion, EmpericalDeckAcceleration);
        mProcessedPhysIn->mEmpericalDeckVelocity = GetPhysOutVar(mPhysOut, SkateboardMotion, EmpericalDeckVelocity);
        mProcessedPhysIn->mCentreOfMass = GetPhysOutVar(mPhysOut, SystemReckoning, CentreOfMass);
        mProcessedPhysIn->mCentreOfMassVelocity = GetPhysOutVar(mPhysOut, SystemReckoning, CentreOfMassVelocity);
        mProcessedPhysIn->mUpVector = GetPhysOutVar(mPhysOut, SystemReckoning, UpVector);
        mProcessedPhysIn->mGroundNormal = GetPhysOutVar(mPhysOut, Ground, LastValidGroundUpVector);
        mProcessedPhysIn->mDynamicUpVector = GetPhysOutVar(mPhysOut, Ground, DynamicUpVector);
        mProcessedPhysIn->mAntiFlipTorque = GetPhysOutVar(mPhysOut, Ground, AntiFlipTorque);
        mProcessedPhysIn->mIsAntiTorqueNudgePresent = GetPhysOutVar(mPhysOut, Ground, AntiFlipNudgePresent);
        mProcessedPhysIn->mIsPinning = GetPhysOutVar(mPhysOut, Ground, IsPinning);

        mProcessedPhysIn->mTrajCollisionTime = GetPhysOutVar(mPhysOut, Air, TrajCollisionTime);
        mProcessedPhysIn->mIsBodyFlipping = GetPhysOutVar(mPhysOut, Air, IsFlipping);

        mProcessedPhysIn->mIsGrindOnFront = GetPhysOutVar(mPhysOut, Grinds, IsGrindOnFront);
        mProcessedPhysIn->mGrindJump = GetPhysOutVar(mPhysOut, Grinds, DidJump);

        mProcessedPhysIn->mIsSkeletonInContact = GetPhysOutVar(mPhysOut, Collision, IsSkeletonInContact);
        mProcessedPhysIn->mIsDeckInContact = GetPhysOutVar(mPhysOut, Collision, IsDeckInContact);
        mProcessedPhysIn->mIsATruckInContact = GetPhysOutVar(mPhysOut, Collision, IsATruckInContact);
        mProcessedPhysIn->mNumWheelsInContact = GetPhysOutVar(mPhysOut, Collision, NumWheelsInContact);
        mProcessedPhysIn->mIsImpulseForWipeout = GetPhysOutVar(mPhysOut, Physics, IsImpulseForWipeout);
        mProcessedPhysIn->mWipeoutImpulse = GetPhysOutVar(mPhysOut, Physics, WipeoutImpulse);

        mProcessedPhysIn->mSkateboardDontPush = GetPhysOutVar(mPhysOut, Skeleton, SkateboardDontPush);
        mProcessedPhysIn->mFilteredPhysicsState = GetPhysOutVar(mPhysOut, Filtered, FilteredPhysicsState);

        // Wheel contacts relative to the skater, swapped when the board is flipped.
        const PhysOut_Collision *collision = mPhysOut->GetCollision();
        const bool backWheelsInContact = collision->GetIsWheelInContact(WHEEL_REAR_LEFT) || collision->GetIsWheelInContact(WHEEL_REAR_RIGHT);


        const bool frontWheelsInContact = collision->GetIsWheelInContact(WHEEL_FRONT_LEFT) || collision->GetIsWheelInContact(WHEEL_FRONT_RIGHT);


        const bool leftWheelsInContact = collision->GetIsWheelInContact(WHEEL_REAR_LEFT) || collision->GetIsWheelInContact(WHEEL_FRONT_LEFT);


        const bool rightWheelsInContact = collision->GetIsWheelInContact(WHEEL_REAR_RIGHT) || collision->GetIsWheelInContact(WHEEL_FRONT_RIGHT);

        mProcessedPhysIn->mIsBackWheelInContact = mProcessedPhysIn->mSkateboardFlipped ? frontWheelsInContact : backWheelsInContact;
        mProcessedPhysIn->mIsFrontWheelInContact = mProcessedPhysIn->mSkateboardFlipped ? backWheelsInContact : frontWheelsInContact;
        mProcessedPhysIn->mIsLeftWheelInContact = mProcessedPhysIn->mSkateboardFlipped ? rightWheelsInContact : leftWheelsInContact;
        mProcessedPhysIn->mIsRightWheelInContact = mProcessedPhysIn->mSkateboardFlipped ? leftWheelsInContact : rightWheelsInContact;
    }

    mGroundPosAllStates = GetSkateboard()->CalculateGroundPos();
    SK8_MOD_offboard(Mods::OffBoard::ProcessInput(*this);)  // MOD(offboard): anim attributes + PhysOut_OffBoard -> PPI ext (sk83 Update1 OffBoard part)
    if (GetPhysOutVar(mPhysOut, State, PhysicsStateCategory) != PHYSICS_CATEGORY_AIR && mFramesSinceJump > 0)
    {



        // Damped velocity of the ground point (not tracked across a teleport).
        const rw::math::vpu::VecFloat damping(0.95f);

        const rw::math::vpu::Vector3 lastGroundPos = mGroundPos;
        mGroundPos = mGroundPosAllStates;

        if (mProcessedPhysIn->mFramesSinceTeleport > 1)
        {


            mGroundPosDelta = mGroundPos - lastGroundPos;
            mGroundVelDamped = mGroundVelDamped * damping + mGroundPosDelta * (rw::math::vpu::VecFloat(1.0f) - damping) / rw::math::vpu::VecFloat(mProcessedPhysIn->mTimeDelta);
        }
    }







    mProcessedPhysIn->mGroundPos = mGroundPos;

    mProcessedPhysIn->mGroundPosAllStates = mGroundPosAllStates;
    mProcessedPhysIn->mGroundVelDamped = mGroundVelDamped;

    mSkateboard->PrepareToolkitInput();

    {
        PROFILE_SCOPE(PhysicalPlayerHiLOD_Update1_ProcessInput_ProcessData);
        mSkeleton->ProcessData(mAnimOutPhysIn, mProcessedPhysIn, mAnimOut);
    }


    mTimeSinceLastInput = mProcessedPhysIn->mIsNoInput ? mTimeSinceLastInput + mProcessedPhysIn->mTimeDelta : 0.0f;
    mProcessedPhysIn->mTimeSinceLastInput = mTimeSinceLastInput;


    if (mProcessedPhysIn->mPrepareJump)
    {
        mPrepareJumpVel = mProcessedPhysIn->mVelocity;
    }
    else
    {





        // Not preparing a jump: build the jump velocity up from the slope (gravity along the surface).
        const rw::math::vpu::Vector3 surfaceDirection = Math::NormalizeSafe(mProcessedPhysIn->mSurfaceVelocity);

        const float slopeAcceleration = -surfaceDirection.GetY() * 9.8f;

        mPrepareJumpVel += surfaceDirection * slopeAcceleration * (1.0f / 60.0f);
    }







    mFramesSpinningTheSameWay = mProcessedPhysIn->mSpin * mLastSpin > 0.0f ? mFramesSpinningTheSameWay + 1 : 0;

    mLastSpin = mProcessedPhysIn->mSpin;
    mProcessedPhysIn->mFramesSpinningTheSameWay = mFramesSpinningTheSameWay;
    mProcessedPhysIn->mPrepareJumpVel = mPrepareJumpVel;

    mGrindManager->Update();

    if (GetPhysOutVar(mPhysOut, Ground, WallRideExit))
    {
        mFramesSinceJump = 0;
    }

    ++mFramesSinceJump;
    const bool startJump = mProcessedPhysIn->mStartJump;
    if (startJump && mAllowJump)
    {
        TheDebugOverlay::Get().DrawText2DPersistent(600, 680, xcore::tRGBA::kGreen, false, 90, "Jump Height: %f", mProcessedPhysIn->mJumpStrength);

        mFramesSinceJump = 0;
        mAllowJump = false;
    }
    else
    {
        // A jump is only allowed again once the jump input was released.
        mAllowJump = !mProcessedPhysIn->mStartJump;
        mProcessedPhysIn->mStartJump = false;
    }

    mProcessedPhysIn->mFramesSinceJump = mFramesSinceJump;

    if (GetPhysOutVar(mPhysOut, Air, StateTriggeredJump))
    {

        mFramesSinceJumpCorrect = 1;
        mStateIntendedJumpVel = GetPhysOutVar(mPhysOut, Air, StateIntendedJumpVel);
    }
    else
    {

        ++mFramesSinceJumpCorrect;
    }

    mProcessedPhysIn->mFramesSinceJumpCorrect = mFramesSinceJumpCorrect;

    mProcessedPhysIn->mLastIntendedJumpVel = mStateIntendedJumpVel;
    {
        PROFILE_SCOPE(PhysicalPlayerHiLOD_Update1_ProcessInput_TrajectorySelector);
        mProcessedPhysIn->mTrajectorySelectorReady = mTrajectorySelector->Update();
    }

    mProcessedPhysIn->mHeadingAdjustFactor = CalculateHeadingAdjustFactor();

    CheckAllowGrindLogic();


    {
        PROFILE_SCOPE(PhysicalPlayerHiLOD_Update1_ProcessInput_PhysOutReset);
        mPhysOut->Reset();
    }

    if (kSpewJumpStuff)
    {
        const rw::math::vpu::Vector3 &jumpVel = mStateIntendedJumpVel;




        TheDebugOverlay::Get().DrawText2D(500, 400, xcore::tRGBA::kWhite, true, "fsjc %d (%f %f %f) gi(%s) sj(%s) rsj(%s)", mProcessedPhysIn->mFramesSinceJumpCorrect, (float)jumpVel.GetX(), (float)jumpVel.GetY(), (float)jumpVel.GetZ(),
                                          mProcessedPhysIn->mGrindIllegal ? "1" : "0", mProcessedPhysIn->mStartJump ? "1" : "0", startJump ? "1" : "0");
    }
}

/**
  \brief Teleports the skeleton somewhere appropriate when the board ended up inside a vehicle.
  \param physicalcollection  Every physical in the world (unused).
*/
// 0x82D21EA0
#line 582
void PhysicalPlayerHiLOD::CheckPlayerInsideVehicle(Sk8::PhysicalCollection &physicalcollection)
{
    LivingWorld::Manager &livingWorld = Sk8::TheSimulation::Get().GetLivingWorldManager();

    const rw::math::vpu::Vector3 testPos = GetSkateboard()->GetTransform().wAxis;

    if (livingWorld.IsPositionInsideAnyVehicle(testPos))
    {
        mSkeleton->TeleportSomewhereAppropriate();
    }
}

/**
  \brief While colliding with the world only (after a reset), switches back to normal collisions once no other
         player of the same simulation is within 1.5 metres and no pedestrian or vehicle overlaps the board.
  \param physicalcollection  Every physical in the world.
*/
// 0x82D21FA0
#line 595
void PhysicalPlayerHiLOD::UpdateCollisionStatus(Sk8::PhysicalCollection &physicalcollection)
{



    Sk8::PhysicalCollection::iterator it = physicalcollection.begin();
    Sk8::PhysicalCollection::iterator itEnd = physicalcollection.end();

    rw::math::vpu::VecFloat nearestPlayerDistSq(1000000.0f);
    const rw::math::vpu::VecFloat minPlayerDist(1.5f);
    const rw::math::vpu::Vector3 myPosition = GetSkateboard()->GetTransform().wAxis;
    for (; it != itEnd; ++it)
    {
        IPhysical *other = *it;
        if (other != this)
        {

            if (other->GetFlags() == GetFlags())
            {
                const rw::math::vpu::Vector3 otherPosition = other->GetSkateboard()->GetTransform().wAxis;

                nearestPlayerDistSq = rw::math::vpu::Min(nearestPlayerDistSq, rw::math::vpu::MagnitudeSquared(myPosition - otherPosition));
            }
        }
    }

    if (kDrawCollisionStatusUpdate)
    {
        XCORE_PRINT("Physics", "NearestPlayer is %f metres away.\n", (float)rw::math::vpu::Sqrt(nearestPlayerDistSq));
    }



    if (nearestPlayerDistSq > minPlayerDist * minPlayerDist)
    {



        // Test a sphere just above the board against the living world.
        const rw::math::vpu::VecFloat radius(kLWTestRadius);
        rw::math::vpu::Vector3 testPosition = myPosition;
        testPosition.SetY(myPosition.GetY() + radius);
        LivingWorld::Manager &livingWorld = Sk8::TheSimulation::Get().GetLivingWorldManager();

        if (!livingWorld.DoesAnyPedestrianIntersectSphere(testPosition, radius))
        {

            if (!livingWorld.DoesAnyVehicleIntersectSphere(testPosition, radius))
            {

                if (kDrawCollisionStatusUpdate)
                {
                    XCORE_PRINT("Physics", "Changing to Collide Normally\n");
                }

                CollideNormally();
            }
            else
            {
                if (kDrawCollisionStatusUpdate)
                {
                    XCORE_PRINT("Physics", "Vehicle TOO close!\n");
                }
            }
        }
        else
        {
            if (kDrawCollisionStatusUpdate)
            {
                XCORE_PRINT("Physics", "Pedestrian TOO close!\n");
            }
        }
    }
}

/**
  \brief Copies the animation's per-frame data the physics uses into the processed input.
*/
// 0x82D15130
#line 673
void PhysicalPlayerHiLOD::ProcessAnimOut()
{






    mProcessedPhysIn->mSkateboardFlipped = mAnimOutPhysIn->mBoardIsFlipped;
    mProcessedPhysIn->mTimeDelta = mAnimOutPhysIn->mTimeDelta;
    mProcessedPhysIn->mCompression = mAnimOutPhysIn->mCompression;
    mProcessedPhysIn->mLivingWorldImpulseActive = mAnimOutPhysIn->mLivingWorldImpulseActive;
    mProcessedPhysIn->mLivingWorldImpulse = mAnimOutPhysIn->mLivingWorldImpulse;
    mProcessedPhysIn->mExternalPlayerResetActive = mAnimOutPhysIn->mExternalPlayerResetActive;
    mProcessedPhysIn->mExternalPlayerReset = mAnimOutPhysIn->mExternalPlayerReset;
    mProcessedPhysIn->mTruckTightness = mAnimOutPhysIn->mTruckTightness;
    mProcessedPhysIn->mWheelHardness = mAnimOutPhysIn->mWheelHardness;
}

/**
  \brief Decides whether grinds are illegal: a jump or late trick makes them illegal until the animation's danger
         zone ends (or after kMaxGrindIllegalFrames frames), and passes the result to the processed input.
*/
// 0x82D22400
#line 687
void PhysicalPlayerHiLOD::CheckAllowGrindLogic()
{

    if (mProcessedPhysIn->mPrepareJump)
    {

        mGrindIllegalCount = 0;
        mGrindStartIllegal = true;
    }



    if (mProcessedPhysIn->mLateTrick || mProcessedPhysIn->mStartJump)
    {

        mGrindIllegalCount = 0;
        mGrindIllegal = true;
        mGrindStartIllegal = true;
    }



    if (mGrindStartIllegal)
    {


        if (mProcessedPhysIn->mNoDangerZone || (mDangerZoneLast && !mProcessedPhysIn->mAnimationDangerZone))
        {


            mGrindIllegal = false;
            mGrindStartIllegal = false;
        }

        if (mGrindIllegalCount > kMaxGrindIllegalFrames && !mDangerZoneLast)
        {


            TheDebugOverlay::Get().DrawText2DPersistent(202, 516, xcore::tRGBA::kRed, true, 90, "WARNING! GRIND ILLEGAL TIMED OUT");


            mGrindIllegal = false;
            mGrindStartIllegal = false;
        }

        ++mGrindIllegalCount;
    }

    mNoDangerZoneLast = mProcessedPhysIn->mNoDangerZone;
    mDangerZoneLast = mProcessedPhysIn->mAnimationDangerZone;

    mProcessedPhysIn->mGrindIllegal = mGrindIllegal;
    mProcessedPhysIn->mGrindStartIllegal = mGrindStartIllegal;
}

/**
  \brief How much the heading adjusts towards the velocity: the product of the turn torque graphs at the slope
         (ground normal angle from up, 0 to 1 for 0 to 90 degrees; ignored above 1.2) and at the speed.
  \return The factor.
*/
// 0x82D225E0
#line 738
float PhysicalPlayerHiLOD::CalculateHeadingAdjustFactor()
{







    const rw::math::vpu::VecFloat zero(0.0f);
    const rw::math::vpu::VecFloat maxSlope(1.2f);
    rw::math::vpu::VecFloat slope = rw::math::vpu::ACos(rw::math::vpu::Clamp(mProcessedPhysIn->mGroundNormal.GetY(), rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f)))
                                    / rw::math::vpu::VecFloat(rw::math::vpu::HALF_PI);
    XCORE_ASSERT(slope >= zero);



    if (slope > maxSlope)
    {
        slope = zero;
    }

    const float slopeScalar = TheGlobalAttributeCollection::Get().physics_heading_default->TurnTorqueVsSlope().Evaluate(slope);
    const float maxSpeed = TheGlobalAttributeCollection::Get().physics_heading_default->HeadingAdjustMaxSpeed();
    const float speedScalar = TheGlobalAttributeCollection::Get().physics_heading_default->TurnTorqueVsSpeed().Evaluate(rw::math::vpu::Clamp(fabsf(mProcessedPhysIn->mZSpeed), 0.0f, maxSpeed) / maxSpeed);

    if (kDrawVertTurningInput)
    {

        TheDebugOverlay::Get().DrawText2D(360, 410, xcore::tRGBA::kRed, true, "slopeScalar      = %f", slopeScalar);
        TheDebugOverlay::Get().DrawText2D(360, 400, xcore::tRGBA::kRed, true, "speedScalar      = %f", speedScalar);
    }



    return speedScalar * slopeScalar;
}

/**
  \brief Update stage 2: changes the physics state when the state changer suggests another one, then clears the
         wipeout requests.
*/
// 0x82D22980
#line 776
void PhysicalPlayerHiLOD::Update2_SystemLogic()
{
    CheckForStateChange();
#if defined(SK8_PC)
    PcPhysTrace(true);
#endif
    mWipeout->ClearWipeoutRequests();
}

/**
  \brief Update stage 3: predicts the deck for the skeleton, updates the current physics state and prepares the
         skateboard for the physics step.
*/
// 0x82D34378
#line 785
void PhysicalPlayerHiLOD::Update3_State()
{
    PROFILE_SCOPE(PhysicalPlayerHiLOD_Update3_State);


    ++mStateCount;
    GetSkeleton()->SetPredictedSkateboardPos(mPhysicsState->PredictFutureOfDeck().wAxis);
    GetSkeleton()->ResetPushAbort();
    GetSkateboard()->ResetPushAbort();

    {

        PROFILE_SCOPE(PhysicsState);
        mPhysicsState->Update();
    }
    SK8_MOD_offboard(Mods::OffBoard::AfterStateUpdate(*this);)  // MOD(offboard): SkateboardController::Update (sk83 0x83098868)
    GetSkateboard()->DebugOutput();

    GetSkateboard()->UpdatePrePhysics();

    GetSkateboard()->StoreForceDisplacement();




    mStateTimer += mProcessedPhysIn->mTimeDelta; SK8_MOD_offboard(Mods::OffBoard::PostStateUpdate(*this);)  // MOD(offboard): Biped_Ground::PostUpdate (sk83 stage 0x83098908)
}

#line 813
static cVarBoolRef kMakeDataBad("Physics_ATEST", "kMakeDataBad", "Make Data Bad", false, NULL);
static cVarBoolRef kMakeSkeletonBad("Physics_ATEST", "kMakeSkeletonBad", "Make Skeleton Bad", false, NULL);
static cVarBoolRef kMakeSkateboardBad("Physics_ATEST", "kMakeSkateboardBad", "Make Skateboard Bad", false, NULL);
static cVarBoolRef kMakeSkateboardBadVel("Physics_ATEST", "kMakeSkateboardBadVel", "Make Skateboard BadVel", false, NULL);

/**
  \brief Update stage 4: after the physics step, applies the test cvars that corrupt the bodies, checks the
         skateboard (a bad acceleration requests a wipeout), and runs the post-physics updates of the skeleton
         and the physics state.
*/
// 0x82D38180
#line 823
void PhysicalPlayerHiLOD::Update4_PostEngineAdjust()
{
    PROFILE_SCOPE(PhysicalPlayerHiLOD_PostEngineAdjust);




    if (kMakeDataBad)
    {
        kMakeDataBad.Set(false);
        MakeDataBad();
    }

    if (kMakeSkateboardBad)
    {
        kMakeSkateboardBad.Set(false);
        MakeSkateboardBad();
    }

    if (kMakeSkeletonBad)
    {
        kMakeSkeletonBad.Set(false);
        MakeSkeletonBad();
    }


    if (kMakeSkateboardBadVel)
    {
        kMakeSkateboardBadVel.Set(false);
        MakeSkateboardBadVel();
    }





    if (GetSkateboard()->UpdatePostPhysics() == Skateboard::eSKATEBOARD_BADACCELERATION)
    {
        SK8_MOD_offboard(if (!Mods::OffBoard::IsOffBoardCategory(*this)))  // MOD(offboard): guards the next line: no bad-board wipeout off board (sk83 0x8309BB98)
        mWipeout->RegisterWipeoutRequest(Wipeout::kWipeoutBadSkateboard);
    }

    SK8_MOD_offboard(if (!Mods::OffBoard::SkeletonUpdatePostPhysics(*this)))  // MOD(offboard): HC1 guards the next line: the off-board Skeleton::UpdatePostPhysics in a mod state
    GetSkeleton()->UpdatePostPhysics(mProcessedPhysIn->mTimeDelta);
    mPhysicsState->UpdatePostPhysics();
    GetSkeleton()->UpdatePostPhysics_PostWipeoutCheck(mProcessedPhysIn->mTimeDelta, mWipeout->DoesPlayerRequestWipeout());
}

/**
  \brief Test: corrupts the skeleton and the skateboard.
*/
// 0x82D34550
#line 869
void PhysicalPlayerHiLOD::MakeDataBad()
{
    MakeSkeletonBad();
    MakeSkateboardBad();
}

/**
  \brief Test: gives every skeleton part an infinite transform and velocity.
*/
// 0x82D2C908
#line 875
void PhysicalPlayerHiLOD::MakeSkeletonBad()
{
    XCORE_PRINT("Physics", "Making Skeleton Data Bad\n");


    const rw::math::vpu::VecFloat zero(0.0f);
    const rw::math::vpu::VecFloat bad = rw::math::vpu::VecFloat(1.0f) / zero;
    const float badValue = bad;

    const rw::math::vpu::Matrix44Affine badMatrix(rw::math::vpu::Vector3(badValue, badValue, badValue), rw::math::vpu::Vector3(badValue, badValue, badValue), rw::math::vpu::Vector3(badValue, badValue, badValue), rw::math::vpu::Vector3(badValue, badValue, badValue));
    const rw::math::vpu::Vector3 badVelocity(bad, bad, bad);
    for (SkeletonData::PartIndex partIdx = SkeletonData::FIRST_PART_INDEX; partIdx != SkeletonData::NUM_PHYSICS_BONES; ++partIdx)
    {
        rw::physics::Part &part = GetSkeleton()->GetSkeletonBody()->GetPart(partIdx);
        part.SetTransform(badMatrix);
        part.GetBody()->SetVelocity(badVelocity);
    }
}

/**
  \brief Test: spins the skateboard a quarter turn about its vertical axis, lifts it half a metre and gives it the
         matching angular and upward velocity.
*/
// 0x82D15248
#line 894
void PhysicalPlayerHiLOD::MakeSkateboardBadVel()
{



    const rw::math::vpu::Vector3 lift(0.0f, 0.5f, 0.0f);
    const float timeDelta = mProcessedPhysIn->mTimeDelta;
    const rw::math::vpu::Matrix44Affine rotation = rw::math::vpu::Matrix44AffineFromZRotationAngle(rw::math::vpu::VecFloat(rw::math::vpu::HALF_PI));

    rw::math::vpu::Matrix44Affine transform = GetSkateboard()->GetTransform();
    rw::math::vpu::Vector3 angularVelocity = GetSkateboard()->GetSkateboardBody()->GetDeckAngularVelocity();
    rw::math::vpu::Vector3 velocity = GetSkateboard()->GetDeckVelocity();


    angularVelocity += transform.zAxis * rw::math::vpu::HALF_PI;

    GetSkateboard()->GetSkateboardBody()->GetAssembly()->Part(SkateboardBody::DECK).GetBody()->SetAngularVelocity(angularVelocity);



    const rw::math::vpu::Vector3 position = transform.wAxis;
    transform = rw::math::vpu::Mult(rotation, transform);




    velocity += lift / timeDelta;
    GetSkateboard()->SetVelocity(velocity);

    transform.wAxis = position + lift;
    GetSkateboard()->SetTransform(transform);
}

/**
  \brief Test: gives every skateboard part an infinite transform and velocity.
*/
// 0x82D2CBB8
#line 921
void PhysicalPlayerHiLOD::MakeSkateboardBad()
{
    XCORE_PRINT("Physics", "Making Skateboard Data Bad\n");


    const rw::math::vpu::VecFloat zero(0.0f);
    const rw::math::vpu::VecFloat bad = rw::math::vpu::VecFloat(1.0f) / zero;
    const float badValue = bad;
    const rw::math::vpu::Matrix44Affine badMatrix(rw::math::vpu::Vector3(badValue, badValue, badValue), rw::math::vpu::Vector3(badValue, badValue, badValue), rw::math::vpu::Vector3(badValue, badValue, badValue), rw::math::vpu::Vector3(badValue, badValue, badValue));

    const rw::math::vpu::Vector3 badVelocity(bad, bad, bad);

    for (int part = SkateboardBody::FIRST_PART; part < SkateboardBody::NUM_SKATEBOARD_PARTS; ++part)
    {
        rw::physics::Part &skateboardPart = GetSkateboard()->GetSkateboardBody()->GetAssembly()->Part(part);
        skateboardPart.SetTransform(badMatrix);
        skateboardPart.GetBody()->SetVelocity(badVelocity);
    }
}

/**
  \brief Update stage 5: fills the physics output from the bodies, the systems and the processed input (state,
         motion, pushing, grinds, animation and intents), requests a teleport on unrideable contact, and resets
         the animation output for the next frame.
*/
// 0x82D43A80
#line 945
void PhysicalPlayerHiLOD::Update5_ProcessOutput()
{
    PROFILE_SCOPE(PhysicalPlayerHiLOD_Update5_ProcessOutput);


    GetSkateboard()->FillPhysOut(mPhysOut);
    GetSkeleton()->FillPhysOut(mPhysOut);

    mPumping->FillPhysOut(mPhysOut);
    mGrindManager->FillPhysOut(mPhysOut);
    mTrajectorySelector->FillPhysOut(mPhysOut);
    mReckoning->FillPhysOut(mPhysOut);
    mStateChanger->FillPhysOut(mPhysOut);


    mPhysOut->GetState()->SetIsManualBraking(mProcessedPhysIn->mIsManualBraking);
    mPhysOut->GetState()->SetIsFootBraking(mProcessedPhysIn->mIsFootBraking);
    mPhysOut->GetState()->SetIsPhysicallyPushing(mProcessedPhysIn->mIsPhysicallyPushing);
    mPhysOut->GetState()->SetIsGenerallyPushing(mProcessedPhysIn->mIsGenerallyPushing);
    mPhysOut->GetState()->SetIsGenerallyBraking(mProcessedPhysIn->mIsGenerallyBraking);
    mPhysOut->GetState()->SetIsDebugRenderPlayer(mOwner->IsLocalPlayer());










    mPhysOut->GetState()->SetStateUpdateCount(mStateCount);
    mPhysOut->GetState()->SetCollideWithWorldOnly(mCollideWithWorldOnly);
    mPhysOut->GetState()->SetApplyPinningOptimizations(mProcessedPhysIn->mApplyPinningOptimizations);
    mPhysOut->GetState()->SetHasJustTeleported(mProcessedPhysIn->mJustTeleported);
    mPhysOut->GetAir()->SetIsPreparingToJump(mProcessedPhysIn->mPrepareJump);
    mPhysOut->GetAir()->SetIsStartingToJump(mProcessedPhysIn->mStartJump);
    mPhysOut->GetGround()->SetTurn(mProcessedPhysIn->mTurn);
    mPhysOut->GetGround()->SetLastGroundPos(mProcessedPhysIn->mGroundPos);
    mPhysOut->GetState()->SetIsWipingOut(mProcessedPhysIn->mIsWipingOut);
    mPhysOut->GetState()->SetIsManual(mProcessedPhysIn->mBalance != 0.0f);
    mPhysOut->GetState()->SetPhysicsState(mPhysicsState->GetType());
    mPhysOut->GetState()->SetPhysicsRequestsWipeout(mWipeout->DoesPlayerRequestWipeout());
    mPhysOut->GetSkateboardMotion()->SetHeadingAdjustFactor(mProcessedPhysIn->mHeadingAdjustFactor);
    mPhysOut->GetSkateboardMotion()->SetSkateboardFlipped(mProcessedPhysIn->mSkateboardFlipped);
    mPhysOut->GetSkateboardMotion()->SetAnimPushSpeed(mProcessedPhysIn->mAnimPushSpeed);
    mPhysOut->GetSkateboardMotion()->SetIsPhysicallyPushing(mProcessedPhysIn->mIsPhysicallyPushing);



    const ePhysicsState physicsState = mPhysicsState->GetType();
    mPhysOut->GetAir()->SetIsSkateboardAirborne(PhysicsState::IsAirState(physicsState) && GetPhysOutVar(mPhysOut, Collision, NumWheelsInContact) == 0);
    mPhysOut->GetState()->SetPhysicsStateCategory(PhysicsState::GetPhysicsCategory(physicsState));
    mPhysOut->GetState()->SetUpdateCount(mUpdateCount);
    mPhysOut->GetPhysics()->SetTimestep(mProcessedPhysIn->mTimeDelta);

    if (mProcessedPhysIn->mIsPhysicallyPushing)
    {
        // How far the board lags behind the animation's push this frame.
        mPhysOut->GetSkateboardReckoning()->SetContactErrorDist((mProcessedPhysIn->mAnimPushSpeed - GetPhysOutVar(mPhysOut, SkateboardMotion, SkateboardZSpeed)) * mAnimOutPhysIn->mTimeDelta);
    }
    else
    {

        mPhysOut->GetSkateboardReckoning()->SetContactErrorDist(0.0f);
    }



    mPhysicsState->FillPhysOut(mPhysOut);
    SK8_MOD_offboard(Mods::OffBoard::FillPhysOut(*this);)  // MOD(offboard): PhysOut_OffBoard + the shared blocks off board

    const eGrindSubstate grindSubstate = GetPhysOutVar(mPhysOut, Grinds, GrindSubstate);
    const bool isGrinding = grindSubstate == GRIND_SUBSTATE_CONTACT || grindSubstate == GRIND_SUBSTATE_INVOLUNTARY_EXIT;



    mPhysOut->GetGrinds()->SetIsGrinding(isGrinding);
    mPhysOut->GetTrick()->SetCurrentAnimData(mAnimOutPhysIn->mTrickData);
    mPhysOut->GetAnimation()->SetInputTurn(mProcessedPhysIn->mTurn);
    mPhysOut->GetAnimation()->SetInputKickturn(mProcessedPhysIn->mSpin);


    mPhysOut->GetAnimation()->SetCentreOfMassToDeck(rw::math::vpu::Dot(GetPhysOutVar(mPhysOut, SystemReckoning, CentreOfMass) - GetPhysOutVar(mPhysOut, SkateboardReckoning, Transform).wAxis,
                                                                       GetPhysOutVar(mPhysOut, SystemReckoning, UpVector)));
    mPhysOut->GetAnimation()->SetIsRidingSwitch(mAnimOutPhysIn->mIsRidingSwitch);
    mPhysOut->GetAnimation()->SetIsRidingFakie(mAnimOutPhysIn->mIsRidingFakie);
    mPhysOut->GetAnimation()->SetIsRegularStance(mAnimOutPhysIn->mIsRegularStance);
    mPhysOut->GetAnimation()->SetIsNoInput(mProcessedPhysIn->mIsNoInput);
    mPhysOut->GetAnimation()->SetTimeSinceLastInput(mProcessedPhysIn->mTimeSinceLastInput);
    mPhysOut->GetAnimation()->SetIsGenerallyPushing(mProcessedPhysIn->mIsGenerallyPushing);






    // A push with the front foot (relative to the stance) is a mongo push.
    bool pushMongo = false;
    bool pushRegular = false;
    if (mProcessedPhysIn->mIsPhysicallyPushing)
    {

        if (mProcessedPhysIn->mIsGenerallyPushingRightFoot == (mAnimOutPhysIn->mIsRegularStance == mAnimOutPhysIn->mIsRidingSwitch))
        {
            pushMongo = true;
        }
        else
        {
            pushRegular = true;
        }
    }

    // The animation is told only when a push starts.
    if (!mPushedMongo && pushMongo)
    {
        mPhysOut->GetAnimation()->SetPushMongo(true);
    }
    else if (!mPushedRegular && pushRegular)
    {
        mPhysOut->GetAnimation()->SetPushRegular(true);
    }


    mPushedMongo = pushMongo;
    mPushedRegular = pushRegular;

    mPhysOut->GetIntents()->SetIsGenerallyDoingCoffin(mProcessedPhysIn->mIsGenerallyDoingCoffin);
    mPhysOut->GetIntents()->SetIsGenerallyGrabbing(mProcessedPhysIn->mIsGrabbing);

    if (!GetPhysOutVar(mPhysOut, State, PhysicsRequestedTeleport))
    {

        bool unrideableContact = false;
        if (GetPhysOutVar(mPhysOut, Collision, PhysicsSurfaceType) == pegasus::ePhysicsSurfaceType_Unrideable)
        {

            XCORE_PRINT("Physics", "Skateboard is on an unridable surface!\n");
            unrideableContact = true;
        }









        if (!unrideableContact)
        {

            unrideableContact = GetPhysOutVar(mPhysOut, Collision, SkeletonCollisionInfo).HasHitUnrideableSurface();
        }



        if (unrideableContact)
        {

            mPhysOut->GetState()->SetPhysicsRequestedTeleport(true);
        }
    }





    ProcessIntentsForPhysOut();















    mAnimOut->FillPhysOut(mPhysOut);
#if defined(SK8_PC)
    PcPhysTrace(false);
#endif
    mAnimOut->Reset();
    ++mUpdateCount;
}

#if defined(SK8_PC)
/**
  \brief PC debug aid (not in the binary): SK8_PHYS_TRACE=<file> writes one line per physics update of every
  skater ("p=<id>L" is the local player): game tick, time step, physics state, deck position / velocity / speed,
  wheels in contact, ground normal, centre of mass, the push (physically pushing, the animation's push speed, the
  body speed), the manual balance and the wipeout requests of this update (WR:"<name>"); with requestsOnly (called before
  ClearWipeoutRequests, after the state change) a "req" line when this update's checks requested a wipeout.
*/
void PhysicalPlayerHiLOD::PcPhysTrace(bool requestsOnly) const
{
    static FILE *sFile = NULL;
    static bool sChecked = false;
    if (!sChecked)
    {
        sChecked = true;
        const char *path = getenv("SK8_PHYS_TRACE");
        if (path != NULL && path[0] != 0)
            sFile = fopen(path, "w");
    }
    if (sFile == NULL)
        return;
    if (requestsOnly)
    {
        bool any = false;
        for (int i = 0; i < 23; ++i)
            any = any || mWipeout->DoesPlayerRequestWipeoutOfType((Wipeout::WipeoutType)i);
        if (!any)
            return;
        fprintf(sFile, "req p=%d%s t=%u st=%s", GetPlayerID(), mOwner->IsLocalPlayer() ? "L" : "", Sk8::TheSimulation::Get().GetGameTick(),
                mPhysicsState->GetTypeString());
    }
    else
    {
    const rw::math::vpu::Vector3 pos = GetPhysOutVar(mPhysOut, SkateboardReckoning, Transform).wAxis;
    const rw::math::vpu::Vector3 vel = GetSkateboard()->GetDeckVelocity();
    const rw::math::vpu::Vector3 com = GetPhysOutVar(mPhysOut, SystemReckoning, CentreOfMass);
    const rw::math::vpu::Vector3 &gn = mProcessedPhysIn->mGroundNormal;
    fprintf(sFile, "p=%d%s t=%u dt=%.5f st=%s pos=%.3f,%.3f,%.3f vel=%.3f,%.3f,%.3f spd=%.3f zs=%.3f wh=%d gn=%.3f,%.3f,%.3f com=%.3f,%.3f,%.3f push=%d aps=%.3f abs=%.3f bal=%.3f",
            GetPlayerID(), mOwner->IsLocalPlayer() ? "L" : "", Sk8::TheSimulation::Get().GetGameTick(), mProcessedPhysIn->mTimeDelta, mPhysicsState->GetTypeString(),
            pos.GetX().GetFloat(), pos.GetY().GetFloat(), pos.GetZ().GetFloat(),
            vel.GetX().GetFloat(), vel.GetY().GetFloat(), vel.GetZ().GetFloat(),
            GetPhysOutVar(mPhysOut, SkateboardMotion, DeckSpeed), GetPhysOutVar(mPhysOut, SkateboardMotion, SkateboardZSpeed),
            GetPhysOutVar(mPhysOut, Collision, NumWheelsInContact),
            gn.GetX().GetFloat(), gn.GetY().GetFloat(), gn.GetZ().GetFloat(),
            com.GetX().GetFloat(), com.GetY().GetFloat(), com.GetZ().GetFloat(), mProcessedPhysIn->mIsPhysicallyPushing ? 1 : 0, mProcessedPhysIn->mAnimPushSpeed, mProcessedPhysIn->mAbsBodySpeed, mProcessedPhysIn->mBalance);
    }
    for (int i = 0; i < 23; ++i)
    {
        if (mWipeout->DoesPlayerRequestWipeoutOfType((Wipeout::WipeoutType)i))
            fprintf(sFile, " WR:%s", kWipeoutNames[i]);
    }
    fputs("\n", sFile);
    fflush(sFile);
}
#endif

/**
  \brief Tells the physics output whether the motion graph's intents include pushing.
*/
// 0x82D41B80
#line 1129
void PhysicalPlayerHiLOD::ProcessIntentsForPhysOut()
{



    static const Util::FastString<36> pushing("PUSHING");
    mPhysOut->GetIntents()->SetIsPushing(mAnimOutPhysIn->motionGraphIntents.find(pushing) != mAnimOutPhysIn->motionGraphIntents.end());
}

/**
  \brief Whether session points are enabled: always offline, online only outside online races.
  \return True when session points may be used.
*/
// 0x82D229C8
#line 1142
bool IsSessionPointEnabled()
{

    if (Sk8::TheSimulation::Get().IsNetworkGame())
    {

        return !Sk8::Net::IsInOnlineRace();
    }


    return true;
}

/**
  \brief Updates the physics output conditioners.
  \param externalInput  The game's input to the conditioners.
*/
// 0x82D0CB28
#line 1153
void PhysicalPlayerHiLOD::UpdateConditioners(const PhysOutConditionerExternalInput &externalInput)
{
    mPhysOutConditioners->UpdateAll(externalInput);
}

/**
  \brief Switches to the state the state changer suggests, when it differs from the current one.
*/
// 0x82D155B0
#line 1160
void PhysicalPlayerHiLOD::CheckForStateChange()
{
    const ePhysicsState currentState = mPhysicsState->GetType();
    const ePhysicsState suggestedState = mStateChanger->CalcSuggestedState(currentState);

    if (suggestedState != currentState)
    {

        mFramesSinceJump = 100;

        SetPhysicsState(suggestedState);
    }
}

/**
  \brief Leaves the current physics state and enters newState (which must differ from it).
  \param newState  The state to change to.
*/
// 0x82D0CB38
#line 1175
void PhysicalPlayerHiLOD::SetPhysicsState(ePhysicsState newState)
{
    XCORE_ASSERT(newState != GetPhysicsStateType());

    mStateTimer = 0.0f;
    mStateCount = 0;
    mProcessedPhysIn->mStateTimer = 0.0f;
    mProcessedPhysIn->mLastPhysicsState = mPhysicsState->GetType();

    mProcessedPhysIn->mNextPhysicsState = mProcessedPhysIn->mCurrentPhysicsState = newState;
    SK8_MOD_offboard(if (Mods::OffBoard::SetPhysicsState(*this, newState)) return;)  // MOD(offboard): states 800..803, SkateboardController
    mPhysicsState->Exit();

    switch (newState)
    {

        case PHYSICS_STATE_SLEEPING:            mPhysicsState = mPhysState_Sleeping;            break;
        case PHYSICS_STATE_PHYSICS_GROUND:      mPhysicsState = mPhysState_PhysicsGround;       break;
        case PHYSICS_STATE_SLIDE_GROUND:        mPhysicsState = mPhysState_SlideGround;         break;
        case PHYSICS_STATE_REVERT_GROUND:       mPhysicsState = mPhysState_RevertGround;        break;
        case PHYSICS_STATE_GROUND_ANIMATION:    mPhysicsState = mPhysState_GroundAnimation;     break;
        case PHYSICS_STATE_PHYSICS_AIR:         mPhysicsState = mPhysState_PhysicsAir;          break;
        case PHYSICS_STATE_KNOWN_AIR:           mPhysicsState = mPhysState_KnownAir;            break;
        case PHYSICS_STATE_GRIND_BOARDSLIDE:    mPhysicsState = mPhysState_Grind_Boardslide;    break;
        case PHYSICS_STATE_GRIND_5050:          mPhysicsState = mPhysState_Grind_5050;          break;
        case PHYSICS_STATE_GRIND_TIPSLIDE:      mPhysicsState = mPhysState_Grind_Tipslide;      break;
        case PHYSICS_STATE_GRIND_5_O:           mPhysicsState = mPhysState_Grind_5_O;           break;
        case PHYSICS_STATE_GRIND_BACKSLASH:     mPhysicsState = mPhysState_Grind_Backslash;     break;
        case PHYSICS_STATE_WIPEOUT_GROUND:      mPhysicsState = mPhysState_WipeoutGround;       break;
        case PHYSICS_STATE_NONSPECIFIC:         mPhysicsState = mPhysState_Nonspecific;         break;
        case PHYSICS_STATE_TELEPORTING:         mPhysicsState = mPhysState_Teleporting;         break;
        case PHYSICS_STATE_FOLLOW_PATH:         mPhysicsState = mPhysState_FollowPath;          break;
        default:

            XCORE_ASSERT(0);
            break;
    }

    mPhysicsState->Enter();
}

#line 1217
static cVarBoolRef kShowSkateboardCollision("Physics_Debug", "kShowSkateboardCollision", "Draw Skateboard Collision", false, NULL);
static cVarBoolRef kDrawTrajectoryInfo("Physics_Debug", "kDrawTrajectoryInfo", "Draw Trajectory Info", false, NULL);
static cVarBoolRef kbShowUpVector("Physics_Debug", "kbShowUpVector", "Show Up Vector", false, NULL);
static cVarBoolRef kbShowGroundNormal("Physics_Debug", "kbShowGroundNormal", "Show Ground Normal", false, NULL);
static cVarBoolRef kbShowDynamicUp("Physics_Debug", "kbShowDynamicUp", "Show Dynamic Up", false, NULL);

/**
  \brief Draws the physics state names, the last jump's distances (kDrawTrajectoryInfo), the skateboard and the
         skeleton, the current state's debug draw and the up vectors the cvars select.
*/
// 0x82D22A78
#line 1224
void PhysicalPlayerHiLOD::DebugDraw() const
{


    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();


    const char *grindGeometryName;
    if (PhysicsState::GetPhysicsCategory(mPhysicsState->GetType()) == PHYSICS_CATEGORY_GRIND)
    {
        const eGrindGeometryType grindGeometryType = mProcessedPhysIn->mGrindInvestigation.mGrindGeometry.mGrindGeometryType;



        grindGeometryName = grindGeometryType == GRIND_GEOMETRY_TYPE_FAT_RAIL ? "(FAT RAIL)" : grindGeometryType == GRIND_GEOMETRY_TYPE_THIN_RAIL ? "(THIN RAIL)" : grindGeometryType == GRIND_GEOMETRY_TYPE_LEDGE ? "(LEDGE)" : "(?TYPE?)";
    }
    else
    {
        grindGeometryName = " ";
    }


    overlay.DrawText2D(40, 80, xcore::tRGBA(0.0f, 0.7f, 1.0f, 1.0f), true, "%s %s", mPhysicsState->GetTypeString(), grindGeometryName);


    const eFilteredPhysicsState filteredState = GetPhysOutVar(mPhysOut, Filtered, FilteredPhysicsState);
    const char *filteredStateName = filteredState == FILTERED_PHYSICS_STATE_GROUND ? "Phys Filtered - Ground"
                                  : filteredState == FILTERED_PHYSICS_STATE_AIR ? "Phys Filtered - Air"
                                  : filteredState == FILTERED_PHYSICS_STATE_GRIND ? "Phys Filtered - Grind"
                                  : filteredState == FILTERED_PHYSICS_STATE_WIPEOUT ? "Phys Filtered - Wipeout"
                                  : filteredState == FILTERED_PHYSICS_STATE_TELEPORT ? "Phys Filtered - Teleport"
                                  : "Phys Filtered - UNLABELED";
    TheDebugOverlay::Get().DrawText2D(40, 100, xcore::tRGBA(0.0f, 0.7f, 1.0f, 1.0f), true, filteredStateName);

    if (kDrawTrajectoryInfo)
    {
        // The ground point, and the last jump (its start and end, the distances) while it is still large.
        overlay.DrawBox(rw::math::vpu::Matrix44Affine(rw::math::vpu::GetVector3_XAxis(), rw::math::vpu::GetVector3_YAxis(), rw::math::vpu::GetVector3_ZAxis(), mProcessedPhysIn->mGroundPos),
                        rw::math::vpu::Vector3(0.05f, 0.05f, 0.05f), xcore::tRGBA::kRed, xcore::tRGBA::kRed, 1);

        if (rw::math::vpu::MagnitudeSquared(mGroundPosDelta) > 0.5f)
        {
            const rw::math::vpu::Vector3 &jumpDelta = mGroundPosDelta;


            const rw::math::vpu::VecFloat yDistance = rw::math::vpu::Abs(jumpDelta.GetY());



            const rw::math::vpu::Vector3 &endPos = mGroundPos;



            const rw::math::vpu::Vector3 startPos = endPos - jumpDelta;
            rw::math::vpu::Vector3 xzDelta = jumpDelta;
            xzDelta.SetY(0.0f);
            const rw::math::vpu::VecFloat distance = rw::math::vpu::Magnitude(jumpDelta);
            const rw::math::vpu::VecFloat xzDistance = rw::math::vpu::Magnitude(xzDelta);
            overlay.DrawBox(rw::math::vpu::Matrix44Affine(rw::math::vpu::GetVector3_XAxis(), rw::math::vpu::GetVector3_YAxis(), rw::math::vpu::GetVector3_ZAxis(), startPos),
                            rw::math::vpu::Vector3(0.02f, 0.2f, 0.2f), xcore::tRGBA(0.25f, 1.0f, 0.2f, 0.5f), xcore::tRGBA(0.25f, 1.0f, 0.0f, 0.5f), 60);
            overlay.DrawBox(rw::math::vpu::Matrix44Affine(rw::math::vpu::GetVector3_XAxis(), rw::math::vpu::GetVector3_YAxis(), rw::math::vpu::GetVector3_ZAxis(), endPos),
                            rw::math::vpu::Vector3(0.2f, 0.2f, 0.2f), xcore::tRGBA(0.25f, 1.0f, 0.2f, 0.5f), xcore::tRGBA(0.25f, 1.0f, 0.0f, 0.5f), 60);
            overlay.DrawLine3D(mGroundPos - mGroundPosDelta, mGroundPos, 4, xcore::tRGBA(0.25f, 1.0f, 0.2f, 1.0f), 60);




            overlay.DrawRectangle(rw::math::vpu::Vector2(184.0f, 281.0f), rw::math::vpu::Vector2(460.0f, 400.0f), xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f), xcore::tRGBA(0.75f, 0.5f, 0.25f, 0.8f), 60);

            overlay.DrawText2DPersistent(200, 300, xcore::tRGBA(0.25f, 1.0f, 0.2f, 1.0f), true, 60, "start pos   (%1.3f, %1.3f, %1.3f)", (float)startPos.GetX(), (float)startPos.GetY(), (float)startPos.GetZ());
            overlay.DrawText2DPersistent(200, 320, xcore::tRGBA(0.25f, 1.0f, 0.2f, 1.0f), true, 60, "end pos     (%1.3f, %1.3f, %1.3f)", (float)endPos.GetX(), (float)endPos.GetY(), (float)endPos.GetZ());
            overlay.DrawText2DPersistent(200, 340, xcore::tRGBA(0.25f, 1.0f, 0.2f, 1.0f), true, 60, "distance    (%1.3f)", (float)distance);
            overlay.DrawText2DPersistent(200, 360, xcore::tRGBA(0.25f, 1.0f, 0.2f, 1.0f), true, 60, "Y Distance  (%1.3f)", (float)yDistance);
            overlay.DrawText2DPersistent(200, 380, xcore::tRGBA(0.25f, 1.0f, 0.2f, 1.0f), true, 60, "XZ Distance (%1.3f)", (float)xzDistance);
        }
    }





    if (kShowSkateboardCollision)
    {
        mSkateboard->DebugDraw();
    }


    mSkeleton->DebugDraw();

    if (mPhysicsState != NULL)
    {
        mPhysicsState->DebugDraw();
    }



    const rw::math::vpu::Vector3 deckPosition = GetPhysOutVar(mPhysOut, SkateboardReckoning, DeckPosition);

    Attrib::Gen::physics_reckoning attribs(PHYSICS_COLLECTION_DEFAULT, 0);

    if (kbShowDynamicUp)
    {


        overlay.DrawArrow(deckPosition, deckPosition + GetPhysOutVar(mPhysOut, Ground, DynamicUpVector), xcore::tRGBA(1.0f, 0.8f, 0.0f, 1.0f), xcore::tRGBA::kBlack, 1);
    }


    if (kbShowGroundNormal)
    {


        overlay.DrawArrow(deckPosition, deckPosition + GetPhysOutVar(mPhysOut, Ground, GroundUpVector), xcore::tRGBA::kBlack, xcore::tRGBA(0.2f, 1.0f, 0.1f, 1.0f), 1);
    }


    if (kbShowUpVector)
    {

        overlay.DrawArrow(deckPosition, deckPosition + GetPhysOutVar(mPhysOut, SystemReckoning, UpVector), xcore::tRGBA::kRed, xcore::tRGBA::kWhite, 1);
    }
}

/**
  \brief The owner's player ID.
  \return The player ID.
*/
// 0x82D0D3D8
#line 1332
int PhysicalPlayerHiLOD::GetPlayerID() const
{
    return mOwner->GetPlayerID();
}

/**
  \brief The owner's simulation flags.
  \return The flags.
*/
// 0x82D0D3F8
#line 1337
Sk8::SimulationFlags PhysicalPlayerHiLOD::GetFlags() const
{
    return mOwner->GetFlags();
}

/**
  \brief The animation's world pose buffer.
  \return The pose buffer.
*/
// 0x82D0D418
#line 1342
rw::math::vpu::Matrix44Affine *PhysicalPlayerHiLOD::GetPoseBuffer()
{
    return mAnimOutPhysIn->poseBuffer;
}

/**
  \brief The animation's world pose buffer.
  \return The pose buffer.
*/
// 0x82D0D428
#line 1347
const rw::math::vpu::Matrix44Affine *PhysicalPlayerHiLOD::GetPoseBuffer() const
{
    return mAnimOutPhysIn->poseBuffer;
}

/**
  \brief The animation's local pose buffer.
  \return The local pose buffer.
*/
// 0x82D0D438
#line 1352
rw::math::vpu::Matrix44Affine *PhysicalPlayerHiLOD::GetLocalPoseBuffer()
{
    return mAnimOutPhysIn->localPoseBuffer;
}

/**
  \brief The animation's local pose buffer.
  \return The local pose buffer.
*/
// 0x82D0D448
#line 1357
const rw::math::vpu::Matrix44Affine *PhysicalPlayerHiLOD::GetLocalPoseBuffer() const
{
    return mAnimOutPhysIn->localPoseBuffer;
}

/**
  \brief Teleports the player once the physics output says a teleport finished.
*/
// 0x82D2CE20
#line 1362
void PhysicalPlayerHiLOD::CheckForTeleport()
{

    if (GetPhysOutVar(mPhysOut, State, IsTeleportFinished))
    {
        XCORE_ASSERT(GetPhysOutVar( mPhysOut, SkateboardMotion, DidTeleport));


        const rw::math::vpu::Matrix44Affine mtx = GetPhysOutVar(mPhysOut, SkateboardMotion, TeleportTransform);
        TeleportPlayerNow(mtx);
    }
}

/**
  \brief Teleports the player: the board to mtx (upright, heading kept, a little above it), the
         systems, skeleton and conditioners reset, the teleport's exit state entered, a bread crumb dropped, and
         the collision mode chosen again.
  \param mtx  Where to put the board.
*/
// 0x82D237C0
#line 1375
void PhysicalPlayerHiLOD::TeleportPlayerNow(const rw::math::vpu::Matrix44Affine &resetTransform)
{
    XCORE_SPAM("Player teleporting to (%f %f %f)\n", (float)resetTransform.wAxis.GetX(), (float)resetTransform.wAxis.GetY(), (float)resetTransform.wAxis.GetZ());







    // Keep only the heading of the reset transform: the board is put down upright.
    rw::math::vpu::Matrix44Affine modifiedtransform = rw::math::vpu::GetMatrix44Affine_Identity();
    rw::math::vpu::Vector3 heading = resetTransform.zAxis;
    heading.SetY(0.0f);
    const rw::math::vpu::VecFloat headingLength = rw::math::vpu::Magnitude(heading);


    if (headingLength > rw::math::vpu::VecFloat(0.001f))
    {








        modifiedtransform.yAxis = rw::math::vpu::GetVector3_YAxis();
        modifiedtransform.zAxis = heading / headingLength;
        modifiedtransform.xAxis = rw::math::vpu::Cross(modifiedtransform.yAxis, modifiedtransform.zAxis);
        modifiedtransform = rw::math::vpu::OrthoNormalize(modifiedtransform);
    }







    static const rw::math::vpu::Vector3 UpABit(0.0f, 0.1f, 0.0f);













    modifiedtransform.wAxis = resetTransform.wAxis + UpABit;
    mLastSpin = 0.0f;
    mFramesSpinningTheSameWay = 0;
    mAllowJump = true;
    mJustTeleported = true;
    mNoDangerZoneLast = false;
    mDangerZoneLast = false;
    mGrindIllegal = false;
    mGrindStartIllegal = false;
    const ePhysicsState exitState = GetPhysOutVar(mPhysOut, State, TeleportExitState);
    mPhysOut->Reset();
    mSkateboard->TeleportReset(modifiedtransform);

    ResetSystems();

    mSkeleton->TeleportReset();

    mWipeout->SetInvincibleTime(0.4f);


    mPhysOutConditioners->ResetAll();

    SetPhysicsState(exitState);

    GetSkateboard()->SetStandard();


    mOwner->GetBreadCrumbSystem()->DropBreadCrumb(modifiedtransform);

    if (!Sk8::TheSimulation::Get().IsNetworkGame())
    {
        CollideWithWorldOnly();
    }
    else
    {
        CollideNormally();
    }
}

/**
  \brief Makes the board and skeleton collide with the world only (not with other players or the living world).
*/
// 0x82D0D458
#line 1456
void PhysicalPlayerHiLOD::CollideWithWorldOnly()
{

    mCollideWithWorldOnly = true;
    mSkateboard->CollideWithWorldOnly();
    mSkeleton->CollideWithWorldOnly();
}

/**
  \brief Makes the board and skeleton collide with everything again.
*/
// 0x82D0D4B0
#line 1463
void PhysicalPlayerHiLOD::CollideNormally()
{

    mCollideWithWorldOnly = false;
    mSkateboard->CollideNormally();
    mSkeleton->CollideNormally();
}

/**
  \brief While fading out: collisions with the world only, without the collision status checks that would switch
         back (mCollideWithWorldOnly stays clear).
*/
// 0x82D0D508
#line 1472
void PhysicalPlayerHiLOD::DisableNonWorldCollisionsForFadeout()
{






    mCollideWithWorldOnly = false;
    mSkateboard->CollideWithWorldOnly();
    mSkeleton->CollideWithWorldOnly();
}

/**
  \brief Resets the reckoning (ground states upright, heading from the board), the wipeout, the trajectory
         selector and the state changer.
*/
// 0x82D0D560
#line 1484
void PhysicalPlayerHiLOD::ResetSystems()
{
    mReckoning->Reset();
    mReckoning->UpdateGroundStates(rw::math::vpu::GetVector3_YAxis(), rw::math::vpu::GetVector3_YAxis(), mSkateboard->GetTransform().zAxis);
    mWipeout->Reset();
    mTrajectorySelector->Reset();
    mStateChanger->TeleportReset();
}

// Adds a value to the log's checksum and logs it under its own name.
#define PHYSICALPLAYER_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

/**
  \brief Logs the player for network synchronization checks: at the high level also the bodies and systems, at
         the medium and high levels the current state and the player's own values.
  \param log  The sync log.
*/
// 0x82D23C08
#line 1496
void PhysicalPlayerHiLOD::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "PhysicalPlayerHiLOD", TableSyncToken::PUSH));

    switch (log.GetSyncLevel())
    {
        case Sk8::SyncLog::SL_High:
        {
            mSkateboard->GetSyncLog(log);
            mSkeleton->GetSyncLog(log);

            mReckoning->GetSyncLog(log);
            mPumping->GetSyncLog(log);

            mProcessedPhysIn->GetSyncLog(log);

            mTrajectorySelector->GetSyncLog(log);

            GetPhysOut()->GetSyncLog(log);
        }
        // Fall through: the high level logs everything the medium level does.
        case Sk8::SyncLog::SL_Med:
        {
            if (mPhysicsState != NULL)
            {
                const int currentStateType = mPhysicsState->GetType();
                DoCRC(log, currentStateType);
                log.AddToken(MakeValueToken(log, "CurrentStateType", static_cast<int>(mPhysicsState->GetType())));
                mPhysicsState->GetSyncLog(log);
            }


            PHYSICALPLAYER_SYNC_VALUE(mPrepareJumpVel);
            PHYSICALPLAYER_SYNC_VALUE(mGroundPos);
            PHYSICALPLAYER_SYNC_VALUE(mGroundPosDelta);
            PHYSICALPLAYER_SYNC_VALUE(mGroundVelDamped);
            PHYSICALPLAYER_SYNC_VALUE(mConsiderMultipleTrajectories);
            PHYSICALPLAYER_SYNC_VALUE(mAllowJump);
            PHYSICALPLAYER_SYNC_VALUE(mGroundStateCount);
            PHYSICALPLAYER_SYNC_VALUE(mFramesSinceJump);
            PHYSICALPLAYER_SYNC_VALUE(mStateCount);
            PHYSICALPLAYER_SYNC_VALUE(mUpdateCount);
            PHYSICALPLAYER_SYNC_VALUE(mTimeInState);
            PHYSICALPLAYER_SYNC_VALUE(mStateTimer);
            PHYSICALPLAYER_SYNC_VALUE(mTimeSinceLastInput);
            PHYSICALPLAYER_SYNC_VALUE(mTimeOnGround);
            PHYSICALPLAYER_SYNC_VALUE(mCollideWithWorldOnly);
            break;
        }
        default:
            break;
    }

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef PHYSICALPLAYER_SYNC_VALUE

} // namespace Physics
} // namespace Sk8
