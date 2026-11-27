// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Operations on rw::math::vpu::Vector4: comparison, arithmetic with vectors, VecFloats, element
/// references and floats, dot and cross products, lengths and normalization, interpolation,
/// element masks and selection (VMX code).
///
/// Written as the reference (RenderWare math vpu/detail/vector4_operation_inline.h). The PDB line
/// numbers of this version are those of rwmath 1.02.00's file plus Divide(Vector4, Vector4),
/// CheckedNormalizeReturnMagnitude and GetXY, so the reference's Vector4FromFloat,
/// ClampToNegPosRange, Reciprocal, MagnitudeFast, MagnitudeEstimate, Permute, MaxComponent,
/// MinComponent, SqrtFast, InvSqrtFast, ReciprocalFast, RotateLeft/Right and the unaligned load
/// and store are left out. The other functions without a copy in the binary sit in the gaps of
/// those line numbers and are written as the reference too. The output parameter versions
/// (deprecated in later versions) follow the selection functions; the ones after
/// Normalize(v, result) are not written (no copy, and this version has no Vector4 SLerp). The
/// asserts of the reference are compiled out in this build.

#ifndef RW_MATH_VPU_DETAIL_VECTOR4_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_VECTOR4_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/scalar.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/mask4.h"
#include "rw/math/vpu/maskscalar.h"
#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/detail/mask4_type_inline.h"

namespace rw {
namespace math {
namespace vpu {

/**
  \brief True when every element of v is within tolerance of zero.
*/
inline bool IsZero(const Vector4 &v, const VecFloat &tolerance)
{
    return _asmIsZeroV4(v.mV, tolerance.mV);
}

/**
  \brief True when an element of v is a NaN: a NaN is not equal to itself.
*/
// 0x827EFD88
inline bool IsAnyNaN(const Vector4 &v)
{
    bool equal;
    RW_MATH_VPU_IsEqualV4(equal, v.mV, v.mV);
    return !equal;
}

/**
  \brief True when every element of a is within tolerance of the same element of b.
*/
inline bool IsSimilar(const Vector4 &a, const Vector4 &b, const VecFloat &tolerance)
{
    return _asmIsSimilarV4(a.mV, b.mV, tolerance.mV);
}

/**
  \brief True when no element of v is a NaN.
*/
inline bool IsValid(const Vector4 &v)
{
    return (IsValid(v.X()) && IsValid(v.Y()) && IsValid(v.Z()) && IsValid(v.W()));
}

// 0x827EFDB0
inline bool operator==(const Vector4 &a, const Vector4 &b)
{
    return _asmIsEqualV4(a.mV, b.mV);
}

// 0x82DF0300
inline bool operator!=(const Vector4 &a, const Vector4 &b)
{
    return !_asmIsEqualV4(a.mV, b.mV);
}

// 0x83444A88
inline Vector4 Negate(const Vector4 &v)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Negate(result, v.mV);
    return Vector4(result);
}

// 0x83428D90
inline Vector4 Min(const Vector4 &v0, const Vector4 &v1)
{
    VectorIntrinsic r;
    RW_MATH_VPU_Min(r, v0.mV, v1.mV);
    return Vector4(r);
}

// 0x83428DA8
inline Vector4 Max(const Vector4 &v0, const Vector4 &v1)
{
    VectorIntrinsic r;
    RW_MATH_VPU_Max(r, v0.mV, v1.mV);
    return Vector4(r);
}

/**
  \brief v0 clamped to [v1, v2] element by element.
*/
inline Vector4 Clamp(const Vector4 &v0, const Vector4 &v1, const Vector4 &v2)
{
    VectorIntrinsic r;
    RW_MATH_VPU_Max(r, v0.mV, v1.mV);
    RW_MATH_VPU_Min(r, r, v2.mV);
    return Vector4(r);
}

// 0x83428DC0
inline Vector4 Abs(const Vector4 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Abs(ret, v.mV);
    return Vector4(ret);
}

/**
  \brief The four-element dot product, in every element of the result.
*/
// 0x82EE2F68
inline VecFloat Dot(const Vector4 &a, const Vector4 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DotV4(ret, b.mV, a.mV);
    return VecFloat(ret);
}

inline Vector4 Mult(const Vector4 &v, const VecFloat &s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, s.mV);
    return Vector4(ret);
}

inline Vector4 operator*(const Vector4 &v, const Vector4 &s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, s.mV);
    return Vector4(ret);
}

