// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLivingWorldWaypointActivationManager: queues challenge spectator waypoint groups and force-spawns their spectators.
#include "livingworldwaypointactivationmanager.h"

#include "censusutils.h"
#include "livingworldmanager.h"
#include "generated/attribsys/classes/challenges.h"
#include "generated/attribsys/classes/livingworld_categorygroups.h"
#include "livingworld_ai/waypoint/waypointgroup.h"
#include "sim/sim.h"

namespace Sk8 {
namespace LivingWorld {

/**
  \brief Queues a waypoint group: its spectator category group and how many spectators to force-spawn.
  \param waypointGroup  The waypoint group (NULL leaves the GUID 0).
  \param group          The category group the spectators are drawn from.
  \param numForceSpawn  The number of spectators to force-spawn.
*/
#line 14
// 0x82ACAF40
cLivingWorldWaypointActivationManager::tSpectatorActivationInfo::tSpectatorActivationInfo(Sk8::WaypointGroup *waypointGroup, const Attrib::RefSpec &group, unsigned int numForceSpawn)
    : CategoryGroup(group)
    , WaypointActivated(false)
    , ForceSpawnRemaining(numForceSpawn)
    , waypointGUID(0)
{
    if (waypointGroup != NULL)
    {
        waypointGUID = waypointGroup->GetGUID();
    }
}

#line 23
// 0x82AF98C0
cLivingWorldWaypointActivationManager::cLivingWorldWaypointActivationManager()
{
}

#line 27
// 0x82AEEF30
cLivingWorldWaypointActivationManager::~cLivingWorldWaypointActivationManager()
{
}

/**
  \brief Drops every queued activation.
*/
#line 32
// 0x82AE45C8
void cLivingWorldWaypointActivationManager::Init()
{
    PendingSpectatorActivation.clear();
}

/**
  \brief Drops every queued activation.
*/
#line 37
// 0x82AE4618
void cLivingWorldWaypointActivationManager::DeInit()
{
    PendingSpectatorActivation.clear();
}

/**
  \brief Reserves census slots for the queued force-spawns and works through the queue, dropping each activation
         whose spectators have all been spawned.
  \param dT  The frame time (unused).
*/
#line 43
// 0x82B1EBF8
void cLivingWorldWaypointActivationManager::Update(float dT)
{
    const unsigned int numPending = PendingSpectatorActivation.size();

    if (numPending != 0)
    {
        TheSimulation::Get().GetLivingWorldManager().GetCensusMan().ReserveForceSpawnSlots(numPending);

        tSpectatorActivationVector::iterator it = PendingSpectatorActivation.begin();
        while (it != PendingSpectatorActivation.end())
        {
            if (UpdateSpectatorActivationInfo(*it) == true)
            {
                it = PendingSpectatorActivation.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }
}

/**
  \brief Activates the waypoint group of a queued activation and force-spawns one spectator at its first unlocked
         waypoint, handing the pedestrian the first of the group's behaviours it accepts.
  \param info  The queued activation; its remaining force-spawn count drops by one for each spectator spawned.
  \return      Whether no force-spawns remain (the activation is finished).
*/
#line 69
// 0x82B1D700
bool cLivingWorldWaypointActivationManager::UpdateSpectatorActivationInfo(cLivingWorldWaypointActivationManager::tSpectatorActivationInfo &info)
{
    Sk8::WaypointGroup *waypointGroup = TheSimulation::Get().GetLivingWorldManager().GetWaypointByGUID(info.waypointGUID);

    if (waypointGroup != NULL)
    {
        // Nothing sets WaypointActivated, so the shipped code activates the group again on every update until its
        // spectators are spawned (kept).
        if (info.WaypointActivated == false)
        {
            waypointGroup->Activate();
        }

#line 83
        XCORE_ASSERT(info.ForceSpawnRemaining > 0);

        Sk8::Waypoint *waypoint = waypointGroup->GetFirstUnlockedWaypoint();
        if (waypoint != NULL)
        {
            Attrib::Gen::livingworld_categorygroups categoryGroups(info.CategoryGroup, 0);
            const unsigned __int64 entityKey = CensusUtils::ResolveCategoryGroupToEntity(categoryGroups);
            Sk8::Pedestrian *pedestrian = static_cast<Sk8::Pedestrian *>(CensusMan::SpawnByType(eBaseEntityType_PEDESTRIANTYPE, entityKey, waypoint->GetLocation(), false, false, true, true));

            if (pedestrian != NULL)
            {
                Manager &livingWorldManager = TheSimulation::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership).GetLivingWorldManager();
                IBehaviourSource *behaviourSource = waypointGroup;

                for (unsigned int behaviourIndex = 0; behaviourIndex < behaviourSource->GetNumTransferableBehaviours(); ++behaviourIndex)
                {
                    eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour> behaviour = behaviourSource->GetTransferableBehaviour(behaviourIndex);
                    if (livingWorldManager.DoBehaviourPluginTransfer(behaviourSource, behaviour.get(), pedestrian))
                    {
                        waypoint->LockWaypoint(pedestrian);
                        pedestrian->SetCurrentWaypoint(*waypoint);
                        break;
                    }
                }

                --info.ForceSpawnRemaining;
            }
        }
    }

    return info.ForceSpawnRemaining == 0;
}

/**
  \brief Queues a challenge's spectator waypoint group for activation, unless it is queued already. The number of
         spectators to force-spawn is the group's waypoint count times the spawn percentage; a group that forces
         none is activated at once.
  \param group  The spectator waypoint group.
  \param info   The challenge's spectator spawn info (category group and force-spawn percentage).
*/
#line 120
// 0x82B0A758
void cLivingWorldWaypointActivationManager::ActivateSpectatorWaypoint(Sk8::WaypointGroup &group, const Sk8::Challenge::tSpectatorSpawnInfo &info)
{
    for (tSpectatorActivationVector::iterator it = PendingSpectatorActivation.begin(); it != PendingSpectatorActivation.end(); ++it)
    {
        if (it->waypointGUID == group.GetGUID())
        {
            return;
        }
    }

    // The percentage is given either as a fraction or, from 5 up, in percent.
    float forceSpawnFraction = info.ForceSpawnPercentage;
    if (forceSpawnFraction >= 5.0f)
    {
        forceSpawnFraction *= 0.01f;
    }
    forceSpawnFraction = rw::math::vpu::Clamp(forceSpawnFraction, 0.0f, 1.0f);

    const int numForceSpawn = (int)((float)group.GetNumWaypoints() * forceSpawnFraction);
    if (numForceSpawn > 0)
    {
        PendingSpectatorActivation.push_back(tSpectatorActivationInfo(&group, info.LivingWorldCategoryGroup, numForceSpawn));
    }
    else
    {
        group.Activate();
    }
}

/**
  \brief Drops a waypoint group from the activation queue and deactivates it.
  \param group      The spectator waypoint group.
  \param forceCull  Whether the pedestrians locked to its waypoints are culled (else they are released).
*/
#line 156
// 0x82B03490
void cLivingWorldWaypointActivationManager::DeactivateSpectatorWaypoint(Sk8::WaypointGroup &group, bool forceCull)
{
    for (tSpectatorActivationVector::iterator it = PendingSpectatorActivation.begin(); it != PendingSpectatorActivation.end(); ++it)
    {
        if (it->waypointGUID == group.GetGUID())
        {
            PendingSpectatorActivation.erase(it);
            break;
        }
    }

    group.Deactivate(forceCull ? Prop::eDeactivateOperation_CullLockedEntities : Prop::eDeactuvateOperation_ReleaseEntities);
}

} // namespace LivingWorld
} // namespace Sk8
