// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AreaLock: the living world prop that locks an area (renderable, with its own collision).

#ifndef LIVINGWORLD_ENTITY_PROP_AREALOCK_H
#define LIVINGWORLD_ENTITY_PROP_AREALOCK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "prop.h"
#include "interfaces/iarealock.h"
#include "livingworld/collision/livingworldcollision.h"

namespace Sk8 {
struct tPedestrianAnimConstructInfo;

/// A prop that locks an area of the living world: unlike a plain prop it is renderable and has a living world
/// collision, which it updates in its collision stage.
class AreaLock : public Prop, public IAreaLock
{
public:
    AreaLock(unsigned __int64 entityKey, unsigned __int64 modelKey);

    virtual ~AreaLock();

    static ILivingEntity *Create(char *pBlock, unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo *info);

    virtual bool OnLOSimFrameRateSwitch(LivingWorld::eLOSimType fromType, LivingWorld::eLOSimType toType);

    virtual void CreateLivingWorldCollision();

    // 0x82B52168
    virtual bool IsRenderable() const
    {
        return true;
    }

    // 0x82B52178
    virtual void PreCollisionUpdate()
    {
    }

    // 0x82B52180
    virtual void UpdateCollisions(const float dT)
    {
        if (mpLivingWorldCollision != NULL)
        {
            mpLivingWorldCollision->UpdateCollisions(dT, this);
        }
    }

    // 0x82B521B8
    virtual void PostCollisionUpdate()
    {
    }

    // 0x82B52200
    virtual void UpdateTransform(const float dT)
    {
        ILivingEntity::UpdateTransform(dT);
    }
};

} // namespace Sk8

#endif // LIVINGWORLD_ENTITY_PROP_AREALOCK_H
