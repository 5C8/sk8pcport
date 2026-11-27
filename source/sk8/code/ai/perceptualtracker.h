// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PerceptualTracker: follows a moving target with clamped acceleration and speed, reacting less to
/// small deviations (umbra/penumbra) the way an observer would.

#ifndef AI_PERCEPTUALTRACKER_H
#define AI_PERCEPTUALTRACKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <math.h>
#include "rw/math/vpu/scalar.h"
#include "rw/math/vpu/vector3.h"
#include "scaffold/core/math/angle.h"
#include "ai/tracker.h"
namespace Sk8 {
namespace AI {

/**
  \brief Tracks a target value: each Update accelerates the tracked value towards the target,
         clamps the acceleration and the speed, then smooths the step.

  The distance to the target picks the reaction: inside the umbra the tracker uses the maximum
  acceleration clamp and smoothing (it barely reacts to small deviations), beyond the penumbra the
  minimum ones, and in between a linear blend (EvaluatePenumbra).

  T is the tracked value (float, Math::Angle or rw::math::vpu::Vector3) and TParam the way it is
  passed; D is the type of its velocity and acceleration (float for float and Math::Angle, Vector3
  for Vector3) and DParam the way that is passed. The binary has the instantiations
  <float,float,float,float>, <Math::Angle,Math::Angle,float,float> and
  <Vector3,const Vector3 &,Vector3,const Vector3 &> (Vector3 = rw::math::vpu::Vector3).
*/
template <typename T, typename TParam, typename D, typename DParam>
class PerceptualTracker
{
public:
    /// What the tracker follows: the target position.
    struct Input
    {
        T mPosition;
    };

    /// The tracked position, its velocity and acceleration, and the clamp and smoothing of the last Update.
    struct Output
    {
        T mPosition;
        D mVelocity;
        D mAcceleration;
        float mAccelerationClamp;
        float mSmoothing;
    };

    /// Tuning: umbra and penumbra distances, speed clamp, acceleration clamp and smoothing ranges.
    struct Parameters
    {
        float mUpdateTime;
        float mUmbra;
        float mPenumbra;
        float mSpeedClamp;
        float mAccelerationClampMin;
        float mAccelerationClampMax;
        float mSmoothingMin;
        float mSmoothingMax;
    };

private:
    Input mInput;
    Output mOutput;
    Parameters mParameters;

public:
    PerceptualTracker(float updateTime, TParam zeroPosition, DParam zeroDelta);

    void Update(const float dT, TParam target);

    // 0x8296CAA0: <float,float,float,float>
    // 0x8296CEB8: <Math::Angle,Math::Angle,float,float>
    // 0x8296D1B0: <Vector3,const Vector3 &,Vector3,const Vector3 &>
    T GetValue() const { return mOutput.mPosition; }

    // 0x8296CAB0: <float,float,float,float>
    // 0x8296CEC8: <Math::Angle,Math::Angle,float,float>
    T GetTarget() const { return mInput.mPosition; }

    // 0x8296CAC0: <float,float,float,float>
    // 0x8296CED8: <Math::Angle,Math::Angle,float,float>
    D GetVelocity() const { return mOutput.mVelocity; }

    // 0x8296CAD0: <float,float,float,float>
    // 0x8296CEE8: <Math::Angle,Math::Angle,float,float>
    D GetAcceleration() const { return mOutput.mAcceleration; }

    // 0x8296CAE0: <float,float,float,float>
    // 0x8296CEF8: <Math::Angle,Math::Angle,float,float>
    float GetSmoothing() const { return mOutput.mSmoothing; }

    // 0x8296CAF0: <float,float,float,float>
    // 0x8296CF08: <Math::Angle,Math::Angle,float,float>
    float GetSpeedClamp() const { return mParameters.mSpeedClamp; }

