// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scaffold math helpers on the RenderWare vpu types: angles between vectors, look-at and rotation
/// matrices, safe normalization, magnitude and distance comparisons, and random choices.

#ifndef SCAFFOLD_CORE_MATH_MATH_H
#define SCAFFOLD_CORE_MATH_MATH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_vector.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/random.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/vector2.h"

#include <ppcintrinsics.h>
#include <xboxmath.h>

namespace Math {

// Math::Magnitude is rw::math::vpu::Magnitude: the game's Math::Magnitude(v) calls are calls to
// ?Magnitude@vpu@math@rw@@YA?AVVecFloat@123@ABVVector3@123@@Z (the binary has no Math::Magnitude).
using rw::math::vpu::Magnitude;

// Math::IsNaN is rw::math::vpu::IsNaN as well: the game's asserts call Math::IsNaN, the binary has
// only ?IsNaN@vpu@math@rw@@YA_NABVVecFloat@123@@Z.
using rw::math::vpu::IsNaN;

// Math::IsAnyNaN is rw::math::vpu::IsAnyNaN (the game asserts !Math::IsAnyNaN( offset ); the binary has
// only the ?IsAnyNaN@vpu@math@rw@@ overloads).
using rw::math::vpu::IsAnyNaN;

// Math::IsZero is rw::math::vpu::IsZero (the game asserts !Math::IsZero( v ) with the default tolerance).
using rw::math::vpu::IsZero;

// Math::IsSimilar is rw::math::vpu::IsSimilar (the game asserts !Math::IsSimilar( a, b ); the binary has
// only the ?IsSimilar@vpu@math@rw@@ overloads).
using rw::math::vpu::IsSimilar;

// Math::IsValid is rw::math::vpu::IsValid (the game asserts Math::IsValid( pos ); the binary has only the
// ?IsValid@vpu@math@rw@@ overloads).
using rw::math::vpu::IsValid;

// Math::VecFloat is rw::math::vpu::VecFloat (physicsskateboardbody.cpp's SetTransform assert spells it so).
using rw::math::vpu::VecFloat;

rw::math::vpu::VecFloat AngleBetweenVectors(const rw::math::vpu::Vector2 &v0, const rw::math::vpu::Vector2 &v1);

rw::math::vpu::VecFloat AngleBetweenVectors(const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &v1);

rw::math::vpu::VecFloat AngleBetweenVectors(const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &v1, const rw::math::vpu::Vector3 &windAxis);

rw::math::vpu::Matrix33 Matrix33FromLookAtRoll(const rw::math::vpu::Vector3 &lookAt, const float roll);

rw::math::vpu::Matrix44Affine Matrix44AffineFromLookAtUpEyePos(const rw::math::vpu::Vector3 &lookAt, const rw::math::vpu::Vector3 &up, const rw::math::vpu::Vector3 &eyePosition);

rw::math::vpu::Matrix44 Matrix44FromLookAtUpEyePos(const rw::math::vpu::Vector3 &lookAt, const rw::math::vpu::Vector3 &up, const rw::math::vpu::Vector3 &eyePosition);

rw::math::vpu::Matrix33 SpinMatrix(const rw::math::vpu::Vector3 &in);

rw::math::vpu::Vector3 Axial(const rw::math::vpu::Matrix33 &in);

rw::math::vpu::VecFloat Trace(const rw::math::vpu::Matrix33 &in);

rw::math::vpu::Matrix33 Matrix33FromRotationVector(const rw::math::vpu::Vector3 &axisAng);

rw::math::vpu::Vector3 RotationVectorFromMatrix33(const rw::math::vpu::Matrix33 &rotMat);

/// Vectors whose magnitude is not above this are too short to normalize (1.0e-6).
extern const rw::math::vpu::VecFloat kBadMagnitude;
/// 0.0 as a VecFloat.
extern const rw::math::vpu::VecFloat kZero;

/**
  \brief The floating-point select: positiveReturn when test >= 0, else negativeReturn (also for
         a NaN test), without a branch.
*/
// 0x82842680
inline float Fsel(float test, float positiveReturn, float negativeReturn)
{
    return static_cast<float>(__fsel(test, positiveReturn, negativeReturn));
}

/**
  \brief The rotation of Matrix33FromLookAtRoll(lookAt, roll) as a quaternion.
*/
// 0x82965A20
inline rw::math::vpu::Quaternion QuaternionFromLookAtRoll(const rw::math::vpu::Vector3 &lookAt, const float roll)
{
    return rw::math::vpu::QuaternionFromMatrix33(Matrix33FromLookAtRoll(lookAt, roll), rw::math::vpu::VecFloat(1.0e-7f));
}

/**
  \brief The distance between the points a and b.
*/
// 0x82880ED8
inline float Distance(const rw::math::vpu::Vector3 &a, const rw::math::vpu::Vector3 &b)
{
    return rw::math::vpu::Magnitude(a - b);
}

/**
  \brief Compares the distance between a and b with r without a square root.
  \return |a - b|^2 - r^2: negative when the points are closer than r, positive when further apart.
*/
// 0x82AC9490
inline float CompareDistance(const rw::math::vpu::Vector3 &a, const rw::math::vpu::Vector3 &b, float r)
{
    return rw::math::vpu::MagnitudeSquared(a - b) - r * r;
}

/**
  \brief Compares the magnitude of a with r without a square root.
  \return |a|^2 - r^2: negative when a is shorter than r, positive when longer.
*/
// 0x82965AB0
inline rw::math::vpu::VecFloat CompareMagnitude(const rw::math::vpu::Vector3 &a, const rw::math::vpu::VecFloat &r)
{
    return rw::math::vpu::MagnitudeSquared(a) - r * r;
}

/**
  \brief Compares the magnitude of a with r without a square root.
  \return |a|^2 - r^2: negative when a is shorter than r, positive when longer.
*/
// 0x82AC94F0
inline float CompareMagnitude(const rw::math::vpu::Vector3 &a, float r)
{
    return rw::math::vpu::MagnitudeSquared(a) - r * r;
}

/**
  \brief The unit vector in the direction of in projected onto the XZ plane (y set to 0). in must
         not be vertical.
*/
// 0x82AD6BB0
inline rw::math::vpu::Vector3 NormalizeXZ(const rw::math::vpu::Vector3 &in)
{
    return rw::math::vpu::Normalize(rw::math::vpu::Vector3(in.GetX(), 0.0f, in.GetZ()));
}

/**
  \brief The unit vector in the direction of in, or the zero vector when in is not longer than
         kBadMagnitude.
*/
// 0x82965AD8
inline rw::math::vpu::Vector3 NormalizeSafe(const rw::math::vpu::Vector3 &in)
{
    if (CompareMagnitude(in, kBadMagnitude) > kZero)
    {
        return rw::math::vpu::Normalize(in);
    }
    return rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
}

/**
  \brief The unit vector in the direction of in, or defaultVector when in is not longer than
         kBadMagnitude.
*/
// 0x82DBEA38
inline rw::math::vpu::Vector3 NormalizeSafe(const rw::math::vpu::Vector3 &in, const rw::math::vpu::Vector3 &defaultVector)
{
    if (CompareMagnitude(in, kBadMagnitude) > kZero)
    {
        return rw::math::vpu::Normalize(in);
    }
    return defaultVector;
}

/**
  \brief NormalizeSafe of in projected onto the ground plane. Despite the name the shipped code,
         like NormalizeXZ, sets y to 0 and keeps x and z.
*/
// 0x82B871A8
inline rw::math::vpu::Vector3 NormalizeXYSafe(const rw::math::vpu::Vector3 &in)
{
    return NormalizeSafe(rw::math::vpu::Vector3(in.GetX(), 0.0f, in.GetZ()));
}

/**
  \brief The angle a wrapped into [-pi, pi): a minus the nearest multiple of 2 pi.
*/
// 0x83733968
inline float MinRadian(float a)
{
    const float turns = rw::math::vpu::Floor(rw::math::vpu::VecFloat(a * (1.0f / rw::math::fpu::TWO_PI) + 0.5f)) * rw::math::fpu::TWO_PI;
    const rw::math::vpu::VecFloat result = a - turns;
    return result;
}

/**
  \brief mtx rotated by angle (radians) about axis, which must be a unit vector.
  \return mtx * R, where R is the rotation about axis (Rodrigues' formula, row vectors).
*/
// 0x82975368
inline rw::math::vpu::Matrix33 RotateAroundArbitraryAxis(const rw::math::vpu::Matrix33 &mtx, const rw::math::vpu::Vector3 &axis, const rw::math::vpu::VecFloat &angle)
{
    const rw::math::vpu::VecFloat x = axis.GetX();
    const rw::math::vpu::VecFloat y = axis.GetY();
    const rw::math::vpu::VecFloat z = axis.GetZ();
    const rw::math::vpu::VecFloat c = rw::math::vpu::Cos(angle);
    const rw::math::vpu::VecFloat s = rw::math::vpu::Sin(angle);
    const rw::math::vpu::VecFloat t = rw::math::vpu::VecFloat(1.0f) - c;

    const rw::math::vpu::Matrix33 rotation(
        rw::math::vpu::Vector3(t * x * x + c,     t * x * y + s * z, t * x * z - s * y),
        rw::math::vpu::Vector3(t * y * x - s * z, t * y * y + c,     t * y * z + s * x),
        rw::math::vpu::Vector3(t * z * x + s * y, t * z * y - s * x, t * z * z + c));
    return mtx * rotation;
}

/**
  \brief The angle between v1 and v2 projected onto the plane through the origin with normal
         planeNormal (a unit vector): AngleBetweenVectors(v1Plane, v2Plane, planeNormal).
  \return 0 when |v1|^2 |v2|^2 is not above SMALL_FLOAT.
*/
// 0x82DBEAF8
inline rw::math::vpu::VecFloat AngleBetweenVectorsOnPlane(const rw::math::vpu::Vector3 &v1, const rw::math::vpu::Vector3 &v2, const rw::math::vpu::Vector3 &planeNormal)
{
    rw::math::vpu::Vector3 v1Plane = v1 - planeNormal * rw::math::vpu::Dot(planeNormal, v1);
    rw::math::vpu::Vector3 v2Plane = v2 - planeNormal * rw::math::vpu::Dot(planeNormal, v2);

    if (rw::math::vpu::MagnitudeSquared(v1) * rw::math::vpu::MagnitudeSquared(v2) > rw::math::fpu::SMALL_FLOAT)
    {
        // Qualified: argument-dependent lookup also finds rw::math::vpu::AngleBetweenVectors.
        return Math::AngleBetweenVectors(v1Plane, v2Plane, planeNormal);
    }
    return rw::math::vpu::VecFloat(0.0f);
}

/**
  \brief mtxIn with its rotation orthonormalized and its translation kept.
*/
// 0x82D6F900
inline rw::math::vpu::Matrix44Affine OrthoNormalizeRotation(const rw::math::vpu::Matrix44Affine &mtxIn)
{
    const rw::math::vpu::Vector3 wAxis = mtxIn.wAxis;
    rw::math::vpu::Matrix44Affine result = rw::math::vpu::OrthoNormalize(mtxIn);
    result.wAxis = wAxis;
    return result;
}

/**
  \brief Whether the rotation part of mtx is orthogonal within tolerance (the translation is
         ignored).
*/
// 0x82D80120
inline bool IsOrthogonalRotation(const rw::math::vpu::Matrix44Affine &mtx, rw::math::vpu::VecFloat tolerance)
{
    rw::math::vpu::Matrix44Affine testMtx = mtx;
    testMtx.wAxis = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    return rw::math::vpu::IsOrthogonal(testMtx, tolerance);
}

/**
  \brief A Bernoulli trial: true with the given probability (0 to 1), in steps of 1%.
*/
// 0x82B22EB0
inline bool BernoulliRandom(rw::math::vpu::VecFloat probability)
{
    // A uniform roll of 1 to 100 against the probability in percent.
    const rw::math::vpu::VecFloat roll(static_cast<float>(rw::math::Random() % 100 + 1));
    return probability * 100.0f >= roll;
}

/**
  \brief Picks an index at random by the probabilities in a container of VecFloats (each 0 to 1,
         summing to at most 1), in steps of 1%.
  \return The index picked, or -1 when the probabilities sum to less than the roll.
*/
// 0x82ADA3B0: DiscreteRandom<eastl::fixed_vector<rw::math::vpu::VecFloat,16,0,eastl::allocator> >
// 0x82ADA5E8: DiscreteRandom<eastl::vector<rw::math::vpu::VecFloat,xcore::eastl_flag_alloc<26,0> > >
// 0x82B2D820: DiscreteRandom<xcore::xvector<rw::math::vpu::VecFloat,26,0> >
template <typename T>
inline int DiscreteRandom(T &probabilities)
{
    // A uniform roll of 1 to 100 against the running sum of the probabilities in percent.
    const unsigned int randomPercent = rw::math::Random() % 100 + 1;
    rw::math::vpu::VecFloat sum(0.0f);
    const rw::math::vpu::VecFloat roll(static_cast<float>(randomPercent));
    int index = 0;

    typename T::iterator it = probabilities.begin();
    typename T::iterator end = probabilities.end();
    for (; it != end; ++it, ++index)
    {
        sum = sum + *it;
        if (sum * 100.0f >= roll)
        {
            break;
        }
    }

    if (it == end)
    {
        return -1;
    }
    return index;
}

} // namespace Math

#endif // SCAFFOLD_CORE_MATH_MATH_H
