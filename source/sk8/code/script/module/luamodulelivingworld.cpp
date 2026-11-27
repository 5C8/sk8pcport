// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua LivingWorld module: challenge spectator waypoints, the chase state and challenge photographers.

#include "sk8extern/challenge/spectatorspawninfo.h"
#include "attribsys/runtime/attribsys.h"
#include "challenge/challengestatus.h"
#include "challenge/challengecharactermanager.h"
#include "challenge/sk8challengesystem.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld_ai/state/chasemanager.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "livingworld_ai/waypoint/waypointgroup.h"
#include "scaffold/util/singletonholder.h"
#include "scaffold/util/UCOM.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace ModuleLivingWorld {

/**
  \brief LivingWorld.ActivateSpectatorWaypoint(info): queues the waypoint group of a challenge's spectator spawn
         info (light userdata, a Sk8::Challenge::tSpectatorSpawnInfo) for activation, when the group has waypoints.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBB070
int ActivateSpectatorWaypoint(lua_State *lua)
{
    const Sk8::Challenge::tSpectatorSpawnInfo *info = Binding::GetData<const Sk8::Challenge::tSpectatorSpawnInfo>(lua, 1);
    if (info != NULL)
    {
        Sk8::LivingWorld::Manager &livingWorld = Sk8::TheSimulation::Get().GetLivingWorldManager();
        Sk8::WaypointGroup *waypoint = livingWorld.GetWaypointByGUID(info->Waypoint.WaypointID);
        if (waypoint != NULL)
        {
            Sk8::WaypointGroup *group =
                static_cast<Sk8::WaypointGroup *>(UCOM::QueryInterface<Sk8::IWaypointGroup>(waypoint));
            if (group != NULL && group->GetNumWaypoints() > 0)
                livingWorld.GetWaypointManager().ActivateSpectatorWaypoint(*group, *info);
        }
    }
    return 0;
}

/**
  \brief LivingWorld.DeactivateSpectatorWaypoint(info, forceCull): deactivates the waypoint group of a challenge's
         spectator spawn info. Argument 2 is read but not used: the group is always culled.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBB1E8
int DeactivateSpectatorWaypoint(lua_State *lua)
{
    const Sk8::Challenge::tSpectatorSpawnInfo *info = Binding::GetData<const Sk8::Challenge::tSpectatorSpawnInfo>(lua, 1);
    bool forceCull = Binding::GetBool(lua, 2, true);
    if (info != NULL)
    {
        Sk8::WaypointGroup *waypoint =
            Sk8::TheSimulation::Get().GetLivingWorldManager().GetWaypointByGUID(info->Waypoint.WaypointID);
        if (waypoint != NULL)
        {
            Sk8::WaypointGroup *group =
                static_cast<Sk8::WaypointGroup *>(UCOM::QueryInterface<Sk8::IWaypointGroup>(waypoint));
            if (group != NULL)
                Sk8::TheSimulation::Get().GetLivingWorldManager().GetWaypointManager().DeactivateSpectatorWaypoint(*group, true);
        }
    }
    return 0;
}

/**
  \brief LivingWorld.GetIfPlayerBeingChased(): whether a chase (security guards after the player) is on.
  \param lua  The Lua state.
  \return     1: the result.
*/
// 0x82FBB370
int GetIfPlayerBeingChased(lua_State *lua)
{
    Binding::PushBool(lua, Sk8::TheSimulation::Get().GetLivingWorldManager().GetChaseManager().ChaseIsOn());
    return 1;
}

/**
  \brief LivingWorld.StartTakingPhotos(activity, characterIndex): makes a challenge photographer (a pedestrian
         challenge character) take pictures.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBB430
int StartTakingPhotos(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int characterIndex = Binding::GetInt(lua, 2, -1);
    if (characterIndex != -1)
    {
        Sk8::ILivingEntity *character = Sk8::TheSimulation::Get().GetChallengeSys().GetActivityManager()
            .GetCharacterManager().GetChallengeCharacter(activity, characterIndex);
        if (character != NULL && character->GetID().Type == Sk8::LivingWorld::eBaseEntityType_PEDESTRIANTYPE)
        {
            Sk8::Pedestrian *pedestrian = static_cast<Sk8::Pedestrian *>(character);
            pedestrian->GetAIStateStorage().mPhotographerTakingPictures = true;
            pedestrian->GetAIStateStorage().mPhotographerReviewingPictures = false;
        }
    }
    return 0;
}

/**
  \brief LivingWorld.StopTakingPhotos(activity, characterIndex): makes a challenge photographer stop taking
         pictures and review them.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBB5B0
int StopTakingPhotos(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int characterIndex = Binding::GetInt(lua, 2, -1);
    if (characterIndex != -1)
    {
        Sk8::ILivingEntity *character = Sk8::TheSimulation::Get().GetChallengeSys().GetActivityManager()
            .GetCharacterManager().GetChallengeCharacter(activity, characterIndex);
        if (character != NULL && character->GetID().Type == Sk8::LivingWorld::eBaseEntityType_PEDESTRIANTYPE)
        {
            Sk8::Pedestrian *pedestrian = static_cast<Sk8::Pedestrian *>(character);
            pedestrian->GetAIStateStorage().mPhotographerTakingPictures = false;
            pedestrian->GetAIStateStorage().mPhotographerReviewingPictures = true;
        }
    }
    return 0;
}

} // namespace ModuleLivingWorld

/**
  \brief Registers the LivingWorld module's functions in the global table LivingWorld.
  \param lua  The Lua state.
*/
// 0x82FBB730
void BindModuleLivingWorld(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "ActivateSpectatorWaypoint", ModuleLivingWorld::ActivateSpectatorWaypoint },
        { Binding::BIND::TYPE_FUNC, "DeactivateSpectatorWaypoint", ModuleLivingWorld::DeactivateSpectatorWaypoint },
        { Binding::BIND::TYPE_FUNC, "GetIfPlayerBeingChased", ModuleLivingWorld::GetIfPlayerBeingChased },
        { Binding::BIND::TYPE_FUNC, "StartTakingPhotos", ModuleLivingWorld::StartTakingPhotos },
        { Binding::BIND::TYPE_FUNC, "StopTakingPhotos", ModuleLivingWorld::StopTakingPhotos },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "LivingWorld", binding);
}

} // namespace Lua