    // 0x8296CB00: <float,float,float,float>
    // 0x8296CF18: <Math::Angle,Math::Angle,float,float>
    float GetAccelerationClamp() const { return mOutput.mAccelerationClamp; }

    float GetAccelerationClampMin() const;

    float GetAccelerationClampMax() const;

    // 0x8296CB10: <float,float,float,float>
    // 0x8296CF28: <Math::Angle,Math::Angle,float,float>
    float GetUmbra() const { return mParameters.mUmbra; }

    // 0x8296CB20: <float,float,float,float>
    // 0x8296CF38: <Math::Angle,Math::Angle,float,float>
    float GetPenumbra() const { return mParameters.mPenumbra; }

    // 0x8296CB30: <float,float,float,float>
    // 0x8296CF48: <Math::Angle,Math::Angle,float,float>
    float GetSmoothingMin() const { return mParameters.mSmoothingMin; }

    // 0x8296CB40: <float,float,float,float>
    // 0x8296CF58: <Math::Angle,Math::Angle,float,float>
    float GetSmoothingMax() const { return mParameters.mSmoothingMax; }

    // 0x8296CB50: <float,float,float,float>
    // 0x8296CF68: <Math::Angle,Math::Angle,float,float>
    // 0x8296D1C8: <Vector3,const Vector3 &,Vector3,const Vector3 &>
    void SetInitialSubjectValues(const T &position) { mInput.mPosition = position; }

    // 0x8296CB60: <float,float,float,float>
    // 0x8296CF78: <Math::Angle,Math::Angle,float,float>
    // 0x8296D1D8: <Vector3,const Vector3 &,Vector3,const Vector3 &>
    void SetInitialTrackerValues(const T &position, DParam velocity, DParam acceleration)
    {
        mOutput.mPosition = position;
        mOutput.mVelocity = velocity;
        mOutput.mAcceleration = acceleration;
    }

    // 0x8296CB80: <float,float,float,float>
    // 0x8296CF98: <Math::Angle,Math::Angle,float,float>
    // 0x8296D210: <Vector3,const Vector3 &,Vector3,const Vector3 &>
    void SetSpeedClamp(const float value) { mParameters.mSpeedClamp = value; }

    // 0x8296DCF0: <float,float,float,float>
    // 0x8296CFA8: <Math::Angle,Math::Angle,float,float>
    // 0x8296DFB0: <Vector3,const Vector3 &,Vector3,const Vector3 &>
    void SetAccelerationClampMin(const float value) { mParameters.mAccelerationClampMin = value; }

    // 0x8296DD00: <float,float,float,float>
    // 0x8296CFB8: <Math::Angle,Math::Angle,float,float>
    // 0x8296DFC0: <Vector3,const Vector3 &,Vector3,const Vector3 &>
    void SetAccelerationClampMax(const float value) { mParameters.mAccelerationClampMax = value; }

    // 0x8297E618: <float,float,float,float>
    // 0x8297EAE8: <Vector3,const Vector3 &,Vector3,const Vector3 &>
    void SetAccelerationClampConstant(const float value)
    {
        mParameters.mAccelerationClampMin = value;
        mParameters.mAccelerationClampMax = value;
    }

    // 0x8296DD10: <float,float,float,float>
    // 0x8296CFC8: <Math::Angle,Math::Angle,float,float>
    // 0x8296DFD0: <Vector3,const Vector3 &,Vector3,const Vector3 &>
    void SetSmoothingMin(const float value) { mParameters.mSmoothingMin = value; }

    // 0x8296DD20: <float,float,float,float>
    // 0x8296CFD8: <Math::Angle,Math::Angle,float,float>
    // 0x8296DFE0: <Vector3,const Vector3 &,Vector3,const Vector3 &>
    void SetSmoothingMax(const float value) { mParameters.mSmoothingMax = value; }

