// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The batch integrator of the Xbox 360 solver: the dynamic update of every active rigid body.
///
/// RenderWare Physics 5.01 (no reference source covers this file).

#include "rw/physics/rigidbodymethods.h"

namespace rw {
namespace physics {

/**
  \brief Runs RigidBody::DynamicUpdate on each body of the circular active list, from the one after
  the anchor round to the anchor. The test comes after the first update, so the caller must not
  call it with an empty list (it would update the anchor itself).
*/
// 0x834387C0
void Simulation::BatchIntegrator()
{
    RigidBody *body = (RigidBody *)m_ActiveRB_Anchor->m_right;
    do
    {
        body->DynamicUpdate();
        body = (RigidBody *)body->m_right;
    }
    while (body != m_ActiveRB_Anchor);
}

} // namespace physics
} // namespace rw
