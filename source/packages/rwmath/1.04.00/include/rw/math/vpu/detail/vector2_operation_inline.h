// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Operations on rw::math::vpu::Vector2: comparison, arithmetic with vectors, VecFloats, element
/// references and floats, dot and cross products, lengths and normalization, interpolation,
/// element masks and selection (VMX code; z and w are carried along and ignored).
///
/// Written as the reference (RenderWare math vpu/detail/vector2_operation_inline.h) with the
/// function set and forms of rwmath 1.02.00 (Burnout Headers), whose PDB lines this version has
/// plus Divide(Vector2, Vector2) and CheckedNormalizeReturnMagnitude (the newer reference's
/// Vector2FromFloat, Reciprocal, MagnitudeFast/Estimate, ClampToNegPosRange, Permute,
/// Max/MinComponent, SqrtFast..StoreUnAlignedPacked are left out). The functions without a copy in
/// the binary sit in the gaps of those line numbers and are written as the reference too. The
/// output parameter versions (deprecated in later versions) follow the selection functions; the
/// SLerp ones are not written (this version has no Vector2 SLerp). The asserts of the reference
/// are compiled out in this build.

#ifndef RW_MATH_VPU_DETAIL_VECTOR2_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_VECTOR2_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/scalar.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/maskscalar.h"
#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"

#include <xboxmath.h>

namespace rw {
namespace math {
namespace vpu {

/**
  \brief True when x and y of a and b differ by at most tolerance.
*/
inline bool IsSimilar(const Vector2 &a, const Vector2 &b, const VecFloat &tolerance)
{
    return _asmIsSimilarV2(a.mV, b.mV, tolerance.mV);
}

/**
  \brief -v (the sign bits flipped).
*/
inline Vector2 Negate(const Vector2 &v)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Negate(result, v.mV);
    return Vector2(result);
}

/**
  \brief v scaled by s (a VecFloat, a float, or an element of a vector).
*/
inline Vector2 Mult(const Vector2 &v, const VecFloat &s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, s.mV);
    return Vector2(ret);
}

inline Vector2 Mult(const Vector2 &v, float s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_MultFloat(result, v.mV, s);
    return Vector2(result);
}

template <VectorAxis INDEX>
inline Vector2 Mult(const Vector2 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_MultAxisA1_I(result, v.mV, s.mV, INDEX);
    return Vector2(result);
}

inline Vector2 Mult(const Vector2 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Mult(result, v.mV, sVI);
    return Vector2(result);
}

/**
  \brief v divided by s (a VecFloat, a float, or an element of a vector).
*/
inline Vector2 Divide(const Vector2 &v, const VecFloat &s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Divide(result, v.mV, s.mV);
    return Vector2(result);
}

inline Vector2 Divide(const Vector2 &v, float s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DivideFloat(ret, v.mV, s);
    return Vector2(ret);
}

template <VectorAxis INDEX>
inline Vector2 Divide(const Vector2 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_DivideAxisA1_I(result, v.mV, s.mV, INDEX);
    return Vector2(result);
}

inline Vector2 Divide(const Vector2 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Divide(result, v.mV, sVI);
    return Vector2(result);
}

inline Vector2 Add(const Vector2 &a, const Vector2 &b)
{
    return Vector2(RW_MATH_VPU_Add_R(a.mV, b.mV));
}

inline Vector2 Subtract(const Vector2 &a, const Vector2 &b)
{
    return Vector2(RW_MATH_VPU_Subtract_R(a.mV, b.mV));
}

/**
  \brief a.x * b.x + a.y * b.y, in every element of the result.
*/
// 0x829073F8
inline VecFloat Dot(const Vector2 &a, const Vector2 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DotV2(ret, a.mV, b.mV);
    return VecFloat(ret);
}

/**
  \brief The z of the cross product of (a, 0) and (b, 0): a.x * b.y - a.y * b.x.
*/
inline VecFloat Cross(const Vector2 &a, const Vector2 &b)
{
    VectorIntrinsic a_x, a_y, b_x, b_y, prod1, prod2;
    RW_MATH_VPU_Splat_I(a_x, a.mV, VectorAxisX);
    RW_MATH_VPU_Splat_I(a_y, a.mV, VectorAxisY);
    RW_MATH_VPU_Splat_I(b_x, b.mV, VectorAxisX);
    RW_MATH_VPU_Splat_I(b_y, b.mV, VectorAxisY);
    RW_MATH_VPU_Mult(prod1, a_x, b_y);
    RW_MATH_VPU_Mult(prod2, a_y, b_x);
    return VecFloat(RW_MATH_VPU_Subtract_R(prod1, prod2));
}

/**
  \brief The element-wise product or quotient of a and b.
*/
inline Vector2 Mult(const Vector2 &a, const Vector2 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, a.mV, b.mV);
    return Vector2(ret);
}

