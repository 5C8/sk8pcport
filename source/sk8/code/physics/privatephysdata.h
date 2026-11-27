// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Skateboard physics private data: the processed physics input (ProcessedPhysIn) the physics states
/// work from each update, and small grind/collision helper records.

#ifndef PHYSICS_PRIVATEPHYSDATA_H
#define PHYSICS_PRIVATEPHYSDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physdata.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"
#include "pegasus/raindata.h"

#include <string.h>

namespace Attrib {
namespace Gen {

class physics_surfaces;

} // namespace Gen
} // namespace Attrib

namespace Sk8 {

class SyncLog;

namespace Physics {

/// Extra collision information kept for a custom collision: the collision point.
struct CustomCollisionInfo
{
    rw::math::vpu::Vector3 mCollisionPoint;

    CustomCollisionInfo()
    : mCollisionPoint(rw::math::vpu::GetVector3_Zero())
    {
    }
};

/// Dead reckoning of a grind approach: the deck side, position, velocity and the feet's positions
/// and directions.
struct GrindApproachReckoning
{
    rw::math::vpu::Vector3 mDeckSide;
    rw::math::vpu::Vector3 mPosition;
    rw::math::vpu::Vector3 mVelocity;
    rw::math::vpu::Vector3 mRightFootPos;
    rw::math::vpu::Vector3 mLeftFootPos;
    rw::math::vpu::Vector3 mRightFootDir;
    rw::math::vpu::Vector3 mLeftFootDir;

    GrindApproachReckoning();
};

/// Base of the grind collision test results: whether the test was performed.
struct GrindCollTestResultParent
{
    bool mTestPerformed;