inline Vector4 operator/(const Vector4 &v, const Vector4 &s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Divide(ret, v.mV, s.mV);
    return Vector4(ret);
}

inline Vector4 Mult(const Vector4 &v, float s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_MultFloat(result, v.mV, s);
    return Vector4(result);
}

template <VectorAxis INDEX>
inline Vector4 Mult(const Vector4 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_MultAxisA1_I(result, v.mV, s.mV, INDEX);
    return Vector4(result);
}

inline Vector4 Mult(const Vector4 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Mult(result, v.mV, sVI);
    return Vector4(result);
}

inline Vector4 Divide(const Vector4 &v, const VecFloat &s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Divide(result, v.mV, s.mV);
    return Vector4(result);
}

inline Vector4 Divide(const Vector4 &v, float s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DivideFloat(ret, v.mV, s);
    return Vector4(ret);
}

template <VectorAxis INDEX>
inline Vector4 Divide(const Vector4 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_DivideAxisA1_I(result, v.mV, s.mV, INDEX);
    return Vector4(result);
}

inline Vector4 Divide(const Vector4 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Divide(result, v.mV, sVI);
    return Vector4(result);
}

// 0x82EE2F88
inline Vector4 Add(const Vector4 &a, const Vector4 &b)
{
    return Vector4(RW_MATH_VPU_Add_R(a.mV, b.mV));
}

inline Vector4 Subtract(const Vector4 &a, const Vector4 &b)
{
    return Vector4(RW_MATH_VPU_Subtract_R(a.mV, b.mV));
}

// 0x82E479D8
inline Vector4 Mult(const Vector4 &a, const Vector4 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, a.mV, b.mV);
    return Vector4(ret);
}

inline Vector4 Divide(const Vector4 &a, const Vector4 &b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Divide(ret, a.mV, b.mV);
    return Vector4(ret);
}

/**
  \brief a * b + c element by element.
*/
inline Vector4 MultAdd(const Vector4 &a, const Vector4 &b, const Vector4 &c)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_MultAdd(ret, a.mV, b.mV, c.mV);
    return Vector4(ret);
}

/**
  \brief v divided by its w element (the projection of a homogeneous point).
*/
inline Vector4 DivideByW(const Vector4 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DivideAxisA1_I(ret, v.mV, v.mV, VectorAxisW);
    return Vector4(ret);
}

/**
  \brief The length of v (0 for the zero vector).
*/
// 0x82842480
inline VecFloat Magnitude(const Vector4 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_SquareRootDotV4(ret, v.mV, v.mV);
    return VecFloat(ret);
}

// 0x82D6F550
inline VecFloat MagnitudeSquared(const Vector4 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DotV4(ret, v.mV, v.mV);
    return VecFloat(ret);
}

/**
  \brief 1 / the length of v.
*/
inline VecFloat MagnitudeRecip(const Vector4 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_ReciprocalSquareRootDotV4(ret, v.mV, v.mV);
    return VecFloat(ret);
}

/**
  \brief v scaled to about unit length (the reciprocal square root estimate only).
*/
inline Vector4 NormalizeEstimate(const Vector4 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeEstimateV4(ret, v.mV);
    return Vector4(ret);
}

/**
  \brief v scaled to unit length, with one refinement of the reciprocal square root estimate.
*/
inline Vector4 NormalizeFast(const Vector4 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeFastV4(ret, v.mV);
    return Vector4(ret);
}

/**
  \brief v scaled to unit length.
*/
// 0x82DF0328
inline Vector4 Normalize(const Vector4 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeV4(ret, v.mV);
    return Vector4(ret);
}

/**
  \brief v scaled to unit length.
  \param magnitude  Receives the length of v (0 for the zero vector).
*/
inline Vector4 Normalize(const Vector4 &v, VecFloat &magnitude)
{
    VectorIntrinsic normalized;
    RW_MATH_VPU_NormalizeWithMagnitudeV4(normalized, magnitude.mV, v.mV);
    return Vector4(normalized);
}

