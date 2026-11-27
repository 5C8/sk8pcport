// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutModule_StatsKeeper: the stats keeping module of the physics output (empty in this build).

#include "statskeeper.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Constructs the module; mOutput is left as its constructor leaves it.
*/
// 0x82D5AEE8
#line 16
PhysOutModule_StatsKeeper::PhysOutModule_StatsKeeper()
{
}

/**
  \brief Nothing to update in this build.
  \param updateMask  The simulation flags of the actors to update.
*/
// 0x82D562C8
#line 22
void PhysOutModule_StatsKeeper::Update(Sk8::SimulationFlags updateMask)
{
    // Empty in this build (its closing brace is on line 58 of the original).
}

} // namespace Physics
} // namespace Sk8
