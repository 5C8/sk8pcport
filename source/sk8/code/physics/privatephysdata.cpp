// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ProcessedPhysIn (the physics input processed for one update): reset and sync logging; the
/// grind approach reckoning's constructor.
#include "privatephysdata.h"

#include "physics/physicsworld.h"
#include "sim/sim.h"
#include "util/synclog.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Puts every input back to its start value: identity frames, zero vectors, no flags (except
         considering multiple trajectories), invalid states, the world's gravity.
*/
// 0x82D18AB0
void ProcessedPhysIn::Reset()
{
    mSkateboardOrientation = rw::math::vpu::GetMatrix44Affine_Identity();
    mDeckTransform = rw::math::vpu::GetMatrix44Affine_Identity();
    mEffectiveTransform = rw::math::vpu::GetMatrix44Affine_Identity();
    mBodyXAxis = rw::math::vpu::GetVector3_XAxis();
    mBodyYAxis = rw::math::vpu::GetVector3_YAxis();
    mBodyZAxis = rw::math::vpu::GetVector3_ZAxis();
    mBodyZDirection = rw::math::vpu::GetVector3_ZAxis();
    mBodyYDirection = rw::math::vpu::GetVector3_YAxis();
    mVelocity = rw::math::vpu::GetVector3_Zero();
    mSurfaceVelocity = rw::math::vpu::GetVector3_Zero();
    mZAxisVelocity = rw::math::vpu::GetVector3_Zero();
    mZAxisVelocityDir = rw::math::vpu::GetVector3_Zero();
    mGroundNormal = rw::math::vpu::GetVector3_Zero();
    mGroundPos = rw::math::vpu::GetVector3_Zero();
    mGroundPosAllStates = rw::math::vpu::GetVector3_Zero();
    mGroundVelDamped = rw::math::vpu::GetVector3_Zero();
    mDynamicUpVector = rw::math::vpu::GetVector3_Zero();
    mUpVector = rw::math::vpu::GetVector3_YAxis();
    mJumpNormal = rw::math::vpu::GetVector3_YAxis();
    mCentreOfMass = rw::math::vpu::GetVector3_Zero();
    mCentreOfMassVelocity = rw::math::vpu::GetVector3_Zero();
    mBallSpringOffset = rw::math::vpu::GetVector3_Zero();
    mPrepareJumpVel = rw::math::vpu::GetVector3_Zero();
    mDeckAngularVelocity = rw::math::vpu::GetVector3_Zero();
    mCollisionHookToHips = rw::math::vpu::GetVector3_Zero();
    mComToDeck = rw::math::vpu::GetVector3_Zero();
    mComToDeckDelta = rw::math::vpu::GetVector3_Zero();
    mEmpericalDeckAcceleration = rw::math::vpu::GetVector3_Zero();
    mEmpericalDeckVelocity = rw::math::vpu::GetVector3_Zero();
    mWipeoutImpulse = rw::math::vpu::GetVector3_Zero();
    // Cleared twice, and mAntiFlipTorque not at all (as in the binary).
    mWipeoutImpulse = rw::math::vpu::GetVector3_Zero();
    mAIPhysicsInput.Reset();
    mIsFootBraking = false;
    mIsManualBraking = false;
    mIsGenerallyBraking = false;
    mIsGenerallyPushing = false;
    mIsGenerallyPushingRightFoot = false;
    mIsPhysicallyPushing = false;
    mIsLeavingPush = false;
    mIsLeavingBrake = false;
    mStartJump = false;
    mPrepareJump = false;
    mSkateboardFlipped = false;
    mSkateboardOrientationValid = false;
    mIsWipingOut = false;
    mIsATruckInContact = false;
    mIsDeckInContact = false;
    mIsSkeletonInContact = false;
    mConsiderMultipleTrajectores = true;
    mIsNoseLifting = false;
    mIsTailLifting = false;
    mTrajectorySelectorReady = false;
    mIsGrindOnFront = false;
    mGrindJump = false;
    mTopFaceButtonPressed = false;
    mLeftAnalogStickButtonHeld = false;
    mRightAnalogStickButtonHeld = false;
    mTopLeftShoulderHeld = false;
    mDPadLeftPressed = false;
    mDPadRightPressed = false;
    mFrontFlip = false;
    mBackFlip = false;
    mIsGrabbing = false;
    mWantsAirGrab = false;
    mLivingWorldImpulseActive = false;
    mExternalPlayerResetActive = false;
    mPreventManualRespawn = false;
    mIsTeleportFinished = false;
    mIsAIPathFollowing = false;
    mIsBackWheelInContact = false;
    mIsFrontWheelInContact = false;
    mIsLeftWheelInContact = false;
    mIsRightWheelInContact = false;
    mIsNoInput = false;
    mIsFlipTrick = false;
    mIsReverting = false;
    mWipeoutRecoverRequest = false;
    mPhysicsRequestedTeleport = false;
    mIsSkeletonInCollision = false;
    mIsLocalPlayer = false;
    mAnimationDangerZone = false;
    mIsOnGround = false;
    mIsWeightForwards = false;
    mIsImpulseForWipeout = false;
    mJustTeleported = false;
    mSkateboardDontPush = false;
    mIsRightGrabbing = false;
    mIsLeftGrabbing = false;
    mIsDoingChristAir = false;
    mLateTrick = false;
    mNoDangerZone = false;
    mGrindIllegal = false;
    mGrindStartIllegal = false;
    mIsEnteringCoffin = false;
    mIsInCoffin = false;
    mIsLeavingCoffin = false;
    mIsGenerallyDoingCoffin = false;
    mExitIfInGrind = false;
    mIsPlayingLanding = false;
    mIsAntiTorqueNudgePresent = false;
    mIsBodyFlipping = false;
    mLowEnergyJumpAvoidGrinds = false;
    mApplyPinningOptimizations = false;
    mIsPinning = false;
    mLastIntendedJumpVel = rw::math::vpu::GetVector3_Zero();
    mTeleportExitState = PHYSICS_STATE_INVALID;
    mNextPhysicsState = PHYSICS_STATE_INVALID;
    mLastPhysicsState = PHYSICS_STATE_INVALID;
    mPhysicsState = PHYSICS_STATE_INVALID;
    mCurrentPhysicsState = PHYSICS_STATE_INVALID;
    mPhysicsCategory = PHYSICS_CATEGORY_INVALID;
    mFilteredPhysicsState = FILTERED_PHYSICS_STATE_INVALID;
    mGrindType = GRIND_TYPE_NONE;
    mTimeDelta = kUpdateTime;
    mGrindSubstate = GRIND_SUBSTATE_INVALID;
    mPhysicsSurfaceType = pegasus::ePhysicsSurfaceType_Undefined;
    mSurfacePhysicsCollection = NULL;
    mSurfacePhysicsWheelMaterial = NULL;
    mAnimPushSpeed = 0.0f;
    mGrindInvestigation.mIsGrindPossible = false;
    mZSpeed = 0.0f;
    mNumWheelsInContact = 0;
    mAbsBodySpeed = 0.0f;
    mContactBoneID = 0;
    mStateCount = 0;
    mFlippedControlsScalar = 1.0f;
    mUpdateCount = 0;
    mFramesSinceJumpCorrect = 1000;
    mFramesSpinningTheSameWay = 0;
    mFramesSinceTeleport = 0;
    mFramesSinceJump = 100;
    mGravity = TheSimulation::Get().GetPhysicsWorld().GetGravityAsFloat();
    mDeckSpeed = 0.0f;
    mSurfaceSpeed = 0.0f;
    mSkateboardMass = 0.0f;
    mStateTimer = 0.0f;
    mCompression = 0.0f;
    mSpin = 0.0f;
    mTurn = 0.0f;
    mRawTurn = 0.0f;
    mHardTurn = 0.0f;
    mBalance = 0.0f;
    mPush = 0.0f;
    mSlide = 0.0f;
    mJumpStrength = 0.0f;
    mJumpAdjustX = 0.0f;
    mJumpAdjustZ = 0.0f;
    mTransitionInput = 0.0f;
    mBodySpin = 0.0f;
    mFootBrake = 0.0f;
    mLeftAnalogLR = 0.0f;
    mLeftAnalogUD = 0.0f;
    mRightAnalogLR = 0.0f;
    mRightAnalogUD = 0.0f;
    mDeckToSurfaceVelocityAngle = 0.0f;
    mHeadingAdjustFactor = 0.0f;
    mStartRevert = 0.0f;
    mTimeSinceLastInput = 0.0f;
    mTimeOnGround = 0.0f;
    mTruckTightness = 0.0f;
    mWheelHardness = 0.0f;
    mAnimDeckZYDelta = 0.0f;
    mTrajCollisionTime = 0.0f;
}

