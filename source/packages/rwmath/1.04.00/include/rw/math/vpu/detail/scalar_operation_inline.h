// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The inline VecFloat functions of rw/math/vpu/scalar.h: rounding, Modulo, the VecFloat Abs, Min
/// and Max, Lerp, reciprocals and square roots, Pow, Log, Exp, Clamp and the comparisons.
///
/// Written as the reference (RenderWare math vpu/detail/scalar_operation_inline.h, Xbox 360
/// branches) with the forms of this version that the binary and the PDB line numbers show: IntFloor
/// and Modulo work in the vector unit, but Ceil, IntCeil, Pow, Log and Exp take the float value
/// through the C library (ceilf, powf, logf, expf); CompLessThan and CompLessEqual negate the
/// opposite comparison, so they are true when an operand is a NaN; there is no ReciprocalEstimate,
/// SqrtEstimate or ClampToNegPosRange yet. Round, IntRound, DivSqrt, DivSqrtFast, Clamp(double),
/// SgnNonZero, MultAdd, CompEqual and CompNotEqual have no copy in the binary, but the gaps in the
/// PDB line numbers show them; they are written as the reference. The asserts of the reference are
/// compiled out in this build.

#ifndef RW_MATH_VPU_DETAIL_SCALAR_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_SCALAR_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <math.h>
#include "rw/math/vpu/scalar.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_operation_platform_inline.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/scalar_operation_platform_inline.h"
#include "rw/math/vpu/detail/maskscalar_type_inline.h"

namespace rw {
namespace math {
namespace vpu {

/**
  \brief The largest whole number not greater than a.
*/
// 0x82AC9150
inline VecFloat Floor(VecFloat::InParam a)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Floor(result, a.mV);
    return VecFloat(result);
}

/**
  \brief a rounded toward minus infinity, as an integer.

  The vector is floored and converted in the vector unit, and one element is stored to memory to
  reach the integer registers.
*/
// 0x82D052E0
inline int IntFloor(VecFloat::InParam a)
{
    int result;
    VectorIntrinsic flooredVec;
    // Floor the vector
    RW_MATH_VPU_Floor(flooredVec, a.mV);
    // Convert to integer
    VectorIntrinsic intVector = RWMATH_VPU_DETAIL_VecCtsxs(flooredVec, 0);
    // Store single element to 'result'
    RWMATH_VPU_DETAIL_VecStvewx(intVector, 0, &result);
    return result;
}

/**
  \brief The smallest whole number not less than a (ceilf on the float value).
*/
// 0x82EE2EE8
inline VecFloat Ceil(VecFloat::InParam a)
{
    float val = a.GetFloat();
    val = ceilf(val);
    return VecFloat(val);
}

/**
  \brief a rounded toward plus infinity, as an integer (ceilf on the float value).
*/
// 0x82A7C3B0
inline int IntCeil(VecFloat::InParam a)
{
    float val = a.GetFloat();
    val = ceilf(val);
    return int(val);
}

/**
  \brief a rounded to the nearest whole number (halves round up).
*/
inline VecFloat Round(VecFloat::InParam a)
{
    return Floor(Add(a, GetVecFloat_Half()));
}

/**
  \brief a rounded to the nearest integer (halves round up).
*/
inline int IntRound(VecFloat::InParam a)
{
    return IntFloor(Add(a, GetVecFloat_Half()));
}

// TODO : properly document the results returned by Modulo.  It looks like it behaves the same as fmod.
/**
  \brief The remainder of a / modulus, with the sign of a (a - trunc(a / modulus) * modulus).
  \param a        The dividend.
  \param modulus  The divisor; it must not be zero.
*/
// 0x828BD4E8
inline VecFloat Modulo(VecFloat::InParam a, VecFloat::InParam modulus)
{
    VectorIntrinsic divResult, truncDivResult, result;
    RW_MATH_VPU_Divide( divResult, a.mV, modulus.mV );
    RW_MATH_VPU_RoundToZero( truncDivResult, divResult );
    RW_MATH_VPU_MultSubNeg( result, truncDivResult, modulus.mV, a.mV );
    return VecFloat(result);
}

/**
  \brief |a| (the sign bit cleared).
*/
// 0x827EF7F8
template <>
inline VecFloat Abs<VecFloat>(const VecFloat &a)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Abs(ret, a.mV);
    return VecFloat(ret);
}

/**
  \brief |a| of one element of a vector.
*/
// 0x82A15C98: Abs<0> (0x82A15CC0 <1>, 0x82A94558 <2>)
template <VectorAxis INDEX>
inline VecFloat Abs(const VecFloatRef<INDEX> &a)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat_I(aVI, a.mV, INDEX);
    RW_MATH_VPU_Abs(ret, aVI);
    return VecFloat(ret);
}

