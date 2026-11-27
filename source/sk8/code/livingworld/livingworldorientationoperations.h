// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorldOrientationOps: orientation helpers for living world actors.

#ifndef LIVINGWORLD_LIVINGWORLDORIENTATIONOPERATIONS_H
#define LIVINGWORLD_LIVINGWORLDORIENTATIONOPERATIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector3.h"

namespace rw {
namespace math {
namespace vpu {

class VecFloat;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {
// Orientation helpers of the living world actors: ReorientToGlobalUp rebuilds a transform with a look-at so
// that its up axis follows the given up vector, RotateToTarget turns a transform towards a target point within a
// minimum and a maximum angle, GetBearingToTarget returns the bearing angle from an orientation to a point.
namespace LivingWorldOrientationOps {

void ReorientToGlobalUp(rw::math::vpu::Matrix44Affine &currentTransform, const rw::math::vpu::Vector3 &upVector);

void RotateToTarget(const rw::math::vpu::Vector3 &target, const rw::math::vpu::VecFloat &maxAngle, const rw::math::vpu::VecFloat &minAngle, rw::math::vpu::Matrix44Affine &currentTransform);

float GetBearingToTarget(const rw::math::vpu::Matrix44Affine &currentOrientation, const rw::math::vpu::Vector3 &targetPoint);

} // namespace LivingWorldOrientationOps
} // namespace Sk8

#endif // LIVINGWORLD_LIVINGWORLDORIENTATIONOPERATIONS_H
