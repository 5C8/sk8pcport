// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game camera rig: follows the subject with heading, elevation and framing trackers and places the camera.

#ifndef CAMERA_CONTROLLERS_GAME_RIG_H
#define CAMERA_CONTROLLERS_GAME_RIG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "shotparameterdefinitions.h"
#include "LogicalCameraPositioner.h"
#include "ai/perceptualtracker.h"
#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/matrix44affine.h"

namespace rw {
namespace collision {

class VolumeLineQuery;

} // namespace collision
} // namespace rw

namespace xcore {

struct tRGBA;

} // namespace xcore

namespace Sk8 {

class Actor;
namespace Camera {

class BreadcrumbManager;
struct GameCameraParameters;
class LogicalCameraPositioner;
class PathEvaluator;

} // namespace Camera

namespace Debug {

class PathTracer;

} // namespace Debug

namespace Physics {

class OctreeLineQueryBuffer;
struct PhysOut;

} // namespace Physics

namespace Camera {

/// The camera rig of the game camera: tracks the subject (matrix, velocity, acceleration, a smoothed
/// dummy matrix), the requested heading, elevation, arm length and height through perceptual
/// trackers, and drives the LogicalCameraPositioner (collision avoidance, tuck-in, hard cuts).
class Rig
{
    // ShotEditor::CalculateHeight calls the private GetYOffset (inlined there in the binary).
    friend class ShotEditor;

public:
    /// What the subject is doing, as the rig sees it.
    enum SubjectState
    {
        SS_ONGROUND = 0,
        SS_INAIR = 1,
        SS_GRINDING = 2,
    };

    /// How the rig moves the camera out of the way of collision.
    enum AvoidanceType
    {
        eAvoidanceType_None = 0,
        eAvoidanceType_SubjectPath = 1,
        eAvoidanceType_Inwards = 2,
        eAvoidanceType_Upwards = 3,
    };

    /// The current collision avoidance strategy.
    enum AvoidanceStrategy
    {
        AS_NONE = 0,
        AS_FREEZE_ARM = 1,
        AS_TUCK_IN = 2,
    };

    /// State of a pending line query.
    enum QueryState
    {
        PS_NONE = 0,
        PS_WAITING = 1,
    };

private:
    rw::math::vpu::Matrix44Affine mSubjectMatrix;
    rw::math::vpu::Matrix44Affine mSubjectDummyMtx;
    rw::math::vpu::Matrix33 mHumanizedMtx;
    rw::math::vpu::Quaternion mPreviousShotQuat;
    rw::math::vpu::Quaternion mTargetQuat;
    Sk8::Physics::OctreeLineQueryBuffer &mOctreeLineQueryBuffer;
    rw::collision::VolumeLineQuery *mLineQuery;
    PathEvaluator *mPathEvaluatorDesired;
    PathEvaluator *mPathEvaluatorTuckIn;
    Sk8::AI::PerceptualTracker<Math::Angle,Math::Angle,float,float> *mTrackerHeading;
    Sk8::AI::PerceptualTracker<Math::Angle,Math::Angle,float,float> *mTrackerElevation;
    Sk8::AI::PerceptualTracker<Math::Angle,Math::Angle,float,float> *mTrackerPitch;
    Sk8::AI::PerceptualTracker<Math::Angle,Math::Angle,float,float> *mTrackerYaw;
    Sk8::AI::PerceptualTracker<rw::math::vpu::Vector3,rw::math::vpu::Vector3 const &,rw::math::vpu::Vector3,rw::math::vpu::Vector3 const &> *mTrackerSubject;
    Sk8::AI::PerceptualTracker<float,float,float,float> *mTrackerStanceOffset;
    LogicalCameraPositioner *mLogicalCameraPositioner;
    BreadcrumbManager *mBreadcrumbManager;
    CamPlayerData *mCamPlayerData;
    const Sk8::Physics::PhysOut *mPhysOut;
    const GameCameraParameters *mParameters;
    rw::math::vpu::Vector3 mSubjectVelocity;
    rw::math::vpu::Vector3 mSubjectAcceleration;
    rw::math::vpu::Vector3 mSubjectAngularVelocity;
    rw::math::vpu::Vector3 mLastCameraPos;
    rw::math::vpu::Vector3 mLastDesiredCameraPos;
    Math::Angle mCompassNorthHeading;
    Math::Angle mRequestedHeading;
    Math::Angle mPreAvoidanceHeading;
    Math::Angle mRequestedElevation;
    Math::Angle mElevation;
    Math::Angle mPreAvoidanceElevation;
    Math::Angle mIncline;
    Math::Angle mAvoidanceHeading;
    Math::Angle mAvoidanceElevation;
    Math::Angle mVelocityCompassNorth;
    float mSubjectAccelerationScalar;
    float mSubjectAccelerationScalarLast;
    float mCollisionInterpolationTime;
    float mInitialisationTime;
    float mCollisionAvoidanceOffTime;
    float mBlendFromHeight;
    float mBlendToHeight;
    float mBlendToHeightDuration;
    float mBlendToHeightElapsed;
    float mHeadingMirroringMultiplier;
    float mFramingMirroringMultiplier;
    float mRequestedHeight;
    float mReferenceHeight;
    float mReferenceHeightAtLaunch;
    float mInterpolatedHeight;
    float mPushTime;
    float mPumpTime;
    float mDistance;
    float mArmLength;
    float mArmExtension;
    float mHeadingSpeed;
    float mElevationSpeed;
    float mPanSmoothing;
    float mTiltSmoothing;
    float mSubjectTrackerSmoothingTimer;
    float mRoll;
    float mAvoidanceAmount;
    float mSubjectStateTimer;
    float mRequestedStanceOffset;
    unsigned int mUpdateCounter;
    CollisionHint mCollisionHint;
    Rig::AvoidanceStrategy mAvoidanceStrategy;
    Rig::AvoidanceType mAvoidanceType;
    Rig::SubjectState mSubjectState;
    Rig::SubjectState mSubjectStatePrevious;
    bool mCollisionEnabled : 1;
    bool mFollowSubjectInAir : 1;
    bool mIsInterpolating : 1;
    bool mSubjectMatrixSet : 1;
    bool mUpdateTrackersInstantly : 1;
    bool mCurrentPushIsValid : 1;
    bool mAvoidanceOverride : 1;
    bool mUseAvoidanceElevation : 1;
    bool mFakie : 1;
    bool mIsCrouching : 1;
    Sk8::Debug::PathTracer *mPathTracerActual;

public:
    Rig(const GameCameraParameters *parameters, Rig::AvoidanceType avoidanceType, Sk8::Physics::OctreeLineQueryBuffer &buffer, rw::collision::VolumeLineQuery *lineQuery);

