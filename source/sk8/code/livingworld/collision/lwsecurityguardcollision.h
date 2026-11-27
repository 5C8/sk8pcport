// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLWSecurityGuardCollision: the collision of a security guard (four skater collision parts).

#ifndef LIVINGWORLD_COLLISION_LWSECURITYGUARDCOLLISION_H
#define LIVINGWORLD_COLLISION_LWSECURITYGUARDCOLLISION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "lwpedestriancollision.h"
#include "livingworld/model/lwsecurityguardmodel.h"

namespace Sk8 {
namespace LivingWorld {

/// A security guard's collision: a pedestrian collision whose skater collision body has four parts (main body,
/// secondary body, left and right arm).
class cLWSecurityGuardCollision : public cLWPedestrianCollision
{
    bool SkaterModelPartColliding[4];

public:
    // The asserts below report their lines of the original header (#line).
    // 0x82B2AFF0
    cLWSecurityGuardCollision()
        : cLWPedestrianCollision()
    {
        SkaterModelPartColliding[0] = false;
        SkaterModelPartColliding[1] = false;
        SkaterModelPartColliding[2] = false;
        SkaterModelPartColliding[3] = false;
    }

    // 0x82B2B058
    virtual ~cLWSecurityGuardCollision()
    {
    }

    // 0x82B2B0B0
#line 24
    virtual bool IsSkaterCollisionBodyPartColliding(int partIndex) const
    {
        XCORE_ASSERT(partIndex < LWSecurityGuardModel::eSecurityGuardsCollisionVolume_Count);
        return SkaterModelPartColliding[partIndex];
    }

    // 0x82B2B128
#line 29
    virtual void SetSkaterCollisionBodyPartColliding(int partIndex, bool colliding)
    {
        XCORE_ASSERT(partIndex < LWSecurityGuardModel::eSecurityGuardsCollisionVolume_Count);
        SkaterModelPartColliding[partIndex] = colliding;
    }

    // 0x82B239A8
    virtual void SetAllSkaterCollisionBodyPartsColliding(bool colliding)
    {
        SkaterModelPartColliding[0] = colliding;
        SkaterModelPartColliding[1] = colliding;
        SkaterModelPartColliding[2] = colliding;
        SkaterModelPartColliding[3] = colliding;
    }

    virtual void FillSkaterCollisionVisibility(eastl::vector<bool,eastl::allocator> &visibility);

    virtual void FillSkaterCollisionMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_COLLISION_LWSECURITYGUARDCOLLISION_H
