// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutConditioner_MissionSystem: the mission system conditioner of the physics output (empty in this build).
#include "missionconditioner.h"

#include "physics/output/data/physout.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Keeps the physics output.
  \param physOut  The physics output it conditions.
*/
// 0x82D59A48
#line 21
PhysOutConditioner_MissionSystem::PhysOutConditioner_MissionSystem(PhysOut *physOut)
    : IPhysOutConditioner(physOut)
{

}

/**
  \brief Nothing to reset.
*/
// 0x82D54EE0
#line 29
void PhysOutConditioner_MissionSystem::Reset()
{
    // Empty in this build.
}

/**
  \brief Nothing to update.
*/
// 0x82D59AE0
#line 36
void PhysOutConditioner_MissionSystem::Update(const PhysOutConditionerExternalInput &)
{
    // Empty in this build (UpdateTutorial is not called).
}

/**
  \brief Empty in this build.
*/
// 0x82D54EE8
#line 44
void PhysOutConditioner_MissionSystem::UpdateTutorial()
{
    // The tutorial data of the mission system were filled here; the body is
    // compiled out in this build.
}

} // namespace Physics
} // namespace Sk8
