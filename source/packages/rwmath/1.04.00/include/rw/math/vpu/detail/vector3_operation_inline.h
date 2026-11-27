// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Operations on rw::math::vpu::Vector3: comparison, arithmetic with vectors, VecFloats, element
/// references and floats, dot and cross products, lengths and normalization, interpolation,
/// element masks and selection (VMX code).
///
/// Written as the reference (RenderWare math vpu/detail/vector3_operation_inline.h); the PDB line
/// numbers of this version are the reference's without its Vector3FromFloat, Reciprocal,
/// MagnitudeFast, MagnitudeEstimate, ClampToNegPosRange, Permute, MaxComponent, MinComponent,
/// SqrtFast, InvSqrtFast, ReciprocalFast, RotateLeft/Right and the unaligned load/store, and
/// without the RWCROSS branches, so those are left out. The other functions without a copy in the
/// binary sit in the gaps of those line numbers and are written as the reference too. The output
/// parameter versions (deprecated in later versions) follow the selection functions, as in the
/// reference; the ones after Normalize(v, result) are not written (no copy, and this version has
/// no Vector3 SLerp). The asserts of the reference are compiled out in this build.

#ifndef RW_MATH_VPU_DETAIL_VECTOR3_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_VECTOR3_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/scalar.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/mask3.h"
#include "rw/math/vpu/maskscalar.h"
#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "rw/math/vpu/detail/mask3_type_inline.h"

#include <xboxmath.h>

namespace rw {
namespace math {
namespace vpu {

// 0x828BD5D0
inline bool operator==(const Vector3 &a, const Vector3 &b)
{
    return _asmIsEqualV3(a.mV, b.mV);
}

// 0x827EF9E8
inline bool operator!=(const Vector3 &a, const Vector3 &b)
{
    return !_asmIsEqualV3(a.mV, b.mV);
}

// 0x83732C88
inline Vector3 Mult(const Vector3 &v, const VecFloat &s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, s.mV)
    return Vector3(ret);
}

/**
  \brief v * s, the float splatted through memory.
*/
// 0x82907560
inline Vector3 Mult(const Vector3 &v, float s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_MultFloat(result, v.mV, s);
    return Vector3(result);
}

template <VectorAxis INDEX>
inline Vector3 Mult(const Vector3 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_MultAxisA1_I(result, v.mV, s.mV, INDEX);
    return Vector3(result);
}

inline Vector3 Mult(const Vector3 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Mult(result, v.mV, sVI);
    return Vector3(result);
}

inline Vector3 Divide(const Vector3 &v, const VecFloat &s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Divide(result, v.mV, s.mV);
    return Vector3(result);
}

inline Vector3 Divide(const Vector3 &v, float s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DivideFloat(ret, v.mV, s);
    return Vector3(ret);
}

template <VectorAxis INDEX>
inline Vector3 Divide(const Vector3 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_DivideAxisA1_I(result, v.mV, s.mV, INDEX);
    return Vector3(result);
}

inline Vector3 Divide(const Vector3 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Divide(result, v.mV, sVI);
    return Vector3(result);
}

// 0x829075A8
inline Vector3 Add(const Vector3 &a, const Vector3 &b)
{
    return Vector3(RW_MATH_VPU_Add_R(a.mV, b.mV));
}

// 0x829075C8
inline Vector3 Subtract(const Vector3 &a, const Vector3 &b)
{
    return Vector3(RW_MATH_VPU_Subtract_R(a.mV, b.mV));
}

// 0x82D05510
inline Vector3 Mult(const Vector3 &a, const Vector3 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, a.mV, b.mV);
    return Vector3(ret);
}

inline Vector3 Divide(const Vector3 &a, const Vector3 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Divide(ret, a.mV, b.mV);
    return Vector3(ret);
}

// 0x83430118
inline Vector3 operator*(const Vector3 &a, const Vector3 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, a.mV, b.mV);
    return Vector3(ret);
}

