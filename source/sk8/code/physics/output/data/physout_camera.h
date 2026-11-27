// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_Camera: the camera output of the physics.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_CAMERA_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_CAMERA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/math.h"
#include "rw/math/vpu/matrix44affine.h"

namespace Sk8 {
namespace Physics {

/// Camera data the physics hands to the rest of the game: the camera matrix and the position, velocity and
/// front direction of the physics debug system focus.
struct PhysOut_Camera
{
private:
    rw::math::vpu::Matrix44Affine mCameraMatrix;
    rw::math::vpu::Vector3 mPhysicsDebugSystemFocusPos;
    rw::math::vpu::Vector3 mPhysicsDebugSystemFocusVel;
    rw::math::vpu::Vector3 mPhysicsDebugSystemFocusFront;

public:
    const rw::math::vpu::Matrix44Affine &GetCameraMatrix() const;

    const rw::math::vpu::Vector3 &GetPhysicsDebugSystemFocusPos() const;

    const rw::math::vpu::Vector3 &GetPhysicsDebugSystemFocusVel() const;

    const rw::math::vpu::Vector3 &GetPhysicsDebugSystemFocusFront() const;

    void SetCameraMatrix(const rw::math::vpu::Matrix44Affine &cameraMatrix);

    void SetPhysicsDebugSystemFocusPos(const rw::math::vpu::Vector3 &focusPos);

    void SetPhysicsDebugSystemFocusVel(const rw::math::vpu::Vector3 &focusVel);

    void SetPhysicsDebugSystemFocusFront(const rw::math::vpu::Vector3 &focusFront);

    PhysOut_Camera();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_Camera
#define PHYSOUT_VALUES(X) \
    X(rw::math::vpu::Matrix44Affine, CameraMatrix, rw::math::vpu::GetMatrix44Affine_Identity()) \
    X(rw::math::vpu::Vector3, PhysicsDebugSystemFocusPos, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, PhysicsDebugSystemFocusVel, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, PhysicsDebugSystemFocusFront, rw::math::vpu::GetVector3_ZAxis())
#define PHYSOUT_BOOLS(X)
#define PHYSOUT_STRUCTS(X)
#define PHYSOUT_ARRAYS(X)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_CAMERA_H
