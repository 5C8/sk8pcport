// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Scalar (float, double and integer) helpers of the math library: rounding, absolute value,
/// minimum/maximum and clamping (branch-free fsel forms for float and double), reciprocal, square
/// root, power, logarithm, sign and tolerance tests (rw::math::fpu).

#ifndef RW_MATH_FPU_SCALAR_H
#define RW_MATH_FPU_SCALAR_H

#if defined _MSC_VER
    #pragma once
#endif

#include <math.h>
#include <ppcintrinsics.h>     // __fsel, __fabs

namespace rw {
namespace math {
namespace fpu {

/**
  \brief a converted to an int (truncated toward zero).
*/
// 0x8345A990: FastFloatToInt32<float>
template <class T> inline int FastFloatToInt32(T a)
{
    return (int)a;
}

/**
  \brief The largest integral value not greater than a.
*/
template <class T> inline T Floor(T a)
{
    return (T)Floor(static_cast<double>(a));
}

/**
  \brief The largest integral value not greater than a, without a library call: adding and
         subtracting 2^52 (the size of the double mantissa) drops the fraction, rounding to
         nearest; 1 is subtracted where that rounded up.
*/
// 0x834447F8
template <> inline float Floor<float>(float a)
{
    // Note: This implementation returns +0.0 when the input is -0.0.
    // The implementation works on the data as a double (for the most part).  This avoid unnecessary rounding back to single precision values.
    const double maxMantissa = 4503599627370496.0; // constant is pow(2, 52), 52 is the number of bits in the mantissa of a double precision floating point number.
    const double doubleInput = a;
    double c = __fsel(doubleInput, -maxMantissa, maxMantissa);
    double result = (doubleInput - c) + c;
    result -= __fsel(doubleInput - result, 0.0, 1.0);
    return static_cast<float>(result);
}

/**
  \brief The largest integral value not greater than a (the method of Floor<float>).
*/
template <> inline double Floor<double>(double a)
{
    // Note: This implementation returns +0.0 when the input is -0.0.
    const double maxMantissa = 4503599627370496.0; // constant is pow(2, 52), 52 is the number of bits in the mantissa of a double precision floating point number.
    double c = __fsel(a, -maxMantissa, maxMantissa);
    double result = (a - c) + c;
    result -= __fsel(a - result, 0.0, 1.0);
    return result;
}

/**
  \brief Floor(a) as an int.
*/
// 0x83457F00: IntFloor<float>
template <class T> inline int IntFloor(T a)
{
    return (int)Floor(a);
}

/**
  \brief The smallest integral value not less than a (the C library ceil).
*/
// 0x83444840: Ceil<float>
template <class T> inline T Ceil(T a)
{
    return (T)ceil(a);
}

/**
  \brief a rounded to the nearest integral value (halves rounded up).
*/
// 0x83458BC8: Round<float>
template <class T> inline T Round(T a)
{
    return Floor(a + 0.5f);
}

/**
  \brief The absolute value of a.
*/
template <class T> inline T Abs(const T &a)
{
    return a >= static_cast<T>(0.0f) ? a : -a;
}

/**
  \brief The absolute value of a (the fabs instruction).
*/
// 0x82EE2E18
template <> inline float Abs<float>(const float &a)
{
    return (float)__fabs(a);
}

/**
  \brief The smaller of a and b.
*/
// 0x83458C18: Min<int>
template <class T> inline T Min(const T &a, const T &b)
{
    return (a < b ? a : b);
}

/**
  \brief The smaller of a and b, selected by the sign of a - b (fsel).
*/
// 0x83444868
template <> inline float Min<float>(const float &a, const float &b)
{
    return (float)__fsel((a) - (b), b, a);
}

/**
  \brief The smaller of a and b, selected by the sign of a - b (fsel).
*/
// 0x83444880
template <> inline double Min<double>(const double &a, const double &b)
{
    return __fsel((a) - (b), b, a);
}

/**
  \brief The smallest of a, b and c.
*/
// 0x83457F78: Min<float>
template <class T> inline T Min(const T &a, const T &b, const T &c)
{
    return Min(Min(a, b), c);
}

/**
  \brief The larger of a and b.
*/
// 0x82EE5D08: Max<unsigned int> (0x83458C30 <int>)
template <class T> inline T Max(const T &a, const T &b)
{
    return (a > b ? a : b);
}

/**
  \brief The larger of a and b, selected by the sign of a - b (fsel).
*/
// 0x83444898
template <> inline float Max<float>(const float &a, const float &b)
{
    return (float)__fsel((a) - (b), a, b);
}

/**
  \brief The larger of a and b, selected by the sign of a - b (fsel).
*/
// 0x834448B0
template <> inline double Max<double>(const double &a, const double &b)
{
    return __fsel((a) - (b), a, b);
}

/**
  \brief The largest of a, b and c.
*/
// 0x83457F58: Max<float>
template <class T> inline T Max(const T &a, const T &b, const T &c)
{
    return Max(Max(a, b), c);
}

/**
  \brief 1 / a.
*/
// 0x8341EBB0: Reciprocal<float>
template <class T> inline T Reciprocal(T a)
{
    return 1.0f / a;
}

/**
  \brief The square root of a (computed as a float).
*/
template <class T> inline T Sqrt(T a)
{
    return Sqrt((float)a);
}

/**
  \brief The square root of a (the fsqrts instruction).
*/
// 0x83410788
template <> inline float Sqrt<float>(float a)
{
    return sqrtf(a);
}

/**
  \brief The square root of a (the fsqrt instruction).
*/
// 0x834448C8
template <> inline double Sqrt<double>(double a)
{
    return sqrt(a);
}

/**
  \brief base raised to the power exponent (the C library pow).
*/
// 0x834448D0: Pow<float> (0x834448F8 <double>)
template <class T> inline T Pow(T base, T exponent)
{
    return (T)pow(base, exponent);
}

/**
  \brief value limited to the range [min, max].
*/
// 0x83457958: Clamp<float> (0x8345A860 <double>, 0x8346C0D0 <int>)
template <class T> inline T Clamp(T value, T min, T max)
{
    return Min(max, Max(min, value));
}

/**
  \brief The natural logarithm of a (computed as a float).
*/
template <class T> inline T Log(T a)
{
    // cast param to float in case a is an int
    return static_cast<T>(Log(static_cast<float>(a)));
}

/**
  \brief The natural logarithm of a (the C library logf).
*/
template <> inline float Log<float>(float a)
{
    return logf(a);
}

/**
  \brief The natural logarithm of a (the C library log).
*/
// 0x83444900
template <> inline double Log<double>(double a)
{
    return log(a);
}

/**
  \brief 1 for a >= 0, -1 otherwise (never 0).
*/
// 0x8340CA78: SgnNonZero<float>
template <class T> inline T SgnNonZero(T a)
{
    if (a >= 0.0f)
    {
        return 1.0f;
    }
    else
    {
        return -1.0f;
    }
}

/**
  \brief True when value lies within [-tolerance, tolerance].
*/
// 0x83444908
inline bool IsZero(float value, float tolerance)
{
    return (value <= tolerance) && (value >= -tolerance);
}

/**
  \brief True when a and b differ by less than epsilon.
*/
// 0x83444930
inline bool IsSimilar(float a, float b, float epsilon)
{
    return Abs(a - b) < epsilon;
}

} // namespace fpu
} // namespace math
} // namespace rw

#endif // RW_MATH_FPU_SCALAR_H