    // 0x8297E628: <float,float,float,float>
    // 0x8296CFE8: <Math::Angle,Math::Angle,float,float>
    // 0x8297EAF8: <Vector3,const Vector3 &,Vector3,const Vector3 &>
    void SetSmoothingConstant(const float value)
    {
        mParameters.mSmoothingMin = value;
        mParameters.mSmoothingMax = value;
    }

    // 0x8296CFF8: <Math::Angle,Math::Angle,float,float>
    void SetUmbraValue(const float value) { mParameters.mUmbra = value; }

    // 0x8296D008: <Math::Angle,Math::Angle,float,float>
    void SetPenumbraValue(const float value) { mParameters.mPenumbra = value; }

private:
    /**
      \brief value with its magnitude limited to max (the direction kept).
    */
    // 0x829806D8: <float,float,float,float>::ClampMagnitude<float,float>
    // 0x829806F8: <Math::Angle,Math::Angle,float,float>::ClampMagnitude<float,float>
    // 0x82980718: <Vector3,const Vector3 &,Vector3,const Vector3 &>::ClampMagnitude<Vector3,const Vector3 &>
    template <typename X, typename XParam>
    X ClampMagnitude(XParam value, float max)
    {
        X result = value;
        const float magnitude = Mag(value);
        if (magnitude > max)
        {
            // Written as a compound assignment: for float this compiler then computes
            // value / magnitude * max (the binary's float instances), for Vector3 value * (max / magnitude).
            result *= max / magnitude;
        }
        return result;
    }

    float EvaluatePenumbra(float value, float umbra, float penumbra);

    float Mag(const rw::math::vpu::Vector3 &value);

    float Mag(float value);

    float Project(const rw::math::vpu::Vector3 &value1, const rw::math::vpu::Vector3 &value2);