// Adds a value to the log's checksum and logs it under its own name.
#define PROCESSEDPHYSIN_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

// The same for a one-bit flag, logged as a bool.
#define PROCESSEDPHYSIN_SYNC_FLAG(flag) \
    DoCRC(log, flag != 0); \
    log.AddToken(MakeValueToken(log, #flag, flag != 0))

/**
  \brief Logs the processed input for network synchronization checks (at every sync level).
  \param log  The sync log.
*/
// 0x82D18ED8
void ProcessedPhysIn::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "ProcessedPhysIn", TableSyncToken::PUSH));
    PROCESSEDPHYSIN_SYNC_VALUE(mSkateboardOrientation);
    PROCESSEDPHYSIN_SYNC_VALUE(mDeckTransform);
    PROCESSEDPHYSIN_SYNC_VALUE(mBodyXAxis);
    PROCESSEDPHYSIN_SYNC_VALUE(mBodyYAxis);
    PROCESSEDPHYSIN_SYNC_VALUE(mBodyZAxis);
    PROCESSEDPHYSIN_SYNC_VALUE(mBodyZDirection);
    PROCESSEDPHYSIN_SYNC_VALUE(mBodyYDirection);
    PROCESSEDPHYSIN_SYNC_VALUE(mVelocity);
    PROCESSEDPHYSIN_SYNC_VALUE(mSurfaceVelocity);
    PROCESSEDPHYSIN_SYNC_VALUE(mZAxisVelocity);
    PROCESSEDPHYSIN_SYNC_VALUE(mGroundNormal);
    PROCESSEDPHYSIN_SYNC_VALUE(mGroundPos);
    PROCESSEDPHYSIN_SYNC_VALUE(mGroundVelDamped);
    PROCESSEDPHYSIN_SYNC_VALUE(mDynamicUpVector);
    PROCESSEDPHYSIN_SYNC_VALUE(mJumpNormal);
    PROCESSEDPHYSIN_SYNC_VALUE(mCentreOfMass);
    PROCESSEDPHYSIN_SYNC_VALUE(mCentreOfMassVelocity);
    PROCESSEDPHYSIN_SYNC_VALUE(mBallSpringOffset);
    PROCESSEDPHYSIN_SYNC_VALUE(mPrepareJumpVel);
    PROCESSEDPHYSIN_SYNC_VALUE(mDeckAngularVelocity);
    PROCESSEDPHYSIN_SYNC_VALUE(mCollisionHookToHips);
    PROCESSEDPHYSIN_SYNC_VALUE(mComToDeck);
    PROCESSEDPHYSIN_SYNC_VALUE(mComToDeckDelta);
    const bool isFootBraking = mIsFootBraking;
    PROCESSEDPHYSIN_SYNC_VALUE(isFootBraking);
    PROCESSEDPHYSIN_SYNC_FLAG(mIsManualBraking);
    PROCESSEDPHYSIN_SYNC_FLAG(mIsGenerallyPushing);
    PROCESSEDPHYSIN_SYNC_FLAG(mIsPhysicallyPushing);
    PROCESSEDPHYSIN_SYNC_FLAG(mStartJump);
    PROCESSEDPHYSIN_SYNC_FLAG(mPrepareJump);
    PROCESSEDPHYSIN_SYNC_FLAG(mSkateboardFlipped);
    PROCESSEDPHYSIN_SYNC_FLAG(mSkateboardOrientationValid);
    PROCESSEDPHYSIN_SYNC_FLAG(mIsWipingOut);
    PROCESSEDPHYSIN_SYNC_FLAG(mIsATruckInContact);
    PROCESSEDPHYSIN_SYNC_FLAG(mIsDeckInContact);
    const bool isSkeletonInContact = mIsSkeletonInContact;
    PROCESSEDPHYSIN_SYNC_VALUE(isSkeletonInContact);
    PROCESSEDPHYSIN_SYNC_FLAG(mConsiderMultipleTrajectores);
    PROCESSEDPHYSIN_SYNC_FLAG(mIsNoseLifting);
    PROCESSEDPHYSIN_SYNC_FLAG(mIsTailLifting);
    PROCESSEDPHYSIN_SYNC_VALUE(mNumWheelsInContact);
    PROCESSEDPHYSIN_SYNC_VALUE(mContactBoneID);
    PROCESSEDPHYSIN_SYNC_VALUE(mStateCount);
    PROCESSEDPHYSIN_SYNC_VALUE(mUpdateCount);
    PROCESSEDPHYSIN_SYNC_VALUE(mFramesSinceJump);
    PROCESSEDPHYSIN_SYNC_VALUE(mTimeDelta);
    PROCESSEDPHYSIN_SYNC_VALUE(mAnimPushSpeed);
    PROCESSEDPHYSIN_SYNC_VALUE(mZSpeed);
    PROCESSEDPHYSIN_SYNC_VALUE(mAbsBodySpeed);
    PROCESSEDPHYSIN_SYNC_VALUE(mFlippedControlsScalar);
    PROCESSEDPHYSIN_SYNC_VALUE(mJumpStrength);
    PROCESSEDPHYSIN_SYNC_VALUE(mJumpAdjustX);
    PROCESSEDPHYSIN_SYNC_VALUE(mJumpAdjustZ);
    PROCESSEDPHYSIN_SYNC_VALUE(mTransitionInput);
    PROCESSEDPHYSIN_SYNC_VALUE(mBodySpin);
    PROCESSEDPHYSIN_SYNC_VALUE(mGravity);
    PROCESSEDPHYSIN_SYNC_VALUE(mDeckSpeed);
    PROCESSEDPHYSIN_SYNC_VALUE(mSurfaceSpeed);
    PROCESSEDPHYSIN_SYNC_VALUE(mSkateboardMass);
    PROCESSEDPHYSIN_SYNC_VALUE(mStateTimer);
    PROCESSEDPHYSIN_SYNC_VALUE(mCompression);
    PROCESSEDPHYSIN_SYNC_VALUE(mSpin);
    PROCESSEDPHYSIN_SYNC_VALUE(mTurn);
    PROCESSEDPHYSIN_SYNC_VALUE(mRawTurn);
    PROCESSEDPHYSIN_SYNC_VALUE(mHardTurn);
    PROCESSEDPHYSIN_SYNC_VALUE(mBalance);
    PROCESSEDPHYSIN_SYNC_VALUE(mPush);
    PROCESSEDPHYSIN_SYNC_VALUE(mFootBrake);
    PROCESSEDPHYSIN_SYNC_VALUE(mSlide);
    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef PROCESSEDPHYSIN_SYNC_VALUE
#undef PROCESSEDPHYSIN_SYNC_FLAG

/**
  \brief A deck side along x, the feet along +z and -z pointing along x, at rest at the origin.
*/
// 0x82D113F0
GrindApproachReckoning::GrindApproachReckoning()
{
    mDeckSide = rw::math::vpu::GetVector3_XAxis();
    mPosition = rw::math::vpu::GetVector3_Zero();
    mVelocity = rw::math::vpu::GetVector3_Zero();
    mRightFootPos = rw::math::vpu::GetVector3_ZAxis();
    mLeftFootPos = -rw::math::vpu::GetVector3_ZAxis();
    mRightFootDir = rw::math::vpu::GetVector3_XAxis();
    mLeftFootDir = rw::math::vpu::GetVector3_XAxis();
}

} // namespace Physics
} // namespace Sk8