/**
  \brief a / b element by element (the reciprocal estimate of b refined, times a).
*/
// 0x82DF0258
inline Vector3 operator/(const Vector3 &a, const Vector3 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Divide(ret, a.mV, b.mV);
    return Vector3(ret);
}

/**
  \brief a * b + c element by element.
*/
inline Vector3 MultAdd(const Vector3 &a, const Vector3 &b, const Vector3 &c)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_MultAdd(ret, a.mV, b.mV, c.mV);
    return Vector3(ret);
}

// 0x827EFA28
inline VecFloat Dot(const Vector3 &a, const Vector3 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DotV3(ret, a.mV, b.mV);
    return VecFloat(ret);
}

// 0x827EFA48
inline Vector3 Cross(const Vector3 &a, const Vector3 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_CrossV3(ret, a.mV, b.mV);
    return Vector3(ret);
}

/**
  \brief The length of v (0 for the zero vector).
*/
// 0x827EFA80
inline VecFloat Magnitude(const Vector3 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_SquareRootDotV3(ret, v.mV, v.mV)
    return VecFloat(ret);
}

// 0x827EFAF0
inline VecFloat MagnitudeSquared(const Vector3 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DotV3(ret, v.mV, v.mV);
    return VecFloat(ret);
}

/**
  \brief 1 / the length of v.
*/
// 0x83444A40
inline VecFloat MagnitudeRecip(const Vector3 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_ReciprocalSquareRootDotV3(ret, v.mV, v.mV);
    return VecFloat(ret);
}

/**
  \brief v scaled to about unit length (the reciprocal square root estimate only).
*/
inline Vector3 NormalizeEstimate(const Vector3 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeEstimateV3(ret, v.mV);
    return Vector3(ret);
}

/**
  \brief v scaled to unit length, with one refinement of the reciprocal square root estimate.
*/
inline Vector3 NormalizeFast(const Vector3 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeFastV3(ret, v.mV);
    return Vector3(ret);
}

/**
  \brief v scaled to unit length.
*/
// 0x827EFB08
inline Vector3 Normalize(const Vector3 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeV3(ret, v.mV);
    return Vector3(ret);
}

/**
  \brief v scaled to unit length.
  \param magnitude  Receives the length of v (0 for the zero vector).
*/
inline Vector3 Normalize(const Vector3 &v, VecFloat &magnitude)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeWithMagnitudeV3(ret, magnitude.mV, v.mV);
    return Vector3(ret);
}

/**
  \brief Normalizes v into result and returns the length of v (0 for the zero vector).
*/
// 0x82B22648
inline VecFloat NormalizeReturnMagnitude(const Vector3 &v, Vector3 &result)
{
    VectorIntrinsic magnitude;
    RW_MATH_VPU_NormalizeWithMagnitudeV3(result.mV, magnitude, v.mV);
    return VecFloat(magnitude);
}

/**
  \brief Normalizes v into result and returns its length; for the zero vector both are zero.
*/
inline VecFloat CheckedNormalizeReturnMagnitude(const Vector3 &v, Vector3 &result)
{
    VectorIntrinsic normalized;
    VectorIntrinsic magnitude;
    VectorIntrinsic zero = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic minMagnitude = zero;
    RW_MATH_VPU_NormalizeWithMagnitudeV3(normalized, magnitude, v.mV);
    VectorIntrinsic magnitudeSufficientMask;
    RW_MATH_VPU_IsGreater(magnitudeSufficientMask, magnitude, minMagnitude);
    result.mV = RW_MATH_VPU_Select_R(zero, normalized, magnitudeSufficientMask);
    VectorIntrinsic magResult;
    RW_MATH_VPU_And(magResult, magnitude, magnitudeSufficientMask);
    return VecFloat(magResult);
}

