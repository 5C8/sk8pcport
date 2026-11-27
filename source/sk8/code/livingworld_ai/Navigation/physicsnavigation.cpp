// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::PhysicsNavigation: navigation of an entity that physics moves; it only tracks the
/// entity's heading and position.

#include "physicsnavigation.h"

#include "livingworld/entity/ilivingentity.h"

namespace Sk8 {
namespace LivingWorld {

// 0x82B8ECB8
PhysicsNavigation::PhysicsNavigation(Sk8::ILivingEntity *pEntity)
    : Navigation(pEntity)
{
}

/**
  \brief Takes the entity's current heading and position (physics moves it, so there is nothing to seek).
  \param bForceRetarget  Unused.
  \return                Always true.
*/
// 0x82B8ED40
bool PhysicsNavigation::Seek(bool bForceRetarget)
{
    mHeading = mpEntity->GetHeading();
    SetPosition(mpEntity->GetPosition());
    return true;
}

// 0x82B7C0E8
void PhysicsNavigation::Update(float dT)
{
}

} // namespace LivingWorld
} // namespace Sk8