/**
  \brief Normalizes v into result and returns the length of v (0 for the zero vector).
*/
inline VecFloat NormalizeReturnMagnitude(const Vector4 &v, Vector4 &result)
{
    VectorIntrinsic magnitude;
    RW_MATH_VPU_NormalizeWithMagnitudeV4(result.mV, magnitude, v.mV);
    return VecFloat(magnitude);
}

/**
  \brief Normalizes v into result and returns its length; for the zero vector both are zero.
*/
inline VecFloat CheckedNormalizeReturnMagnitude(const Vector4 &v, Vector4 &result)
{
    VectorIntrinsic normalized;
    VectorIntrinsic magnitude;
    VectorIntrinsic zero = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic minMagnitude = zero;
    RW_MATH_VPU_NormalizeWithMagnitudeV4(normalized, magnitude, v.mV);
    VectorIntrinsic magnitudeSufficientMask;
    RW_MATH_VPU_IsGreater(magnitudeSufficientMask, magnitude, minMagnitude);
    result.mV = RW_MATH_VPU_Select_R(zero, normalized, magnitudeSufficientMask);
    VectorIntrinsic magResult;
    RW_MATH_VPU_And(magResult, magnitude, magnitudeSufficientMask);
    return VecFloat(magResult);
}

/**
  \brief v0 + (v1 - v0) * t.
*/
// 0x83786C88
inline Vector4 Lerp(const Vector4 &v0, const Vector4 &v1, const VecFloat &t)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Lerp(ret, v0.mV, v1.mV, t.mV);
    return Vector4(ret);
}

inline Vector4 NLerpEstimate(const Vector4 &v0, const Vector4 &v1, const VecFloat &t)
{
    VectorIntrinsic lerp;
    RW_MATH_VPU_Lerp(lerp, v0.mV, v1.mV, t.mV);
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeEstimateV4(ret, lerp);
    return Vector4(ret);
}

inline Vector4 NLerpFast(const Vector4 &v0, const Vector4 &v1, const VecFloat &t)
{
    VectorIntrinsic lerp;
    RW_MATH_VPU_Lerp(lerp, v0.mV, v1.mV, t.mV);
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeFastV4(ret, lerp);
    return Vector4(ret);
}

/**
  \brief The linear interpolation of v0 and v1 by t, normalized.
*/
inline Vector4 NLerp(const Vector4 &v0, const Vector4 &v1, const VecFloat &t)
{
    VectorIntrinsic lerp;
    RW_MATH_VPU_Lerp(lerp, v0.mV, v1.mV, t.mV);
    VectorIntrinsic ret;
    RW_MATH_VPU_NormalizeV4(ret, lerp);
    return Vector4(ret);
}

/**
  \brief Sets the x, y and z elements of v; w is kept.
*/
inline void SetXYZ(Vector4 &v, const VecFloat &x, const VecFloat &y, const VecFloat &z)
{
    VectorIntrinsic result;
    RW_MATH_VPU_CreateVectorAxisA4_I(result, x.mV, VectorAxisX, y.mV, VectorAxisY, z.mV, VectorAxisZ, v.mV, VectorAxisW);
    v = Vector4(result);
}

template <VectorAxis INDEX0, VectorAxis INDEX1, VectorAxis INDEX2>
inline void SetXYZ(Vector4 &v, VecFloatRef<INDEX0> x, VecFloatRef<INDEX1> y, VecFloatRef<INDEX2> z)
{
    VectorIntrinsic result;
    RW_MATH_VPU_CreateVectorAxisA4_I(result, x.mV, INDEX0, y.mV, INDEX1, z.mV, INDEX2, v.mV, VectorAxisW);
    v = Vector4(result);
}

inline void SetXYZ(Vector4 &v, const VecFloatRefIndex &x, const VecFloatRefIndex &y, const VecFloatRefIndex &z)
{
    VectorIntrinsic result = v.mV;
    RW_MATH_VPU_SwizzleStore_I_V(result, result, VectorAxisX, x.mV, x.mIndex);
    RW_MATH_VPU_SwizzleStore_I_V(result, result, VectorAxisY, y.mV, y.mIndex);
    RW_MATH_VPU_SwizzleStore_I_V(result, result, VectorAxisZ, z.mV, z.mIndex);
    v = Vector4(result);
}

