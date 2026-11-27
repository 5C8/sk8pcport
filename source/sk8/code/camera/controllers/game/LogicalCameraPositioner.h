// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The logical camera positioner: places the game camera on its arm around the anchor, avoiding collision.

#ifndef CAMERA_CONTROLLERS_GAME_LOGICALCAMERAPOSITIONER_H
#define CAMERA_CONTROLLERS_GAME_LOGICALCAMERAPOSITIONER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/perceptualtracker.h"
#include "rw/math/vpu/matrix44affine.h"
#include "scaffold/core/math/math.h"
#include "xcore/impl/assert.h"

namespace rw {
namespace collision {

class VolumeLineQuery;
struct VolumeLineSegIntersectResult;

} // namespace collision
} // namespace rw

namespace Sk8 {

class Actor;
namespace Physics {

class OctreeLineQueryBuffer;

} // namespace Physics

namespace Camera {

struct GameCameraParameters;

/// Positions the camera at the requested heading, elevation and distance from the anchor matrix:
/// line tests the arm against the world, pulls the camera in (distance and near plane trackers) or
/// moves it to an avoidance position when the arm collides, flags hard cuts and adds the shake offset.
class LogicalCameraPositioner
{
public:
    /// Outcome of one attempt to place the camera.
    enum ePositionResult
    {
        ePositionResult_Valid = 0,
        ePositionResult_ValidButColliding = 1,
        ePositionResult_TooClose = 2,
        ePositionResult_InvalidAnchor = 3,
    };

private:
    Sk8::AI::PerceptualTracker<float,float,float,float> mDistanceTracker;
    Sk8::AI::PerceptualTracker<float,float,float,float> mTrackerNearPlane;
    rw::math::vpu::Matrix44Affine mAnchorMtx;
    rw::math::vpu::Matrix44Affine mLastAnchorMtx;
    Sk8::Physics::OctreeLineQueryBuffer &mOctreeLineQueryBuffer;
    rw::collision::VolumeLineQuery *mLineQuery;
    const GameCameraParameters *mParameters;
    rw::math::vpu::Vector3 mCameraPosition;
    rw::math::vpu::Vector3 mLastCameraPosition;
    rw::math::vpu::Vector3 mLastGoodCameraPosition;
    rw::math::vpu::Vector3 mShakeOffset;
    Math::Angle mAvoidanceHeading;
    Math::Angle mAvoidanceElevation;
    Math::Angle mHeading;
    Math::Angle mElevation;
    float mRequestedDistance;
    float mNearClippingDistance;
    float mCollisionSphereRadius;
    float mTimeSinceLastCollision;
    float mMinimumDistance;
    bool mColliding;
    bool mRequestAvoidance;
    bool mUsingAvoidancePosition;
    bool mUsesAvoidance;
    bool mCameraPositionInvalid;
    bool mAnchorColliding;
    bool mRetryWhilstPositioning;
    bool mDoHeavyweightHardCutCheck;
    bool mHeadingElevationContinuous;
    bool mCollisionCheck;
    bool mIsHardCut;

public:
    LogicalCameraPositioner(const GameCameraParameters *parameters, Sk8::Physics::OctreeLineQueryBuffer &buffer, rw::collision::VolumeLineQuery *lineQuery, bool usesAvoidance);

    virtual ~LogicalCameraPositioner();

    /// Sets the anchor matrix, keeping the previous one.
    // 0x829729B8
    void SetAnchorMatrix(const rw::math::vpu::Matrix44Affine &mtx)
    {
        mLastAnchorMtx = mAnchorMtx;
        mAnchorMtx = mtx;
    }

    // 0x82972A28
    void SetAvoidanceHeading(const Math::Angle &heading)
    {
        mAvoidanceHeading = heading;
    }

    // 0x82972A38
    void SetAvoidanceElevation(const Math::Angle &elevation)
    {
        mAvoidanceElevation = elevation;
    }

    // 0x82972A48
    void SetRequestedHeading(const Math::Angle &heading)
    {
        mHeading = heading;
    }

    // 0x82972A58
    void SetRequestedElevation(const Math::Angle &elevation)
    {
        mElevation = elevation;
    }