/**
  \brief The dot product of two unit vectors, clamped to [-1, 1] (a valid cosine).
*/
// 0x82D8C7D8
inline VecFloat CosAngleBetweenNormalizedVectors(const Vector3 &v0, const Vector3 &v1)
{
    VectorIntrinsic dotProduct, temp0, result;
    VectorIntrinsic one, negOne;
    RW_MATH_VPU_GetOne(one);
    RW_MATH_VPU_GetNegOne(negOne);
    RW_MATH_VPU_DotV3(dotProduct, v0.mV, v1.mV);
    RW_MATH_VPU_Max(temp0, dotProduct, negOne);
    RW_MATH_VPU_Min(result, temp0, one);
    return VecFloat(result);
}

/**
  \brief v0 + (v1 - v0) * t.
*/
// 0x828423E8
inline Vector3 Lerp(const Vector3 &v0, const Vector3 &v1, const VecFloat &t)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Lerp(ret, v0.mV, v1.mV, t.mV);
    return Vector3(ret);
}

inline Vector3 NLerpEstimate(const Vector3 &v0, const Vector3 &v1, const VecFloat &t)
{
    VectorIntrinsic lerp;
    RW_MATH_VPU_Lerp(lerp, v0.mV, v1.mV, t.mV);
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeEstimateV3(ret, lerp);
    return Vector3(ret);
}

inline Vector3 NLerpFast(const Vector3 &v0, const Vector3 &v1, const VecFloat &t)
{
    VectorIntrinsic lerp;
    RW_MATH_VPU_Lerp(lerp, v0.mV, v1.mV, t.mV);
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeFastV3(ret, lerp);
    return Vector3(ret);
}

/**
  \brief The linear interpolation of v0 and v1, normalized.
*/
// 0x82AC9190
inline Vector3 NLerp(const Vector3 &v0, const Vector3 &v1, const VecFloat &t)
{
    VectorIntrinsic lerp;
    RW_MATH_VPU_Lerp(lerp, v0.mV, v1.mV, t.mV);
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeV3(ret, lerp);
    return Vector3(ret);
}

inline Vector2 GetXY(const Vector3 &v)
{
    return Vector2(v.mV);
}

/**
  \brief True when no element of v is a NaN or an infinity.
*/
// 0x82A40398
inline bool IsValid(const Vector3 &v)
{
    return (IsValid(v.X()) && IsValid(v.Y()) && IsValid(v.Z()));
}

/**
  \brief True when an element of v (x, y or z) is a NaN: a NaN is not equal to itself.
*/
// 0x827EFB68
inline bool IsAnyNaN(const Vector3 &v)
{
    bool equal;
    RW_MATH_VPU_IsEqualV3(equal, v.mV, v.mV);
    return !equal;
}

// 0x834230C8
inline Vector3 Negate(const Vector3 &v)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Negate(result, v.mV);
    return Vector3(result);
}

// 0x82880E50
inline Vector3 Min(const Vector3 &v0, const Vector3 &v1)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Min(result, v0.mV, v1.mV);
    return Vector3(result);
}

// 0x82880E70
inline Vector3 Max(const Vector3 &v0, const Vector3 &v1)
{
    VectorIntrinsic r;
    RW_MATH_VPU_Max(r, v0.mV, v1.mV);
    return Vector3(r);
}

/**
  \brief v0 clamped to [v1, v2] element by element.
*/
// 0x82AC9208
inline Vector3 Clamp(const Vector3 &v0, const Vector3 &v1, const Vector3 &v2)
{
    VectorIntrinsic r;
    RW_MATH_VPU_Max(r, v0.mV, v1.mV);
    RW_MATH_VPU_Min(r, r, v2.mV);
    return Vector3(r);
}

// 0x82D05530
inline Vector3 Abs(const Vector3 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Abs(ret, v.mV);
    return Vector3(ret);
}

/**
  \brief The angle between two vectors, in [0, PI].
*/
// 0x82D8C810
inline VecFloat AngleBetweenVectors(const Vector3 &v0, const Vector3 &v1)
{
    VectorIntrinsic nv0, nv1;
    RW_MATH_VPU_NormalizeFastV3(nv0, v0.mV);
    RW_MATH_VPU_NormalizeFastV3(nv1, v1.mV);
    return ACos(CosAngleBetweenNormalizedVectors(Vector3(nv0), Vector3(nv1)));
}

