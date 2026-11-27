// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera shake effect: a looping keyframed shake (loaded from a .shk token file) scaled by the subject speed and
/// distance, plus a decaying one-shot effect on landings and grinds.

#include "shakeeffect.h"

#include "gamecameraparameters.h"
#include "debug/debugoverlay.h"
#include "rw/math/vpu.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/bezierlite.h"
#include "scaffold/util/singletonholder.h"
#include "util/TokenFile.h"

#include <stdlib.h>
#include <xboxmath.h>

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

namespace Sk8 {
namespace Camera {

// Defined (static) in CameraManager.cpp, which the camera_lib unity build includes before this file: debug drawing
// is skipped while the camera updates in jobs.
extern cVarBoolRef kbEnableMultithreadedCamera;

static cVarBoolRef kbShakeShowDebugInfo("Camera_Debug", "kbShakeShowDebugInfo", "Show shake debug (continuous)", false, NULL);
static cVarBoolRef kbShakeShowOneShotDebugInfo("Camera_Debug", "kbShakeShowOneShotDebugInfo", "Show shake debug (one shot)", false, NULL);

/**
  \brief A shake with no keyframes yet (Load reads them), fully faded in, no one-shot effect.
  \param parameters  The game camera parameters (shake curves, multipliers and one-shot tuning).
*/
// 0x82969F90
ShakeEffect::ShakeEffect(const GameCameraParameters *parameters)
: mParameters(parameters),
      mTime(0.0f),
      mNumKeyframes(0),
      mOneShotEffect(0.0f),
      mWaitForDrop(false),
      mOneShotMagnitude(0.0f),
      mLandingHarshness(0.0f),
      mMultiplier(1.0f),
      mLandingSpeed(0.0f)
{
    mShakeOffset = rw::math::vpu::GetVector3_Zero();
}

/**
  \brief Frees the keyframes (the arrays Load allocated; never set when Load was not called).
*/
// 0x82969FF0
ShakeEffect::~ShakeEffect()
{
    delete[] mPositions;
    delete[] mRotations;
}

/**
  \brief Reads a speed curve: the bezier curve's y at speed / topSpeed (clamped to 0..1), mapped to min..max.
  \param mtx       The bezier curve.
  \param min       The value at curve y 0 (and the value when topSpeed is 0).
  \param max       The value at curve y 1.
  \param speed     The subject speed.
  \param topSpeed  The speed at the end of the curve.
  \return          The value.
*/
// 0x8296A038
float ShakeEffect::EvaluateCurve(const rw::math::vpu::Matrix44 &mtx, float min, float max, float speed, float topSpeed)
{
    if (topSpeed == 0.0f)
    {
        return min;
    }

    const float x = rw::math::fpu::Clamp(speed / topSpeed, 0.0f, 1.0f);
    const float scaled = Math::BezierLite::EvaluateYatX(mtx, x) * (max - min);
    return scaled + min;
}

/**
  \brief Starts a one-shot shake of amplitude times the one-shot magnitude, unless a stronger one is running.
  \param amplitude  The tremor strength (0..1).
  \return           Whether the tremor replaced the running one-shot effect.
*/
// 0x8296A0D0
bool ShakeEffect::Tremor(float amplitude)
{
    if (mParameters->mShakeOneShotMagnitude * amplitude > mOneShotEffect)
    {
        mOneShotEffect = mParameters->mShakeOneShotMagnitude * amplitude;
        return true;
    }

    return false;
}

/**
  \brief A landing tremor: its strength grows with the velocity component into the surface (a grazing landing gives
         none), squared, between the one-shot minimum and maximum velocities.
  \param normal    The landing surface normal.
  \param velocity  The subject velocity at the landing.
  \return          Whether the tremor started (it then records its magnitude, harshness and speed for the debug
                   display).
*/
// 0x8296A108
bool ShakeEffect::Tremor(const rw::math::vpu::Vector3 &normal, const rw::math::vpu::Vector3 &velocity)
{
    const rw::math::vpu::VecFloat vellength = rw::math::vpu::Magnitude(velocity);

    if (vellength < rw::math::vpu::VecFloat(0.00001f))
    {
        return false;
    }

    // The cosine of the angle between the velocity and the surface, then that angle as 0 (head on) to 1 (90 degrees
    // or more).
    const float landingHarshness = rw::math::fpu::Clamp<float>(rw::math::vpu::Dot(-normal, velocity / vellength), -1.0f, 1.0f);
    const float grazing = rw::math::fpu::Clamp<float>(rw::math::vpu::ACos(rw::math::vpu::VecFloat(landingHarshness)) * (2.0f / rw::math::fpu::PI), 0.0f, 1.0f);
    const float headOn = 1.0f - grazing;
    const float impactSpeed = static_cast<float>(vellength) * headOn;

    if (impactSpeed > 0.0f)
    {
        float magnitude = rw::math::fpu::Clamp((impactSpeed - mParameters->mShakeOneShotMinVelocity) / (mParameters->mShakeOneShotMaxVelocity - mParameters->mShakeOneShotMinVelocity), 0.0f, 1.0f);
        magnitude *= magnitude;

        if (Tremor(magnitude))
        {
            mOneShotMagnitude = magnitude;
            mLandingHarshness = headOn * 100.0f;
            mLandingSpeed = rw::math::vpu::Magnitude(velocity);
            return true;
        }
    }

    return false;
}

/**
  \brief Shakes a camera matrix: plays the keyframes at the speed curve's frequency, scaled by the speed curve's
         amplitude plus the one-shot effect, faded in or out over a fifth of a second and fading with the subject
         distance; the keyframe rotation (euler angles) rotates the matrix, the keyframe translation (in the matrix's
         axes) is kept for GetTranslationOffset. The one-shot effect then decays.
  \param dT               The frame time (seconds).
  \param subjectSpeed     The subject speed (the curves' x).
  \param subjectDistance  The camera's distance from the subject: full shake up to 2.8, none from 3.4.
  \param mtx              The camera matrix.
  \param activate         Whether the shake fades in (else out).
  \return                 The shaken camera matrix.
*/
// 0x82991CA8
rw::math::vpu::Matrix44Affine ShakeEffect::Apply(const float dT, const float subjectSpeed, const float subjectDistance, const rw::math::vpu::Matrix44Affine &mtx, const bool activate)
{
    enum { kFadeRate = 5 };                 // multiplier change per second
    const float kFullShakeDistance = 2.8f;
    const float kNoShakeDistance = 3.4f;
    const float kMinOneShotEffect = 0.005f; // below this the one-shot effect stops

    if (activate)
    {
        mMultiplier += dT * kFadeRate;
    }
    else
    {
        mMultiplier -= dT * kFadeRate;
    }
    mMultiplier = rw::math::fpu::Clamp(mMultiplier, 0.0f, 1.0f);

    const float amplitude = EvaluateCurve(mParameters->mShakeAmplitudeCurve, mParameters->mShakeAmplitudeMin, mParameters->mShakeAmplitudeMax,
                                          subjectSpeed, mParameters->mShakeAmplitudeTopSkaterSpeed);
    const float magnitude = (amplitude + mOneShotEffect) * mMultiplier;

    float frequency = EvaluateCurve(mParameters->mShakeFrequencyCurve, mParameters->mShakeFrequencyMin, mParameters->mShakeFrequencyMax,
                                    subjectSpeed, mParameters->mShakeFrequencyTopSkaterSpeed);
    if (mOneShotEffect > 0.0f)
    {
        frequency = mParameters->mShakeOneShotFrequency;
    }

    const float fps = mParameters->mShakeDataFPS * frequency;
    mTime += fps * dT;

    const float distanceMultiplier = rw::math::fpu::Clamp((kNoShakeDistance - subjectDistance) * (1.0f / (kNoShakeDistance - kFullShakeDistance)), 0.0f, 1.0f);

    // Interpolate between the two keyframes around mTime (the shake loops).
    const float fraction = rw::math::vpu::Modulo(rw::math::vpu::VecFloat(mTime), rw::math::vpu::VecFloat(1.0f));
    const unsigned int frame = static_cast<unsigned int>(mTime - fraction);
    const unsigned int key = frame % mNumKeyframes;
    const unsigned int nextKey = (key + 1) % mNumKeyframes;

    rw::math::vpu::Vector3 shakeRotation = mRotations[key] * (1.0f - fraction) + mRotations[nextKey] * fraction;
    const rw::math::vpu::Vector3 translation = mPositions[key] * (1.0f - fraction) + mPositions[nextKey] * fraction;

    shakeRotation = shakeRotation * magnitude * distanceMultiplier * mParameters->mShakeRotationMultiplier;
    shakeRotation.SetZ((shakeRotation * mParameters->mShakeDutchMultiplier).GetZ());

    rw::math::vpu::Matrix44Affine shakeMatrix = rw::math::vpu::Matrix44AffineFromEulerXYZ(shakeRotation);
    shakeMatrix.wAxis = rw::math::vpu::GetVector3_Zero();

    rw::math::vpu::Matrix44Affine rotationOnlyMtx = mtx;
    rotationOnlyMtx.wAxis = rw::math::vpu::GetVector3_Zero();
    mShakeOffset = translation * mParameters->mShakeTranslationMultiplier * magnitude * distanceMultiplier;
    mShakeOffset = rw::math::vpu::TransformPoint(mShakeOffset, rotationOnlyMtx);

    shakeMatrix = rw::math::vpu::Mult(shakeMatrix, mtx);

    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    if (kbShakeShowDebugInfo)
    {
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 200, xcore::tRGBA::kWhite, false, "Shake fps %f, amplitude %f", fps, magnitude);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 220, xcore::tRGBA::kWhite, false, "Distance %0.2f, distanceMult %0.3f", subjectDistance, distanceMultiplier);
    }