    float Project(float value1, float value2);
};

/**
  \brief A tracker at rest on zeroPosition.
  \param updateTime    Stored in the parameters (Update takes its own time step).
  \param zeroPosition  The initial target and tracked position.
  \param zeroDelta     The initial velocity and acceleration (the zero of D).
*/
// 0x8296E630: <float,float,float,float>
// 0x82980158: <Math::Angle,Math::Angle,float,float>
// 0x829801A0: <Vector3,const Vector3 &,Vector3,const Vector3 &>
template <typename T, typename TParam, typename D, typename DParam>
PerceptualTracker<T, TParam, D, DParam>::PerceptualTracker(float updateTime, TParam zeroPosition, DParam zeroDelta)
{
    mParameters.mUpdateTime = updateTime;
    mInput.mPosition = zeroPosition;
    mOutput.mPosition = zeroPosition;
    mOutput.mVelocity = zeroDelta;
    mOutput.mAcceleration = zeroDelta;
    mOutput.mSmoothing = 0.0f;
    mOutput.mAccelerationClamp = 0.0f;
}

/**
  \brief Moves the tracked value towards target.
  \param dT      The time step.
  \param target  The new target position.
*/
// 0x82995B30: <float,float,float,float>
// 0x82995D08: <Math::Angle,Math::Angle,float,float>
// 0x82995FF8: <Vector3,const Vector3 &,Vector3,const Vector3 &>
template <typename T, typename TParam, typename D, typename DParam>
void PerceptualTracker<T, TParam, D, DParam>::Update(const float dT, TParam target)
{
    mInput.mPosition = target;

    const D delta = target - mOutput.mPosition;

    // The acceleration that would reach the target in one step.
    const D desiredVelocity = delta / dT;
    mOutput.mAcceleration = (desiredVelocity - mOutput.mVelocity) / dT;

    // 1 inside the umbra, 0 beyond the penumbra: picks the clamp and smoothing between their minimum
    // and maximum.
    const float penumbraScale = EvaluatePenumbra(Mag(delta), mParameters.mUmbra, mParameters.mPenumbra);

    // Only acceleration towards the target is clamped.
    if (Project(mOutput.mAcceleration, delta) > 0.0f)
    {
        if (mParameters.mAccelerationClampMin != mParameters.mAccelerationClampMax)
        {
            mOutput.mAccelerationClamp = rw::math::vpu::Lerp(mParameters.mAccelerationClampMin, mParameters.mAccelerationClampMax, penumbraScale);
        }
        else
        {
            mOutput.mAccelerationClamp = mParameters.mAccelerationClampMax;
        }
        mOutput.mAcceleration = ClampMagnitude<D, DParam>(mOutput.mAcceleration, mOutput.mAccelerationClamp);
    }

    mOutput.mVelocity += mOutput.mAcceleration * dT;
    const float speedClamp = mParameters.mSpeedClamp;
    mOutput.mVelocity = ClampMagnitude<D, DParam>(mOutput.mVelocity, speedClamp);

    // The step converts to T (for Math::Angle a wrapped angle) before it is added.
    const T newPosition = mOutput.mPosition + T(mOutput.mVelocity * dT);

    if (mParameters.mSmoothingMin != mParameters.mSmoothingMax)
    {
        mOutput.mSmoothing = rw::math::vpu::Lerp(mParameters.mSmoothingMin, mParameters.mSmoothingMax, penumbraScale);
    }
    else
    {
        mOutput.mSmoothing = mParameters.mSmoothingMax;
    }

    // Smoothing 0 takes the whole step, 1 stays put.
    mOutput.mPosition = mOutput.mPosition + (newPosition - mOutput.mPosition) * (1.0f - mOutput.mSmoothing);
}

/**
  \brief The magnitude of a float: its absolute value.
*/
// 0x8296FF80: <float,float,float,float>
// 0x8296FFF8: <Math::Angle,Math::Angle,float,float>
template <typename T, typename TParam, typename D, typename DParam>
float PerceptualTracker<T, TParam, D, DParam>::Mag(float value)
{
    return fabsf(value);
}

/**
  \brief The magnitude of a vector: its length.
*/
// 0x82970070: <Vector3,const Vector3 &,Vector3,const Vector3 &>
template <typename T, typename TParam, typename D, typename DParam>
float PerceptualTracker<T, TParam, D, DParam>::Mag(const rw::math::vpu::Vector3 &value)
{
    return rw::math::vpu::Magnitude(value);
}

/**
  \brief The projection of two floats: their product (positive when they have the same sign).
*/
// 0x8296FF90: <float,float,float,float>
// 0x82970008: <Math::Angle,Math::Angle,float,float>
template <typename T, typename TParam, typename D, typename DParam>
float PerceptualTracker<T, TParam, D, DParam>::Project(float value1, float value2)
{
    return value1 * value2;
}

/**
  \brief The projection of two vectors: their dot product (positive when they point the same way).
*/
// 0x829700E8: <Vector3,const Vector3 &,Vector3,const Vector3 &>
template <typename T, typename TParam, typename D, typename DParam>
float PerceptualTracker<T, TParam, D, DParam>::Project(const rw::math::vpu::Vector3 &value1, const rw::math::vpu::Vector3 &value2)
{
    return rw::math::vpu::Dot(value1, value2);
}

/**
  \brief How far value is from the penumbra.
  \return 1 below umbra, 0 from penumbra on, falling linearly in between.
*/
// 0x8296FF28: <float,float,float,float>
// 0x8296FFA0: <Math::Angle,Math::Angle,float,float>
// 0x82970018: <Vector3,const Vector3 &,Vector3,const Vector3 &>
template <typename T, typename TParam, typename D, typename DParam>
float PerceptualTracker<T, TParam, D, DParam>::EvaluatePenumbra(float value, float umbra, float penumbra)
{
    if (value < umbra)
    {
        return 1.0f;
    }
    if (value < penumbra)
    {
        return 1.0f - (value - umbra) / (penumbra - umbra);
    }
    return 0.0f;
}

} // namespace AI
} // namespace Sk8

#endif // AI_PERCEPTUALTRACKER_H
