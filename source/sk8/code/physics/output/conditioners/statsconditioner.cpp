// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutConditioner_Stats: the stats conditioner of the physics output (empty in this build).

#include "statsconditioner.h"

#include "physics/output/data/physout.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Keeps the physics output.
  \param physOut  The physics output it conditions.
*/
// 0x82D5ADB8
#line 19
PhysOutConditioner_Stats::PhysOutConditioner_Stats(PhysOut *physOut)
    : IPhysOutConditioner(physOut)
{
}

/**
  \brief Nothing to reset.
*/
// 0x82D56218
#line 26
void PhysOutConditioner_Stats::Reset()
{
    // Empty in this build.
}

/**
  \brief Nothing to update.
*/
// 0x82D56220
#line 32
void PhysOutConditioner_Stats::Update(const PhysOutConditionerExternalInput &)
{
    // Empty in this build.
}

} // namespace Physics
} // namespace Sk8