inline Vector2 Divide(const Vector2 &a, const Vector2 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Divide(ret, a.mV, b.mV);
    return Vector2(ret);
}

// 0x830A24B8
inline Vector2 operator*(const Vector2 &a, const Vector2 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, a.mV, b.mV);
    return Vector2(ret);
}

inline Vector2 operator/(const Vector2 &a, const Vector2 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Divide(ret, a.mV, b.mV);
    return Vector2(ret);
}

/**
  \brief a * b + c element by element.
*/
inline Vector2 MultAdd(const Vector2 &a, const Vector2 &b, const Vector2 &c)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_MultAdd(ret, a.mV, b.mV, c.mV);
    return Vector2(ret);
}

/**
  \brief The length of v: sqrt(dot) as dot * 1 / sqrt(dot), 0 for the zero vector.
*/
// 0x828BD538
inline VecFloat Magnitude(const Vector2 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_SquareRootDotV2(ret, v.mV, v.mV);
    return VecFloat(ret);
}

// 0x82965298
inline VecFloat MagnitudeSquared(const Vector2 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DotV2(ret, v.mV, v.mV);
    return VecFloat(ret);
}

/**
  \brief 1 / the length of v.
*/
inline VecFloat MagnitudeRecip(const Vector2 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_ReciprocalSquareRootDotV2(ret, v.mV, v.mV);
    return VecFloat(ret);
}

/**
  \brief v scaled to about unit length: the reciprocal square root estimate only, or refined once
         (Fast), or twice (Normalize).
*/
inline Vector2 NormalizeEstimate(const Vector2 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeEstimateV2(ret, v.mV);
    return Vector2(ret);
}

inline Vector2 NormalizeFast(const Vector2 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeFastV2(ret, v.mV);
    return Vector2(ret);
}

// 0x82907420
inline Vector2 Normalize(const Vector2 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeV2(ret, v.mV);
    return Vector2(ret);
}

/**
  \brief v scaled to unit length; its length is stored to magnitude (0 for the zero vector).
*/
inline Vector2 Normalize(const Vector2 &v, VecFloat &magnitude)
{
    VectorIntrinsic normalized;
    RW_MATH_VPU_NormalizeWithMagnitudeV2(normalized, magnitude.mV, v.mV);
    return Vector2(normalized);
}

/**
  \brief Normalizes v into result and returns the length of v (0 for the zero vector).
*/
inline VecFloat NormalizeReturnMagnitude(const Vector2 &v, Vector2 &result)
{
    VectorIntrinsic normalized;
    VectorIntrinsic magnitude;
    RW_MATH_VPU_NormalizeWithMagnitudeV2(normalized, magnitude, v.mV);
    result = Vector2(normalized);
    return VecFloat(magnitude);
}

/**
  \brief As NormalizeReturnMagnitude, but a vector of length 0 gives a zero result (not the
         infinities the reciprocal square root gives) and a zero length.
*/
inline VecFloat CheckedNormalizeReturnMagnitude(const Vector2 &v, Vector2 &result)
{
    VectorIntrinsic normalized;
    VectorIntrinsic magnitude;
    VectorIntrinsic zero = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic minMagnitude = zero;
    RW_MATH_VPU_NormalizeWithMagnitudeV2(normalized, magnitude, v.mV);
    VectorIntrinsic magnitudeSufficientMask;
    RW_MATH_VPU_IsGreater(magnitudeSufficientMask, magnitude, minMagnitude);
    result.mV = RW_MATH_VPU_Select_R(zero, normalized, magnitudeSufficientMask);
    VectorIntrinsic magResult;
    RW_MATH_VPU_And(magResult, magnitude, magnitudeSufficientMask);
    return VecFloat(magResult);
}