/**
  \brief The angle from v0 to v1 about windAxis, in [0, 2 PI): the angle between the vectors,
         or 2 PI less it when their cross product points against windAxis.
*/
// 0x83732CA0
inline VecFloat AngleBetweenVectors(const Vector3 &v0, const Vector3 &v1, const Vector3 &windAxis)
{
    VectorIntrinsic nv0, nv1;
    RW_MATH_VPU_NormalizeFastV3(nv0, v0.mV);
    RW_MATH_VPU_NormalizeFastV3(nv1, v1.mV);
    VecFloat angle = ACos(CosAngleBetweenNormalizedVectors(Vector3(nv0), Vector3(nv1)));

    VectorIntrinsic norm, dotProduct;
    RW_MATH_VPU_CrossV3(norm, nv0, nv1);
    RW_MATH_VPU_DotV3(dotProduct, norm, windAxis.mV);
    if (VecFloat(dotProduct) < VecFloat(RW_MATH_VPU_GetZero_R()))
    {
        return (VecFloat(fpu::TWO_PI) - angle);
    }
    return (angle);
}

// 0x827EFB90
// The default tolerance is the reference's (rwmath vpu/vector3_operation.h declares it there; the
// recreated vector3_operation.h stub is not included by the users of this file).
inline bool IsZero(const Vector3 &v, const VecFloat &tolerance = VecFloat(fpu::EPSILON))
{
    return _asmIsZeroV3(v.mV, tolerance.mV);
}

// 0x82965348
inline bool IsSimilar(const Vector3 &a, const Vector3 &b, const VecFloat &epsilon)
{
    return _asmIsSimilarV3(a.mV, b.mV, epsilon.mV);
}

// 0x82965390
inline Vector3 &operator*=(Vector3 &v, const VecFloat &a)
{
    RW_MATH_VPU_Mult(v.mV, v.mV, a.mV);
    return v;
}

// 0x82D05550
inline Vector3 &operator/=(Vector3 &v, const VecFloat &a)
{
    RW_MATH_VPU_Divide(v.mV, v.mV, a.mV);
    return v;
}

// 0x82D05598
inline Vector3 &operator+=(Vector3 &v, const VecFloat &a)
{
    v.mV = RW_MATH_VPU_Add_R(v.mV, a.mV);
    return v;
}

// 0x82D055B8
inline Vector3 &operator-=(Vector3 &v, const VecFloat &a)
{
    v.mV = RW_MATH_VPU_Subtract_R(v.mV, a.mV);
    return v;
}

// 0x828BD608
inline Vector3 operator*(const Vector3 &v, const VecFloat &s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, s.mV)
    return Vector3(ret);
}

// 0x829653B0
inline Vector3 operator*(const VecFloat &s, const Vector3 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, s.mV)
    return Vector3(ret);
}

// 0x827EFBC8
inline Vector3 operator/(const Vector3 &v, const VecFloat &s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Divide(ret, v.mV, s.mV);
    return Vector3(ret);
}

// 0x82B79630
inline Vector3 operator+(const Vector3 &v, const VecFloat &s)
{
    return Vector3(RW_MATH_VPU_Add_R(v.mV, s.mV));
}

// 0x83420840
inline Vector3 operator-(const Vector3 &v, const VecFloat &s)
{
    return Vector3(RW_MATH_VPU_Subtract_R(v.mV, s.mV));
}

// 0x82B7A560
inline Vector3 operator+(const VecFloat &s, const Vector3 &v)
{
    return Vector3(RW_MATH_VPU_Add_R(v.mV, s.mV));
}

// 0x82B74168
inline Vector3 operator-(const VecFloat &s, const Vector3 &v)
{
    return Vector3(RW_MATH_VPU_Subtract_R(s.mV, v.mV));
}

// 0x827EFC10
inline Vector3 &operator*=(Vector3 &v, float s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(s));
    v.mV = ret;
    return v;
}

