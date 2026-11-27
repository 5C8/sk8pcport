// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera frame composer: the reference point a shot frames and the camera orientation that frames it.

#ifndef CAMERA_CONTROLLERS_GAME_FRAMECOMPOSER_H
#define CAMERA_CONTROLLERS_GAME_FRAMECOMPOSER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "shotparameterdefinitions.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/impl/colour.h"

namespace Sk8 {

class Actor;
namespace Camera {

class IFramingTechnique;
class ShotInstance;
class ShotParameterCollection;
struct GameCameraParameters;

/// Composes the camera frame of a shot: the reference point from the subject and the shot's reference weights,
/// the camera rotation of the shot's framing technique (blended between two shots in a transition) and the roll.
class FrameComposer
{
    const GameCameraParameters *mParameters;
    const Sk8::Actor *mActor;
    float mLastRoll;
    rw::math::vpu::Quaternion mLastRotation;
    rw::math::vpu::Vector3 mAnchorPos;
    IFramingTechnique *mTechnique[2];

public:
    FrameComposer(const GameCameraParameters *parameters, const Sk8::Actor *actor);

    ~FrameComposer();

    rw::math::vpu::Quaternion DoFraming(const float dT, const rw::math::vpu::Quaternion &previousQuat, const ShotInstance &previousShot, const ShotInstance &currentShot, float framingInterpolation, const rw::math::vpu::Vector3 &subjectPos, const rw::math::vpu::Vector3 &cameraPos, float aspectRatio, float mirroring);

    rw::math::vpu::Vector3 CalculateReferencePoint(const rw::math::vpu::Vector3 &subjectPos, float headWeight, float hipsWeight, float grindWeight, float COMWeight, float boardWeight, float trajectoryWeight, float anchorWeight);

    float GetRoll() const
    {
        return mLastRoll;
    }

    void SetRoll(float roll)
    {
        mLastRoll = roll;
    }

    void SetActor(const Sk8::Actor *actor)
    {
        mActor = actor;
    }

    void SetAnchorPos(const rw::math::vpu::Vector3 &pos)
    {
        mAnchorPos = pos;
    }

    void DrawReferencePoint(const rw::math::vpu::Vector3 &subjectPos, const ShotParameterCollection *shot, bool direct);

private:
    rw::math::vpu::Quaternion DoFramingRecursive(const float dT, const ShotInstance &shot, const rw::math::vpu::Vector3 &subjectPos, const rw::math::vpu::Vector3 &cameraPos, float aspectRatio, float mirroring);

    rw::math::vpu::Quaternion DoSingleFraming(const float dT, const ShotInstance &shot, const rw::math::vpu::Vector3 &subjectPos, const rw::math::vpu::Vector3 &cameraPos, float aspectRatio, float mirroring);

    float CalculateTurningDutchAngle(const float dT, const ShotInstance &shot);

    void ConstructCameraMatrix(const rw::math::vpu::Quaternion &quat, rw::math::vpu::Matrix44Affine &cameraMatrix);

    IFramingTechnique *GetTechnique(FramingTechniqueID id);

    void ReleaseTechnique(IFramingTechnique *technique);

    void InterpolateRoll(const float dT, float &roll);

    void DrawLocator(const rw::math::vpu::Vector3 &pos, xcore::tRGBA rgba, bool direct);
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_FRAMECOMPOSER_H
