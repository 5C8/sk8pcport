// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_Ground: physics output of the ground contact (transform, up vectors, forces and flags).

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_GROUND_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_GROUND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/math.h"
#include "rw/math/vpu/matrix44affine.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_state.h"

namespace Sk8 {
namespace Physics {

/// Physics output of the ground contact (160 bytes): ground transform, dynamic, ground and last valid ground up
/// vectors, last ground position, anti-flip torque, turn, pumping acceleration, ground force, and the wall ride
/// exit, anti-flip nudge and pinning flags. Reset (SetResetValues) restores the identity transform, the J axis as
/// every up vector, zero vectors and scalars and cleared flags.
struct PhysOut_Ground
{
private:
    rw::math::vpu::Matrix44Affine mGroundTransform;
    rw::math::vpu::Vector3 mDynamicUpVector;
    rw::math::vpu::Vector3 mGroundUpVector;
    rw::math::vpu::Vector3 mLastValidGroundUpVector;
    rw::math::vpu::Vector3 mLastGroundPos;
    rw::math::vpu::Vector3 mAntiFlipTorque;
    float mTurn;
    float mPumpingAcceleration;
    float mGroundForce;
    bool mWallRideExit;
    bool mAntiFlipNudgePresent;
    bool mIsPinning;

public:
    const rw::math::vpu::Matrix44Affine &GetGroundTransform() const;

    const rw::math::vpu::Vector3 &GetDynamicUpVector() const;

    const rw::math::vpu::Vector3 &GetGroundUpVector() const;

    const rw::math::vpu::Vector3 &GetLastValidGroundUpVector() const;

    const rw::math::vpu::Vector3 &GetLastGroundPos() const;

    const rw::math::vpu::Vector3 &GetAntiFlipTorque() const;

    const float &GetTurn() const;

    const float &GetPumpingAcceleration() const;

    const float &GetGroundForce() const;

    const bool GetWallRideExit() const;

    const bool GetAntiFlipNudgePresent() const;

    const bool GetIsPinning() const;

    void SetGroundTransform(const rw::math::vpu::Matrix44Affine &val);

    void SetDynamicUpVector(const rw::math::vpu::Vector3 &val);

    void SetGroundUpVector(const rw::math::vpu::Vector3 &val);

    void SetLastValidGroundUpVector(const rw::math::vpu::Vector3 &val);

    void SetLastGroundPos(const rw::math::vpu::Vector3 &val);

    void SetAntiFlipTorque(const rw::math::vpu::Vector3 &val);

    void SetTurn(const float &val);

    void SetPumpingAcceleration(const float &val);

    void SetGroundForce(const float &val);

    void SetWallRideExit(const bool &val);

    void SetAntiFlipNudgePresent(const bool &val);

    void SetIsPinning(const bool &val);

    PhysOut_Ground();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_Ground
#define PHYSOUT_VALUES(X) \
    X(rw::math::vpu::Matrix44Affine, GroundTransform, rw::math::vpu::GetMatrix44Affine_Identity()) \
    X(rw::math::vpu::Vector3, DynamicUpVector, rw::math::vpu::GetVector3_YAxis()) \
    X(rw::math::vpu::Vector3, GroundUpVector, rw::math::vpu::GetVector3_YAxis()) \
    X(rw::math::vpu::Vector3, LastValidGroundUpVector, rw::math::vpu::GetVector3_YAxis()) \
    X(rw::math::vpu::Vector3, LastGroundPos, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, AntiFlipTorque, rw::math::vpu::GetVector3_Zero()) \
    X(float, Turn, 0.0f) \
    X(float, PumpingAcceleration, 0.0f) \
    X(float, GroundForce, 0.0f)
#define PHYSOUT_BOOLS(X) \
    X(bool, WallRideExit, false) \
    X(bool, AntiFlipNudgePresent, false) \
    X(bool, IsPinning, false)
#define PHYSOUT_STRUCTS(X)
#define PHYSOUT_ARRAYS(X)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_GROUND_H
