// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera shake effect: keyframed shake curves loaded from a .shk file, one-shot tremors on landings and grinds.

#ifndef CAMERA_CONTROLLERS_GAME_SHAKEEFFECT_H
#define CAMERA_CONTROLLERS_GAME_SHAKEEFFECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Camera {

struct GameCameraParameters;

/// Shakes the camera matrix: a looping keyframed shake scaled by the subject speed and distance, plus a decaying
/// one-shot effect (Tremor) on landings and grinds.
class ShakeEffect
{
    const GameCameraParameters *mParameters;
    rw::math::vpu::Vector3 *mPositions;
    rw::math::vpu::Vector3 *mRotations;
    rw::math::vpu::Vector3 mShakeOffset;
    int mNumKeyframes;
    float mTime;
    float mOneShotEffect;
    float mMultiplier;
    bool mWaitForDrop;
    float mOneShotMagnitude;
    float mLandingHarshness;
    float mLandingSpeed;

public:
    ShakeEffect(const GameCameraParameters *parameters);

    ~ShakeEffect();

    rw::math::vpu::Matrix44Affine Apply(const float dT, const float subjectSpeed, const float subjectDistance, const rw::math::vpu::Matrix44Affine &mtx, const bool activate);

    bool Tremor(float amplitude);

    bool Tremor(const rw::math::vpu::Vector3 &normal, const rw::math::vpu::Vector3 &velocity);

    rw::math::vpu::Vector3 GetTranslationOffset() const
    {
        return mShakeOffset;
    }

    void Load(const char *filename);

private:
    float EvaluateCurve(const rw::math::vpu::Matrix44 &mtx, float min, float max, float speed, float topSpeed);
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_SHAKEEFFECT_H