// 0x82D49870
inline Vector3 &operator/=(Vector3 &v, float s)
{
    VectorIntrinsic result;
    VectorIntrinsic divisor;
    divisor = RW_MATH_VPU_CreateVectorFromScalar_R(s);
    RW_MATH_VPU_Divide(result, v.mV, divisor);
    v.mV = result;
    return v;
}

// 0x827EFC58
inline Vector3 operator*(const Vector3 &v, float s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(s));
    return Vector3(ret);
}

// 0x827EFCA0
inline Vector3 operator*(float s, const Vector3 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(s));
    return Vector3(ret);
}

// 0x82842410
inline Vector3 operator/(const Vector3 &v, float s)
{
    VectorIntrinsic result;
    VectorIntrinsic divisor;
    divisor = RW_MATH_VPU_CreateVectorFromScalar_R(s);
    RW_MATH_VPU_Divide(result, v.mV, divisor);
    return Vector3(result);
}

// 0x82A94150
inline Vector3 operator+(const Vector3 &v, float s)
{
    return Vector3(RW_MATH_VPU_Add_R(v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(s)));
}

// 0x82A94198
inline Vector3 operator-(const Vector3 &v, float s)
{
    return Vector3(RW_MATH_VPU_Subtract_R(v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(s)));
}

inline Vector3 operator+(float s, const Vector3 &v)
{
    return Vector3(RW_MATH_VPU_Add_R(v.mV, RW_MATH_VPU_CreateVectorFromScalar_R(s)));
}

inline Vector3 operator-(float s, const Vector3 &v)
{
    return Vector3(RW_MATH_VPU_Subtract_R(RW_MATH_VPU_CreateVectorFromScalar_R(s), v.mV));
}

// 0x83412E28: operator*=<0> (0x83412E48 <1>, 0x83412E68 <2>)
template <VectorAxis INDEX>
inline Vector3 &operator*=(Vector3 &v, VecFloatRef<INDEX> a)
{
    RW_MATH_VPU_MultAxisA1_I(v.mV, v.mV, a.mV, INDEX);
    return v;
}

template <VectorAxis INDEX>
inline Vector3 &operator/=(Vector3 &v, VecFloatRef<INDEX> a)
{
    RW_MATH_VPU_DivideAxisA1_I(v.mV, v.mV, a.mV, INDEX);
    return v;
}

template <VectorAxis INDEX>
inline Vector3 &operator+=(Vector3 &v, VecFloatRef<INDEX> a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat_I(aVI, a.mV, INDEX);
    v.mV = RW_MATH_VPU_Add_R(v.mV, aVI);
    return v;
}

template <VectorAxis INDEX>
inline Vector3 &operator-=(Vector3 &v, VecFloatRef<INDEX> a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat_I(aVI, a.mV, INDEX);
    v.mV = RW_MATH_VPU_Subtract_R(v.mV, aVI);
    return v;
}

// 0x82B23A98: operator*<0> (0x82DD0D30 <1>, 0x82B23AC0 <2>)
template <VectorAxis INDEX>
inline Vector3 operator*(const Vector3 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_MultAxisA1_I(result, v.mV, s.mV, INDEX);
    return Vector3(result);
}

// 0x83457918: operator*<0> (0x82ACEA68 <1>, 0x83457938 <2>)
template <VectorAxis INDEX>
inline Vector3 operator*(VecFloatRef<INDEX> s, const Vector3 &v)
{
    VectorIntrinsic result;
    RW_MATH_VPU_MultAxisA1_I(result, v.mV, s.mV, INDEX);
    return Vector3(result);
}

template <VectorAxis INDEX>
inline Vector3 operator/(const Vector3 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_DivideAxisA1_I(result, v.mV, s.mV, INDEX);
    return Vector3(result);
}

template <VectorAxis INDEX>
inline Vector3 operator+(const Vector3 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    VectorIntrinsic ret = RW_MATH_VPU_Add_R(v.mV, sVI);
    return Vector3(ret);
}

