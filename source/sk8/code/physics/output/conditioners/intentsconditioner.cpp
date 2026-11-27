// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutConditioner_Intents: the intents conditioner of the physics output (empty in this build).
#include "intentsconditioner.h"

#include "physics/output/data/physout.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Keeps the physics output.
  \param physOut  The physics output it conditions.
*/
// 0x82D5AE50
#line 20
PhysOutConditioner_Intents::PhysOutConditioner_Intents(PhysOut *physOut)
    : IPhysOutConditioner(physOut)
{

}

/**
  \brief Nothing to reset.
*/
// 0x82D56228
#line 28
void PhysOutConditioner_Intents::Reset()
{
    // Empty in this build.
}

/**
  \brief Nothing to update.
*/
// 0x82D56230
#line 35
void PhysOutConditioner_Intents::Update(const PhysOutConditionerExternalInput &)
{
}

} // namespace Physics
} // namespace Sk8
