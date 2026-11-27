// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Scalar interpolators (the IInterpolator implementations: cubic spline, decelerate, linear, S-curve)
/// and Smooth, the smoothstep curve.

#ifndef SCAFFOLD_CORE_MATH_INTERPOLATORS_H
#define SCAFFOLD_CORE_MATH_INTERPOLATORS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/interfaces/iinterpolator.h"
#include "rw/math/fpu/constants.h"     // PI, HALF_PI

#include <xtl.h>                        // the Win32 types xboxmath.h uses
#include <xboxmath.h>                   // XMVectorSin, XMVectorReplicate

namespace Math {

/// Cubic spline interpolator: moves a value (and its first derivative) towards a desired value and
/// derivative over a duration; the spline coefficients are rebuilt when the target changes.
class CubicInterpolator : public IInterpolator
{
public:
    enum eFE_CUBIC_STATE
    {
        eFE_RESTING = 0,
        eFE_INPROGRESS = 1,
        eFE_NEWSPLINE = 2,
    };

    enum eFE_CUBIC_FLAGS
    {
        eFE_ONE_SPLINE = 0,
        eFE_RE_EVALUATE = 1,
    };

private:
    bool mCoeffsSet;
    float Val;
    float dVal;
    float ValDesired;
    float dValDesired;
    float Coeff[4];
    float time;
    float duration;
    short state;
    short flags;

public:
    CubicInterpolator(short, float);

    virtual ~CubicInterpolator();

    void Update(float, float, float);

    virtual float Interpolate(const float, const float, const float);

    void Snap();

    void SetVal(const float);

    void SetdVal(float);

    void SetValDesired(float);

    void SetdValDesired(float);

    void SetDuration(const float);

    void SetState(short);

    void SetFlags(short);

    float GetVal();

    float GetVal(float);

    float GetdVal();

    float GetdVal(float);

    float GetddVal();

    float GetddVal(float);

    float GetValDesired();

    float GetdValDesired();

    float GetDerivative(float);

    float GetSecondDerivative(float);

    void ClampDerivative(float);

    void ClampSecondDerivative(float);

    void MakeCoeffs();

    int HasArrived();

    void PathdValDesired(float);
};

/// Interpolator that slows down towards the end.
class DecelerateInterpolator : public IInterpolator
{
public:
    virtual float Interpolate(const float, const float, const float);

    virtual ~DecelerateInterpolator();

    DecelerateInterpolator();
};

/// Straight-line interpolation between two values.
class LinearInterpolator : public IInterpolator
{
public:
    // 0x82972CC8
    virtual float Interpolate(const float paramIn1, const float paramIn2, const float amount)
    {
        return (paramIn2 - paramIn1) * amount + paramIn1;
    }

    // 0x82965E28
    virtual ~LinearInterpolator()
    {
    }
};

/// Interpolation that eases in and out (half a sine wave from its minimum to its maximum).
class SCurveInterpolator : public IInterpolator
{
public:
    // 0x82965E40
    virtual float Interpolate(const float paramIn1, const float paramIn2, const float amount)
    {
        // sin rises from -1 to 1 over [-pi/2, pi/2] with zero slope at both ends; mapped to 0..1
        // it eases the move out of paramIn1 and into paramIn2.
        float curvedAmount = XMVectorSin(XMVectorReplicate(amount * rw::math::fpu::PI - rw::math::fpu::HALF_PI)).v[0];
        curvedAmount *= 0.5f;      // two statements: as one expression (curvedAmount * 0.5f + 0.5f) the compiler factors it
        curvedAmount += 0.5f;      // into (curvedAmount + 1) * 0.5f, where the binary has a single multiply-add
        return (paramIn2 - paramIn1) * curvedAmount + paramIn1;
    }

    // 0x82965EE0
    virtual ~SCurveInterpolator()
    {
    }
};

/**
  \brief Smoothstep: 3x^2 - 2x^3 rises from 0 to 1 over [0, 1] with zero slope at both ends.
  \param x  The value to smooth; values outside [0, 1] come back unchanged.
  \return   The smoothed value.
*/
// 0x82843BD0
inline float Smooth(float x)
{
    const float xSquared = x * x;

    if (x > 1.0f || x < 0.0f)
        return x;
    return xSquared * 3.0f - xSquared * x * 2.0f;
}

} // namespace Math

#endif // SCAFFOLD_CORE_MATH_INTERPOLATORS_H