template <VectorAxis INDEX>
inline Vector3 operator-(const Vector3 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    VectorIntrinsic ret = RW_MATH_VPU_Subtract_R(v.mV, sVI);
    return Vector3(ret);
}

template <VectorAxis INDEX>
inline Vector3 operator+(VecFloatRef<INDEX> s, const Vector3 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    VectorIntrinsic ret = RW_MATH_VPU_Add_R(v.mV, sVI);
    return Vector3(ret);
}

template <VectorAxis INDEX>
inline Vector3 operator-(VecFloatRef<INDEX> s, const Vector3 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    VectorIntrinsic ret = RW_MATH_VPU_Subtract_R(sVI, v.mV);
    return Vector3(ret);
}

inline Vector3 &operator*=(Vector3 &v, const VecFloatRefIndex &a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat(aVI, a.mV, a.mIndex);
    RW_MATH_VPU_Mult(v.mV, v.mV, aVI);
    return v;
}

inline Vector3 &operator/=(Vector3 &v, const VecFloatRefIndex &a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat(aVI, a.mV, a.mIndex);
    RW_MATH_VPU_Divide(v.mV, v.mV, aVI);
    return v;
}

inline Vector3 &operator+=(Vector3 &v, const VecFloatRefIndex &a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat(aVI, a.mV, a.mIndex);
    v.mV = RW_MATH_VPU_Add_R(v.mV, aVI);
    return v;
}

inline Vector3 &operator-=(Vector3 &v, const VecFloatRefIndex &a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat(aVI, a.mV, a.mIndex);
    v.mV = RW_MATH_VPU_Subtract_R(v.mV, aVI);
    return v;
}

inline Vector3 operator*(const Vector3 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Mult(result, v.mV, sVI);
    return Vector3(result);
}

inline Vector3 operator*(const VecFloatRefIndex &s, const Vector3 &v)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Mult(result, sVI, v.mV);
    return Vector3(result);
}

inline Vector3 operator/(const Vector3 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Divide(result, v.mV, sVI);
    return Vector3(result);
}

inline Vector3 operator+(const Vector3 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    VectorIntrinsic ret = RW_MATH_VPU_Add_R(v.mV, sVI);
    return Vector3(ret);
}

inline Vector3 operator-(const Vector3 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    VectorIntrinsic ret = RW_MATH_VPU_Subtract_R(v.mV, sVI);
    return Vector3(ret);
}

inline Vector3 operator+(const VecFloatRefIndex &s, const Vector3 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    VectorIntrinsic ret = RW_MATH_VPU_Add_R(v.mV, sVI);
    return Vector3(ret);
}

inline Vector3 operator-(const VecFloatRefIndex &s, const Vector3 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    VectorIntrinsic ret = RW_MATH_VPU_Subtract_R(sVI, v.mV);
    return Vector3(ret);
}

// 0x827EFCE8
inline Vector3 operator-(const Vector3 &v)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Negate(result, v.mV);
    return Vector3(result);
}

// 0x827EFD08
inline Vector3 &operator+=(Vector3 &v, const Vector3 &b)
{
    v.mV = RW_MATH_VPU_Add_R(v.mV, b.mV);
    return v;
}

// 0x827EFD28
inline Vector3 &operator-=(Vector3 &v, const Vector3 &b)
{
    v.mV = RW_MATH_VPU_Subtract_R(v.mV, b.mV);
    return v;
}

inline Vector3 &operator*=(Vector3 &v, const Vector3 &b)
{
    RW_MATH_VPU_Mult(v.mV, v.mV, b.mV);
    return v;
}

inline Vector3 &operator/=(Vector3 &v, const Vector3 &b)
{
    RW_MATH_VPU_Divide(v.mV, v.mV, b.mV);
    return v;
}

// 0x827EFD48
inline Vector3 operator-(const Vector3 &a, const Vector3 &b)
{
    return Vector3(RW_MATH_VPU_Subtract_R(a.mV, b.mV));
}

