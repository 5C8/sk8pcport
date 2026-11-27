// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lion quick trigonometry (C implementation): a polynomial cosine, sine as a shifted cosine, square root.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (the
/// functions' out-of-line copies in LionTokeniser.obj; names of locals are reconstructions).

// cVector (the coefficient table's type, ext-include/maths/vector.h) comes from the former global PDB type header, whose cMatrix (matrix_c.inl)
// needs these functions. The include sits outside the guard so that including this file first still
// defines cVector before the functions (as matrix_c.inl does).
#include <xtl.h>  // sqrtf
#include "ext-include/maths/vector.h"  // cVector

#ifndef EXT_INCLUDE_MATHS_C_QTRIG_C_INL
#define EXT_INCLUDE_MATHS_C_QTRIG_C_INL

#if defined _MSC_VER
    #pragma once
#endif

#include <math.h>
#include <ppcintrinsics.h>
#include "ext-include/maths/mathsconstants.h"

/// Taylor coefficients of the cosine, (-1)^n / (2n)! for n = 1..8, four per vector (defined in qtrig.obj).
extern cVector gQtrigCosMults[2];

/**
  \brief Quick cosine: reduces the angle to 0..pi/2 and evaluates the cosine's Taylor series to x^16.
  \param aAngle  Angle in radians.
  \return        cos(aAngle).
*/
// 0x831DF368
inline float qcosf(const float aAngle)
{
    // Remove whole turns, then fold into 0..pi (cos(2pi - a) = cos(a)) and 0..pi/2 (cos(pi - a) = -cos(a)).
    const int turns = (int)(aAngle * LION_RECIP_TWO_PI);
    float angle = aAngle - (float)turns * LION_TWO_PI;
    const float mirrored = LION_TWO_PI - angle;
    if (mirrored < angle)
    {
        angle = mirrored;
    }
    const float supplement = LION_PI - angle;
    if (supplement < angle)
    {
        angle = supplement;
    }
    // Zero only when the angle was folded to its supplement: the cosine is negated.
    const float folded = supplement - angle;

    const float angleSq = angle * angle;
    float power = angleSq;
    float result = gQtrigCosMults[0].GetX() * power + 1.0f;
    power *= angleSq;
    result += gQtrigCosMults[0].GetY() * power;
    power *= angleSq;
    result += gQtrigCosMults[0].GetZ() * power;
    power *= angleSq;
    result += gQtrigCosMults[0].GetW() * power;
    power *= angleSq;
    result += gQtrigCosMults[1].GetX() * power;
    power *= angleSq;
    result += gQtrigCosMults[1].GetY() * power;
    power *= angleSq;
    result += gQtrigCosMults[1].GetZ() * power;
    power *= angleSq;
    result += gQtrigCosMults[1].GetW() * power;

    if (folded == 0.0f)
    {
        result = -result;
    }
    return result;
}

/**
  \brief Quick sine: qcosf(aAngle - pi/2).
  \param aAngle  Angle in radians.
  \return        sin(aAngle).
*/
// 0x831DF470
inline float qsinf(const float aAngle)
{
    return qcosf(aAngle - LION_HALF_PI);
}

/**
  \brief Square root (the hardware fsqrts).
  \param aValue  Non-negative value.
  \return        sqrt(aValue).
*/
// 0x831DF0D8
inline float qsqrtf(const float aValue)
{
    return sqrtf(aValue);
}

/**
  \brief Absolute value (fsel, no branch).
  \param aValue  The value.
  \return        |aValue|.
*/
// 0x831DF0C8
inline float fabs_f(const float aValue)
{
    return (float)__fsel(aValue, aValue, -aValue);
}

/**
  \brief Floating-point remainder, truncated towards zero; a zero divisor leaves the value as it is.
  \param aValue    The dividend.
  \param aDivisor  The divisor.
  \return          aValue - (int)(aValue / aDivisor) * aDivisor.
*/
// 0x831D7C40
inline float qfmodf(float aValue, float aDivisor)
{
    if (aDivisor != 0.0f)
    {
        aValue -= (float)(int)(aValue / aDivisor) * aDivisor;
    }

    return aValue;
}

/**
  \brief Quick arc tangent: a rational approximation on -1..1; outside it, atan(x) = +-pi/2 - atan(1/x).
  \param aValue  The tangent.
  \return        atan(aValue), in -pi/2..pi/2.
*/
// 0x831DF480
inline float qatanf(float aValue)
{
    float offset = 0.0f;
    float sign = 1.0f;

    if (aValue > 1.0f || aValue < -1.0f)
    {
        aValue = 1.0f / aValue;
        sign = -1.0f;
        offset = (float)__fsel(aValue, LION_HALF_PI, -LION_HALF_PI);
    }

    const float square = aValue * aValue;
    const float cube = square * aValue;

    return ((cube * 0.431579739f + aValue) * sign) / (cube * aValue * 0.0583193786f + square * 0.764439464f + 1.0f) + offset;
}

/**
  \brief Quick arc cosine through qatanf: acos(x) = atan(sqrt(1 - x^2) / |x|), mirrored for negative x.
  \param aValue  The cosine, in -1..1.
  \return        acos(aValue), in 0..pi.
*/
// 0x831DF510 (static: no symbol)
static inline float qacosf(const float aValue)
{
    const float absValue = fabs_f(aValue);
    float angle;

    if (absValue == 0.0f)
    {
        angle = LION_HALF_PI;
    }
    else if (absValue < 1.0f)
    {
        angle = qatanf(qsqrtf(1.0f - aValue * aValue) / absValue);
    }
    else
    {
        angle = qatanf(0.0f / absValue);
    }

    if (aValue < 0.0f)
    {
        angle = LION_PI - angle;
    }

    return angle;
}

#endif // EXT_INCLUDE_MATHS_C_QTRIG_C_INL
