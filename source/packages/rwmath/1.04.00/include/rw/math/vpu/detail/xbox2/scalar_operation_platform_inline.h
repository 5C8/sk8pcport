// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Xbox 360 scalar operations: float/double Min, Max and Abs on the FPU (fsel, fabs), and the
/// VecFloat tests IsNaN, Sgn, IsZero and IsSimilar.
///
/// Written as the reference (RenderWare math vpu/detail/xbox2/scalar_operation_platform_inline.h)
/// with the forms of this version: Min, Max and Abs are specializations of the templates of
/// rw/math/vpu/scalar.h (the binary has Min<float>, Max<float>, Abs<float>), and IsZero builds its
/// gather control on the stack instead of reading detail::gGatherMostSignificantBytesV4.

#ifndef RW_MATH_VPU_DETAIL_XBOX2_SCALAR_OPERATION_PLATFORM_INLINE_H
#define RW_MATH_VPU_DETAIL_XBOX2_SCALAR_OPERATION_PLATFORM_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/scalar.h"
#include "rw/math/vpu/detail/vec_float_operation_platform_inline.h"

#include <math.h>              // fabs (__fabs)
#include <ppcintrinsics.h>     // __fsel, __fabs

namespace rw {
namespace math {
namespace vpu {

/**
  \brief The smaller of a and b (fsel on a - b).
*/
// 0x827EF780
template <>
inline float Min<float>(const float &a, const float &b)
{
    return (float)__fsel((a) - (b), b, a);
}

/**
  \brief The larger of a and b (fsel on a - b).
*/
// 0x827EF7A0
template <>
inline float Max<float>(const float &a, const float &b)
{
    return (float)__fsel((a) - (b), a, b);
}

/**
  \brief The smaller of a and b (fsel on a - b).
*/
template <>
inline double Min<double>(const double &a, const double &b)
{
    return __fsel((a) - (b), b, a);
}

/**
  \brief The larger of a and b (fsel on a - b).
*/
template <>
inline double Max<double>(const double &a, const double &b)
{
    return __fsel((a) - (b), a, b);
}

// this code is there for usability, so user can pass float and double into the vpu namespace and
// still get good performance

/**
  \brief |a|.
*/
// 0x827EF7C0
template <>
inline float Abs<float>(const float &a)
{
    return (float)__fabs(a);
}

/**
  \brief |a|.
*/
template <>
inline double Abs<double>(const double &a)
{
    return __fabs(a);
}

/**
  \brief Whether value is not a number (a NaN is the only value not equal to itself).
*/
// 0x827EF7D0
inline bool IsNaN(const VecFloat &value)
{
    bool equal;
    RW_MATH_VPU_IsEqualV4(equal, value.mV, value.mV);
    return !equal;
}

/**
  \brief a converted to an integer, rounding toward zero.
*/
// 0x82A19968
inline int FastFloatToInt32(float a)
{
    return (int)a;
}

/**
  \brief The sign of a: 1 when a > 0, 0 when a == 0, -1 when a < 0.
*/
// 0x82964F88
inline VecFloat Sgn(const VecFloat &a)
{
    // zero will be used to compare against to determine the sign.
    VectorIntrinsic zero = __vspltisw(0);
    VectorIntrinsic one = RW_MATH_VPU_CreateVectorFromScalar_R(1.0f);
    VectorIntrinsic negOne = RW_MATH_VPU_CreateVectorFromScalar_R(-1.0f);

    // Determine if 'a' is greater than 0.
    VectorIntrinsic greaterThanZeroMask = __vcmpgtfp(a.mV, zero);

    // The next line will set result to 0 if 'a' is not greater than zero. Otherwise it will set it to 1.
    VectorIntrinsic result0 = __vsel(zero, one, greaterThanZeroMask);

    // Determine if 'a' is less than 0.
    VectorIntrinsic greaterEqualThanZeroMask = __vcmpgefp(a.mV, zero);

    // The next line will leave result unchanged if 'a' is not less than zero. Otherwise it will be set to -1.
    return VecFloat(__vsel(negOne, result0, greaterEqualThanZeroMask));
}

/**
  \brief Whether |v| <= tolerance in every element.

  The compare gives 0xFFFFFFFF where |v| > tolerance; the permute gathers the most significant byte
  of each element into the first word, which is 0 when no element failed.
*/
// 0x82A402A0
inline bool IsZero(const VecFloat &v, const VecFloat &tolerance)
{
    VectorIntrinsic result = __vcmpgtfp(Abs(v).mV, tolerance.mV);
    detail::vector4i_vector4_union gatherMostSignificantBytes = { 0x0004080C, 0x0004080C, 0x0004080C, 0x0004080C };
    VectorIntrinsic ret = __vperm(result, result, gatherMostSignificantBytes.vector4);
    return ((int *)(&ret))[0] == 0;
}

/**
  \brief Whether |value| <= tolerance.
*/
template <VectorAxis INDEX>
inline bool IsZero(VecFloatRef<INDEX> value, const VecFloat &tolerance)
{
    VecFloat v(value);
    VectorIntrinsic result = __vcmpgtfp(Abs(v).mV, tolerance.mV);
    detail::vector4i_vector4_union gatherMostSignificantBytes = { 0x0004080C, 0x0004080C, 0x0004080C, 0x0004080C };
    VectorIntrinsic ret = __vperm(result, result, gatherMostSignificantBytes.vector4);
    return ((int *)(&ret))[0] == 0;
}

// IsSimilar: whether |a - b| <= epsilon, for every combination of operands.

inline bool IsSimilar(const VecFloatRefIndex &a, const VecFloat &b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

// 0x82E90588
inline bool IsSimilar(const VecFloat &a, const VecFloat &b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

template <VectorAxis INDEX>
inline bool IsSimilar(const VecFloat &a, VecFloatRef<INDEX> b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

inline bool IsSimilar(const VecFloat &a, const VecFloatRefIndex &b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

// 0x82D12988
inline bool IsSimilar(const VecFloat &a, const float &b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

// VecFloatRef comparison
template <VectorAxis INDEX>
inline bool IsSimilar(VecFloatRef<INDEX> a, const VecFloat &b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

template <VectorAxis INDEX1, VectorAxis INDEX2>
inline bool IsSimilar(VecFloatRef<INDEX1> a, VecFloatRef<INDEX2> b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

template <VectorAxis INDEX>
inline bool IsSimilar(VecFloatRef<INDEX> a, const VecFloatRefIndex &b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

template <VectorAxis INDEX>
inline bool IsSimilar(VecFloatRef<INDEX> a, const float &b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

// VecFloatRefIndex comparison
template <VectorAxis INDEX>
inline bool IsSimilar(const VecFloatRefIndex &a, VecFloatRef<INDEX> b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

inline bool IsSimilar(const VecFloatRefIndex &a, const VecFloatRefIndex &b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

inline bool IsSimilar(const VecFloatRefIndex &a, const float &b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

// float comparison
inline bool IsSimilar(const float &a, const VecFloat &b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

template <VectorAxis INDEX>
inline bool IsSimilar(const float &a, VecFloatRef<INDEX> b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

inline bool IsSimilar(const float &a, const VecFloatRefIndex &b, const VecFloat &epsilon)
{
    return IsZero(Subtract(a, b), epsilon);
}

/**
  \brief Whether |a - b| <= epsilon; the difference is taken on the FPU.
*/
// 0x82A40310
inline bool IsSimilar(const float &a, const float &b, const VecFloat &epsilon)
{
    return IsZero(VecFloat(a - b), epsilon);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_XBOX2_SCALAR_OPERATION_PLATFORM_INLINE_H