    ~Rig();

    void Reset();

    void SetSubjectMatrix(const rw::math::vpu::Matrix44Affine &mtx);

    void SetSubjectVelocity(const rw::math::vpu::Vector3 &velocity);

    void SetSubjectAngularVelocity(const rw::math::vpu::Vector3 &velocity);

    rw::math::vpu::Matrix44Affine GetSubjectMatrix();

    void DoUpdate(const Sk8::Actor *actor, const float dT, const bool editor, const bool retryWhilstPositioning);

    void DoFramingUpdate(const float dT, bool instant);

    void SetCompassNorthHeading(const Math::Angle heading);

    void SetRequestedElevation(const float elevation);

    void SetRequestedArmLength(const float armLength);

    void SetRequestedHeading(const float heading);

    /// The heading tracker's speed: 1 - ConvertSmoothingValue(smoothing) (inlined in the binary).
    // 0x82973000
    void SetHeadingSmoothing(const float smoothing)
    {
        mHeadingSpeed = 1.0f - ConvertSmoothingValue(smoothing);
    }

    // 0x82973028
    void SetElevationSmoothing(const float smoothing)
    {
        mElevationSpeed = 1.0f - ConvertSmoothingValue(smoothing);
    }

    // 0x829632C8
    void SetHeadingMirroringMultiplier(const float multiplier)
    {
        mHeadingMirroringMultiplier = multiplier;
    }

    // 0x829632D8
    void SetFramingMirroringMultiplier(const float multiplier)
    {
        mFramingMirroringMultiplier = multiplier;
    }

    void SetBlendReferenceHeight(const float height, const float duration);

    rw::math::vpu::Matrix44Affine GetCameraGlobalTransform(bool ignorePhysicalRig);

    // 0x82973050
    void SetCameraOrientationTarget(const rw::math::vpu::Quaternion &targetQuat)
    {
        mTargetQuat = targetQuat;
    }

    // 0x829632E8
    void SetIsInterpolating(const bool isInterpolating)
    {
        mIsInterpolating = isInterpolating;
    }

    // 0x82963308
    void SetCollisionHint(const CollisionHint hint)
    {
        mCollisionHint = hint;
    }

