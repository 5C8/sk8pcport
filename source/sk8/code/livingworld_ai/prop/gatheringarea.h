// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::GatheringArea, a waypoint group where pedestrians gather in rings to converse.

#ifndef LIVINGWORLD_AI_PROP_GATHERINGAREA_H
#define LIVINGWORLD_AI_PROP_GATHERINGAREA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_map.h"
#include "livingworld_ai/waypoint/waypointgroup.h"

namespace Sk8 {

class ILivingEntity;
struct tPedestrianAnimConstructInfo;

namespace LivingWorld {

/// Waypoint group where up to eMaxNumberGatherers pedestrians of a gather category stand in a ring
/// (radius from mMinRingRadius and mRingRadiusMultiplier) and converse; its gatherers are the
/// behaviour sinks it has.
class GatheringArea : public Sk8::WaypointGroup
{
public:
    enum
    {
        eMaxNumberGatherers = 5,
    };

    typedef eastl::fixed_map<Sk8::ILivingEntity *,bool,5,0,eastl::less<Sk8::ILivingEntity *>,eastl::allocator> tGathererList;
private:
    float mMinRingRadius;
    float mRingRadiusMultiplier;
    unsigned __int64 mGatherCategory;

public:
    GatheringArea(unsigned __int64 entityKey);

    virtual ~GatheringArea();

    static Sk8::ILivingEntity *Create(char *pBlock, unsigned __int64 entityKey, unsigned __int64 modelKey, const Sk8::tPedestrianAnimConstructInfo *info);

    bool IsLeadConverser(Sk8::ILivingEntity *pEntity);

    bool IsCompatibleEntityType(Sk8::ILivingEntity *pEntity) const;

    // 0x82B8FBA8
    virtual unsigned int GetNumGatherers() const
    {
        return GetBehaviourSinkCount();
    }

    float GetRadius() const;

    virtual void FullFPSDebugDraw();

    void SetRingRadiusMultiplier(float);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_PROP_GATHERINGAREA_H