    GrindCollTestResultParent()
    : mTestPerformed(false)
    {
    }
};

/// The physics input processed for one update: board and body frames, velocities, ground contact,
/// grind investigation, AI input, control flags, physics state and the analog control values.
struct ProcessedPhysIn
{
    rw::math::vpu::Matrix44Affine mSkateboardOrientation;
    rw::math::vpu::Matrix44Affine mDeckTransform;
    rw::math::vpu::Matrix44Affine mEffectiveTransform;
    rw::math::vpu::Vector3 mBodyXAxis;
    rw::math::vpu::Vector3 mBodyYAxis;
    rw::math::vpu::Vector3 mBodyZAxis;
    rw::math::vpu::Vector3 mBodyZDirection;
    rw::math::vpu::Vector3 mBodyYDirection;
    rw::math::vpu::Vector3 mVelocity;
    rw::math::vpu::Vector3 mSurfaceVelocity;
    rw::math::vpu::Vector3 mZAxisVelocity;
    rw::math::vpu::Vector3 mZAxisVelocityDir;
    rw::math::vpu::Vector3 mGroundNormal;
    rw::math::vpu::Vector3 mGroundPos;
    rw::math::vpu::Vector3 mGroundPosAllStates;
    rw::math::vpu::Vector3 mGroundVelDamped;
    rw::math::vpu::Vector3 mDynamicUpVector;
    rw::math::vpu::Vector3 mUpVector;
    rw::math::vpu::Vector3 mJumpNormal;
    rw::math::vpu::Vector3 mCentreOfMass;
    rw::math::vpu::Vector3 mCentreOfMassVelocity;
    rw::math::vpu::Vector3 mBallSpringOffset;
    rw::math::vpu::Vector3 mPrepareJumpVel;
    rw::math::vpu::Vector3 mDeckAngularVelocity;
    rw::math::vpu::Vector3 mCollisionHookToHips;
    rw::math::vpu::Vector3 mComToDeck;
    rw::math::vpu::Vector3 mComToDeckDelta;
    rw::math::vpu::Vector3 mEmpericalDeckAcceleration;
    rw::math::vpu::Vector3 mEmpericalDeckVelocity;
    rw::math::vpu::Vector3 mWipeoutImpulse;
    rw::math::vpu::Vector3 mAntiFlipTorque;
    rw::math::vpu::Vector3 mLastIntendedJumpVel;
    GrindInvestigation mGrindInvestigation;
    ExternalPlayerImpulse mLivingWorldImpulse;
    ExternalPlayerReset mExternalPlayerReset;
    AIPhysicsInput mAIPhysicsInput;
    unsigned int mIsFootBraking : 1;
    unsigned int mIsManualBraking : 1;
    unsigned int mIsGenerallyBraking : 1;
    unsigned int mIsGenerallyPushing : 1;
    unsigned int mIsGenerallyPushingRightFoot : 1;
    unsigned int mIsPhysicallyPushing : 1;
    unsigned int mIsLeavingPush : 1;
    unsigned int mIsLeavingBrake : 1;
    unsigned int mStartJump : 1;
    unsigned int mPrepareJump : 1;
    unsigned int mSkateboardFlipped : 1;
    unsigned int mSkateboardOrientationValid : 1;
    unsigned int mIsWipingOut : 1;
    unsigned int mIsATruckInContact : 1;
    unsigned int mIsDeckInContact : 1;
    unsigned int mIsSkeletonInContact : 1;
    unsigned int mConsiderMultipleTrajectores : 1;
    unsigned int mIsNoseLifting : 1;
    unsigned int mIsTailLifting : 1;
    unsigned int mTrajectorySelectorReady : 1;
    unsigned int mIsGrindOnFront : 1;
    unsigned int mGrindJump : 1;
    unsigned int mTopFaceButtonPressed : 1;
    unsigned int mLeftAnalogStickButtonHeld : 1;
    unsigned int mRightAnalogStickButtonHeld : 1;
    unsigned int mTopLeftShoulderHeld : 1;
    unsigned int mDPadLeftPressed : 1;
    unsigned int mDPadRightPressed : 1;
    unsigned int mFrontFlip : 1;
    unsigned int mBackFlip : 1;
    unsigned int mIsGrabbing : 1;
    unsigned int mWantsAirGrab : 1;
    unsigned int mLivingWorldImpulseActive : 1;
    unsigned int mExternalPlayerResetActive : 1;
    unsigned int mPreventManualRespawn : 1;
    unsigned int mIsTeleportFinished : 1;
    unsigned int mIsAIPathFollowing : 1;
    unsigned int mIsBackWheelInContact : 1;
    unsigned int mIsFrontWheelInContact : 1;
    unsigned int mIsLeftWheelInContact : 1;
    unsigned int mIsRightWheelInContact : 1;
    unsigned int mIsNoInput : 1;
    unsigned int mIsFlipTrick : 1;
    unsigned int mIsReverting : 1;
    unsigned int mWipeoutRecoverRequest : 1;
    unsigned int mPhysicsRequestedTeleport : 1;
    unsigned int mIsSkeletonInCollision : 1;
    unsigned int mIsLocalPlayer : 1;
    unsigned int mAnimationDangerZone : 1;
    unsigned int mIsOnGround : 1;
    unsigned int mIsWeightForwards : 1;
    unsigned int mIsImpulseForWipeout : 1;
    unsigned int mJustTeleported : 1;
    unsigned int mSkateboardDontPush : 1;
    unsigned int mIsRightGrabbing : 1;
    unsigned int mIsLeftGrabbing : 1;
    unsigned int mIsDoingChristAir : 1;
    unsigned int mLateTrick : 1;
    unsigned int mNoDangerZone : 1;
    unsigned int mGrindIllegal : 1;
    unsigned int mGrindStartIllegal : 1;
    unsigned int mIsEnteringCoffin : 1;
    unsigned int mIsInCoffin : 1;
    unsigned int mIsLeavingCoffin : 1;
    unsigned int mIsGenerallyDoingCoffin : 1;
    unsigned int mExitIfInGrind : 1;
    unsigned int mIsPlayingLanding : 1;
    unsigned int mIsAntiTorqueNudgePresent : 1;
    unsigned int mIsBodyFlipping : 1;
    unsigned int mLowEnergyJumpAvoidGrinds : 1;
    unsigned int mApplyPinningOptimizations : 1;
    unsigned int mIsPinning : 1;
    ePhysicsState mTeleportExitState;
    ePhysicsState mNextPhysicsState;
    ePhysicsState mLastPhysicsState;
    ePhysicsState mPhysicsState;
    ePhysicsState mCurrentPhysicsState;
    ePhysicsCategory mPhysicsCategory;
    eFilteredPhysicsState mFilteredPhysicsState;
    eGrindType mGrindType;
    eGrindSubstate mGrindSubstate;
    pegasus::tPhysicsSurfaceType mPhysicsSurfaceType;
    Attrib::Gen::physics_surfaces *mSurfacePhysicsCollection;
    rw::physics::Material *mSurfacePhysicsWheelMaterial;
    int mNumWheelsInContact;
    int mContactBoneID;
    int mStateCount;
    int mUpdateCount;
    int mFramesSinceJump;
    int mFramesSinceJumpCorrect;
    int mFramesSpinningTheSameWay;
    int mFramesSinceTeleport;
    float mTimeDelta;
    float mAnimPushSpeed;
    float mZSpeed;
    float mAbsBodySpeed;
    float mFlippedControlsScalar;
    float mJumpStrength;
    float mJumpAdjustX;
    float mJumpAdjustZ;
    float mTransitionInput;
    float mBodySpin;
    float mGravity;
    float mDeckSpeed;
    float mSurfaceSpeed;
    float mSkateboardMass;
    float mStateTimer;
    float mCompression;
    float mSpin;
    float mTurn;
    float mRawTurn;
    float mHardTurn;
    float mBalance;
    float mPush;
    float mFootBrake;
    float mSlide;
    float mLeftAnalogLR;
    float mLeftAnalogUD;
    float mRightAnalogLR;
    float mRightAnalogUD;
    float mDeckToSurfaceVelocityAngle;
    float mHeadingAdjustFactor;
    float mStartRevert;
    float mTimeSinceLastInput;
    float mTimeOnGround;
    float mTruckTightness;
    float mWheelHardness;
    float mAnimDeckZYDelta;
    float mTrajCollisionTime;

    // The member constructors do the clearing seen inlined in the binary: GrindInvestigation (its
    // GrindGeometry zeroed, then the whole investigation memset to 0), AIPhysicsInput (trajectory
    // cleared with time -1, flags cleared).
    ProcessedPhysIn()
    {
        Reset();
    }

    void GetSyncLog(Sk8::SyncLog &log) const;

    void Reset();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_PRIVATEPHYSDATA_H