/**
  \brief The cosine of the angle between two unit vectors: their dot product clamped to [-1, 1]
         (-1 is 1 with the sign bit flipped).
*/
// 0x83732B60
inline VecFloat CosAngleBetweenNormalizedVectors(const Vector2 &v0, const Vector2 &v1)
{
    VecFloat one(RW_MATH_VPU_GetOne_R());
    return Clamp(Dot(v0, v1), Negate(one), one);
}

/**
  \brief Linear interpolation from v0 (t = 0) to v1 (t = 1); the NLerp forms normalize the result
         (estimate, one or two refinements).
*/
inline Vector2 Lerp(const Vector2 &v0, const Vector2 &v1, const VecFloat &t)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Lerp(ret, v0.mV, v1.mV, t.mV);
    return Vector2(ret);
}

inline Vector2 NLerpEstimate(const Vector2 &v0, const Vector2 &v1, const VecFloat &t)
{
    VectorIntrinsic lerp;
    RW_MATH_VPU_Lerp(lerp, v0.mV, v1.mV, t.mV);
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeEstimateV2(ret, lerp);
    return Vector2(ret);
}

inline Vector2 NLerpFast(const Vector2 &v0, const Vector2 &v1, const VecFloat &t)
{
    VectorIntrinsic lerp;
    RW_MATH_VPU_Lerp(lerp, v0.mV, v1.mV, t.mV);
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeFastV2(ret, lerp);
    return Vector2(ret);
}

inline Vector2 NLerp(const Vector2 &v0, const Vector2 &v1, const VecFloat &t)
{
    VectorIntrinsic lerp;
    RW_MATH_VPU_Lerp(lerp, v0.mV, v1.mV, t.mV);
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeV2(ret, lerp);
    return Vector2(ret);
}

/**
  \brief True when x and y are valid floats (not NaN).
*/
inline bool IsValid(const Vector2 &v)
{
    return (IsValid(v.X()) && IsValid(v.Y()));
}

/**
  \brief True when x and y are within tolerance of zero.
*/
inline bool IsZero(const Vector2 &v, const VecFloat &tolerance)
{
    return (IsZero(v.X(), tolerance) && IsZero(v.Y(), tolerance));
}

/**
  \brief True when x or y is a NaN: a NaN is not equal to itself (x, y copied over z, w first).
*/
// 0x82AC9168
inline bool IsAnyNaN(const Vector2 &v)
{
    bool equal;
    RW_MATH_VPU_IsEqualV2(equal, v.mV, v.mV);
    return !equal;
}

/**
  \brief Element-wise minimum, maximum, clamp (v0 between v1 and v2) and absolute value.
*/
inline Vector2 Min(const Vector2 &v0, const Vector2 &v1)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Min(result, v0.mV, v1.mV);
    return Vector2(result);
}

inline Vector2 Max(const Vector2 &v0, const Vector2 &v1)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Max(result, v0.mV, v1.mV);
    return Vector2(result);
}

inline Vector2 Clamp(const Vector2 &v0, const Vector2 &v1, const Vector2 &v2)
{
    VectorIntrinsic r;
    RW_MATH_VPU_Max(r, v0.mV, v1.mV);
    RW_MATH_VPU_Min(r, r, v2.mV);
    return Vector2(r);
}

inline Vector2 Abs(const Vector2 &v)
{
    return Max(v, Negate(v));
}

/**
  \brief The angle between v0 and v1, in [0, pi]: the arc cosine of the dot product of the
         normalized vectors.
*/
// 0x83732BA0
inline VecFloat AngleBetweenVectors(const Vector2 &v0, const Vector2 &v1)
{
    Vector2 nv0, nv1;
    nv0 = Normalize(v0);
    nv1 = Normalize(v1);
    return ACos(CosAngleBetweenNormalizedVectors(nv0, nv1));
}

