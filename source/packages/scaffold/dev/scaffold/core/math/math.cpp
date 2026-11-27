// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scaffold math functions on the RenderWare vpu types: angles between vectors that may be too
/// short to have a direction, look-at matrices, and rotation vector (axis * angle) conversions.

#include "math.h"

#include "rw/math/vpu/detail/vector2_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/matrix33_operation_platform_inline.h"
#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector2.h"

#include <xboxmath.h>

namespace Math {

const rw::math::vpu::VecFloat kBadMagnitude(1.0e-6f);
const rw::math::vpu::VecFloat kZero(0.0f);

/**
  \brief The angle between two 2D vectors, or 0 when either is too short to have a direction.
  \return The angle in radians, in [0, PI].
*/
// 0x83739838
rw::math::vpu::VecFloat AngleBetweenVectors(const rw::math::vpu::Vector2 &v0, const rw::math::vpu::Vector2 &v1)
{
    const rw::math::vpu::VecFloat magnitudeSquared0 = rw::math::vpu::MagnitudeSquared(v0);
    const rw::math::vpu::VecFloat magnitudeSquared1 = rw::math::vpu::MagnitudeSquared(v1);
    const rw::math::vpu::VecFloat minMagnitudeSquared(0.0001f);

    if (magnitudeSquared0 > minMagnitudeSquared && magnitudeSquared1 > minMagnitudeSquared)
    {
        return rw::math::vpu::AngleBetweenVectors(v0, v1);
    }
    return rw::math::vpu::VecFloat(0.0f);
}

/**
  \brief The angle between two vectors, or 0 when either is too short to have a direction.
  \return The angle in radians, in [0, PI].
*/
// 0x837398F0
rw::math::vpu::VecFloat AngleBetweenVectors(const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &v1)
{
    const rw::math::vpu::VecFloat magnitudeSquared0 = rw::math::vpu::MagnitudeSquared(v0);
    const rw::math::vpu::VecFloat magnitudeSquared1 = rw::math::vpu::MagnitudeSquared(v1);
    const rw::math::vpu::VecFloat minMagnitudeSquared(0.0001f);

    if (magnitudeSquared0 > minMagnitudeSquared && magnitudeSquared1 > minMagnitudeSquared)
    {
        return rw::math::vpu::AngleBetweenVectors(v0, v1);
    }
    return rw::math::vpu::VecFloat(0.0f);
}

/**
  \brief The angle from v0 to v1 about windAxis, or 0 when either vector is too short to have a
         direction.
  \return The angle in radians, in [0, 2 PI).
*/
// 0x83739990
rw::math::vpu::VecFloat AngleBetweenVectors(const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &v1, const rw::math::vpu::Vector3 &windAxis)
{
    const rw::math::vpu::VecFloat magnitudeSquared0 = rw::math::vpu::MagnitudeSquared(v0);
    const rw::math::vpu::VecFloat magnitudeSquared1 = rw::math::vpu::MagnitudeSquared(v1);
    const rw::math::vpu::VecFloat minMagnitudeSquared(0.0001f);

    if (magnitudeSquared0 > minMagnitudeSquared && magnitudeSquared1 > minMagnitudeSquared)
    {
        return rw::math::vpu::AngleBetweenVectors(v0, v1, windAxis);
    }
    return rw::math::vpu::VecFloat(0.0f);
}

/**
  \brief The orientation looking along lookAt with the world y axis as up, times a rotation by
         roll about the z axis.
  \param lookAt  The look direction (the z axis of the look-at orientation).
  \param roll    The roll angle in radians.
*/
// 0x8373F4E8
rw::math::vpu::Matrix33 Matrix33FromLookAtRoll(const rw::math::vpu::Vector3 &lookAt, const float roll)
{
    rw::math::vpu::Vector3 lookUp(0.0f, 1.0f, 0.0f);
    rw::math::vpu::Vector3 lookRight = rw::math::vpu::Normalize(rw::math::vpu::Cross(lookUp, lookAt));
    lookUp = rw::math::vpu::Normalize(rw::math::vpu::Cross(lookAt, lookRight));
    rw::math::vpu::Matrix33 mtx(lookRight, lookUp, lookAt);
    mtx = rw::math::vpu::OrthoNormalize(mtx);

    // mtx * rollMtx: each axis (row) of the look-at orientation turned by roll about the z axis.
    const rw::math::vpu::Matrix33 rollMtx(
        rw::math::vpu::Vector3(rw::math::vpu::Cos(roll), -rw::math::vpu::Sin(roll), rw::math::vpu::VecFloat(0.0f)),
        rw::math::vpu::Vector3(rw::math::vpu::Sin(roll), rw::math::vpu::Cos(roll), rw::math::vpu::VecFloat(0.0f)),
        rw::math::vpu::Vector3(0.0f, 0.0f, 1.0f));
    mtx = mtx * rollMtx;
    return mtx;
}

/**
  \brief The transform of a camera at eyePosition looking at the point lookAt: z axis towards lookAt,
         x axis perpendicular to up, translation eyePosition.
*/
// 0x83739A30
rw::math::vpu::Matrix44Affine Matrix44AffineFromLookAtUpEyePos(const rw::math::vpu::Vector3 &lookAt, const rw::math::vpu::Vector3 &up, const rw::math::vpu::Vector3 &eyePosition)
{
    const rw::math::vpu::Vector3 zAxis = rw::math::vpu::Normalize(lookAt - eyePosition);
    const rw::math::vpu::Vector3 xAxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(up, zAxis));
    const rw::math::vpu::Vector3 yAxis = rw::math::vpu::Cross(zAxis, xAxis);