    /// Sets the requested arm length; a NaN distance is replaced by 1.
    // 0x82972B50
    void SetRequestedDistance(const float distance)
    {
        if (Math::IsNaN(distance))
        {
            mRequestedDistance = 1.0f;
        }
        else
        {
            mRequestedDistance = distance;
        }
    }

    /**
      \brief Sets the camera shake offset. For 5 seconds after a collision the shake is scaled down
             (by the time since the collision over 5), so it fades back in.
    */
    // 0x82972A68: the assert reports line 158.
    void SetShakeOffset(const rw::math::vpu::Vector3 &offset)
    {
        const float kShakeFadeInTime = 5.0f;
#line 158
        XCORE_ASSERT(!Math::IsAnyNaN( offset ));

        mShakeOffset = offset;

        if (mTimeSinceLastCollision < kShakeFadeInTime)
        {
            mShakeOffset *= rw::math::vpu::VecFloat(mTimeSinceLastCollision / kShakeFadeInTime);
        }
    }
#line 158

    // 0x829630F0
    void SetMinimumDistance(const float distance)
    {
        mMinimumDistance = distance;
    }

    // 0x829630C0
    void SetRetryWhilstPositioning(const bool retry)
    {
        mRetryWhilstPositioning = retry;
    }

    // 0x829630D0
    void SetCollisionCheck(const bool check)
    {
        mCollisionCheck = check;
    }

    // 0x829630E0
    void SetDoHeavyweightHardCutCheck(const bool check)
    {
        mDoHeavyweightHardCutCheck = check;
    }

    // 0x82972BA0
    rw::math::vpu::Vector3 GetCameraPosition() const
    {
        return mCameraPosition;
    }

    // 0x82972BB8
    float GetNearClippingDistance() const
    {
        return mTrackerNearPlane.GetValue();
    }

    // 0x82963170
    float GetCollisionSphereRadius() const
    {
        return mCollisionSphereRadius;
    }

    // 0x82963100
    bool IsColliding() const
    {
        return mColliding;
    }

    // 0x82963110
    bool IsHardCut() const
    {
        return mIsHardCut;
    }

    // 0x82963120
    bool IsRequestingAvoidance() const
    {
        return mRequestAvoidance;
    }

    // 0x82963130
    bool IsUsingAvoidancePosition() const
    {
        return mUsingAvoidancePosition;
    }

    // 0x82963140
    bool IsCameraPositionInvalid() const
    {
        return mCameraPositionInvalid;
    }

    // 0x82963150
    bool IsAnchorColliding() const
    {
        return mAnchorColliding;
    }

    // 0x82963160
    bool IsHeadingElevationContinuous() const
    {
        return mHeadingElevationContinuous;
    }

    // 0x82972BC8
    Math::Angle GetHeading() const
    {
        return mHeading;
    }

    // 0x82972BD8
    Math::Angle GetElevation() const
    {
        return mElevation;
    }

    void Update(const Sk8::Actor *actor, const float dT);

    void Teleport();

    static rw::math::vpu::Vector3 CalculateCameraPosition(const rw::math::vpu::Matrix44Affine &anchorMtx, const rw::math::vpu::Vector3 &shakeOffset, float elevation, float heading, float distance);

private:
    void UpdateDistanceTracker(const float dT);

    void UpdateDistanceTrackerInstant();

    void UpdateNearClippingDistance();

    void UpdateHardCutFlag(const bool wasColliding);

    void UpdateHardCutFlagLightweight(const bool wasColliding);

    void UpdateHardCutFlagHeavyweight();

    rw::collision::VolumeLineSegIntersectResult *ArmCollisionTest(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, float radius);

    void PositionCamera(const Sk8::Actor *actor);

    LogicalCameraPositioner::ePositionResult AttemptPositionCamera(const Sk8::Actor *actor);

    void SetClippingPlaneToMinimum();

    bool IntersectsSubject(const Sk8::Actor *actor, const rw::math::vpu::Vector3 &pos);

    void ShowTrackerDebug();
};

extern int kMaxFinalRetries;
extern float kAddedOffset;
extern float kTrackerNearPlaneSpeedClamp;
extern float kTrackerNearPlaneAccelerationClamp;
extern float kTrackerNearPlaneSmoothing;

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_LOGICALCAMERAPOSITIONER_H
