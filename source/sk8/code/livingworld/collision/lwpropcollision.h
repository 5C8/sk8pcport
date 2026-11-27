// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLWPropCollision, the collision of a living world prop (switched by the "props" livingworld attributes).

#ifndef LIVINGWORLD_COLLISION_LWPROPCOLLISION_H
#define LIVINGWORLD_COLLISION_LWPROPCOLLISION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworldcollision.h"
#include "generated/attribsys/classes/livingworld.h"

namespace Sk8 {
namespace LivingWorld {

/// The collision of a living world prop (an AreaLock's): no per-part update of its own; the "props" livingworld
/// attributes switch its world and skater collisions on.
class cLWPropCollision : public cLivingWorldCollision
{
    Attrib::Gen::livingworld PropAttribs;

public:
    // 0x82B2B760
    cLWPropCollision()
        : cLivingWorldCollision(),
          PropAttribs(0x21D3CDD93EAE05E5ull, 0)   // Attrib::StringToKey("props")
    {
    }

    // 0x82B2B7F8
    virtual ~cLWPropCollision()
    {
    }

    // 0x82B2B850
    virtual void UpdateCollisions(const float dT, const eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms)
    {
    }

    // 0x82B2B858
    virtual bool DoWorldCollisions()
    {
        return PropAttribs.DoWorldCollisions();
    }

    // 0x82B2B8C0
    virtual bool DoWorldCollisionsOnlyInHiFi()
    {
        return PropAttribs.DoWorldCollisionsOnlyInHiFi();
    }

    // 0x82B2B928
    virtual bool DoSkaterCollisions()
    {
        return PropAttribs.DoSkaterCollisions();
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_COLLISION_LWPROPCOLLISION_H
