// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Entity: the base of the simulation's entities (handle, heading, physics island).

#include "Entity.h"

#include "physics/physicsworld.h"
#include "scaffold/core/math/euler.h"
#include "sim/sim.h"

namespace Sk8 {

// 0x82A43EE0
Entity::Entity()
    : mHandle(1234)
{
}

// 0x82A44008
Entity::~Entity()
{
}

/**
  \brief The entity's heading: the heading of its transform's z axis.
*/
// 0x82A44020
float Entity::GetHeading() const
{
    const rw::math::vpu::Matrix44Affine transform = GetTransform();
    return Math::EulerXYZFromNormalizedVector(transform.GetZ(), 0.0f).GetY();
}

/**
  \brief The physics island the entity simulates in (chosen by its simulation flags).
*/
// 0x82A44090
Physics::Island &Entity::GetPhysicsIsland() const
{
    return TheSimulation::Get().GetPhysicsWorld().GetIsland(GetFlags());
}

} // namespace Sk8
