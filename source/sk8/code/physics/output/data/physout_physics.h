// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_Physics: the physics block of the physics output.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_PHYSICS_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_PHYSICS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/math.h"
#include "rw/math/vpu/vector3.h"
#include "physics/output/data/physout_ground.h"

namespace Sk8 {
namespace Physics {

/// Physics block of the PhysOut: the timestep (1/60 second by default), the wipeout impulse and whether an impulse
/// belongs to a wipeout; the constructor, Reset and SetResetValues set these defaults.
struct PhysOut_Physics
{
private:
    float mTimestep;
    rw::math::vpu::Vector3 mWipeoutImpulse;
    bool mIsImpulseForWipeout;

public:
    const float &GetTimestep() const;

    const rw::math::vpu::Vector3 &GetWipeoutImpulse() const;

    const bool GetIsImpulseForWipeout() const;

    void SetTimestep(const float &val);

    void SetWipeoutImpulse(const rw::math::vpu::Vector3 &val);

    void SetIsImpulseForWipeout(const bool &val);

    PhysOut_Physics();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_Physics
#define PHYSOUT_VALUES(X) \
    X(float, Timestep, 1.0f / 60.0f) \
    X(rw::math::vpu::Vector3, WipeoutImpulse, rw::math::vpu::GetVector3_Zero())
#define PHYSOUT_BOOLS(X) \
    X(bool, IsImpulseForWipeout, false)
#define PHYSOUT_STRUCTS(X)
#define PHYSOUT_ARRAYS(X)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_PHYSICS_H