/**
  \brief The smaller of a and b.
*/
// 0x827EF818
template <>
inline VecFloat Min<VecFloat>(const VecFloat &a, const VecFloat &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Min(result, a.mV, b.mV);
    return VecFloat(result);
}

/**
  \brief The smallest of a, b and c.
*/
// 0x834211B8
template <>
inline VecFloat Min<VecFloat>(const VecFloat &a, const VecFloat &b, const VecFloat &c)
{
    VectorIntrinsic r0, r1;
    RW_MATH_VPU_Min(r0, a.mV, b.mV);
    RW_MATH_VPU_Min(r1, r0, c.mV);
    return VecFloat(r1);
}

/**
  \brief The larger of a and b.
*/
// 0x827EF838
template <>
inline VecFloat Max<VecFloat>(const VecFloat &a, const VecFloat &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Max(result, a.mV, b.mV);
    return VecFloat(result);
}

/**
  \brief The largest of a, b and c.
*/
// 0x834211D8
template <>
inline VecFloat Max<VecFloat>(const VecFloat &a, const VecFloat &b, const VecFloat &c)
{
    VectorIntrinsic r0, r1;
    RW_MATH_VPU_Max(r0, a.mV, b.mV);
    RW_MATH_VPU_Max(r1, r0, c.mV);
    return VecFloat(r1);
}

/**
  \brief Linear interpolation from a to b.
  \param t  The interpolation parameter, from 0 (a) to 1 (b).
  \return   a + (b - a) * t.
*/
// 0x82965020
inline VecFloat Lerp(VecFloat::InParam a, VecFloat::InParam b, VecFloat::InParam t)
{
    VectorIntrinsic result, delta;
    RW_MATH_VPU_Subtract(delta, b.mV, a.mV);
    RW_MATH_VPU_MultAdd(result, delta, t.mV, a.mV);
    return VecFloat(result);
}

/**
  \brief 1 / a: the reciprocal estimate refined by two Newton-Raphson steps.
*/
// 0x82D05308
inline VecFloat Reciprocal(VecFloat::InParam a)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Reciprocal( result, a.mV );
    return VecFloat(result);
}

/**
  \brief 1 / a: the reciprocal estimate refined by one Newton-Raphson step.
*/
// 0x82D05348
inline VecFloat ReciprocalFast(VecFloat::InParam a)
{
    VectorIntrinsic result;
    RW_MATH_VPU_ReciprocalFast( result, a.mV );
    return VecFloat(result);
}

/**
  \brief The square root of a: a times its reciprocal square root (two Newton-Raphson steps),
         0 for a = 0.
*/
// 0x827EF858
inline VecFloat Sqrt(VecFloat::InParam a)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_SquareRoot(ret, a.mV);
    return VecFloat(ret);
}

/**
  \brief The square root of a: a times its reciprocal square root (one Newton-Raphson step),
         0 for a = 0.
*/
// 0x829E6E08
inline VecFloat SqrtFast(VecFloat::InParam a)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_SquareRootFast(ret, a.mV);
    return VecFloat(ret);
}

/**
  \brief 1 / sqrt(a): the reciprocal square root estimate refined by two Newton-Raphson steps.
*/
// 0x83411C90
inline VecFloat InvSqrt(VecFloat::InParam a)
{
    VectorIntrinsic result;
    RW_MATH_VPU_ReciprocalSquareRoot( result, a.mV);
    return VecFloat(result);
}

/**
  \brief 1 / sqrt(a): the reciprocal square root estimate refined by one Newton-Raphson step.
*/
// 0x82D05378
inline VecFloat InvSqrtFast(VecFloat::InParam a)
{
    VectorIntrinsic result;
    RW_MATH_VPU_ReciprocalSquareRootFast( result, a.mV);
    return VecFloat(result);
}

/**
  \brief dividend / sqrt(a).
  \param a         The value whose square root divides; it must be greater than EPSILON.
  \param dividend  The value divided.
*/
inline VecFloat DivSqrt(VecFloat::InParam a, VecFloat::InParam dividend)
{
    VecFloat divSqrt = Divide(dividend, Sqrt( a ));
    return divSqrt;
}

/**
  \brief dividend / sqrt(a) (the same as DivSqrt).
*/
inline VecFloat DivSqrtFast(VecFloat::InParam a, VecFloat::InParam dividend)
{
    return DivSqrt(a, dividend);
}

