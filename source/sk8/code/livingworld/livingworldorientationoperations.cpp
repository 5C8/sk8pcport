// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorldOrientationOps: turns living world actor transforms upright, towards targets and measures bearings.
#include "livingworldorientationoperations.h"

#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/core/math/math.h"

#include <xboxmath.h>

namespace Sk8 {
namespace LivingWorldOrientationOps {

/**
  \brief Rebuilds the rotation of a transform so that it stands up along upVector, keeping its position and
         its facing as far as possible.
  \param currentTransform  The transform to reorient (its position is kept).
  \param upVector          The up direction the transform should have.
*/
#line 12
// 0x82AD5000
void ReorientToGlobalUp(rw::math::vpu::Matrix44Affine &currentTransform, const rw::math::vpu::Vector3 &upVector)
{
    // Look from the position at a point above it, with the old forward axis as the "up" hint: the look-at
    // basis then has the old forward in its y axis and the new up in its z axis, so swap them back.
    const rw::math::vpu::Vector3 lookAt = currentTransform.GetW() + upVector;
    const rw::math::vpu::Matrix44Affine tempTransform = Math::Matrix44AffineFromLookAtUpEyePos(lookAt, currentTransform.GetZ(), currentTransform.GetW());

    currentTransform.SetX(-tempTransform.GetX());
    currentTransform.SetY(tempTransform.GetZ());
    currentTransform.SetZ(tempTransform.GetY());
#line 22
    XCORE_ASSERT(IsAnyNaN( currentTransform ) == false);
}

/**
  \brief Turns a transform about its up axis towards a target direction, by at most maxAngle and only when the
         turn needed is larger than minAngle.
  \param target            The direction to face (need not be unit length; ignored when about zero).
  \param maxAngle          The largest turn allowed, in degrees.
  \param minAngle          Turns needed up to this angle (degrees) are not made.
  \param currentTransform  The transform to turn.
*/
#line 25
// 0x82ADF730
void RotateToTarget(const rw::math::vpu::Vector3 &target, const rw::math::vpu::VecFloat &maxAngle, const rw::math::vpu::VecFloat &minAngle, rw::math::vpu::Matrix44Affine &currentTransform)
{
    const rw::math::vpu::VecFloat kMinTargetLength(0.000001f);
    const rw::math::vpu::VecFloat kDegreesToRadians(rw::math::fpu::DEGREES_TO_RADIANS);
    const rw::math::vpu::VecFloat kMinTurnLength(0.001f);
    const rw::math::vpu::VecFloat kZero(0.0f);
    const rw::math::vpu::VecFloat kMinusOne(-1.0f);

    if (Math::CompareMagnitude(target, kMinTargetLength) <= kZero)
    {
        return;
    }

    // The target direction flattened into the plane of the transform's up axis.
    const rw::math::vpu::Vector3 targetDirection = rw::math::vpu::Normalize(target);
    const rw::math::vpu::Vector3 up = currentTransform.GetY();
    const rw::math::vpu::Vector3 flatTargetDirection = rw::math::vpu::Normalize(targetDirection - up * rw::math::vpu::Dot(targetDirection, up));
    const rw::math::vpu::Vector3 forward = currentTransform.GetZ();

    if (Math::CompareMagnitude(forward - flatTargetDirection, kMinTurnLength) <= kZero)
    {
        return;
    }

    const rw::math::vpu::Vector3 turnAxis = rw::math::vpu::Cross(forward, flatTargetDirection);
    rw::math::vpu::VecFloat turnAngle = rw::math::vpu::Min(
        rw::math::vpu::ACos(rw::math::vpu::Clamp(rw::math::vpu::Dot(forward, flatTargetDirection), rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f))),
        maxAngle * kDegreesToRadians);

    // ACos gives no sign: turn the other way when the target is on the other side of the up axis.
    turnAngle = (kZero > turnAxis.GetY()) ? turnAngle * kMinusOne : turnAngle;

    if (rw::math::vpu::Abs(turnAngle) > minAngle * kDegreesToRadians)
    {
        const rw::math::vpu::Matrix44Affine rotation = rw::math::vpu::Matrix44AffineFromAxisRotationAngle(up, turnAngle);
        const rw::math::vpu::Matrix44Affine rotated = rw::math::vpu::Mult(rotation, currentTransform);
        currentTransform = rotated;
    }

#line 64
    XCORE_ASSERT(IsAnyNaN( currentTransform ) == false);
}

/**
  \brief The bearing of a point from an orientation, both flattened onto the ground plane.
  \param currentOrientation  The orientation to measure from (its z axis is the forward direction).
  \param targetPoint         The point to measure to.
  \return                    The angle in degrees between the forward direction and the direction to the
                             point, negative when the point is to the left; 0 when either direction is about zero.
*/
#line 67
// 0x82ADFAB0
float GetBearingToTarget(const rw::math::vpu::Matrix44Affine &currentOrientation, const rw::math::vpu::Vector3 &targetPoint)
{
    const rw::math::vpu::VecFloat kMinLength(0.0001f);
    const rw::math::vpu::VecFloat kMinusOne(-1.0f);
    const rw::math::vpu::VecFloat kOne(1.0f);
    float bearing = 0.0f;

    rw::math::vpu::Vector3 forward = currentOrientation.GetZ();
    forward.SetY(0.0f);
    const rw::math::vpu::VecFloat forwardLength = rw::math::vpu::Magnitude(forward);

    if (forwardLength > kMinLength)
    {
        forward = forward / forwardLength;

        const rw::math::vpu::Vector3 toTarget = targetPoint - currentOrientation.GetW();
        const rw::math::vpu::VecFloat distance = rw::math::vpu::Magnitude(toTarget);

        if (distance > kMinLength)
        {
            rw::math::vpu::Vector3 direction = toTarget / distance;
            direction.SetY(0.0f);
            const rw::math::vpu::VecFloat flatDistance = rw::math::vpu::Magnitude(direction);

            if (flatDistance > kMinLength)
            {
                direction = direction / flatDistance;

                const rw::math::vpu::Vector3 turnAxis = rw::math::vpu::Cross(forward, direction);
                const float angle = rw::math::vpu::ACos(rw::math::vpu::Clamp(rw::math::vpu::Dot(direction, forward), kMinusOne, kOne));
                const float sign = Math::Fsel(turnAxis.GetY(), kMinusOne.GetFloat(), kOne.GetFloat());
                bearing = angle * sign * rw::math::fpu::RADIANS_TO_DEGREES;
            }
        }
    }

    return bearing;
}

} // namespace LivingWorldOrientationOps
} // namespace Sk8