/**
  \brief v seen as a Vector3 (the same register; w is ignored by the Vector3 operations).
*/
// 0x82A19988
inline const Vector3 &GetXYZ(const Vector4 &v)
{
    return *reinterpret_cast<const Vector3 *>(&v);
}

inline Vector2 GetXY(const Vector4 &v)
{
    return Vector2(v.mV);
}

/**
  \brief The length of the x, y, z part of v.
*/
inline VecFloat MagnitudeXYZ(const Vector4 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_SquareRootDotV3(ret, v.mV, v.mV);
    return VecFloat(ret);
}

inline VecFloat MagnitudeSquaredXYZ(const Vector4 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DotV3(ret, v.mV, v.mV);
    return VecFloat(ret);
}

inline VecFloat MagnitudeRecipXYZ(const Vector4 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_ReciprocalSquareRootDotV3(ret, v.mV, v.mV);
    return VecFloat(ret);
}

inline VecFloat DotXYZ(const Vector4 &v0, const Vector4 &v1)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DotV3(ret, v0.mV, v1.mV);
    return VecFloat(ret);
}

/**
  \brief The cross product of the x, y, z parts of v0 and v1.
*/
// 0x82EE2FA8
inline Vector4 CrossXYZ(const Vector4 &v0, const Vector4 &v1)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_CrossV3(ret, v0.mV, v1.mV);
    return Vector4(ret);
}

// VecFloat

// 0x82DF0388
inline Vector4 &operator*=(Vector4 &v, const VecFloat &a)
{
    RW_MATH_VPU_Mult(v.mV, v.mV, a.mV);
    return v;
}

inline Vector4 &operator/=(Vector4 &v, const VecFloat &a)
{
    RW_MATH_VPU_Divide(v.mV, v.mV, a.mV);
    return v;
}

inline Vector4 &operator+=(Vector4 &v, const VecFloat &a)
{
    v.mV = RW_MATH_VPU_Add_R(v.mV, a.mV);
    return v;
}

inline Vector4 &operator-=(Vector4 &v, const VecFloat &a)
{
    v.mV = RW_MATH_VPU_Subtract_R(v.mV, a.mV);
    return v;
}

// 0x82DF03A8
inline Vector4 operator*(const Vector4 &v, const VecFloat &s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, v.mV, s.mV);
    return Vector4(ret);
}

// 0x82E8C6D8
inline Vector4 operator*(const VecFloat &s, const Vector4 &v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, s.mV, v.mV);
    return Vector4(ret);
}

inline Vector4 operator/(const Vector4 &v, const VecFloat &s)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Divide(ret, v.mV, s.mV);
    return Vector4(ret);
}

inline Vector4 operator+(const Vector4 &v, const VecFloat &s)
{
    return Vector4(RW_MATH_VPU_Add_R(v.mV, s.mV));
}

inline Vector4 operator-(const Vector4 &v, const VecFloat &s)
{
    return Vector4(RW_MATH_VPU_Subtract_R(v.mV, s.mV));
}

inline Vector4 operator+(const VecFloat &s, const Vector4 &v)
{
    return Vector4(RW_MATH_VPU_Add_R(v.mV, s.mV));
}

inline Vector4 operator-(const VecFloat &s, const Vector4 &v)
{
    return Vector4(RW_MATH_VPU_Subtract_R(s.mV, v.mV));
}

// float

/**
  \brief v * a, the float splatted through memory.
*/
// 0x82DF03C8
inline Vector4 &operator*=(Vector4 &v, float a)
{
    RW_MATH_VPU_MultFloat(v.mV, v.mV, a);
    return v;
}

/**
  \brief v * (1 / a): the reciprocal is taken in the FPU, then splatted through memory.
*/
// 0x82F4B4A0
inline Vector4 &operator/=(Vector4 &v, float a)
{
    RW_MATH_VPU_DivideFloat(v.mV, v.mV, a);
    return v;
}

