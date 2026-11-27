// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PIDFilter: a PID controller that drives a float or vector value towards a target.

#ifndef PHYSICS_PHYSICSPIDFILTER_H
#define PHYSICS_PHYSICSPIDFILTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physdata.h"
#include "physics/collision/grinddata.h"
#include "singletons/theglobalattributecollection.h"
namespace Sk8 {
namespace Physics {

/**
  \brief Drives a value (float or rw::math::vpu::Vector3) towards a target: each Update adds the
         error times mPVal, the integral of the error times mIVal and the target's derivative less
         the value's own last step times mDVal. The integral and the target's derivative are
         low-pass filtered with the gain mIntegralVal (PhysicsControllerData).
*/
template <typename T>
class PIDFilter
{
    PhysicsControllerData mControlData;
    T mVal;
    T mLastTarget;
    T mIntegral;
    T mDerivative;
    T mDerivativeInput;

public:
    PIDFilter(const PhysicsControllerData &data, const T &initVal);

    T Update(T target);

    T GetDerivative();

    void SetControlData(const PhysicsControllerData &data);

    // 0x82DD0A98: PIDFilter<rw::math::vpu::Vector3>
    void SetVal(const T &val) { mVal = val; }

    void Reset(const T &initVal);
};

// The constructor and Reset differ for float and Vector3 (how the zero is written): physicspidfilter.cpp
// defines them for each type.
template <>
PIDFilter<float>::PIDFilter(const PhysicsControllerData &data, const float &initVal);

template <>
PIDFilter<rw::math::vpu::Vector3>::PIDFilter(const PhysicsControllerData &data, const rw::math::vpu::Vector3 &initVal);

template <>
void PIDFilter<float>::Reset(const float &initVal);

template <>
void PIDFilter<rw::math::vpu::Vector3>::Reset(const rw::math::vpu::Vector3 &initVal);

/**
  \brief Moves the value one step towards target.
  \param target  The value to reach.
  \return        The new value.
*/
// 0x82D578B8: PIDFilter<float>
// 0x82DD0AB0: PIDFilter<rw::math::vpu::Vector3>
template <typename T>
T PIDFilter<T>::Update(T target)
{
    const T error = target - mVal;

    // The integral of the error and the target's derivative, both low-pass filtered.
    mIntegral = mIntegral * (1.0f - mControlData.mIntegralVal) + error * mControlData.mIntegralVal;
    mDerivativeInput = mDerivativeInput * (1.0f - mControlData.mIntegralVal) + (target - mLastTarget) * mControlData.mIntegralVal;

    // mDerivative is the value's last step: the D term damps the difference between how fast the
    // target moves and how fast the value follows.
    const T i = mIntegral * mControlData.mIVal;
    const T p = error * mControlData.mPVal;
    const T d = (mDerivativeInput - mDerivative) * mControlData.mDVal;
    const T val = mVal + i + p + d;
    mDerivative = val - mVal;
    mVal = val;
    mLastTarget = target;
    return mVal;
}

/**
  \brief Replaces the controller's gains.
*/
// 0x82D57950: PIDFilter<float>
// 0x82DD0CB8: PIDFilter<rw::math::vpu::Vector3>
template <typename T>
void PIDFilter<T>::SetControlData(const PhysicsControllerData &data)
{
    mControlData = data;
}

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_PHYSICSPIDFILTER_H
