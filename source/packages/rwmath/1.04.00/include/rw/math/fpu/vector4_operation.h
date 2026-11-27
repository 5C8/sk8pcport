// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Operations on the FPU Vector4Template (rw::math::fpu): element-wise arithmetic operators,
/// comparison, length and normalization, dot products, interpolation, the x, y, z part, element-wise
/// minimum/maximum/clamp/absolute value and the forms that write their result to a reference.
///
/// Written as the reference (RenderWare math 1.02 fpu/vector4_operation.h). The PDB lines of this
/// version are the reference's plus 3 up to operator+ (vector, vector) and plus 36 at GetXYZ: as in
/// the vpu files, this version has more functions in between; Divide(vector, vector) is written
/// here. Only operator* (scalar, vector), operator+ (vector, vector) and GetXYZ have copies in the
/// binary, all for float. Left out: the mask comparisons and Select (CompLessEqual.., no fpu
/// Mask4Template/MaskScalarTemplate in this version's tree), and NormalizeReturnMagnitude,
/// IsValid, IsAnyNaN (their scalar helpers InvSqrt, IsValid and IsNaN are not in
/// rw/math/fpu/scalar.h).

#ifndef RW_MATH_FPU_VECTOR4_OPERATION_H
#define RW_MATH_FPU_VECTOR4_OPERATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/constants.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/fpu/trig.h"
#include "rw/math/fpu/vector3.h"
#include "rw/math/fpu/vector4.h"