// 0x827EFDD0
inline Vector4 operator*(const Vector4 &v, float s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_MultFloat(result, v.mV, s);
    return Vector4(result);
}

// 0x82DF0410
inline Vector4 operator*(float s, const Vector4 &v)
{
    VectorIntrinsic result;
    RW_MATH_VPU_MultFloat(result, v.mV, s);
    return Vector4(result);
}

// 0x83444AA0
inline Vector4 operator/(const Vector4 &v, float s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_DivideFloat(result, v.mV, s);
    return Vector4(result);
}

inline Vector4 operator+(const Vector4 &v, float s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_CreateVectorV1(sVI, s);
    return Vector4(RW_MATH_VPU_Add_R(v.mV, sVI));
}

inline Vector4 operator-(const Vector4 &v, float s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_CreateVectorV1(sVI, s);
    return Vector4(RW_MATH_VPU_Subtract_R(v.mV, sVI));
}

inline Vector4 operator+(float s, const Vector4 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_CreateVectorV1(sVI, s);
    return Vector4(RW_MATH_VPU_Add_R(v.mV, sVI));
}

inline Vector4 operator-(float s, const Vector4 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_CreateVectorV1(sVI, s);
    return Vector4(RW_MATH_VPU_Subtract_R(sVI, v.mV));
}

// VecFloatRef

// 0x82DF3FD0: operator*=<VectorAxisX>
// 0x82DF3FF8: operator*=<VectorAxisY>
// 0x82DF4020: operator*=<VectorAxisZ>
template <VectorAxis INDEX>
inline Vector4 &operator*=(Vector4 &v, VecFloatRef<INDEX> a)
{
    RW_MATH_VPU_MultAxisA1_I(v.mV, v.mV, a.mV, INDEX);
    return v;
}

template <VectorAxis INDEX>
inline Vector4 &operator/=(Vector4 &v, VecFloatRef<INDEX> a)
{
    RW_MATH_VPU_DivideAxisA1_I(v.mV, v.mV, a.mV, INDEX);
    return v;
}

template <VectorAxis INDEX>
inline Vector4 &operator+=(Vector4 &v, VecFloatRef<INDEX> a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat_I(aVI, a.mV, INDEX);
    v.mV = RW_MATH_VPU_Add_R(v.mV, aVI);
    return v;
}

template <VectorAxis INDEX>
inline Vector4 &operator-=(Vector4 &v, VecFloatRef<INDEX> a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat_I(aVI, a.mV, INDEX);
    v.mV = RW_MATH_VPU_Subtract_R(v.mV, aVI);
    return v;
}

// 0x837ADC28: operator*<VectorAxisX>
// 0x837ADC48: operator*<VectorAxisY>
// 0x837ADC68: operator*<VectorAxisZ>
// 0x82EEE6E8: operator*<VectorAxisW>
template <VectorAxis INDEX>
inline Vector4 operator*(const Vector4 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_MultAxisA1_I(result, v.mV, s.mV, INDEX);
    return Vector4(result);
}

// 0x8341C5B0: operator*<VectorAxisX>
// 0x8341C5D0: operator*<VectorAxisY>
// 0x8341C5F0: operator*<VectorAxisZ>
// 0x8341C610: operator*<VectorAxisW>
template <VectorAxis INDEX>
inline Vector4 operator*(VecFloatRef<INDEX> s, const Vector4 &v)
{
    VectorIntrinsic result;
    RW_MATH_VPU_MultAxisA1_I(result, v.mV, s.mV, INDEX);
    return Vector4(result);
}

template <VectorAxis INDEX>
inline Vector4 operator/(const Vector4 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic result;
    RW_MATH_VPU_DivideAxisA1_I(result, v.mV, s.mV, INDEX);
    return Vector4(result);
}

template <VectorAxis INDEX>
inline Vector4 operator+(const Vector4 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    VectorIntrinsic ret = RW_MATH_VPU_Add_R(v.mV, sVI);
    return Vector4(ret);
}

// 0x8341C590: operator-<VectorAxisX>
// 0x8341C530: operator-<VectorAxisY>
// 0x8341C570: operator-<VectorAxisZ>
// 0x8341C630: operator-<VectorAxisW>
template <VectorAxis INDEX>
inline Vector4 operator-(const Vector4 &v, VecFloatRef<INDEX> s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    VectorIntrinsic ret = RW_MATH_VPU_Subtract_R(v.mV, sVI);
    return Vector4(ret);
}