// 0x827EFD68
inline Vector3 operator+(const Vector3 &a, const Vector3 &b)
{
    return Vector3(RW_MATH_VPU_Add_R(a.mV, b.mV));
}

/**
  \brief The mask of the elements where a < b, in this version as not (a >= b), so it is set
         where an element is a NaN (as the scalar CompLessThan).
*/
// 0x82D055D8
inline Mask3 CompLessThan(const Vector3 &a, const Vector3 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreaterEqual(result, a.mV, b.mV);
    RW_MATH_VPU_Not(result, result);
    return Mask3(result);
}

// 0x82D055F8
inline Mask3 CompGreaterThan(const Vector3 &a, const Vector3 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreater(result, a.mV, b.mV);
    return Mask3(result);
}

/**
  \brief The mask of the elements where a <= b, as not (a > b) like CompLessThan (no copy in the
         binary; the form of the scalar CompLessEqual of this version).
*/
inline Mask3 CompLessEqual(const Vector3 &a, const Vector3 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreater(result, a.mV, b.mV);
    RW_MATH_VPU_Not(result, result);
    return Mask3(result);
}

inline Mask3 CompGreaterEqual(const Vector3 &a, const Vector3 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreaterEqual(result, a.mV, b.mV);
    return Mask3(result);
}

// 0x83430130
inline Mask3 CompEqual(const Vector3 &a, const Vector3 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsEqual(result, a.mV, b.mV);
    return Mask3(result);
}

inline Mask3 CompNotEqual(const Vector3 &a, const Vector3 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsEqual(result, a.mV, b.mV);
    RW_MATH_VPU_Not(result, result);
    return Mask3(result);
}

/**
  \brief trueValue where mask is set, falseValue where it is clear (bit by bit).
*/
// 0x82D05618
inline Vector3 Select(const MaskScalar &mask, const Vector3 &trueValue, const Vector3 &falseValue)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Select(result, falseValue.mV, trueValue.mV, mask.mV);
    return Vector3(result);
}

// 0x82D05638
inline Vector3 Select(const Mask3 &mask, const Vector3 &trueValue, const Vector3 &falseValue)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Select(result, falseValue.mV, trueValue.mV, mask.mV);
    return Vector3(result);
}

// The output parameter versions.

inline void Negate(const Vector3 &vec, Vector3 &result)
{
    result = Negate(vec);
}

inline void Mult(const Vector3 &vec, const VecFloat &scalar, Vector3 &result)
{
    result = Mult(vec, scalar);
}

template <VectorAxis INDEX>
inline void Mult(const Vector3 &vec, VecFloatRef<INDEX> scalar, Vector3 &result)
{
    result = Mult(vec, scalar);
}

inline void Mult(const Vector3 &vec, const VecFloatRefIndex &scalar, Vector3 &result)
{
    result = Mult(vec, scalar);
}

inline void Divide(const Vector3 &v, const VecFloat &s, Vector3 &result)
{
    result = Divide(v, s);
}

template <VectorAxis INDEX>
inline void Divide(const Vector3 &v, VecFloatRef<INDEX> s, Vector3 &result)
{
    result = Divide(v, s);
}

inline void Divide(const Vector3 &v, const VecFloatRefIndex &s, Vector3 &result)
{
    result = Divide(v, s);
}

inline void Add(const Vector3 &a, const Vector3 &b, Vector3 &result)
{
    result = Add(a, b);
}

inline void Subtract(const Vector3 &a, const Vector3 &b, Vector3 &result)
{
    result = Subtract(a, b);
}

// 0x828BD628
inline void Cross(const Vector3 &a, const Vector3 &b, Vector3 &result)
{
    result = Cross(a, b);
}

inline void Mult(const Vector3 &a, const Vector3 &b, Vector3 &result)
{
    result = Mult(a, b);
}

// 0x82DF02A0
inline void Normalize(const Vector3 &v, Vector3 &result)
{
    result = Normalize(v);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_VECTOR3_OPERATION_INLINE_H