/**
  \brief As AngleBetweenVectors, the vectors normalized with one refinement only.
*/
inline VecFloat AngleBetweenVectorsFast(const Vector2 &v0, const Vector2 &v1)
{
    Vector2 nv0, nv1;
    nv0 = NormalizeFast(v0);
    nv1 = NormalizeFast(v1);
    return ACos(CosAngleBetweenNormalizedVectors(nv0, nv1));
}

//------------------------------------------------------------------------------------------------
// Operators with a VecFloat
//------------------------------------------------------------------------------------------------

inline Vector2 &operator*=(Vector2 &v, const VecFloat &a)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, a.mV);
    v.mV = ret;
    return v;
}

inline Vector2 &operator/=(Vector2 &v, const VecFloat &a)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Divide(result, v.mV, a.mV);
    v.mV = result;
    return v;
}

inline Vector2 &operator+=(Vector2 &v, const VecFloat &a)
{
    v.mV = RW_MATH_VPU_Add_R(v.mV, a.mV);
    return v;
}

inline Vector2 &operator-=(Vector2 &v, const VecFloat &a)
{
    v.mV = RW_MATH_VPU_Subtract_R(v.mV, a.mV);
    return v;
}

// 0x829E6E58
inline Vector2 operator*(const Vector2 &v, const VecFloat &s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, s.mV);
    return Vector2(ret);
}

// 0x829652C0
inline Vector2 operator*(const VecFloat &s, const Vector2 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, s.mV);
    return Vector2(ret);
}

/**
  \brief v * (1 / s), the reciprocal estimate refined twice.
*/
// 0x82907490
inline Vector2 operator/(const Vector2 &v, const VecFloat &s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Divide(result, v.mV, s.mV);
    return Vector2(result);
}

inline Vector2 operator+(const Vector2 &v, const VecFloat &s)
{
    return Vector2(RW_MATH_VPU_Add_R(v.mV, s.mV));
}

inline Vector2 operator-(const Vector2 &v, const VecFloat &s)
{
    return Vector2(RW_MATH_VPU_Subtract_R(v.mV, s.mV));
}

inline Vector2 operator+(const VecFloat &s, const Vector2 &v)
{
    return Vector2(RW_MATH_VPU_Add_R(v.mV, s.mV));
}

inline Vector2 operator-(const VecFloat &s, const Vector2 &v)
{
    return Vector2(RW_MATH_VPU_Subtract_R(s.mV, v.mV));
}

//------------------------------------------------------------------------------------------------
// Operators with a float: the float is splatted through memory (stored into a zeroed vector)
//------------------------------------------------------------------------------------------------

// 0x829652E0
inline Vector2 &operator*=(Vector2 &v, float a)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(a));
    v.mV = ret;
    return v;
}

inline Vector2 &operator/=(Vector2 &v, float a)
{
    VectorIntrinsic result;
    VectorIntrinsic divisor;
    divisor = RW_MATH_VPU_CreateVectorFromScalar_R(a);
    RW_MATH_VPU_Divide(result, v.mV, divisor);
    v.mV = result;
    return v;
}

// 0x829074D8
inline Vector2 operator*(const Vector2 &v, float s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(s));
    return Vector2(ret);
}

// 0x82A7C408
inline Vector2 operator*(float s, const Vector2 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(s));
    return Vector2(ret);
}

inline Vector2 operator/(const Vector2 &v, float s)
{
    VectorIntrinsic result;
    VectorIntrinsic divisor;
    divisor = RW_MATH_VPU_CreateVectorFromScalar_R(s);
    RW_MATH_VPU_Divide(result, v.mV, divisor);
    return Vector2(result);
}

inline Vector2 operator+(const Vector2 &v, float s)
{
    return Vector2(RW_MATH_VPU_Add_R(v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(s)));
}

inline Vector2 operator-(const Vector2 &v, float s)
{
    return Vector2(RW_MATH_VPU_Subtract_R(v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(s)));
}

