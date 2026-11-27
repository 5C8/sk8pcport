// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLWVehicleCollision, the collision of a living world vehicle (one world part, one skater part).

#ifndef LIVINGWORLD_COLLISION_LWVEHICLECOLLISION_H
#define LIVINGWORLD_COLLISION_LWVEHICLECOLLISION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworldcollision.h"
#include "generated/attribsys/classes/livingworld.h"
#include "livingworld/collision/lwsecurityguardcollision.h"

namespace Sk8 {

class ILivingEntity;

namespace LivingWorld {

/// The collision of a living world vehicle: one world and one skater collision part, and the "vehicles" livingworld
/// attributes that switch its world and skater collisions on.
class cLWVehicleCollision : public cLivingWorldCollision
{
    Attrib::Gen::livingworld VehicleAttribs;

public:
    // 0x82B2BA18
    cLWVehicleCollision()
        : cLivingWorldCollision(),
          VehicleAttribs(0x8BE1D151F9DA2D29ull, 0)   // Attrib::StringToKey("vehicles")
    {
    }

    // 0x82B2BAB0
    virtual ~cLWVehicleCollision()
    {
    }

    virtual void InitCollisionBodies(Sk8::ILivingEntity *entity);

    // 0x82B2BB08
    virtual bool DoWorldCollisions()
    {
        return VehicleAttribs.DoWorldCollisions();
    }

    // 0x82B2BB70
    virtual bool DoWorldCollisionsOnlyInHiFi()
    {
        return VehicleAttribs.DoWorldCollisionsOnlyInHiFi();
    }

    // 0x82B2BBD8
    virtual bool DoSkaterCollisions()
    {
        return VehicleAttribs.DoSkaterCollisions();
    }

    virtual void FillWorldCollisionVisibility(eastl::vector<bool,eastl::allocator> &visibility);

    virtual void FillSkaterCollisionVisibility(eastl::vector<bool,eastl::allocator> &visibility);

    virtual void FillWorldCollisionMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses);

    virtual void FillSkaterCollisionMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_COLLISION_LWVEHICLECOLLISION_H
