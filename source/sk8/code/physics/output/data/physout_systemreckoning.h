// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_SystemReckoning: physics output of the skater's centre of mass, velocities and orientation vectors.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_SYSTEMRECKONING_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_SYSTEMRECKONING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/math.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Physics {

/// Physics output of the system reckoning (128 bytes): damped and raw centre-of-mass velocity, ball spring offset,
/// centre of mass, the up, heading and foot-side-of-deck vectors and the target lean angle. The constructor and
/// Reset set the velocities, offset and centre to zero, up/heading/foot side to the J/K/I axes and the lean to 0.
struct PhysOut_SystemReckoning
{
private:
    rw::math::vpu::Vector3 mDampedCentreOfMassVelocity;
    rw::math::vpu::Vector3 mCentreOfMassVelocity;
    rw::math::vpu::Vector3 mBallSpringOffset;
    rw::math::vpu::Vector3 mCentreOfMass;
    rw::math::vpu::Vector3 mUpVector;
    rw::math::vpu::Vector3 mHeadingVector;
    rw::math::vpu::Vector3 mFootSideOfDeck;
    float mTargetLeanAngle;

public:
    const rw::math::vpu::Vector3 &GetDampedCentreOfMassVelocity() const;

    const rw::math::vpu::Vector3 &GetCentreOfMassVelocity() const;

    const rw::math::vpu::Vector3 &GetBallSpringOffset() const;

    const rw::math::vpu::Vector3 &GetCentreOfMass() const;

    const rw::math::vpu::Vector3 &GetUpVector() const;

    const rw::math::vpu::Vector3 &GetHeadingVector() const;

    const rw::math::vpu::Vector3 &GetFootSideOfDeck() const;

    const float &GetTargetLeanAngle() const;

    void SetDampedCentreOfMassVelocity(const rw::math::vpu::Vector3 &val);

    void SetCentreOfMassVelocity(const rw::math::vpu::Vector3 &val);

    void SetBallSpringOffset(const rw::math::vpu::Vector3 &);

    void SetCentreOfMass(const rw::math::vpu::Vector3 &val);

    void SetUpVector(const rw::math::vpu::Vector3 &val);

    void SetHeadingVector(const rw::math::vpu::Vector3 &val);

    void SetFootSideOfDeck(const rw::math::vpu::Vector3 &val);

    void SetTargetLeanAngle(const float &val);

    PhysOut_SystemReckoning();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_SystemReckoning
#define PHYSOUT_VALUES(X) \
    X(rw::math::vpu::Vector3, DampedCentreOfMassVelocity, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, CentreOfMassVelocity, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, BallSpringOffset, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, CentreOfMass, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, UpVector, rw::math::vpu::GetVector3_YAxis()) \
    X(rw::math::vpu::Vector3, HeadingVector, rw::math::vpu::GetVector3_ZAxis()) \
    X(rw::math::vpu::Vector3, FootSideOfDeck, rw::math::vpu::GetVector3_XAxis()) \
    X(float, TargetLeanAngle, 0.0f)
#define PHYSOUT_BOOLS(X)
#define PHYSOUT_STRUCTS(X)
#define PHYSOUT_ARRAYS(X)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_SYSTEMRECKONING_H
