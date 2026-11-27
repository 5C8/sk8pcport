// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ParticlePresentation: the particle effects of the presentation (definitions, skater and
/// world particle systems, waypoints, the Lion effects manager).

#ifndef PRESENTATION_PARTICLE_PARTICLEPRESENTATION_H
#define PRESENTATION_PARTICLE_PARTICLEPRESENTATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "particledefmanager.h"
#include "waypointmanager.h"
#include "worldparticlemanager.h"
#include "presentation/particle/skaterparticlemanager.h"
class LionRECManager;
namespace Sk8 {
namespace Particle {

class cSkaterParticleManager;

} // namespace Particle

/// Owns the particle effects: the particle definitions, one particle controller per skater, the
/// world particle systems, the waypoints and the Lion effects (REC) manager; updated and drawn
/// each frame.
class ParticlePresentation
{
    Particle::cParticleDefManager mParticleDefManager;
    Particle::cSkaterParticleManager *mSkaterPSController[7];
    Particle::cWorldParticleManager mWorldPSController;
    Particle::cWaypointManager mWaypointManager;
    LionRECManager *mpLionRECManager;
    float mPrevFrame;
    float mPrevDelta;
    bool mUpdated;

public:
    ParticlePresentation();

    virtual ~ParticlePresentation();

    void Init();

    void Purge();

    void Flush();

    void InitParticleDefinitions();

    void Update(float dT);

    void Draw();

    void DebugDraw();

    const Particle::cParticleDefManager &GetParticleDefManager() const;
    // 0x82E3BB88
    Particle::cParticleDefManager &GetParticleDefManager() { return mParticleDefManager; }

    const Particle::cWaypointManager &GetWaypointManager() const;
    // 0x82E3BB98
    Particle::cWaypointManager &GetWaypointManager() { return mWaypointManager; }

    const LionRECManager &GetLionManager() const;
    // 0x82E3BBA8
    LionRECManager &GetLionManager() { return *mpLionRECManager; }
};

} // namespace Sk8

#endif // PRESENTATION_PARTICLE_PARTICLEPRESENTATION_H
