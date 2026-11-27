// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Camera::GrindDetector: finds the grind the game camera should anticipate.

#ifndef CAMERA_CONTROLLERS_GAME_GRINDDETECTOR_H
#define CAMERA_CONTROLLERS_GAME_GRINDDETECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "scaffold/core/math/angle.h"
#include "camera/controllers/game/gamecameracontroller.h"

namespace Sk8 {
namespace Physics {

struct GrindPrimitive;

} // namespace Physics

namespace Camera {

struct GameCameraParameters;

/// Looks for the grind the skater is heading for: while not grinding, Update searches the grinds inside a
/// frustum in front of the skater (sized by the GameCameraParameters grind frustum angles and lookahead
/// distance, bounded by a box from AddFrustumRayToBox) for the best candidate, whose position and angle it
/// keeps. UpdateGrindAnticipation turns it into a smoothed anticipation value for the camera, unless an
/// obscurer (kObscurerRadius) hides the grind from the camera.
class GrindDetector
{
    const GameCameraParameters *mParameters;
    rw::math::vpu::Vector3 mNearestGrindPos;
    Math::Angle mGrindPosAngle;
    Math::Angle mGrindHeading;
    float mGrindAnticipation;
    float mGrindAnticipationShaped;
    bool mGrindPosValid;

public:
    GrindDetector(const GameCameraParameters *parameters);

    void Update(const rw::math::vpu::Matrix44Affine &frustumMtx, float speed, bool isGrinding);

    void UpdateGrindAnticipation(const float dT, const rw::math::vpu::Vector3 &cameraPos, const rw::math::vpu::Vector3 &skaterPos);

    bool GetGrindPositionValid() const;

    rw::math::vpu::Vector3 GetGrindPos() const;

    Math::Angle GetGrindPosAngle() const;

    Math::Angle GetGrindHeading() const;

    float GetGrindAnticipation() const;

private:
    void Reset();

    bool FindBestGrindCandidate(const rw::math::vpu::Matrix44Affine &frustumMtx, float frustumRadius, Math::Angle frustumAngleX, Math::Angle frustumAngleY, Math::Angle maxRelativeAngle);

    void AddPointToBox(rw::math::vpu::Vector3 &boxMin, rw::math::vpu::Vector3 &boxMax, const rw::math::vpu::Vector3 &point);

    void AddFrustumRayToBox(rw::math::vpu::Vector3 &boxMin, rw::math::vpu::Vector3 &boxMax, const rw::math::vpu::Matrix44Affine &frustumMtx, float frustumRadius, Math::Angle pitch, Math::Angle yaw);

    float GetGrindDistance(Sk8::Physics::GrindPrimitive *grind, const rw::math::vpu::Vector3 &pos);

    Math::Angle GetPitchToGrind(Sk8::Physics::GrindPrimitive *grind, const rw::math::vpu::Matrix44Affine &inverseFrustumMtx);

    Math::Angle GetYawToGrind(Sk8::Physics::GrindPrimitive *grind, const rw::math::vpu::Matrix44Affine &inverseFrustumMtx);

    bool GetCameraToGrindIsObscured(const rw::math::vpu::Vector3 &cameraPos, const rw::math::vpu::Vector3 &obscurerPos, float obscurerRadius) const;

    static float LineToPointDistance2DSquared(const rw::math::vpu::Vector2 &linePt1, const rw::math::vpu::Vector2 &linePt2, const rw::math::vpu::Vector2 &testPt);
};

extern float kGrindAnticipationDecSpeed;
extern float kGrindAnticipationIncSpeed;
extern float kObscurerRadius;

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_GRINDDETECTOR_H