    // 0x82973068
    void SetPanSmoothing(const float amount)
    {
        mPanSmoothing = ConvertSmoothingValue(amount);
    }

    // 0x82973088
    void SetTiltSmoothing(const float amount)
    {
        mTiltSmoothing = ConvertSmoothingValue(amount);
    }

    // 0x82963318
    void SetRoll(const float roll)
    {
        mRoll = roll;
    }

    // 0x82963328
    void SetFollowSubjectInAir(const bool follow)
    {
        mFollowSubjectInAir = follow;
    }

    // 0x82963348
    void SetAvoidanceOverride(const bool on)
    {
        mAvoidanceOverride = on;
    }

    // 0x82963368
    void SetIsCrouching(const bool crouching)
    {
        mIsCrouching = crouching;
    }

    /// The subject's acceleration along its forward (z) axis.
    // 0x829730A8
    float GetDirectedAccelerationMagnitude()
    {
        return rw::math::vpu::Dot(mSubjectAcceleration, mSubjectMatrix.GetZ());
    }

    // 0x82963388
    float GetHeadingMirroringMultiplier() const
    {
        return mHeadingMirroringMultiplier;
    }

    // 0x82963398
    float GetFramingMirroringMultiplier() const
    {
        return mFramingMirroringMultiplier;
    }

    void UpdateSubjectTrackerInstant();

    void UpdateSubjectAccelerationScalar();

    void Teleport();

    // 0x829633A8
    float GetReferenceHeight() const
    {
        return mReferenceHeight;
    }

    // 0x829633B8
    float GetReferenceHeightAtLaunch() const
    {
        return mReferenceHeightAtLaunch;
    }

    rw::math::vpu::Vector3 GetSubjectMatrixOffset() const;

    // 0x829730D8
    rw::math::vpu::Matrix44Affine GetSubjectDummyMatrix()
    {
        return mSubjectDummyMtx;
    }

    /// The anchor point: the dummy subject position at the reference height.
    // 0x82973120
    rw::math::vpu::Vector3 GetAnchorPos()
    {
        rw::math::vpu::Vector3 anchorPos = mSubjectDummyMtx.GetW();
        anchorPos.SetY(mReferenceHeight);
        return anchorPos;
    }

    // 0x82973158
    rw::math::vpu::Vector3 GetSubjectVelocity()
    {
        return mSubjectVelocity;
    }

    // 0x82973170
    rw::math::vpu::Vector3 GetSubjectAngularVelocity()
    {
        return mSubjectAngularVelocity;
    }

    float GetSubjectSpeed();

    // Inline (as GetSubjectVelocity): neither build has an out-of-line copy (the final map has no
    // symbol, the PDB-derived sources no address); its one caller, ShotInstance's BT_ACCELERATION,
    // has it inlined.
    rw::math::vpu::Vector3 GetSubjectAcceleration()
    {
        return mSubjectAcceleration;
    }

    // 0x829633C8
    float GetSubjectAccelerationScalar()
    {
        return mSubjectAccelerationScalar;
    }

private:
    rw::math::vpu::Vector3 GetDesiredCameraPosition(Math::Angle elevation, Math::Angle worldHeading, float armLength);

public:
    rw::math::vpu::Vector3 GetDesiredCameraPosition();

    float EvaluateShotChoice(Math::Angle elevation, float armLength, Math::Angle shotHeading, Math::Angle compassNorth, const char *name);

    // 0x82973188
    Math::Angle GetCurrentElevation() const
    {
        return mTrackerElevation->GetValue();
    }

    // 0x829731A0
    Math::Angle GetCurrentHeading() const
    {
        return mTrackerHeading->GetValue();
    }

    Math::Angle GetRequestedHeading(bool avoidCollision);

    /// The elevation the rig works with (mElevation, offset 0x170, not mRequestedElevation).
    // 0x829731B8
    Math::Angle GetRequestedElevation() const
    {
        return mElevation;
    }

    float GetRequestedHeight() const;

    float GetNearClippingDistance() const;

    // 0x829731C8
    float GetCollisionSphereRadius() const
    {
        return mLogicalCameraPositioner->GetCollisionSphereRadius();
    }

    rw::math::vpu::Matrix44Affine RemovePitchAndRoll(const rw::math::vpu::Matrix44Affine &mtx);

    // 0x829633D8
    Rig::SubjectState GetSubjectState() const
    {
        return mSubjectState;
    }

    // 0x829633E8
    Rig::SubjectState GetSubjectStatePrevious() const
    {
        return mSubjectStatePrevious;
    }

