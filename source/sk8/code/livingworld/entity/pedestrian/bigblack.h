// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BigBlack: a living world pedestrian that does not navigate.
#ifndef LIVINGWORLD_ENTITY_PEDESTRIAN_BIGBLACK_H
#define LIVINGWORLD_ENTITY_PEDESTRIAN_BIGBLACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "Pedestrian.h"
#include "livingworld_ai/Navigation/nonavigation.h"
#include "livingworld/entity/pedestrian/pedestriancallbacktypes.h"
namespace Sk8 {

class ILivingEntity;
namespace LivingWorld {

class INavModifier;

} // namespace LivingWorld

struct tPedestrianAnimConstructInfo;

/// The "big_black" pedestrian (CensusMan's factory for that entity key): a pedestrian that does not navigate (its
/// navigation modifier is a NoNavigation).
class BigBlack : public Pedestrian
{
    LivingWorld::NoNavigation mNavModifier_NoNav;

public:
    // 0x82B510C0
    BigBlack(unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo &info)
        : Pedestrian(entityKey, modelKey, info)
    {
    }

    // 0x82B51228
    virtual ~BigBlack()
    {
    }

    static ILivingEntity *Create(char *pBlock, unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo *info);

    // 0x82B51198
    virtual const LivingWorld::INavModifier &GetNavModifier(unsigned int id) const
    {
        return mNavModifier_NoNav;
    }

    // 0x82B51188
    virtual LivingWorld::INavModifier &GetNavModifier(unsigned int id)
    {
        return mNavModifier_NoNav;
    }

    virtual void AddModelsToWorld(bool bAllowCollisionsWithWorld);

    // 0x82B511A8
    virtual unsigned int GetTurnMask() const
    {
        return 255;
    }
};

} // namespace Sk8

#endif // LIVINGWORLD_ENTITY_PEDESTRIAN_BIGBLACK_H
