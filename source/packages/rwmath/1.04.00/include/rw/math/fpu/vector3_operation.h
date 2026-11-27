// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Operations on the FPU Vector3Template (rw::math::fpu): element-wise arithmetic operators,
/// comparison, length and normalization, dot and cross products, interpolation, element-wise
/// minimum/maximum/clamp/absolute value and the forms that write their result to a reference.
///
/// Written as the reference (RenderWare math 1.02 fpu/vector3_operation.h; the PDB lines of this
/// version are the reference's plus 3). Only operator+= (vector), operator* (vector, scalar) and
/// operator+ (vector, vector) have copies in the binary, all for float. Left out: the mask
/// comparisons and Select (CompLessEqual.., no fpu Mask3Template/MaskScalarTemplate in this
/// version's tree or PDB), and NormalizeReturnMagnitude, IsValid, IsAnyNaN (their scalar
/// helpers InvSqrt, IsValid and IsNaN are not in rw/math/fpu/scalar.h).

#ifndef RW_MATH_FPU_VECTOR3_OPERATION_H
#define RW_MATH_FPU_VECTOR3_OPERATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/constants.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/fpu/trig.h"
#include "rw/math/fpu/vector3.h"

namespace rw {
namespace math {
namespace fpu {

/**
  \brief Adds, subtracts, multiplies or divides every element of vec by scalar, in place.
*/
template <class T>
Vector3Template<T> &operator+=(Vector3Template<T> &vec, const T &scalar)
{
    vec.Set(vec.x + scalar, vec.y + scalar, vec.z + scalar);
    return vec;
}

template <class T>
Vector3Template<T> &operator-=(Vector3Template<T> &vec, const T &scalar)
{
    vec.Set(vec.x - scalar, vec.y - scalar, vec.z - scalar);
    return vec;
}

template <class T>
Vector3Template<T> &operator*=(Vector3Template<T> &vec, const T &scalar)
{
    vec.Set(vec.x * scalar, vec.y * scalar, vec.z * scalar);
    return vec;
}

template <class T>
Vector3Template<T> &operator/=(Vector3Template<T> &vec, const T &scalar)
{
    T scalarInv = static_cast<T>(1.) / scalar;
    vec.Set(vec.x * scalarInv, vec.y * scalarInv, vec.z * scalarInv);
    return vec;
}

/**
  \brief Adds b to a element by element, in place.
*/
// 0x82D13E58: operator+=<float>
template <class T>
Vector3Template<T> &operator+=(Vector3Template<T> &a, const Vector3Template<T> &b)
{
    a.Set(a.x + b.x, a.y + b.y, a.z + b.z);
    return a;
}

/**
  \brief Subtracts, multiplies or divides a by b element by element, in place.
*/
template <class T>
Vector3Template<T> &operator-=(Vector3Template<T> &a, const Vector3Template<T> &b)
{
    a.Set(a.x - b.x, a.y - b.y, a.z - b.z);
    return a;
}

template <class T>
Vector3Template<T> &operator*=(Vector3Template<T> &a, const Vector3Template<T> &b)
{
    a.Set(a.x * b.x, a.y * b.y, a.z * b.z);
    return a;
}

template <class T>
Vector3Template<T> &operator/=(Vector3Template<T> &a, const Vector3Template<T> &b)
{
    a.Set(a.x / b.x, a.y / b.y, a.z / b.z);
    return a;
}

/**
  \brief The negated vector.
*/
template <class T>
Vector3Template<T> operator-(const Vector3Template<T> &vec)
{
    Vector3Template<T> r(-vec.x, -vec.y, -vec.z);
    return r;
}

/**
  \brief The element-wise product or quotient of a and b.
*/
template <class T>
Vector3Template<T> operator*(const Vector3Template<T> a, const Vector3Template<T> &b)
{
    Vector3Template<T> r(a.x * b.x, a.y * b.y, a.z * b.z);
    return r;
}

template <class T>
Vector3Template<T> operator/(const Vector3Template<T> a, const Vector3Template<T> &b)
{
    Vector3Template<T> r(a.x / b.x, a.y / b.y, a.z / b.z);
    return r;
}

/**
  \brief vec scaled by scalar.
*/
// 0x82D13EA0: operator*<float>
template <class T>
Vector3Template<T> operator*(const Vector3Template<T> &vec, const T &scalar)
{
    Vector3Template<T> r(vec.x * scalar, vec.y * scalar, vec.z * scalar);
    return r;
}

template <class T>
Vector3Template<T> operator*(const T &scalar, const Vector3Template<T> &vec)
{
    Vector3Template<T> r(vec.x * scalar, vec.y * scalar, vec.z * scalar);
    return r;
}

/**
  \brief vec scaled by the reciprocal of scalar.
*/
template <class T>
Vector3Template<T> operator/(const Vector3Template<T> &vec, const T &scalar)
{
    T scalarInv = static_cast<T>(1.) / scalar;
    Vector3Template<T> r(vec.x * scalarInv, vec.y * scalarInv, vec.z * scalarInv);
    return r;
}

/**
  \brief The element-wise sum of a and b.
*/
// 0x82D0B310: operator+<float>
template <class T>
Vector3Template<T> operator+(const Vector3Template<T> &a, const Vector3Template<T> &b)
{
    return Vector3Template<T>(a.x + b.x, a.y + b.y, a.z + b.z);
}

/**
  \brief A vector plus or minus a scalar added to or subtracted from every element.
*/
template <class T>
Vector3Template<T> operator+(const Vector3Template<T> &a, const T &s)
{
    Vector3Template<T> r(a.x + s, a.y + s, a.z + s);
    return r;
}

template <class T>
Vector3Template<T> operator+(const T &s, const Vector3Template<T> &a)
{
    Vector3Template<T> r(a.x + s, a.y + s, a.z + s);
    return r;
}

template <class T>
Vector3Template<T> operator-(const Vector3Template<T> &a, const Vector3Template<T> &b)
{
    Vector3Template<T> r(a.x - b.x, a.y - b.y, a.z - b.z);
    return r;
}

template <class T>
Vector3Template<T> operator-(const Vector3Template<T> &a, const T &s)
{
    Vector3Template<T> r(a.x - s, a.y - s, a.z - s);
    return r;
}

template <class T>
Vector3Template<T> operator-(const T &s, const Vector3Template<T> &a)
{
    Vector3Template<T> r(s - a.x, s - a.y, s - a.z);
    return r;
}

/**
  \brief Exact element-wise equality and inequality.
*/
template <class T>
bool operator==(const Vector3Template<T> &a, const Vector3Template<T> &b)
{
    return (a.x == b.x && a.y == b.y && a.z == b.z);
}

template <class T>
bool operator!=(const Vector3Template<T> &a, const Vector3Template<T> &b)
{
    return (a.x != b.x || a.y != b.y || a.z != b.z);
}

/**
  \brief Whether every element of a is within epsilon of that of b.
*/
template <class T>
bool IsSimilar(const Vector3Template<T> &a, const Vector3Template<T> &b, T epsilon = SMALL_FLOAT)
{
    return (Abs(a.x - b.x) <= epsilon &&
            Abs(a.y - b.y) <= epsilon &&
            Abs(a.z - b.z) <= epsilon);
}

/**
  \brief The length of vec, its square and its reciprocal.
*/
template <class T>
T Magnitude(const Vector3Template<T> &vec)
{
    return Sqrt(vec.x * vec.x + vec.y * vec.y + vec.z * vec.z);
}

template <class T>
T MagnitudeSquared(const Vector3Template<T> &vec)
{
    return vec.x * vec.x + vec.y * vec.y + vec.z * vec.z;
}

template <class T>
T MagnitudeRecip(const Vector3Template<T> &vec)
{
    return static_cast<T>(1.0f) / Sqrt(vec.x * vec.x + vec.y * vec.y + vec.z * vec.z);
}

/**
  \brief The dot product of a and b.
*/
template <class T>
T Dot(const Vector3Template<T> &a, const Vector3Template<T> &b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

/**
  \brief The cross product v0 x v1.
*/
template <class T>
Vector3Template<T> Cross(const Vector3Template<T> &v0, const Vector3Template<T> &v1)
{
    Vector3Template<T> r;
    r.x = v0.y * v1.z - v1.y * v0.z;
    r.y = v0.z * v1.x - v0.x * v1.z;
    r.z = v0.x * v1.y - v0.y * v1.x;
    return r;
}

/**
  \brief The cosine of the angle between two unit vectors: their dot product clamped to [-1, 1].
*/
template <class T>
T CosAngleBetweenNormalizedVectors(const Vector3Template<T> &v0, const Vector3Template<T> &v1)
{
    T cosAngle;
    cosAngle = Dot(v0, v1);
    cosAngle = Clamp(cosAngle, static_cast<T>(-1.0f), static_cast<T>(1.0f));
    return cosAngle;
}

/**
  \brief Function forms of the operators: -vec, vec * scalar, vec / scalar, a + b, a - b.
*/
template <class T>
Vector3Template<T> Negate(const Vector3Template<T> &vec)
{
    Vector3Template<T> r(-vec.x, -vec.y, -vec.z);
    return r;
}

template <class T>
Vector3Template<T> Mult(const Vector3Template<T> &vec, T scalar)
{
    Vector3Template<T> r(vec.x * scalar, vec.y * scalar, vec.z * scalar);
    return r;
}

template <class T>
Vector3Template<T> Divide(const Vector3Template<T> &vec, T scalar)
{
    T scalarInv = static_cast<T>(1.) / scalar;
    Vector3Template<T> r(vec.x * scalarInv, vec.y * scalarInv, vec.z * scalarInv);
    return r;
}

template <class T>
Vector3Template<T> Add(const Vector3Template<T> &a, const Vector3Template<T> &b)
{
    Vector3Template<T> r(a.x + b.x, a.y + b.y, a.z + b.z);
    return r;
}

template <class T>
Vector3Template<T> Subtract(const Vector3Template<T> &a, const Vector3Template<T> &b)
{
    Vector3Template<T> r(a.x - b.x, a.y - b.y, a.z - b.z);
    return r;
}

/**
  \brief vec scaled to unit length (the three forms are the same in the FPU library).
*/
template <class T>
Vector3Template<T> NormalizeFast(const Vector3Template<T> &vec)
{
    Vector3Template<T> r(Mult(vec, MagnitudeRecip(vec)));
    return r;
}

template <class T>
Vector3Template<T> NormalizeEstimate(const Vector3Template<T> &vec)
{
    Vector3Template<T> r(Mult(vec, MagnitudeRecip(vec)));
    return r;
}

template <class T>
Vector3Template<T> Normalize(const Vector3Template<T> &vec)
{
    Vector3Template<T> r(Mult(vec, MagnitudeRecip(vec)));
    return r;
}

/**
  \brief vec scaled to unit length; its length is stored to result.
*/
template <class T>
Vector3Template<T> Normalize(const Vector3Template<T> &vec, T &result)
{
    result = Magnitude(vec);
    Vector3Template<T> r(Mult(vec, static_cast<T>(1.0f) / result));
    return r;
}

/**
  \brief The element-wise product of a and b.
*/
template <class T>
Vector3Template<T> Mult(const Vector3Template<T> &a, const Vector3Template<T> &b)
{
    Vector3Template<T> r(a.x * b.x, a.y * b.y, a.z * b.z);
    return r;
}

/**
  \brief Linear interpolation from v0 (t = 0) to v1 (t = 1).
*/
template <class T>
Vector3Template<T> Lerp(const Vector3Template<T> &v0, const Vector3Template<T> &v1, T t)
{
    Vector3Template<T> r(Subtract(v1, v0));
    r = Mult(r, t);
    return Add(v0, r);
}

/**
  \brief Linear interpolation, normalized.
*/
template <class T>
Vector3Template<T> NLerpEstimate(const Vector3Template<T> &v0, const Vector3Template<T> &v1, T t)
{
    return NormalizeEstimate(Lerp(v0, v1, t));
}

template <class T>
Vector3Template<T> NLerpFast(const Vector3Template<T> &v0, const Vector3Template<T> &v1, T t)
{
    return NormalizeFast(Lerp(v0, v1, t));
}

template <class T>
Vector3Template<T> NLerp(const Vector3Template<T> &v0, const Vector3Template<T> &v1, T t)
{
    return Normalize(Lerp(v0, v1, t));
}

/**
  \brief Spherical interpolation between two unit vectors; vectors closer than
         VECTOR_MIN_SLERP_ANGLE are interpolated linearly (and normalized) instead.
*/
template <class T>
Vector3Template<T> SLerp(const Vector3Template<T> &v0, const Vector3Template<T> &v1, T t)
{
    T dp = Dot(v0, v1);

    if (dp > Cos(VECTOR_MIN_SLERP_ANGLE))
    {
        return NLerp(v0, v1, t);
    }

    T theta = ACos(dp);
    Vector3Template<T> a, b;
    a = Mult(v0, Sin((static_cast<T>(1.0f) - t) * theta) / Sin(theta));
    b = Mult(v1, Sin(t * theta) / Sin(theta));
    return Add(a, b);
}

/**
  \brief The cross product v0 x v1, stored to r.
*/
template <class T>
void Cross(const Vector3Template<T> &v0, const Vector3Template<T> &v1, Vector3Template<T> &r)
{
    r = Vector3Template<T>(
            v0.y * v1.z - v1.y * v0.z,
            v0.z * v1.x - v0.x * v1.z,
            v0.x * v1.y - v0.y * v1.x
        );
}

/**
  \brief Whether every element of v is within tolerance of zero.
*/
template <class T>
bool IsZero(const Vector3Template<T> &v, T tolerance = EPSILON)
{
    return (IsZero(v.x, tolerance) && IsZero(v.y, tolerance) && IsZero(v.z, tolerance));
}

/**
  \brief Element-wise minimum, maximum, clamp and absolute value.
*/
template <class T>
Vector3Template<T> Min(const Vector3Template<T> &v0, const Vector3Template<T> &v1)
{
    Vector3Template<T> retVec(Min(v0.x, v1.x), Min(v0.y, v1.y), Min(v0.z, v1.z));
    return retVec;
}

template <class T>
Vector3Template<T> Max(const Vector3Template<T> &v0, const Vector3Template<T> &v1)
{
    Vector3Template<T> retVec(Max(v0.x, v1.x), Max(v0.y, v1.y), Max(v0.z, v1.z));
    return retVec;
}

template <class T>
Vector3Template<T> Clamp(const Vector3Template<T> &vecToClamp, const Vector3Template<T> &minVecValue, const Vector3Template<T> &maxVecValue)
{
    Vector3Template<T> retVec(Clamp(vecToClamp.x, minVecValue.x, maxVecValue.x),
                              Clamp(vecToClamp.y, minVecValue.y, maxVecValue.y),
                              Clamp(vecToClamp.z, minVecValue.z, maxVecValue.z));
    return retVec;
}

template <class T>
Vector3Template<T> Abs(const Vector3Template<T> &v)
{
    Vector3Template<T> retVec(Abs(v.x), Abs(v.y), Abs(v.z));
    return retVec;
}

/**
  \brief The angle between v0 and v1, in [0, pi].
*/
template <class T>
T AngleBetweenVectors(const Vector3Template<T> &v0, const Vector3Template<T> &v1)
{
    Vector3Template<T> nv0, nv1;
    nv0 = NormalizeFast(v0);
    nv1 = NormalizeFast(v1);
    T angle = CosAngleBetweenNormalizedVectors(nv0, nv1);
    return ACos(angle);
}

/**
  \brief The angle from v0 to v1 around windAxis, in [0, 2 pi): the angle between them, measured
         the other way round when their cross product points away from windAxis.
*/
template <class T>
T AngleBetweenVectors(const Vector3Template<T> &v0, const Vector3Template<T> &v1, const Vector3Template<T> &windAxis)
{
    Vector3Template<T> nv0 = NormalizeFast(v0);
    Vector3Template<T> nv1 = NormalizeFast(v1);
    T angle;
    Vector3Template<T> norm;

    angle = ACos(CosAngleBetweenNormalizedVectors(nv0, nv1));
    norm = Cross(nv0, nv1);
    if (Dot(norm, windAxis) < static_cast<T>(0.0f))
    {
        return (static_cast<T>(TWO_PI) - angle);
    }
    return (angle);
}

/**
  \brief The function forms that store their result to r.
*/
template <class T>
void Negate(const Vector3Template<T> &vec, Vector3Template<T> &r)
{
    r.Set(-vec.x, -vec.y, -vec.z);
}

template <class T>
void Mult(const Vector3Template<T> &vec, T scalar, Vector3Template<T> &r)
{
    r.Set(vec.x * scalar, vec.y * scalar, vec.z * scalar);
}

template <class T>
void Divide(const Vector3Template<T> &vec, T scalar, Vector3Template<T> &r)
{
    r.Set(vec.x / scalar, vec.y / scalar, vec.z / scalar);
}

template <class T>
void Add(const Vector3Template<T> &a, const Vector3Template<T> &b, Vector3Template<T> &r)
{
    r.Set(a.x + b.x, a.y + b.y, a.z + b.z);
}

template <class T>
void Subtract(const Vector3Template<T> &a, const Vector3Template<T> &b, Vector3Template<T> &r)
{
    r.Set(a.x - b.x, a.y - b.y, a.z - b.z);
}

template <class T>
void Normalize(const Vector3Template<T> &vec, Vector3Template<T> &r)
{
    Mult(vec, MagnitudeRecip(vec), r);
}

template <class T>
void Mult(const Vector3Template<T> &a, const Vector3Template<T> &b, Vector3Template<T> &r)
{
    r.Set(a.x * b.x, a.y * b.y, a.z * b.z);
}

template <class T>
void Lerp(const Vector3Template<T> &v0, const Vector3Template<T> &v1, T t, Vector3Template<T> &r)
{
    Subtract(v1, v0, r);
    Mult(r, t, r);
    Add(v0, r, r);
}

template <class T>
void NLerp(const Vector3Template<T> &v0, const Vector3Template<T> &v1, T t, Vector3Template<T> &r)
{
    Subtract(v1, v0, r);
    Mult(r, t, r);
    Add(v0, r, r);
    Normalize(r, r);
}

template <class T>
void SLerp(const Vector3Template<T> &v0, const Vector3Template<T> &v1, T t, Vector3Template<T> &r)
{
    T dp = Dot(v0, v1);

    if (dp > Cos(VECTOR_MIN_SLERP_ANGLE))
    {
        NLerp(v0, v1, t, r);
    }
    else
    {
        T theta = ACos(dp);
        Vector3Template<T> a, b;

        Mult(v0, Sin((static_cast<T>(1.0f) - t) * theta) / Sin(theta), a);
        Mult(v1, Sin(t * theta) / Sin(theta), b);
        Add(a, b, r);
    }
}

} // namespace fpu
} // namespace math
} // namespace rw

#endif // RW_MATH_FPU_VECTOR3_OPERATION_H