    if (kbShakeShowOneShotDebugInfo)
    {
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 540, xcore::tRGBA::kWhite, false, "Landing speed %0.1fm/s", mLandingSpeed);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 560, xcore::tRGBA::kWhite, false, "Landing angle harshness %0.1f%%", mLandingHarshness);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 580, xcore::tRGBA::kWhite, false, "Magnitude %f = %0.f%%", mOneShotMagnitude, mOneShotMagnitude / mParameters->mShakeOneShotMagnitude * 100.0f);
    }

    mOneShotEffect *= 1.0f - mParameters->mShakeOneShotDecay;
    if (mOneShotEffect < kMinOneShotEffect)
    {
        mOneShotEffect = 0.0f;
    }

    return shakeMatrix;
}

/**
  \brief Loads the shake keyframes from data\<filename>: the keyframe count, then per keyframe the rotation (euler
         x, y, z and an unused value) and the translation (x, y, z and an unused value). Both sets are centred on
         their average, so the shake does not drift.
  \param filename  The shake file, relative to data\.
*/
// 0x8299C7D0
void ShakeEffect::Load(const char *filename)
{
    char szFullPath[256];
    rw::core::stdc::Sprintf(szFullPath, "%s%s", "data\\", filename);

    TokenFile tokenFile(szFullPath);

    mNumKeyframes = tokenFile.ReadInt();
    mPositions = new (kMemCategory_Camera, "ShakePositions", EA::Allocator::MEM_PERM) rw::math::vpu::Vector3[mNumKeyframes];
    mRotations = new (kMemCategory_Camera, "ShakeRotations", EA::Allocator::MEM_PERM) rw::math::vpu::Vector3[mNumKeyframes];

    rw::math::vpu::Vector3 positionSum = rw::math::vpu::GetVector3_Zero();
    rw::math::vpu::Vector3 rotationSum = positionSum;

    for (int keyframe = 0; keyframe < mNumKeyframes; ++keyframe)
    {
        const float rotationX = tokenFile.ReadFloat();
        const float rotationY = tokenFile.ReadFloat();
        const float rotationZ = tokenFile.ReadFloat();
        tokenFile.ReadFloat();
        const float positionX = tokenFile.ReadFloat();
        const float positionY = tokenFile.ReadFloat();
        const float positionZ = tokenFile.ReadFloat();
        tokenFile.ReadFloat();

        mRotations[keyframe].SetX(rotationX);
        mRotations[keyframe].SetY(rotationY);
        mRotations[keyframe].SetZ(rotationZ);
        mPositions[keyframe].SetX(positionX);
        mPositions[keyframe].SetY(positionY);
        mPositions[keyframe].SetZ(positionZ);

        positionSum += mPositions[keyframe];
        rotationSum += mRotations[keyframe];
    }

    const float inverseCount = 1.0f / mNumKeyframes;
    const rw::math::vpu::Vector3 positionAverage = positionSum * inverseCount;
    const rw::math::vpu::Vector3 rotationAverage = rotationSum * inverseCount;

    for (int keyframe = 0; keyframe < mNumKeyframes; ++keyframe)
    {
        mPositions[keyframe] -= positionAverage;
        mRotations[keyframe] -= rotationAverage;
    }
}

} // namespace Camera
} // namespace Sk8