inline Vector2 operator+(float s, const Vector2 &v)
{
    return Vector2(RW_MATH_VPU_Add_R(v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(s)));
}

inline Vector2 operator-(float s, const Vector2 &v)
{
    return Vector2(RW_MATH_VPU_Subtract_R(RW_MATH_VPU_CreateVectorFromScalar_R(s), v.mV));
}

//------------------------------------------------------------------------------------------------
// Operators with an element of a vector (axis known at compile time): the element is splatted
//------------------------------------------------------------------------------------------------

template <VectorAxis INDEX>
inline Vector2 &operator*=(Vector2 &v, VecFloatRef<INDEX> a)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat_I(aVI, a.mV, INDEX);
    RW_MATH_VPU_Mult(ret, v.mV, aVI);
    v.mV = ret;
    return v;
}

template <VectorAxis INDEX>
inline Vector2 &operator/=(Vector2 &v, VecFloatRef<INDEX> a)
{
    VectorIntrinsic result;
    VectorIntrinsic divisor;
    RW_MATH_VPU_Splat_I(divisor, a.mV, INDEX);
    RW_MATH_VPU_Divide(result, v.mV, divisor);
    v.mV = result;
    return v;
}

template <VectorAxis INDEX>
inline Vector2 &operator+=(Vector2 &v, VecFloatRef<INDEX> a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat_I(aVI, a.mV, INDEX);
    v.mV = RW_MATH_VPU_Add_R(v.mV, aVI);
    return v;
}

template <VectorAxis INDEX>
inline Vector2 &operator-=(Vector2 &v, VecFloatRef<INDEX> a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat_I(aVI, a.mV, INDEX);
    v.mV = RW_MATH_VPU_Subtract_R(v.mV, aVI);
    return v;
}

template <VectorAxis INDEX>
inline Vector2 operator*(const Vector2 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic ret;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    RW_MATH_VPU_Mult(ret, v.mV, sVI);
    return Vector2(ret);
}

template <VectorAxis INDEX>
inline Vector2 operator*(VecFloatRef<INDEX> s, const Vector2 &v)
{
    VectorIntrinsic ret;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    RW_MATH_VPU_Mult(ret, v.mV, sVI);
    return Vector2(ret);
}

template <VectorAxis INDEX>
inline Vector2 operator/(const Vector2 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic result;
    VectorIntrinsic divisor;
    RW_MATH_VPU_Splat_I(divisor, s.mV, INDEX);
    RW_MATH_VPU_Divide(result, v.mV, divisor);
    return Vector2(result);
}

template <VectorAxis INDEX>
inline Vector2 operator+(const Vector2 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    return Vector2(RW_MATH_VPU_Add_R(v.mV, sVI));
}

template <VectorAxis INDEX>
inline Vector2 operator-(const Vector2 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    return Vector2(RW_MATH_VPU_Subtract_R(v.mV, sVI));
}

template <VectorAxis INDEX>
inline Vector2 operator+(VecFloatRef<INDEX> s, const Vector2 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    return Vector2(RW_MATH_VPU_Add_R(v.mV, sVI));
}

template <VectorAxis INDEX>
inline Vector2 operator-(VecFloatRef<INDEX> s, const Vector2 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    return Vector2(RW_MATH_VPU_Subtract_R(sVI, v.mV));
}

//------------------------------------------------------------------------------------------------
// Operators with an element of a vector (index known at run time)
//------------------------------------------------------------------------------------------------

inline Vector2 &operator*=(Vector2 &v, const VecFloatRefIndex &a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat(aVI, a.mV, a.mIndex);
    RW_MATH_VPU_Mult(v.mV, v.mV, aVI);
    return v;
}

inline Vector2 &operator/=(Vector2 &v, const VecFloatRefIndex &a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat(aVI, a.mV, a.mIndex);
    RW_MATH_VPU_Divide(v.mV, v.mV, aVI);
    return v;
}

inline Vector2 &operator+=(Vector2 &v, const VecFloatRefIndex &a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat(aVI, a.mV, a.mIndex);
    v.mV = RW_MATH_VPU_Add_R(v.mV, aVI);
    return v;
}

