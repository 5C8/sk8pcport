// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera compass: the headings (velocity, incline and trajectory based) and the filtered skater position
/// the game camera takes north from.

#ifndef CAMERA_CONTROLLERS_GAME_CAMERACOMPASS_H
#define CAMERA_CONTROLLERS_GAME_CAMERACOMPASS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "interfaces/irenderobject.h"
#include "physics/physdata.h"
#include "scaffold/core/math/angle.h"
#include "util/adaptivedeadzone.h"

namespace Sk8 {
namespace Camera {

struct GameCameraParameters;

/// Per-frame input of the camera compass: subject transform and angular velocity, ground and
/// landing incline normals, the jump trajectory, the grind direction and state flags.
// Skate 2 PDB: the CameraCompassInput constructor is in cameracompass.h.
class CameraCompassInput
{
public:
    rw::math::vpu::Vector3 mInclineNormal;
    rw::math::vpu::Vector3 mLandingInclineNormal;
    rw::math::vpu::Matrix44Affine mSubjectTransform;
    rw::math::vpu::Vector3 mSubjectAngularVelocity;
    rw::math::vpu::Vector3 mTrajectoryTargetHeading;
    rw::math::vpu::Vector3 mTrajectoryStart;
    rw::math::vpu::Vector3 mTrajectoryEnd;
    rw::math::vpu::Vector3 mGrindDir;
    float mVelocityChangeResponseSpeed;
    float mTrajectoryFraction;
    bool mSubjectIsOnGround;
    bool mOverrideVelocity;
    bool mZeroVelocity;
    bool mIsWipingOut;
    bool mIsWipeOutOver;
    bool mIsGrinding;
    bool mDrawDebug;
};

/// Headings the camera compass derives from the velocity, the incline and the trajectory, and the
/// filtered player position.
class CameraCompassOutput
{
public:
    Math::Angle mVelocityBasedHeading;
    Math::Angle mInclineBasedHeading;
    Math::Angle mTrajectoryBasedHeading;
    rw::math::vpu::Vector3 mFilteredPlayerPosition;
};

/// Works out from the skater's motion (the input) the headings the shots can take as north and the skater
/// position filtered through an adaptive deadzone (the output).
class CameraCompass
{
    CameraCompassInput mInput;
    CameraCompassOutput mOutput;
    const GameCameraParameters *mParameters;
    Math::Angle mGroundVelocityBasedHeading;
    Math::Angle mVelocityBasedHeading;
    Math::Angle mInclineBasedHeading;
    Math::Angle mTrajectoryBasedHeading;
    rw::math::vpu::Vector3 mSubjectVelocity;
    rw::math::vpu::Vector3 mDeadzoneVelocity;
    rw::math::vpu::Vector3 mLastPosition;
    bool mSubjectIsOnGround;
    bool mIsWipeOutOver;
    float mSubjectOnGroundCounter;
    float mTimeSinceDirectionChange;
    float mDeadzoneSize;
    Sk8::AdaptiveDeadzone<rw::math::vpu::Vector2,rw::math::vpu::Vector2 const &,rw::math::vpu::Vector2,rw::math::vpu::Vector2 const &> mAdaptiveDeadzone;

public:
    CameraCompass(const GameCameraParameters *parameters);

    ~CameraCompass();

    void Update(const float dT);

    void SetInput(const CameraCompassInput &input)
    {
        mInput = input;
    }

    const CameraCompassOutput &GetOutput() const
    {
        return mOutput;
    }

private:
    void UpdateGroundVelocityBasedHeading(const float dT);

    void UpdateInclineBasedHeading(const float dT);

    void UpdateTrajectoryBasedHeading(const float dT);

    void UpdateVelocityBasedHeading(const float dT);

    void UpdateVelocity(const float dT);

    static float HeadingFromDirection(const rw::math::vpu::Vector3 &dir);
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_CAMERACOMPASS_H
