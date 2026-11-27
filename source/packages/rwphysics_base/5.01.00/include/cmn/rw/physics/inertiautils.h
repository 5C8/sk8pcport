// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Mass property and inertia utilities for part definitions and primitive collision volumes.

#ifndef RW_PHYSICS_INERTIAUTILS_H
#define RW_PHYSICS_INERTIAUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"

#include <time.h>

namespace rw {
namespace collision {

class Volume;

} // namespace collision

namespace physics {

class PartDefinition;

float ComputeFatBoxInertia(float x, float y, float z, float r, rw::math::vpu::Vector3 &diag);

void ConstructIntegral(rw::math::vpu::Matrix44 &result, const rw::math::vpu::Vector3 &diag, float volint);

void TransformIntegral(rw::math::vpu::Matrix44 &integral, const rw::math::vpu::Matrix44Affine *tm);

float ComputeSphereInertia(float radius, rw::math::vpu::Vector3 &diag);

float ComputeCapsuleInertia(float radius, float halfHeight, rw::math::vpu::Vector3 &diag);

float ComputeCylinderInertia(float innerRadius, float outerRadius, float halfHeight, rw::math::vpu::Vector3 &diag);

unsigned int ComputeSimpleInertia(const rw::collision::Volume &vol, rw::math::vpu::Vector3 &diag, float &volint);

void DiagonaliseVolumeIntegral(rw::math::vpu::Matrix44 &integral, rw::math::vpu::Matrix44Affine &body2part, rw::math::vpu::Vector3 &diag, float &volint);

unsigned int ComputeMassProperties(PartDefinition &partdef, float mass, float density, float *pvolint);

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_INERTIAUTILS_H