    // 0x829633F8
    bool GetIsBlendingToHeight()
    {
        return mBlendToHeightElapsed < mBlendToHeightDuration;
    }

    // 0x829731D8
    rw::math::vpu::Quaternion GetPreviousShotQuat() const
    {
        return mPreviousShotQuat;
    }

    // 0x829731F0
    void SetVelocityCompassNorth(Math::Angle angle)
    {
        mVelocityCompassNorth = angle;
    }

    void ShotChangedCallback();

    // 0x82973200
    bool GetIsColliding() const
    {
        return mLogicalCameraPositioner->IsColliding();
    }

    // 0x82973210
    bool GetIsHardCut() const
    {
        return mLogicalCameraPositioner->IsHardCut();
    }

    // 0x82973220
    bool GetIsCameraPositionInvalid() const
    {
        return mLogicalCameraPositioner->IsCameraPositionInvalid();
    }

    // 0x82973230
    bool GetIsAnchorColliding() const
    {
        return mLogicalCameraPositioner->IsAnchorColliding();
    }

    void SetShakeOffset(const rw::math::vpu::Vector3 &offset);

    // 0x82973240
    void SetIncline(Math::Angle incline)
    {
        mIncline = incline;
    }

    // 0x82963420
    void SetAvoidanceType(const Rig::AvoidanceType avoidanceType)
    {
        mAvoidanceType = avoidanceType;
    }

    // 0x82963430
    Rig::AvoidanceType GetAvoidanceType()
    {
        return mAvoidanceType;
    }

    // 0x82963440
    void SetStanceOffset(const float offset)
    {
        mRequestedStanceOffset = offset;
    }

    // 0x82963450
    void SetIsRidingFakie(const bool fakie)
    {
        mFakie = fakie;
    }

    void UpdateHeadingTrackerInstant();

    void UpdateElevationTrackerInstant();

    // 0x82963468
    CamPlayerData &GetCamPlayerDataForWrite()
    {
        return *mCamPlayerData;
    }

    // 0x82963478
    const CamPlayerData *GetCamPlayerData() const
    {
        return mCamPlayerData;
    }

    void SetPhysOut(const Sk8::Physics::PhysOut *physOut);

    // 0x82963488
    const Sk8::Physics::PhysOut *GetPhysOut() const
    {
        return mPhysOut;
    }

private:
    float CalculatePushSmoothing(const float dT);

    float CalculatePumpSmoothing(const float dT);

    float CalculateElevation(const float height, const float distance);

    void UpdateSubjectDummy(const float dT);

    void UpdateReferenceHeight(const float dT);

    void UpdateInterpolatedHeading(float dT);

    void UpdateInterpolatedElevation(float dT);

    void UpdateSubjectState(float dT);

    void UpdateStanceOffsetTracker(const float dT);

    void ShowIntendedPositionDebug();

    void ShowAvoidancePositionDebug();

    void ShowPositionDebug(Math::Angle elevation, Math::Angle heading, xcore::tRGBA rgba);

    void DebugDrawIntendedCameraPosition();

    void UpdateCameraPositioner(const Sk8::Actor *actor, const float dT, const bool retryWhilstPositioning);

    void UpdateCollisionAvoidance(const float dT);

    void DrawCameraPath();

    rw::math::vpu::Vector3 GetReferencePointVelocity();

    void SetSubjectState(const Rig::SubjectState state);

    float EvaluateUmbra(Math::Angle value, Math::Angle umbra, Math::Angle penumbra);

    void SetRequestedHeight(const float height);

    float CorrectElevation(const float elevation, const float armLength) const;

    float GetYOffset() const;

    float ConvertSmoothingValue(const float smoothing);

    float ConvertOldSmoothingValue(const float smoothing);

    // 0x82963498 (PDB line 169; the const overload is on the next line)
    LogicalCameraPositioner *GetCameraPositioner()
    {
        return mLogicalCameraPositioner;
    }

    // 0x829634A8
    const LogicalCameraPositioner *GetCameraPositioner() const
    {
        return mLogicalCameraPositioner;
    }

    void ShowTrackerDebug();

    void ShowAngularTrackerDebug(const char *name, int x, int y, const Sk8::AI::PerceptualTracker<Math::Angle,Math::Angle,float,float> *tracker);

    static float LimitSmoothing(const float smoothing);
};

extern float gInitialisationTime;
extern float gCollisionAvoidanceOffTime;
extern float kPushMinDist;
extern float kPushMaxDist;

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_RIG_H