/**
  \brief base raised to the power exponent (powf on the float values).
*/
// 0x82CAD298
inline VecFloat Pow(VecFloat::InParam base, VecFloat::InParam exponent)
{
    return VecFloat( powf(base.GetFloat(), exponent.GetFloat()) );
}

/**
  \brief value limited to the range [min, max].
*/
// 0x827EF8C0
inline VecFloat Clamp(VecFloat::InParam value, VecFloat::InParam min, VecFloat::InParam max)
{
    return Min(max, Max(min, value));
}

// this code is there for usability, so user can pass float and double into the vpu namespace and still get good performance
/**
  \brief value limited to the range [min, max] (FPU selects).
*/
// 0x827EF8E8
inline float Clamp(const float &value, const float &min, const float &max)
{
    return Min(max, Max(min, value));
}

// this code is there for usability, so user can pass float and double into the vpu namespace and still get good performance
/**
  \brief value limited to the range [min, max] (FPU selects).
*/
inline double Clamp(const double &value, const double &min, const double &max)
{
    return Min(max, Max(min, value));
}

/**
  \brief The natural logarithm of a (logf on the float value).
*/
// 0x82907388
inline VecFloat Log(VecFloat::InParam a)
{
    float val = a.GetFloat();
    val = logf(val);
    return VecFloat(val);
}

/**
  \brief e raised to the power a (expf on the float value).
*/
// 0x83732B08
inline VecFloat Exp(VecFloat::InParam a)
{
    float val = a.GetFloat();
    val = expf(val);
    return VecFloat(val);
}

/**
  \brief The sign of a, never zero: 1 when a >= 0, -1 when a < 0.
*/
inline VecFloat SgnNonZero(VecFloat::InParam a)
{
    VectorIntrinsic greaterEqualZeroMask, result;
    VectorIntrinsic one = RW_MATH_VPU_GetOne_R();
    VectorIntrinsic negOne = RW_MATH_VPU_GetNegOne_R();
    RW_MATH_VPU_IsGreaterEqual( greaterEqualZeroMask, a.mV, RW_MATH_VPU_GetZero_R());
    RW_MATH_VPU_Select( result, negOne, one, greaterEqualZeroMask );
    return VecFloat(result);
}

/**
  \brief Whether value is a number (not a NaN).
*/
// 0x82A3AEC8
inline bool IsValid(VecFloat::InParam value)
{
    return !IsNaN(value);
}

/**
  \brief a * b + c.
*/
inline VecFloat MultAdd(VecFloat::InParam a, VecFloat::InParam b, VecFloat::InParam c)
{
    VectorIntrinsic result;
    RW_MATH_VPU_MultAdd( result, a.mV, b.mV, c.mV );
    return VecFloat(result);
}

/**
  \brief The mask of a < b, computed as not (a >= b): set when an operand is a NaN.
*/
// 0x82D053B8
inline MaskScalar CompLessThan(VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreaterEqual( result, a.mV, b.mV );
    RW_MATH_VPU_Not( result, result );
    return MaskScalar(result);
}

/**
  \brief The mask of a > b.
*/
// 0x82D053D8
inline MaskScalar CompGreaterThan(VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreater( result, a.mV, b.mV );
    return MaskScalar(result);
}

/**
  \brief The mask of a <= b, computed as not (a > b): set when an operand is a NaN.
*/
// 0x82D053F8
inline MaskScalar CompLessEqual(VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreater( result, a.mV, b.mV );
    RW_MATH_VPU_Not( result, result );
    return MaskScalar(result);
}

/**
  \brief The mask of a >= b.
*/
// 0x82D05418
inline MaskScalar CompGreaterEqual(VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreaterEqual( result, a.mV, b.mV );
    return MaskScalar(result);
}

/**
  \brief The mask of a == b.
*/
inline MaskScalar CompEqual(VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsEqual( result, a.mV, b.mV );
    return MaskScalar(result);
}

/**
  \brief The mask of a != b.
*/
inline MaskScalar CompNotEqual(VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsEqual( result, a.mV, b.mV );
    RW_MATH_VPU_Not( result, result );
    return MaskScalar(result);
}

/**
  \brief trueValue where mask is set, falseValue elsewhere.
*/
// 0x82D05438
inline VecFloat Select(const MaskScalar &mask, VecFloat::InParam trueValue, VecFloat::InParam falseValue)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Select( result, falseValue.mV, trueValue.mV, mask.mV );
    return VecFloat(result);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_SCALAR_OPERATION_INLINE_H