inline Vector2 &operator-=(Vector2 &v, const VecFloatRefIndex &a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat(aVI, a.mV, a.mIndex);
    v.mV = RW_MATH_VPU_Subtract_R(v.mV, aVI);
    return v;
}

inline Vector2 operator*(const Vector2 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Mult(result, v.mV, sVI);
    return Vector2(result);
}

inline Vector2 operator*(const VecFloatRefIndex &s, const Vector2 &v)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Mult(result, sVI, v.mV);
    return Vector2(result);
}

inline Vector2 operator/(const Vector2 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Divide(result, v.mV, sVI);
    return Vector2(result);
}

inline Vector2 operator+(const Vector2 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    VectorIntrinsic ret = RW_MATH_VPU_Add_R(v.mV, sVI);
    return Vector2(ret);
}

inline Vector2 operator-(const Vector2 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    VectorIntrinsic ret = RW_MATH_VPU_Subtract_R(v.mV, sVI);
    return Vector2(ret);
}

inline Vector2 operator+(const VecFloatRefIndex &s, const Vector2 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    VectorIntrinsic ret = RW_MATH_VPU_Add_R(v.mV, sVI);
    return Vector2(ret);
}

inline Vector2 operator-(const VecFloatRefIndex &s, const Vector2 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    VectorIntrinsic ret = RW_MATH_VPU_Subtract_R(sVI, v.mV);
    return Vector2(ret);
}

//------------------------------------------------------------------------------------------------
// Operators with a Vector2
//------------------------------------------------------------------------------------------------

inline Vector2 operator-(const Vector2 &v)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Negate(result, v.mV);
    return Vector2(result);
}

// 0x82965328
inline Vector2 &operator+=(Vector2 &v, const Vector2 &b)
{
    v.mV = RW_MATH_VPU_Add_R(v.mV, b.mV);
    return v;
}

// 0x830A24D8
inline Vector2 &operator*=(Vector2 &v, const Vector2 &b)
{
    RW_MATH_VPU_Mult(v.mV, v.mV, b.mV);
    return v;
}

inline Vector2 &operator/=(Vector2 &v, const Vector2 &b)
{
    RW_MATH_VPU_Divide(v.mV, v.mV, b.mV);
    return v;
}

// 0x82907520
inline Vector2 &operator-=(Vector2 &v, const Vector2 &b)
{
    v.mV = RW_MATH_VPU_Subtract_R(v.mV, b.mV);
    return v;
}

// 0x828BD5B0
inline Vector2 operator-(const Vector2 &a, const Vector2 &b)
{
    return Vector2(RW_MATH_VPU_Subtract_R(a.mV, b.mV));
}

// 0x82907540
inline Vector2 operator+(const Vector2 &a, const Vector2 &b)
{
    return Vector2(RW_MATH_VPU_Add_R(a.mV, b.mV));
}

/**
  \brief Exact equality of x and y (x, y copied over z, w, then one all-equal compare).
*/
// 0x830A24F8
inline bool operator==(const Vector2 &a, const Vector2 &b)
{
    return _asmIsEqualV2(a.mV, b.mV);
}

inline bool operator!=(const Vector2 &a, const Vector2 &b)
{
    return !_asmIsEqualV2(a.mV, b.mV);
}

//------------------------------------------------------------------------------------------------
// Element masks and selection
//------------------------------------------------------------------------------------------------

/**
  \brief The element masks of a < b, a > b, a <= b, a >= b, a == b and a != b. The less forms are
         the negated greater-or-equal and greater compares (so they are set for NaN elements).
*/
inline Mask2 CompLessThan(const Vector2 &a, const Vector2 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreaterEqual(result, a.mV, b.mV);
    RW_MATH_VPU_Not(result, result);
    return Mask2(result);
}

inline Mask2 CompGreaterThan(const Vector2 &a, const Vector2 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreater(result, a.mV, b.mV);
    return Mask2(result);
}

inline Mask2 CompLessEqual(const Vector2 &a, const Vector2 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreater(result, a.mV, b.mV);
    RW_MATH_VPU_Not(result, result);
    return Mask2(result);
}

