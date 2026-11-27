// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::PhysicsNavigation: navigation of an entity that physics moves.

#ifndef LIVINGWORLD_AI_NAVIGATION_PHYSICSNAVIGATION_H
#define LIVINGWORLD_AI_NAVIGATION_PHYSICSNAVIGATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "navigation.h"

namespace Sk8 {

class ILivingEntity;

namespace LivingWorld {

/// Navigation of an entity that physics moves: it only tracks the entity's heading and position.
class PhysicsNavigation : public Navigation
{
public:
    PhysicsNavigation(Sk8::ILivingEntity *pEntity);

    // 0x82B209E8
    virtual ~PhysicsNavigation()
    {
    }

    // 0x82B20A30
    virtual INavigation::eNavigationType GetNavigationType() const
    {
        return eNavigationType_Physics;
    }

    virtual bool Seek(bool bForceRetarget);

    virtual void Update(float dT);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_PHYSICSNAVIGATION_H
