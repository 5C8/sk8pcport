// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Particle::cWorldParticleManager: the particle manager of the world's steam and flash particles.

#ifndef PRESENTATION_PARTICLE_WORLDPARTICLEMANAGER_H
#define PRESENTATION_PARTICLE_WORLDPARTICLEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "particlemanager.h"
#include "xcore/containers/xhash_map.h"

namespace Sk8 {

class cParticlePresEntity;

namespace Particle {

/// Particle manager of the world's ambient particles (324 bytes). Update looks up the steam and flash waypoints within a
/// range (from the settings) of the local skater's board and creates a particle entity for each one that has none yet
/// (world smoke for steam waypoints); the active entities are kept by waypoint GUID in mParticleActiveWaypointMap.
/// DebugDrawWaypoints draws all the waypoints in memory and, with the variable kRenderDebugParticleActiveWaypoints, a wire
/// sphere for each particle entity.
class cWorldParticleManager : public cParticleManager
{
    xcore::xhash_map<unsigned __int64,Sk8::cParticlePresEntity *,33,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0> mParticleActiveWaypointMap;

public:
    cWorldParticleManager();

    virtual ~cWorldParticleManager();

    void DebugDrawWaypoints();

    virtual void Update(float dT);
};

} // namespace Particle
} // namespace Sk8

#endif // PRESENTATION_PARTICLE_WORLDPARTICLEMANAGER_H
