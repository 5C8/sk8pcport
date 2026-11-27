// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PopSmoother: smooths a value over sudden jumps (pops) by decaying the error a pop introduces.

#ifndef PHYSICS_TOOLS_POPSMOOTHER_H
#define PHYSICS_TOOLS_POPSMOOTHER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"

namespace Sk8 {

/// Follows a raw value; when told the raw value popped, it keeps extrapolating the previous motion and
/// lets the difference decay by mSmoothness per update.
template <typename T>
class PopSmoother
{
    T mError;
    T mCurrentVal;
    T mPreviousVal;
    T mZero;
    float mSmoothness;

public:
    PopSmoother(const T &zero, float smoothness);

    void Reset(const T &value);

    T Update(const T &nextRawValue, bool didPop);

    void SetSmoothness(float smoothness);   // how much of the error is kept per update (0 to 1)
};

/**
  \brief Starts at zero with no error.
*/

// 0x82D5B740: PopSmoother<rw::math::vpu::Vector3>
template <typename T>
inline PopSmoother<T>::PopSmoother(const T &zero, float smoothness)
    : mError(zero), mCurrentVal(zero), mPreviousVal(zero), mZero(zero) {
    SetSmoothness(smoothness);
}
/// Restarts at value with no error.
// 0x82D576C0: PopSmoother<rw::math::vpu::Vector3>
template <typename T>
inline void PopSmoother<T>::Reset(const T &value)
{
    mError = mZero;
    mCurrentVal = value;
    mPreviousVal = value;
}
/// The next smoothed value for a raw value (didPop: the raw value jumped this update).
// 0x82D576F8: PopSmoother<rw::math::vpu::Vector3>
template <typename T>
inline T PopSmoother<T>::Update(const T &nextRawValue, bool didPop)
{
    if (didPop)
    {
        // The error is how far the pop moved the value from where the last motion would have taken it.


        const T predictedVal = mCurrentVal + (mCurrentVal - mPreviousVal);
        mError = predictedVal - nextRawValue;
    }

    // The error decays every update.
    mError = mError * mSmoothness;


    const T smoothedVal = nextRawValue + mError;
    mPreviousVal = mCurrentVal;


    mCurrentVal = smoothedVal;
    return smoothedVal;
}
// 0x82D577A0: PopSmoother<rw::math::vpu::Vector3>
template <typename T>
inline void PopSmoother<T>::SetSmoothness(float smoothness)
{
    XCORE_ASSERT(smoothness >= 0.f && smoothness <= 1.f);
    mSmoothness = smoothness;
}

} // namespace Sk8

#endif // PHYSICS_TOOLS_POPSMOOTHER_H
