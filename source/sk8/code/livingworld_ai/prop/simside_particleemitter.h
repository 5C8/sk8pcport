// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SimSide_ParticleEmitter: the simulation-side stand-in of a world particle emitter.

#ifndef LIVINGWORLD_AI_PROP_SIMSIDE_PARTICLEEMITTER_H
#define LIVINGWORLD_AI_PROP_SIMSIDE_PARTICLEEMITTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld_ai/waypoint/waypointgroup.h"

namespace Sk8 {

class ILivingEntity;
struct tPedestrianAnimConstructInfo;

/// Waypoint group prop placed where the world has a particle emitter; the simulation keeps it as a
/// behaviour source but never renders it.
class SimSide_ParticleEmitter : public WaypointGroup
{
public:
    SimSide_ParticleEmitter(unsigned __int64 entityKey);

    virtual ~SimSide_ParticleEmitter();

    static ILivingEntity *Create(char *pBlock, unsigned __int64 key, const tPedestrianAnimConstructInfo *info);

    // 0x82B8FA38
    virtual bool IsRenderable() const
    {
        return false;
    }
};

} // namespace Sk8

#endif // LIVINGWORLD_AI_PROP_SIMSIDE_PARTICLEEMITTER_H
