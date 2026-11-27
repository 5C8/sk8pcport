// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLWPedestrianCollision, the collision of a living world pedestrian (two skater collision parts, one world part).

#ifndef LIVINGWORLD_COLLISION_LWPEDESTRIANCOLLISION_H
#define LIVINGWORLD_COLLISION_LWPEDESTRIANCOLLISION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworldcollision.h"
#include "generated/attribsys/classes/livingworld.h"
#include "livingworld/model/lwpedestrianmodel.h"   // LWPedestrianModel::ePedestrianCollisionVolume_Count
#include "livingworld/collision/lwpropcollision.h"
namespace Sk8 {

class ILivingEntity;

namespace LivingWorld {

/// The collision of a living world pedestrian: the colliding flags of its two skater collision parts (main and
/// secondary body) and its one world collision part, and the "pedestrians" livingworld attributes that switch its
/// world and skater collisions on.
class cLWPedestrianCollision : public cLivingWorldCollision
{
    Attrib::Gen::livingworld PedestrianAttribs;
    bool SkaterModelPartColliding[2];
    bool WorldModelPartColliding;

public:
    // The asserts below report their lines of the original header (#line).
    // 0x82B28F60
    cLWPedestrianCollision()
        : cLivingWorldCollision(),
          PedestrianAttribs(0x5B6A0051DD6A295Cull, 0)   // Attrib::StringToKey("pedestrians")
    {
        SkaterModelPartColliding[0] = false;
        SkaterModelPartColliding[1] = false;
        WorldModelPartColliding = false;
    }

    // 0x82B22728
    virtual ~cLWPedestrianCollision()
    {
    }

    virtual void InitCollisionBodies(Sk8::ILivingEntity *entity);

    // 0x82B228A0
#line 29
    virtual bool IsWorldCollisionBodyPartColliding(int partIndex) const
    {
        XCORE_ASSERT(partIndex < 1);
        return WorldModelPartColliding;
    }

    // 0x82B22908
#line 34
    virtual void SetWorldCollisionBodyPartColliding(int partIndex, bool colliding)
    {
        XCORE_ASSERT(partIndex < 1);
        WorldModelPartColliding = colliding;
    }

    // 0x82B22980
    virtual void SetAllWorldCollisionBodyPartsColliding(bool colliding)
    {
        WorldModelPartColliding = colliding;
    }

    // 0x82B22990
#line 44
    virtual bool IsSkaterCollisionBodyPartColliding(int partIndex) const
    {
        XCORE_ASSERT(partIndex < LWPedestrianModel::ePedestrianCollisionVolume_Count);
        return SkaterModelPartColliding[partIndex];
    }

    // 0x82B22A08
#line 49
    virtual void SetSkaterCollisionBodyPartColliding(int partIndex, bool colliding)
    {
        XCORE_ASSERT(partIndex < LWPedestrianModel::ePedestrianCollisionVolume_Count);
        SkaterModelPartColliding[partIndex] = colliding;
    }

    // 0x82B22A68
    virtual void SetAllSkaterCollisionBodyPartsColliding(bool colliding)
    {
        SkaterModelPartColliding[0] = colliding;
        SkaterModelPartColliding[1] = colliding;
    }

    // 0x82B22A78
    virtual bool DoWorldCollisions()
    {
        return PedestrianAttribs.DoWorldCollisions();
    }

    // 0x82B22AE0
    virtual bool DoWorldCollisionsOnlyInHiFi()
    {
        return PedestrianAttribs.DoWorldCollisionsOnlyInHiFi();
    }

    // 0x82B22B48
    virtual bool DoSkaterCollisions()
    {
        return PedestrianAttribs.DoSkaterCollisions();
    }

    virtual void FillWorldCollisionVisibility(eastl::vector<bool,eastl::allocator> &visibility);

    virtual void FillSkaterCollisionVisibility(eastl::vector<bool,eastl::allocator> &visibility);

    virtual void FillWorldCollisionMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses);

    virtual void FillSkaterCollisionMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_COLLISION_LWPEDESTRIANCOLLISION_H