namespace rw {
namespace math {
namespace fpu {

/**
  \brief Adds, subtracts, multiplies or divides every element of vec by scalar, in place.
*/
template <class T>
Vector4Template<T> &operator+=(Vector4Template<T> &vec, const T &scalar)
{
    vec.Set(vec.x + scalar, vec.y + scalar, vec.z + scalar, vec.w + scalar);
    return vec;
}

template <class T>
Vector4Template<T> &operator-=(Vector4Template<T> &vec, const T &scalar)
{
    vec.Set(vec.x - scalar, vec.y - scalar, vec.z - scalar, vec.w - scalar);
    return vec;
}

template <class T>
Vector4Template<T> &operator*=(Vector4Template<T> &vec, const T &scalar)
{
    vec.Set(vec.x * scalar, vec.y * scalar, vec.z * scalar, vec.w * scalar);
    return vec;
}

template <class T>
Vector4Template<T> &operator/=(Vector4Template<T> &vec, const T &scalar)
{
    T scalarInv = static_cast<T>(1.) / scalar;
    vec.Set(vec.x * scalarInv, vec.y * scalarInv, vec.z * scalarInv, vec.w * scalarInv);
    return vec;
}

/**
  \brief Adds, subtracts, multiplies or divides a by b element by element, in place.
*/
template <class T>
Vector4Template<T> &operator+=(Vector4Template<T> &a, const Vector4Template<T> &b)
{
    a.Set(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
    return a;
}

template <class T>
Vector4Template<T> &operator-=(Vector4Template<T> &a, const Vector4Template<T> &b)
{
    a.Set(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
    return a;
}

template <class T>
Vector4Template<T> &operator*=(Vector4Template<T> &a, const Vector4Template<T> &b)
{
    a.Set(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w);
    return a;
}

template <class T>
Vector4Template<T> &operator/=(Vector4Template<T> &a, const Vector4Template<T> &b)
{
    a.Set(a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w);
    return a;
}

/**
  \brief The negated vector.
*/
template <class T>
Vector4Template<T> operator-(const Vector4Template<T> &vec)
{
    Vector4Template<T> r(-vec.x, -vec.y, -vec.z, -vec.w);
    return r;
}

/**
  \brief The element-wise product or quotient of a and b.
*/
template <class T>
Vector4Template<T> operator*(const Vector4Template<T> a, const Vector4Template<T> &b)
{
    Vector4Template<T> r(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w);
    return r;
}

template <class T>
Vector4Template<T> operator/(const Vector4Template<T> a, const Vector4Template<T> &b)
{
    Vector4Template<T> r(a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w);
    return r;
}

/**
  \brief vec scaled by scalar.
*/
template <class T>
Vector4Template<T> operator*(const Vector4Template<T> &vec, const T &scalar)
{
    Vector4Template<T> r(vec.x * scalar, vec.y * scalar, vec.z * scalar, vec.w * scalar);
    return r;
}

// 0x8345A958: operator*<float>
template <class T>
Vector4Template<T> operator*(const T &scalar, const Vector4Template<T> &vec)
{
    Vector4Template<T> r(vec.x * scalar, vec.y * scalar, vec.z * scalar, vec.w * scalar);
    return r;
}

/**
  \brief vec scaled by the reciprocal of scalar.
*/
template <class T>
Vector4Template<T> operator/(const Vector4Template<T> &vec, const T &scalar)
{
    T scalarInv = static_cast<T>(1.) / scalar;
    Vector4Template<T> r(vec.x * scalarInv, vec.y * scalarInv, vec.z * scalarInv, vec.w * scalarInv);
    return r;
}

/**
  \brief The element-wise sum of a and b.
*/
// 0x8345A8C8: operator+<float>
template <class T>
Vector4Template<T> operator+(const Vector4Template<T> &a, const Vector4Template<T> &b)
{
    Vector4Template<T> r(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
    return r;
}

/**
  \brief A vector plus or minus a scalar added to or subtracted from every element.
*/
template <class T>
Vector4Template<T> operator+(const Vector4Template<T> &a, const T &s)
{
    Vector4Template<T> r(a.x + s, a.y + s, a.z + s, a.w + s);
    return r;
}

template <class T>
Vector4Template<T> operator+(const T &s, const Vector4Template<T> &a)
{
    Vector4Template<T> r(a.x + s, a.y + s, a.z + s, a.w + s);
    return r;
}

template <class T>
Vector4Template<T> operator-(const Vector4Template<T> &a, const Vector4Template<T> &b)
{
    Vector4Template<T> r(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
    return r;
}

template <class T>
Vector4Template<T> operator-(const Vector4Template<T> &a, const T &s)
{
    Vector4Template<T> r(a.x - s, a.y - s, a.z - s, a.w - s);
    return r;
}

template <class T>
Vector4Template<T> operator-(const T &s, const Vector4Template<T> &a)
{
    Vector4Template<T> r(s - a.x, s - a.y, s - a.z, s - a.w);
    return r;
}

/**
  \brief Exact element-wise equality and inequality.
*/
template <class T>
bool operator==(const Vector4Template<T> &a, const Vector4Template<T> &b)
{
    return (a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w);
}

template <class T>
bool operator!=(const Vector4Template<T> &a, const Vector4Template<T> &b)
{
    return (a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w);
}

/**
  \brief Whether every element of a is within epsilon of that of b.
*/
template <class T>
bool IsSimilar(const Vector4Template<T> &a, const Vector4Template<T> &b, T epsilon = SMALL_FLOAT)
{
    return (Abs(a.x - b.x) <= epsilon &&
            Abs(a.y - b.y) <= epsilon &&
            Abs(a.z - b.z) <= epsilon &&
            Abs(a.w - b.w) <= epsilon);
}

/**
  \brief The length of vec, its square and its reciprocal.
*/
template <class T>
T Magnitude(const Vector4Template<T> &vec)
{
    return Sqrt(vec.x * vec.x + vec.y * vec.y + vec.z * vec.z + vec.w * vec.w);
}

template <class T>
T MagnitudeSquared(const Vector4Template<T> &vec)
{
    return vec.x * vec.x + vec.y * vec.y + vec.z * vec.z + vec.w * vec.w;
}

template <class T>
T MagnitudeRecip(const Vector4Template<T> &vec)
{
    return static_cast<T>(1.0f) / Sqrt(vec.x * vec.x + vec.y * vec.y + vec.z * vec.z + vec.w * vec.w);
}

/**
  \brief The four-element dot product of a and b.
*/
template <class T>
T Dot(const Vector4Template<T> &a, const Vector4Template<T> &b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

/**
  \brief Function forms of the operators: -vec, vec * scalar, vec / scalar, a + b, a - b.
*/
template <class T>
Vector4Template<T> Negate(const Vector4Template<T> &vec)
{
    Vector4Template<T> r(-vec.x, -vec.y, -vec.z, -vec.w);
    return r;
}

template <class T>
Vector4Template<T> Mult(const Vector4Template<T> &vec, T scalar)
{
    Vector4Template<T> r(vec.x * scalar, vec.y * scalar, vec.z * scalar, vec.w * scalar);
    return r;
}

template <class T>
Vector4Template<T> Divide(const Vector4Template<T> &vec, T scalar)
{
    T scalarInv = static_cast<T>(1.) / scalar;
    Vector4Template<T> r(vec.x * scalarInv, vec.y * scalarInv, vec.z * scalarInv, vec.w * scalarInv);
    return r;
}

template <class T>
Vector4Template<T> Add(const Vector4Template<T> &a, const Vector4Template<T> &b)
{
    Vector4Template<T> r(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
    return r;
}

template <class T>
Vector4Template<T> Subtract(const Vector4Template<T> &a, const Vector4Template<T> &b)
{
    Vector4Template<T> r(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
    return r;
}

/**
  \brief vec scaled to unit length (the three forms are the same in the FPU library).
*/
template <class T>
Vector4Template<T> NormalizeFast(const Vector4Template<T> &vec)
{
    Vector4Template<T> r(Mult(vec, MagnitudeRecip(vec)));
    return r;
}

template <class T>
Vector4Template<T> NormalizeEstimate(const Vector4Template<T> &vec)
{
    Vector4Template<T> r(Mult(vec, MagnitudeRecip(vec)));
    return r;
}

template <class T>
Vector4Template<T> Normalize(const Vector4Template<T> &vec)
{
    Vector4Template<T> r(Mult(vec, MagnitudeRecip(vec)));
    return r;
}

/**
  \brief The element-wise product or quotient of a and b.
*/
template <class T>
Vector4Template<T> Mult(const Vector4Template<T> &a, const Vector4Template<T> &b)
{
    Vector4Template<T> r(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w);
    return r;
}

template <class T>
Vector4Template<T> Divide(const Vector4Template<T> &a, const Vector4Template<T> &b)
{
    Vector4Template<T> r(a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w);
    return r;
}

/**
  \brief The homogeneous vector divided by its w (w becomes 1).
*/
template <class T>
Vector4Template<T> DivideByW(const Vector4Template<T> &v)
{
    T factor = static_cast<T>(1.) / v.w;
    Vector4Template<T> ret;
    ret.Set(v.x * factor, v.y * factor, v.z * factor, v.w * factor);
    return ret;
}

/**
  \brief Linear interpolation from v0 (t = 0) to v1 (t = 1).
*/
template <class T>
Vector4Template<T> Lerp(const Vector4Template<T> &v0, const Vector4Template<T> &v1, T t)
{
    Vector4Template<T> r(Subtract(v1, v0));
    r = Mult(r, t);
    return Add(v0, r);
}

/**
  \brief Linear interpolation, normalized.
*/
template <class T>
Vector4Template<T> NLerpEstimate(const Vector4Template<T> &v0, const Vector4Template<T> &v1, T t)
{
    return NormalizeEstimate(Lerp(v0, v1, t));
}

template <class T>
Vector4Template<T> NLerpFast(const Vector4Template<T> &v0, const Vector4Template<T> &v1, T t)
{
    return NormalizeFast(Lerp(v0, v1, t));
}

template <class T>
Vector4Template<T> NLerp(const Vector4Template<T> &v0, const Vector4Template<T> &v1, T t)
{
    return Normalize(Lerp(v0, v1, t));
}

/**
  \brief Spherical interpolation between two unit vectors; vectors closer than
         VECTOR_MIN_SLERP_ANGLE are interpolated linearly (and normalized) instead.
*/
template <class T>
Vector4Template<T> SLerp(const Vector4Template<T> &v0, const Vector4Template<T> &v1, T t)
{
    T dp = Dot(v0, v1);

    if (dp > Cos(VECTOR_MIN_SLERP_ANGLE))
    {
        return NLerp(v0, v1, t);
    }

    T theta = ACos(dp);
    Vector4Template<T> a, b;
    a = Mult(v0, Sin((static_cast<T>(1.0f) - t) * theta) / Sin(theta));
    b = Mult(v1, Sin(t * theta) / Sin(theta));
    return Add(a, b);
}

/**
  \brief Sets x, y, z of v, keeping w.
*/
template <class T>
void SetXYZ(Vector4Template<T> &v, T x, T y, T z)
{
    v.x = x;
    v.y = y;
    v.z = z;
}

/**
  \brief The x, y, z of v seen as a Vector3Template (no copy: a bare return in the binary).
*/
// 0x82882ED0: GetXYZ<float>
template <class T>
const Vector3Template<T> &GetXYZ(const Vector4Template<T> &v)
{
    return reinterpret_cast<const Vector3Template<T> &>(v);
}

/**
  \brief The length, squared length and reciprocal length of the x, y, z part.
*/
template <class T>
T MagnitudeXYZ(const Vector4Template<T> &v)
{
    return Sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

template <class T>
T MagnitudeSquaredXYZ(const Vector4Template<T> &v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

template <class T>
T MagnitudeRecipXYZ(const Vector4Template<T> &v)
{
    return static_cast<T>(1.0f) / Sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

/**
  \brief The dot product of the x, y, z parts.
*/
template <class T>
T DotXYZ(const Vector4Template<T> &v0, const Vector4Template<T> &v1)
{
    return v0.x * v1.x + v0.y * v1.y + v0.z * v1.z;
}

/**
  \brief The cross product of the x, y, z parts, w = 0.
*/
template <class T>
Vector4Template<T> CrossXYZ(const Vector4Template<T> &v0, const Vector4Template<T> &v1)
{
    Vector4Template<T> r;
    r.x = v0.y * v1.z - v1.y * v0.z;
    r.y = v0.z * v1.x - v0.x * v1.z;
    r.z = v0.x * v1.y - v0.y * v1.x;
    r.w = static_cast<T>(0.0f);
    return r;
}

/**
  \brief Whether every element of v is within tolerance of zero.
*/
template <class T>
bool IsZero(const Vector4Template<T> &v, T tolerance = EPSILON)
{
    return (IsZero(v.x, tolerance) && IsZero(v.y, tolerance) && IsZero(v.z, tolerance) && IsZero(v.w, tolerance));
}

/**
  \brief Element-wise minimum, maximum, clamp and absolute value.
*/
template <class T>
Vector4Template<T> Min(const Vector4Template<T> &v0, const Vector4Template<T> &v1)
{
    return Vector4Template<T>(Min(v0.x, v1.x), Min(v0.y, v1.y), Min(v0.z, v1.z), Min(v0.w, v1.w));
}

template <class T>
Vector4Template<T> Max(const Vector4Template<T> &v0, const Vector4Template<T> &v1)
{
    return Vector4Template<T>(Max(v0.x, v1.x), Max(v0.y, v1.y), Max(v0.z, v1.z), Max(v0.w, v1.w));
}

template <class T>
Vector4Template<T> Clamp(const Vector4Template<T> &vecToClamp, const Vector4Template<T> &minVecValue, const Vector4Template<T> &maxVecValue)
{
    Vector4Template<T> retVec(Clamp(vecToClamp.x, minVecValue.x, maxVecValue.x),
                              Clamp(vecToClamp.y, minVecValue.y, maxVecValue.y),
                              Clamp(vecToClamp.z, minVecValue.z, maxVecValue.z),
                              Clamp(vecToClamp.w, minVecValue.w, maxVecValue.w));
    return retVec;
}

template <class T>
Vector4Template<T> Abs(const Vector4Template<T> &v)
{
    return Vector4Template<T>(Abs(v.x), Abs(v.y), Abs(v.z), Abs(v.w));
}

/**
  \brief The function forms that store their result to r.
*/
template <class T>
void Negate(const Vector4Template<T> &vec, Vector4Template<T> &r)
{
    r.Set(-vec.x, -vec.y, -vec.z, -vec.w);
}

template <class T>
void Mult(const Vector4Template<T> &vec, T scalar, Vector4Template<T> &r)
{
    r.Set(vec.x * scalar, vec.y * scalar, vec.z * scalar, vec.w * scalar);
}

template <class T>
void Divide(const Vector4Template<T> &vec, T scalar, Vector4Template<T> &r)
{
    T scalarInv = static_cast<T>(1.) / scalar;
    r.Set(vec.x * scalarInv, vec.y * scalarInv, vec.z * scalarInv, vec.w * scalarInv);
}

template <class T>
void Add(const Vector4Template<T> &a, const Vector4Template<T> &b, Vector4Template<T> &r)
{
    r.Set(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}

template <class T>
void Subtract(const Vector4Template<T> &a, const Vector4Template<T> &b, Vector4Template<T> &r)
{
    r.Set(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
}

template <class T>
void Normalize(const Vector4Template<T> &vec, Vector4Template<T> &r)
{
    Mult(vec, MagnitudeRecip(vec), r);
}

template <class T>
void Mult(const Vector4Template<T> &a, const Vector4Template<T> &b, Vector4Template<T> &r)
{
    r.Set(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w);
}

template <class T>
void Lerp(const Vector4Template<T> &v0, const Vector4Template<T> &v1, T t, Vector4Template<T> &r)
{
    Subtract(v1, v0, r);
    Mult(r, t, r);
    Add(v0, r, r);
}

template <class T>
void NLerp(const Vector4Template<T> &v0, const Vector4Template<T> &v1, T t, Vector4Template<T> &r)
{
    Subtract(v1, v0, r);
    Mult(r, t, r);
    Add(v0, r, r);
    Normalize(r, r);
}

template <class T>
void SLerp(const Vector4Template<T> &v0, const Vector4Template<T> &v1, T t, Vector4Template<T> &r)
{
    T dp = Dot(v0, v1);

    if (dp > Cos(VECTOR_MIN_SLERP_ANGLE))
    {
        NLerp(v0, v1, t, r);
    }
    else
    {
        T theta = ACos(dp);
        Vector4Template<T> a, b;

        Mult(v0, Sin((static_cast<T>(1.0f) - t) * theta) / Sin(theta), a);
        Mult(v1, Sin(t * theta) / Sin(theta), b);
        Add(a, b, r);
    }
}

template <class T>
void CrossXYZ(const Vector4Template<T> &v0, const Vector4Template<T> &v1, Vector4Template<T> &r)
{
    r = Vector4Template<T>(
            v0.y * v1.z - v1.y * v0.z,
            v0.z * v1.x - v0.x * v1.z,
            v0.x * v1.y - v0.y * v1.x,
            static_cast<T>(0.0f)
        );
}

} // namespace fpu
} // namespace math
} // namespace rw

#endif // RW_MATH_FPU_VECTOR4_OPERATION_H