    return rw::math::vpu::Matrix44Affine(xAxis, yAxis, zAxis, eyePosition);
}

/**
  \brief Matrix44AffineFromLookAtUpEyePos as a full 4x4 matrix (rows with w 0, translation with w 1).
*/
// 0x83739AF8
rw::math::vpu::Matrix44 Matrix44FromLookAtUpEyePos(const rw::math::vpu::Vector3 &lookAt, const rw::math::vpu::Vector3 &up, const rw::math::vpu::Vector3 &eyePosition)
{
    const rw::math::vpu::Vector3 zAxis = rw::math::vpu::Normalize(lookAt - eyePosition);
    const rw::math::vpu::Vector3 xAxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(up, zAxis));
    const rw::math::vpu::Vector3 yAxis = rw::math::vpu::Cross(zAxis, xAxis);
    const rw::math::vpu::VecFloat zero(0.0f);

    return rw::math::vpu::Matrix44(rw::math::vpu::Vector4(xAxis, zero),
                                   rw::math::vpu::Vector4(yAxis, zero),
                                   rw::math::vpu::Vector4(zAxis, zero),
                                   rw::math::vpu::Vector4(eyePosition, rw::math::vpu::VecFloat(1.0f)));
}

/**
  \brief The cross product matrix of in (skew-symmetric): SpinMatrix(in) times a column vector v
         is Cross(in, v), a row vector v times it is Cross(v, in).
*/
// 0x8373F760
rw::math::vpu::Matrix33 SpinMatrix(const rw::math::vpu::Vector3 &in)
{
    return rw::math::vpu::Matrix33(rw::math::vpu::Vector3(rw::math::vpu::VecFloat(0.0f), -in.GetZ(), in.GetY()),
                                   rw::math::vpu::Vector3(in.GetZ(), rw::math::vpu::VecFloat(0.0f), -in.GetX()),
                                   rw::math::vpu::Vector3(-in.GetY(), in.GetX(), rw::math::vpu::VecFloat(0.0f)));
}

/**
  \brief The axial vector of a skew-symmetric matrix (the inverse of SpinMatrix).
*/
// 0x83739C08
rw::math::vpu::Vector3 Axial(const rw::math::vpu::Matrix33 &in)
{
    return rw::math::vpu::Vector3(in(2, 1), in(0, 2), in(1, 0));
}

/**
  \brief The sum of the diagonal elements of in.
*/
// 0x83739C68
rw::math::vpu::VecFloat Trace(const rw::math::vpu::Matrix33 &in)
{
    return in(0, 0) + in(1, 1) + in(2, 2);
}

/**
  \brief The rotation matrix of a rotation vector (Rodrigues' formula).
  \param axisAng  The rotation axis scaled by the rotation angle in radians.
*/
// 0x8373F800
rw::math::vpu::Matrix33 Matrix33FromRotationVector(const rw::math::vpu::Vector3 &axisAng)
{
    rw::math::vpu::Matrix33 rotMat = rw::math::vpu::GetMatrix33_Identity();

    const rw::math::vpu::VecFloat angle = rw::math::vpu::Magnitude(axisAng);
    if (angle > rw::math::vpu::VecFloat(0.0f))
    {
        const rw::math::vpu::VecFloat invAngle = rw::math::vpu::VecFloat(1.0f) / angle;
        // The spin matrix of the axis, transposed for row vectors; it is not normalized: the
        // coefficients below divide by the angle instead.
        const rw::math::vpu::Matrix33 spin = rw::math::vpu::Transpose(SpinMatrix(axisAng));

        // Rodrigues: I + sin(angle) / angle * spin + (1 - cos(angle)) / angle^2 * spin^2
        rotMat += (rw::math::vpu::Sin(angle) * invAngle) * spin
                  + ((rw::math::vpu::VecFloat(1.0f) - rw::math::vpu::Cos(angle)) * invAngle * invAngle) * spin * spin;
    }
    return rotMat;
}

/**
  \brief The rotation vector of a rotation matrix: the rotation axis scaled by the angle.
  \return The zero vector for the identity.
*/
// 0x83739CC0
rw::math::vpu::Vector3 RotationVectorFromMatrix33(const rw::math::vpu::Matrix33 &rotMat)
{
    // trace = 1 + 2 cos(angle)
    const rw::math::vpu::VecFloat angle = rw::math::vpu::ACos(rw::math::vpu::VecFloat(0.5f) * (Trace(rotMat) - rw::math::vpu::VecFloat(1.0f)));

    rw::math::vpu::Vector3 rotVec(0.0f, 0.0f, 0.0f);
    if (angle > rw::math::vpu::VecFloat(0.0f))
    {
        // For a rotation by angle about the unit axis, Transpose(rotMat) - rotMat is
        // 2 sin(angle) SpinMatrix(axis).
        rotVec += Axial((rw::math::vpu::VecFloat(0.5f) * angle) * (rw::math::vpu::Transpose(rotMat) - rotMat) / rw::math::vpu::Sin(angle));
    }
    return rotVec;
}

} // namespace Math