inline Mask2 CompGreaterEqual(const Vector2 &a, const Vector2 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreaterEqual(result, a.mV, b.mV);
    return Mask2(result);
}

inline Mask2 CompEqual(const Vector2 &a, const Vector2 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsEqual(result, a.mV, b.mV);
    return Mask2(result);
}

inline Mask2 CompNotEqual(const Vector2 &a, const Vector2 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsEqual(result, a.mV, b.mV);
    RW_MATH_VPU_Not(result, result);
    return Mask2(result);
}

/**
  \brief trueValue where the mask is set, falseValue elsewhere.
*/
inline Vector2 Select(const MaskScalar &mask, const Vector2 &trueValue, const Vector2 &falseValue)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Select(result, falseValue.mV, trueValue.mV, mask.mV);
    return Vector2(result);
}

inline Vector2 Select(const Mask2 &mask, const Vector2 &trueValue, const Vector2 &falseValue)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Select(result, falseValue.mV, trueValue.mV, mask.mV);
    return Vector2(result);
}

//------------------------------------------------------------------------------------------------
// Output parameter versions
//------------------------------------------------------------------------------------------------

inline void Negate(const Vector2 &vec, Vector2 &result)
{
    result = Negate(vec);
}

inline void Mult(const Vector2 &vec, const VecFloat &scalar, Vector2 &result)
{
    result = Mult(vec, scalar);
}

template <VectorAxis INDEX>
inline void Mult(const Vector2 &vec, VecFloatRef<INDEX> scalar, Vector2 &result)
{
    result = Mult(vec, scalar);
}

inline void Mult(const Vector2 &vec, const VecFloatRefIndex &scalar, Vector2 &result)
{
    result = Mult(vec, scalar);
}

inline void Divide(const Vector2 &v, const VecFloat &s, Vector2 &result)
{
    result = Divide(v, s);
}

template <VectorAxis INDEX>
inline void Divide(const Vector2 &v, VecFloatRef<INDEX> s, Vector2 &result)
{
    result = Divide(v, s);
}

inline void Divide(const Vector2 &v, const VecFloatRefIndex &s, Vector2 &result)
{
    result = Divide(v, s);
}

inline void Add(const Vector2 &a, const Vector2 &b, Vector2 &result)
{
    result = Add(a, b);
}

inline void Subtract(const Vector2 &a, const Vector2 &b, Vector2 &result)
{
    result = Subtract(a, b);
}

inline void Mult(const Vector2 &a, const Vector2 &b, Vector2 &result)
{
    result = Mult(a, b);
}

inline void Normalize(const Vector2 &v, Vector2 &result)
{
    result = Normalize(v);
}

inline void Lerp(const Vector2 &v0, const Vector2 &v1, const VecFloat &t, Vector2 &result)
{
    result = Lerp(v0, v1, t);
}

template <VectorAxis INDEX>
inline void Lerp(const Vector2 &v0, const Vector2 &v1, VecFloatRef<INDEX> t, Vector2 &result)
{
    result = Lerp(v0, v1, VecFloat(t));
}

inline void Lerp(const Vector2 &v0, const Vector2 &v1, const VecFloatRefIndex &t, Vector2 &result)
{
    result = Lerp(v0, v1, VecFloat(t));
}

inline void NLerp(const Vector2 &v0, const Vector2 &v1, const VecFloat &t, Vector2 &result)
{
    result = NLerp(v0, v1, t);
}

template <VectorAxis INDEX>
inline void NLerp(const Vector2 &v0, const Vector2 &v1, VecFloatRef<INDEX> t, Vector2 &result)
{
    result = NLerp(v0, v1, VecFloat(t));
}

inline void NLerp(const Vector2 &v0, const Vector2 &v1, const VecFloatRefIndex &t, Vector2 &result)
{
    result = NLerp(v0, v1, VecFloat(t));
}

inline void Dot(const Vector2 &a, const Vector2 &b, VecFloat &r)
{
    RW_MATH_VPU_DotV2(r.mV, a.mV, b.mV);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_VECTOR2_OPERATION_INLINE_H