template <VectorAxis INDEX>
inline Vector4 operator+(VecFloatRef<INDEX> s, const Vector4 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    VectorIntrinsic ret = RW_MATH_VPU_Add_R(v.mV, sVI);
    return Vector4(ret);
}

// 0x8341C550: operator-<VectorAxisX>
template <VectorAxis INDEX>
inline Vector4 operator-(VecFloatRef<INDEX> s, const Vector4 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat_I(sVI, s.mV, INDEX);
    VectorIntrinsic ret = RW_MATH_VPU_Subtract_R(sVI, v.mV);
    return Vector4(ret);
}

// VecFloatRefIndex

inline Vector4 &operator*=(Vector4 &v, const VecFloatRefIndex &a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat(aVI, a.mV, a.mIndex);
    RW_MATH_VPU_Mult(v.mV, v.mV, aVI);
    return v;
}

inline Vector4 &operator/=(Vector4 &v, const VecFloatRefIndex &a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat(aVI, a.mV, a.mIndex);
    RW_MATH_VPU_Divide(v.mV, v.mV, aVI);
    return v;
}

inline Vector4 &operator+=(Vector4 &v, const VecFloatRefIndex &a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat(aVI, a.mV, a.mIndex);
    v.mV = RW_MATH_VPU_Add_R(v.mV, aVI);
    return v;
}

inline Vector4 &operator-=(Vector4 &v, const VecFloatRefIndex &a)
{
    VectorIntrinsic aVI;
    RW_MATH_VPU_Splat(aVI, a.mV, a.mIndex);
    v.mV = RW_MATH_VPU_Subtract_R(v.mV, aVI);
    return v;
}

inline Vector4 operator*(const Vector4 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Mult(result, v.mV, sVI);
    return Vector4(result);
}

inline Vector4 operator*(const VecFloatRefIndex &s, const Vector4 &v)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Mult(result, sVI, v.mV);
    return Vector4(result);
}

inline Vector4 operator/(const Vector4 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic result;
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    RW_MATH_VPU_Divide(result, v.mV, sVI);
    return Vector4(result);
}

inline Vector4 operator+(const Vector4 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    VectorIntrinsic ret = RW_MATH_VPU_Add_R(v.mV, sVI);
    return Vector4(ret);
}

inline Vector4 operator-(const Vector4 &v, const VecFloatRefIndex &s)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    VectorIntrinsic ret = RW_MATH_VPU_Subtract_R(v.mV, sVI);
    return Vector4(ret);
}

inline Vector4 operator+(const VecFloatRefIndex &s, const Vector4 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    VectorIntrinsic ret = RW_MATH_VPU_Add_R(v.mV, sVI);
    return Vector4(ret);
}

inline Vector4 operator-(const VecFloatRefIndex &s, const Vector4 &v)
{
    VectorIntrinsic sVI;
    RW_MATH_VPU_Splat(sVI, s.mV, s.mIndex);
    VectorIntrinsic ret = RW_MATH_VPU_Subtract_R(sVI, v.mV);
    return Vector4(ret);
}

// Vector operations

// 0x82EE2FE0
inline Vector4 operator-(const Vector4 &v)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Negate(result, v.mV);
    return Vector4(result);
}

// 0x82DF0458
inline Vector4 &operator+=(Vector4 &v, const Vector4 &b)
{
    v.mV = RW_MATH_VPU_Add_R(v.mV, b.mV);
    return v;
}

// 0x82F4B4F0
inline Vector4 &operator-=(Vector4 &v, const Vector4 &b)
{
    v.mV = RW_MATH_VPU_Subtract_R(v.mV, b.mV);
    return v;
}

inline Vector4 &operator*=(Vector4 &v, const Vector4 &b)
{
    RW_MATH_VPU_Mult(v.mV, v.mV, b.mV);
    return v;
}

inline Vector4 &operator/=(Vector4 &v, const Vector4 &b)
{
    RW_MATH_VPU_Divide(v.mV, v.mV, b.mV);
    return v;
}

