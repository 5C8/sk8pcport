// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::cLivingWorldWaypointActivationManager: activates the spectator waypoints of challenges.

#ifndef LIVINGWORLD_LIVINGWORLDWAYPOINTACTIVATIONMANAGER_H
#define LIVINGWORLD_LIVINGWORLDWAYPOINTACTIVATIONMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "EASTL/fixed_vector.h"

namespace Sk8 {

class WaypointGroup;

namespace Challenge {

struct tSpectatorSpawnInfo;

} // namespace Challenge

namespace LivingWorld {

/// Activates the spectator waypoints of challenges. ActivateSpectatorWaypoint queues a waypoint group (the list holds up to
/// 32) with the category group of its spectators and the number of them to force-spawn (the group's waypoint count times
/// the challenge's spawn percentage; a group that forces no spawn is activated at once). Update reserves that many
/// force-spawns in the census and has UpdateSpectatorActivationInfo activate each queued group and spawn its spectators.
/// DeactivateSpectatorWaypoint drops the group from the list and deactivates it.
class cLivingWorldWaypointActivationManager
{
public:
    /// One queued activation: the category group of the spectators, whether the waypoint group is already activated, how
    /// many force-spawns remain, and the GUID of the waypoint group.
    struct tSpectatorActivationInfo
    {
        Attrib::RefSpec CategoryGroup;
        bool WaypointActivated;
        unsigned int ForceSpawnRemaining;
        unsigned __int64 waypointGUID;

        tSpectatorActivationInfo(Sk8::WaypointGroup *waypointGroup, const Attrib::RefSpec &group, unsigned int numForceSpawn);
    };

    typedef eastl::fixed_vector<cLivingWorldWaypointActivationManager::tSpectatorActivationInfo,32,0,eastl::allocator> tSpectatorActivationVector;
private:
    eastl::fixed_vector<cLivingWorldWaypointActivationManager::tSpectatorActivationInfo,32,0,eastl::allocator> PendingSpectatorActivation;

public:
    cLivingWorldWaypointActivationManager();

    virtual ~cLivingWorldWaypointActivationManager();

    void Init();

    void DeInit();

    void Update(float dT);

    void ActivateSpectatorWaypoint(Sk8::WaypointGroup &group, const Sk8::Challenge::tSpectatorSpawnInfo &info);

    void DeactivateSpectatorWaypoint(Sk8::WaypointGroup &group, bool forceCull);

private:
    bool UpdateSpectatorActivationInfo(cLivingWorldWaypointActivationManager::tSpectatorActivationInfo &info);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_LIVINGWORLDWAYPOINTACTIVATIONMANAGER_H
