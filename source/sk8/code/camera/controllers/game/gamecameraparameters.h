// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Camera::GameCameraParameters: tuning values of the game camera.

#ifndef CAMERA_CONTROLLERS_GAME_GAMECAMERAPARAMETERS_H
#define CAMERA_CONTROLLERS_GAME_GAMECAMERAPARAMETERS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix44.h"
#include "util/pointgraph.h"

namespace Sk8 {
namespace Camera {

/// Tuning values of the game camera (640 bytes, gathered from the camera attribute collections): shake
/// curves and magnitudes, push, pan and pump lag, heading, elevation, pan and tilt clamps, subject
/// tracking, obstacle avoidance, grind look-ahead, compass, positioner distances and near clipping.
struct GameCameraParameters
{
    rw::math::vpu::Matrix44 mShakeAmplitudeCurve;
    rw::math::vpu::Matrix44 mShakeFrequencyCurve;
    Sk8::PointGraphData8 mPushLagCurve;
    Sk8::PointGraphData8 mPanSmoothingCurve;
    Sk8::PointGraphData8 mPumpLagCurve;
    float mRigYOffset;
    float mHeadingSpeedClamp;
    float mHeadingAccelerationClampMin;
    float mHeadingAccelerationClampMax;
    float mHeadingDeltaUmbra;
    float mHeadingDeltaPenumbra;
    float mElevationSpeedClamp;
    float mElevationAccelerationClampMin;
    float mElevationAccelerationClampMax;
    float mElevationDeltaUmbra;
    float mElevationDeltaPenumbra;
    float mTrackerSubjectAccelerationForMaxSmoothing;
    float mTrackerSubjectSmoothingDuration;
    float mTrackerSubjectMaxSpeed;
    float mTrackerSubjectMaxAcceleration;
    float mPushLagDuration;
    float mPushLagMaxSmoothing;
    float mHeadingChangeResponseSpeed;
    float mMirroringSpeed;
    float mTurningCentredDeadzone;
    float mCollisionInterpolationDuration;
    float mPumpingMinAcceleration;
    float mAvoidanceLookahead;
    float mAvoidanceSmoothing;
    float mAvoidanceEaseOut;
    float mDutchInterpolationSpeed;
    float mGrindMinLookaheadDistance;
    float mGrindMaxLookaheadDistance;
    float mGrindLookaheadTime;
    float mGrindFrustumAngleHorizontal;
    float mGrindFrustumAngleVertical;
    float mGrindMaxRelativeAngle;
    float mShakeGrindMagnitude;
    float mShakeOneShotMagnitude;
    float mShakeOneShotMinVelocity;
    float mShakeOneShotMaxVelocity;
    float mShakeOneShotFrequency;
    float mShakeOneShotDecay;
    float mShakeAmplitudeMin;
    float mShakeAmplitudeMax;
    float mShakeAmplitudeTopSkaterSpeed;
    float mShakeFrequencyMin;
    float mShakeFrequencyMax;
    float mShakeFrequencyTopSkaterSpeed;
    float mShakeDataFPS;
    float mShakeTranslationMultiplier;
    float mShakeRotationMultiplier;
    float mShakeDutchMultiplier;
    float mPumpLagDuration;
    float mPumpLagMaxSmoothing;
    float mPanUmbra;
    float mPanPenumbra;
    float mPanMinSmoothing;
    float mPanSmoothingMin;
    float mPanSmoothingMax;
    float mTiltSpeedClamp;
    float mTiltAccelerationClampMin;
    float mTiltSmoothingMin;
    float mTiltSmoothingMax;
    float mTiltAccelerationClampMax;
    float mTiltDeltaUmbra;
    float mTiltDeltaPenumbra;
    float mPanSpeedClamp;
    float mPanAccelerationClampMin;
    float mPanAccelerationClampMax;
    float mPanDeltaUmbra;
    float mPanDeltaPenumbra;
    float mCompassTimeBeforeAutoLineup;
    float mCompassAutoLineupSpeed;
    float mCompassMinDeadzoneSpeed;
    float mCompassMaxDeadzoneSpeed;
    float mCompassMaxDeadzoneSize;
    float mCompassDeadzoneSizeSmoothing;
    float mPositionerDistanceSmoothing;
    float mPositionerMinDistance;
    float mPositionerMinDistanceDuringWipeout;
    float mNearClippingDistanceMin;
    float mNearClippingDistanceMax;
    float mNearClippingDistanceStep;
    int mBlendFunction;
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_GAMECAMERAPARAMETERS_H
