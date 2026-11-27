// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scalar trigonometry of the FPU math library (rw::math::fpu): degree/radian conversion, the C
/// library sine, cosine, tangent and their inverses as templates specialized for float and double,
/// angle normalization and sine/cosine pairs.
///
/// Written as the reference (RenderWare math 1.02 fpu/trig.h, the Xenon NormalizeAngle of the
/// newer reference); only ATan2<float> has a copy in the binary.

#ifndef RW_MATH_FPU_TRIG_H
#define RW_MATH_FPU_TRIG_H

#if defined _MSC_VER
    #pragma once
#endif

#include <math.h>
#include <ppcintrinsics.h>     // __fsel, __fctiwz, __fcfid
#include "rw/math/fpu/constants.h"
#include "rw/math/fpu/vector4.h"

namespace rw {
namespace math {
namespace fpu {

/**
  \brief An angle in degrees converted to radians.
*/
template <class T> inline T DegToRad(T angle_degrees)
{
    return angle_degrees * DEGREES_TO_RADIANS;
}

/**
  \brief An angle in radians converted to degrees.
*/
template <class T> inline T RadToDeg(T angle_radians)
{
    return angle_radians * RADIANS_TO_DEGREES;
}

// The generic forms only exist to be specialized: float and double call the C library.

template <class T> inline T Sin(T a)
{
    return Sin(a);
}
template <> inline float Sin<float>(float a) { return sinf(a); }
template <> inline double Sin<double>(double a) { return sin(a); }

template <class T> inline T Cos(T a)
{
    return Cos(a);
}
template <> inline float Cos<float>(float a) { return cosf(a); }
template <> inline double Cos<double>(double a) { return cos(a); }

template <class T> inline T Tan(T a)
{
    return Tan(a);
}
template <> inline float Tan<float>(float a) { return tanf(a); }
template <> inline double Tan<double>(double a) { return tan(a); }

template <class T> inline T ASin(T a)
{
    return ASin(a);
}
template <> inline float ASin<float>(float a) { return asinf(a); }
template <> inline double ASin<double>(double a) { return asin(a); }

template <class T> inline T ACos(T a)
{
    return ACos(a);
}
template <> inline float ACos<float>(float a) { return acosf(a); }
template <> inline double ACos<double>(double a) { return acos(a); }

template <class T> inline T ATan(T a)
{
    return ATan(a);
}
template <> inline float ATan<float>(float a) { return atanf(a); }
template <> inline double ATan<double>(double a) { return atan(a); }

/**
  \brief The angle of the point (b, a) from the x axis, in [-pi, pi].
*/
template <class T> inline T ATan2(T a, T b)
{
    return ATan2(a, b);
}

/**
  \brief The angle of the point (b, a) from the x axis: atan2 in double precision, rounded to
         float (atan2f is a macro for that in this C library).
*/
// 0x837329B8
template <> inline float ATan2<float>(float a, float b)
{
    return atan2f(a, b);
}

template <> inline double ATan2<double>(double a, double b)
{
    return atan2(a, b);
}

/**
  \brief An angle wrapped into [-pi, pi].
*/
template <class T> inline T NormalizeAngle(T a)
{
    return (T)NormalizeAngle((double)a);
}

/**
  \brief An angle wrapped into [-pi, pi], branch free: the fraction of the angle in turns
         (whole turns truncated away), shifted down one turn when it is at least a half and up
         one turn when it is at most minus a half.
*/
template <> inline double NormalizeAngle(double a)
{
    double scaledAngle = a * (1.0f / TWO_PI);
    double scaledAnglePlusHalf = scaledAngle + 0.5f;
    double scaledAngleMinusHalf = scaledAngle - 0.5f;
    double scaledAngleMinusOne = scaledAngle - 1.0f;
    double truncatedAngle = __fcfid(__fctiwz(scaledAngle));
    double fractionalAngle = scaledAngle - truncatedAngle;
    double wrapGreater = __fsel(scaledAngleMinusHalf - truncatedAngle, scaledAngleMinusOne - truncatedAngle, fractionalAngle);
    double addLess = __fsel(truncatedAngle - scaledAnglePlusHalf, TWO_PI, 0.0f);
    return wrapGreater * TWO_PI + addLess;
}

/**
  \brief The sine and the cosine of a.
*/
template <class T> inline void SinCos(T a, T &sin_out, T &cos_out)
{
    sin_out = Sin(a);
    cos_out = Cos(a);
}

/**
  \brief (sin a, cos a, 0, 0).
*/
template <class T> inline Vector4Template<T> SinCos(T a)
{
    return Vector4Template<T>(Sin(a), Cos(a), 0.0f, 0.0f);
}

template <class T> inline Vector4Template<T> SinCosFast(T a)
{
    return SinCos<T>(a);
}

/**
  \brief (sin a, cos a, sin b, cos b).
*/
template <class T> inline Vector4Template<T> SinCosFast2(T a, T b)
{
    return Vector4Template<T>(Sin(a), Cos(a), Sin(b), Cos(b));
}

} // namespace fpu
} // namespace math
} // namespace rw

#endif // RW_MATH_FPU_TRIG_H