// 0x828424F0
inline Vector4 operator-(const Vector4 &a, const Vector4 &b)
{
    return Vector4(RW_MATH_VPU_Subtract_R(a.mV, b.mV));
}

// 0x82A19AC0
inline Vector4 operator+(const Vector4 &a, const Vector4 &b)
{
    return Vector4(RW_MATH_VPU_Add_R(a.mV, b.mV));
}

/**
  \brief The mask of the elements where a < b, as not (a >= b): also set where an element is a
         NaN (as the scalar CompLessThan).
*/
// 0x8341A2D8
inline Mask4 CompLessThan(const Vector4 &a, const Vector4 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreaterEqual(result, a.mV, b.mV);
    RW_MATH_VPU_Not(result, result);
    return Mask4(result);
}

// 0x83428DD8
inline Mask4 CompGreaterThan(const Vector4 &a, const Vector4 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreater(result, a.mV, b.mV);
    return Mask4(result);
}

/**
  \brief The mask of the elements where a <= b, as not (a > b) like CompLessThan.
*/
inline Mask4 CompLessEqual(const Vector4 &a, const Vector4 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreater(result, a.mV, b.mV);
    RW_MATH_VPU_Not(result, result);
    return Mask4(result);
}

// 0x82EE3000
inline Mask4 CompGreaterEqual(const Vector4 &a, const Vector4 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsGreaterEqual(result, a.mV, b.mV);
    return Mask4(result);
}

inline Mask4 CompEqual(const Vector4 &a, const Vector4 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsEqual(result, a.mV, b.mV);
    return Mask4(result);
}

inline Mask4 CompNotEqual(const Vector4 &a, const Vector4 &b)
{
    VectorIntrinsic result;
    RW_MATH_VPU_IsEqual(result, a.mV, b.mV);
    RW_MATH_VPU_Not(result, result);
    return Mask4(result);
}

/**
  \brief trueValue where the mask is set, falseValue elsewhere.
*/
// 0x83428DF0
inline Vector4 Select(const MaskScalar &mask, const Vector4 &trueValue, const Vector4 &falseValue)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Select(result, falseValue.mV, trueValue.mV, mask.mV);
    return Vector4(result);
}

// 0x82EE3020
inline Vector4 Select(const Mask4 &mask, const Vector4 &trueValue, const Vector4 &falseValue)
{
    VectorIntrinsic result;
    RW_MATH_VPU_Select(result, falseValue.mV, trueValue.mV, mask.mV);
    return Vector4(result);
}

// The output parameter versions.

inline void Negate(const Vector4 &v, Vector4 &result)
{
    result = Negate(v);
}

inline void Mult(const Vector4 &v, const VecFloat &s, Vector4 &result)
{
    result = Mult(v, s);
}

template <VectorAxis INDEX>
inline void Mult(const Vector4 &v, VecFloatRef<INDEX> s, Vector4 &result)
{
    result = Mult(v, s);
}

inline void Mult(const Vector4 &v, const VecFloatRefIndex &s, Vector4 &result)
{
    result = Mult(v, s);
}

inline void Divide(const Vector4 &v, const VecFloat &s, Vector4 &result)
{
    result = Divide(v, s);
}

inline void Add(const Vector4 &a, const Vector4 &b, Vector4 &result)
{
    result = Add(a, b);
}

inline void Subtract(const Vector4 &a, const Vector4 &b, Vector4 &result)
{
    result = Subtract(a, b);
}

// 0x82E479F8
inline void Mult(const Vector4 &a, const Vector4 &b, Vector4 &result)
{
    result = Mult(a, b);
}

inline void DotXYZ(const Vector4 &v0, const Vector4 &v1, VecFloat &result)
{
    result = Dot(GetXYZ(v0), GetXYZ(v1));
}

inline void CrossXYZ(const Vector4 &v0, const Vector4 &v1, Vector4 &result)
{
    result = CrossXYZ(v0, v1);
}

// 0x82DF0478
inline void Normalize(const Vector4 &v, Vector4 &result)
{
    result = Normalize(v);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_VECTOR4_OPERATION_INLINE_H
