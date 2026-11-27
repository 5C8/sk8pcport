// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutConditioner_Camera: the camera conditioner of the physics output (empty in this build).

#include "physoutcamconditioner.h"

#include "physics/output/data/physout.h"

namespace Sk8 {
namespace Physics {

// 0x82D5A630
#line 25
/**
  \brief Constructs the conditioner for the given physics output.
  \param physOut  The physics output the conditioner writes.
*/
PhysOutConditioner_Camera::PhysOutConditioner_Camera(PhysOut *physOut)
    : IPhysOutConditioner(physOut)
{
}

// 0x82D55C88
#line 34
/**
  \brief Resets the conditioner (nothing to reset in this build).
*/
void PhysOutConditioner_Camera::Reset()
{
}

// 0x82D55C90
#line 38
/**
  \brief Updates the camera block of the physics output (empty in this build).
  \param externalInput  The frame's external input.
*/
void PhysOutConditioner_Camera::Update(const PhysOutConditionerExternalInput &externalInput)
{
}

} // namespace Physics
} // namespace Sk8
