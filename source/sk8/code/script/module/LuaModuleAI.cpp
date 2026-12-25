// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua AI module: spawns and places the challenge AI skaters, loads and filters their paths, sets their
/// behaviors, pins and stops skaters, and reads the challenge's AI character data for the scripts.

#include <string.h>

#include "ai/aipaths/aipathmanager.h"
#include "ai/pathcontroller.h"
#include "ai/perception.h"
#include "ai/skater/aicontroller.h"
#include "ai/skater/aiskatermanager.h"
#include "ai/skater/behaviors/followpathbehavior.h"
#include "be/be.h"
#include "be/be_players.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/ai/challengeaimanager.h"
#include "challenge/challengestatus.h"
#include "challenge/locationmanager.h"
#include "challenge/online/challengeonlinemanager.h"
#include "challenge/sk8challengesystem.h"
#include "entity/actor.h"
#include "entity/iskatermotiongraph.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgpinplayer.h"
#include "generated/eventsys/messages/cmsgsetsessionmarker.h"
#include "generated/eventsys/messages/cmsgsetspawnstance.h"
#include "generated/eventsys/messages/cmsgteleport.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace ModuleAI {

/// The player slots the challenge scripts loop over.
enum { kNumChallengePlayers = 6 };

/**
  \brief AI.SpawnAI(player): spawns the challenge AI skater of a player slot at the slot's spawn point of the
         active location, with the character profile the challenge picked for it.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB6788
int SpawnAI(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    Sk8::cLocationManager &locationManager = Sk8::TheSimulation::Get().GetLocationManager();
    Sk8::AI::AISkaterManager &aiSkaterManager = Sk8::AI::TheAISkaterManager::Get();
    aiSkaterManager.SpawnAISkater(locationManager.GetSpawnLocation(aiID), aiID, Sk8::AI::AC_CHALLENGE,
        Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().GetCharacterProfile(aiID), Schema::eMarqueeRecipe_None);
    return 0;
}

/**
  \brief AI.SpawnAIAtLocation(player, location): makes a location active, then spawns the challenge AI skater of a
         player slot there (as SpawnAI).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB6928
int SpawnAIAtLocation(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    const Sk8::Challenge::tLocationID *locationID = Binding::GetData<const Sk8::Challenge::tLocationID>(lua, 2);
    Sk8::cLocationManager &locationManager = Sk8::TheSimulation::Get().GetLocationManager();
    locationManager.SetActiveLocation(locationID->LocationName, false);
    Sk8::AI::AISkaterManager &aiSkaterManager = Sk8::AI::TheAISkaterManager::Get();
    aiSkaterManager.SpawnAISkater(locationManager.GetSpawnLocation(aiID), aiID, Sk8::AI::AC_CHALLENGE,
        Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().GetCharacterProfile(aiID), Schema::eMarqueeRecipe_None);
    return 0;
}

/**
  \brief AI.GetPathCount(): the number of AI paths the challenge has loaded.
  \param lua  The Lua state.
  \return     1: the count.
*/
// 0x82FB6B30
int GetPathCount(lua_State *lua)
{
    Binding::PushInt(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().GetPathCount());
    return 1;
}

/**
  \brief AI.LoadPaths(activity): loads an activity's AI paths, unless the static paths come from the binary path
         data.
  \param lua  The Lua state.
  \return     1: the number of paths loaded.
*/
// 0x82FB6C00
int LoadPaths(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::Challenge::ChallengeAIManager &aiManager = Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager();
    int pathCountBefore = aiManager.GetPathCount();
    if (!Sk8::AIPath::ThePathManager::Get().GetStaticPathBinaryLoadingEnabled())
        aiManager.LoadPaths(activity, false);
    Binding::PushInt(lua, aiManager.GetPathCount() - pathCountBefore);
    return 1;
}

/**
  \brief AI.LoadSKATEProPaths(activity): as LoadPaths, for the S.K.A.T.E. pro paths.
  \param lua  The Lua state.
  \return     1: the number of paths loaded.
*/
// 0x82FB6D90
int LoadSKATEProPaths(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::Challenge::ChallengeAIManager &aiManager = Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager();
    int pathCountBefore = aiManager.GetPathCount();
    if (!Sk8::AIPath::ThePathManager::Get().GetStaticPathBinaryLoadingEnabled())
        aiManager.LoadPaths(activity, true);
    Binding::PushInt(lua, aiManager.GetPathCount() - pathCountBefore);
    return 1;
}

/**
  \brief AI.UnloadPaths(): unloads the challenge's AI paths.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB6F20
int UnloadPaths(lua_State *lua)
{
    Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().UnloadPaths();
    return 0;
}

/**
  \brief AI.FilterPaths(roundPaths): restricts the AI paths to a round's paths.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB6FE0
int FilterPaths(lua_State *lua)
{
    Sk8::Challenge::ChallengeAIManager &aiManager = Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager();
    aiManager.SetFilter(Binding::GetData<Sk8::Challenge::tRoundPaths>(lua, 2));
    return 0;
}

/**
  \brief AI.FilterReset(): stops filtering the AI paths.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB70D8
int FilterReset(lua_State *lua)
{
    Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().IgnoreFilter();
    return 0;
}

/**
  \brief AI.StartPath(player, branch = true): makes a skater follow the challenge's AI path, branching at random
         or not, with the path filter and trick swap mode when a filter is active.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB7198
int StartPath(lua_State *lua)
{
    int skaterIndex = Binding::GetInt(lua, 1);
    bool branch = Binding::GetBool(lua, 2, true);
    Sk8::Actor *actor = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(skaterIndex);
    Sk8::Challenge::ChallengeAIManager &aiManager = Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager();
    if (actor != NULL)
    {
        Sk8::AI::FollowPathBehavior *behavior = static_cast<Sk8::AI::FollowPathBehavior *>(
            actor->GetAIController()->SetBehavior<Sk8::AI::FollowPathBehavior>());
        behavior->SetPathID(aiManager.GetAIPathID());
        if (branch)
            behavior->SetBranchMode(Sk8::AI::PathFollowing::eBranchMode_BranchRandom);
        else
            behavior->SetBranchMode(Sk8::AI::PathFollowing::eBranchMode_DoNotBranch);
        if (aiManager.isFilterActive())
        {
            behavior->SetFilter(aiManager.GetFilter());
            if (aiManager.isDynamicTrickSelection())
                behavior->SetTrickSwapMode(Sk8::AI::PathFollowing::eTrickSwapMode_RandomSwap);
            else
                behavior->SetTrickSwapMode(Sk8::AI::PathFollowing::eTrickSwapMode_DoNotSwap);
        }
    }
    return 0;
}

/**
  \brief AI.UnspawnAI(player): removes the AI skater of a player slot.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB73B0
int UnspawnAI(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    Sk8::AI::TheAISkaterManager::Get().UnspawnAISkater(aiID);
    return 0;
}

/**
  \brief AI.RepositionAI(player, location, position = player, marker = false): moves an AI skater to a spawn
         point of a location (argument 4 stands in for an empty location).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB7448
int RepositionAI(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    const Sk8::Challenge::tLocationID *locationID = Binding::GetData<const Sk8::Challenge::tLocationID>(lua, 2);
    int positionID = Binding::GetInt(lua, 3, aiID);
    bool repositionMarker = Binding::GetBool(lua, 4, false);
    if (locationID == NULL || locationID->LocationName == NULL || locationID->LocationName[0] == '\0')
        locationID = Binding::GetData<const Sk8::Challenge::tLocationID>(lua, 4, NULL);
    Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().RepositionAI(aiID, locationID, positionID, repositionMarker);
    return 0;
}

/**
  \brief AI.RepositionAIAtOneOrOther(player, location, otherLocation): moves an AI skater to the first location,
         or to the second when the first has an empty name.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB7618
int RepositionAIAtOneOrOther(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    const Sk8::Challenge::tLocationID *locationID = Binding::GetData<const Sk8::Challenge::tLocationID>(lua, 2);
    const Sk8::Challenge::tLocationID *otherLocationID = Binding::GetData<const Sk8::Challenge::tLocationID>(lua, 3);
    Sk8::Challenge::ChallengeAIManager &aiManager = Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager();
    if (strlen(locationID->LocationName) != 0)
        aiManager.RepositionAI(aiID, locationID, aiID, false);
    else
        aiManager.RepositionAI(aiID, otherLocationID, aiID, false);
    return 0;
}

/**
  \brief AI.ResetPlayersPosition(location, otherLocation): makes a location active (the second when the first is
         missing or empty) and puts every player at its spawn point: AI skaters directly, the local human skater
         (or every one offline) through a teleport message.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBE558
int ResetPlayersPosition(lua_State *lua)
{
    const Sk8::Challenge::tLocationID *locationID = Binding::GetData<const Sk8::Challenge::tLocationID>(lua, 1);
    if (locationID == NULL || locationID->LocationName == NULL || locationID->LocationName[0] == '\0')
        locationID = Binding::GetData<const Sk8::Challenge::tLocationID>(lua, 2, NULL);

    Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
    Sk8::cLocationManager &locationManager = Sk8::TheSimulation::Get().GetLocationManager();
    if (locationID != NULL)
        locationManager.SetActiveLocation(locationID->LocationName, false);

    Sk8::Challenge::ChallengeOnlineManager &onlineManager = Sk8::TheSimulation::Get().GetChallengeSys().GetOnlineManager();
    const Sk8::BE::PlayersBackEnd *players =
        static_cast<const Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    for (int playerIndex = 0; playerIndex < kNumChallengePlayers; ++playerIndex)
    {
        if (players->GetPlayerType(playerIndex) == Sk8::BE::PT_None)
            continue;

        rw::math::vpu::Matrix44Affine matrix = locationManager.GetSpawnLocation(playerIndex);
        Sk8::Actor *actor = skaterManager.FindByIndex(playerIndex);
        if (actor == NULL)
            continue;

        if (actor->GetAIController() != NULL)
        {
            actor->SetTransform(matrix);
        }
        else if (actor->GetPlayerID() == onlineManager.GetLocalPlayerIndex() || !onlineManager.GetIsOnlineMode())
        {
            cMsgTeleport msg(matrix);
            Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(msg);
        }
    }
    return 0;
}

/**
  \brief AI.StreamTeleportLocalPlayer(location, position = local player, setMarker = false): teleports the local
         skater to a spawn point of a location through the flow (which streams the world in), keeping the stance;
         optionally drops the session marker there first. Offline only.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FC0878
int StreamTeleportLocalPlayer(lua_State *lua)
{
    int localPlayerIndex = Sk8::TheSimulation::Get().GetChallengeSys().GetOnlineManager().GetLocalPlayerIndex();
    const Sk8::Challenge::tLocationID *locationID = Binding::GetData<const Sk8::Challenge::tLocationID>(lua, 1);
#line 340
    XCORE_ASSERT(locationID != 0);
    int positionID = Binding::GetInt(lua, 2, localPlayerIndex);
    bool setSessionMarker = Binding::GetBool(lua, 3, false);

    // The teleport goes through the flow, which a network game does not allow.
    XCORE_ASSERT(Sk8::TheSimulation::Get().IsNetworkGame() == false);

    Sk8::Actor *localSkater = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(localPlayerIndex);
    if (localSkater != NULL)
    {
        Sk8::cLocationManager &locationManager = Sk8::TheSimulation::Get().GetLocationManager();
        locationManager.SetActiveLocation(locationID->LocationName, false);
        rw::math::vpu::Matrix44Affine spawnPos = locationManager.GetSpawnLocation(positionID);
        Sk8::Skater::FootForward footForward = localSkater->GetLastSetFootForward();
        if (setSessionMarker == true)
        {
            cMsgSetSessionMarker msg(spawnPos, footForward);
            Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(msg);
        }

        Sk8::Net::Ptr<Sk8::Flow::StateMessage> teleportMsg(new (kMemCategory_System, "Flow::Teleport", EA::Allocator::MEM_TEMP)
            Sk8::Flow::StateMessage_TeleportToPosition(spawnPos, footForward));
        Sk8::SK8App->GetFlowMan().SendMessage(teleportMsg);
    }
    return 0;
}

/**
  \brief AI.ForceLocalPlayerStop(stop): pins or releases the local skater (cMsgPinPlayer).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBE938
int ForceLocalPlayerStop(lua_State *lua)
{
    cMsgPinPlayer pin(Binding::GetBool(lua, 1));
    Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(pin);
    return 0;
}

/**
  \brief AI.ForceLocalPlayerAndAIStop(stop): pins or releases the local skater, and brakes or releases every AI
         skater.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBEA70
int ForceLocalPlayerAndAIStop(lua_State *lua)
{
    bool stop = Binding::GetBool(lua, 1);
    cMsgPinPlayer pin(stop);
    Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(pin);

    Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
    const Sk8::BE::PlayersBackEnd *players =
        static_cast<const Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    for (int playerIndex = 0; playerIndex < kNumChallengePlayers; ++playerIndex)
    {
        if (!Sk8::BE::IsAnAiPlayerType(players->GetPlayerType(playerIndex)))
            continue;

        Sk8::Actor *actor = skaterManager.FindByIndex(playerIndex);
        if (actor != NULL)
        {
#line 418
            XCORE_ASSERT(actor->GetAIController()!= NULL);
            if (stop)
                actor->ForceBrake();
            else
                actor->ReleaseForceBrake();
        }
    }
    return 0;
}

/**
  \brief AI.SwitchOffFollowMeRubberBanding(player): turns off the follow-me rubber banding of a challenge AI
         skater's path controller.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB77B8
int SwitchOffFollowMeRubberBanding(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    const Sk8::BE::PlayersBackEnd *players =
        static_cast<const Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    if (players->GetPlayerType(playerIndex) == Sk8::BE::PT_AI_Challenge)
    {
        Sk8::Actor *actor = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(playerIndex);
        if (actor != NULL && actor->GetAIController() != NULL)
            actor->GetAIController()->GetPathController()->SwitchOffFollowMeRubberBanding();
    }
    return 0;
}

/**
  \brief AI.PinAI(player): stops a skater: an AI skater brakes, the local human skater (or any one offline) is
         pinned.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBECC0
int PinAI(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    const Sk8::BE::PlayersBackEnd *players =
        static_cast<const Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    if (players->GetPlayerType(playerIndex) != Sk8::BE::PT_None)
    {
        Sk8::Challenge::ChallengeOnlineManager &onlineManager = Sk8::TheSimulation::Get().GetChallengeSys().GetOnlineManager();
        Sk8::Actor *actor = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(playerIndex);
        if (actor != NULL)
        {
            if (actor->GetAIController() != NULL)
            {
                actor->ForceBrake();
                return 0;
            }
            if (actor->GetPlayerID() == onlineManager.GetLocalPlayerIndex() || !onlineManager.GetIsOnlineMode())
            {
                cMsgPinPlayer pin(true);
                Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(pin);
            }
        }
    }
    return 0;
}

/**
  \brief AI.UnpinAI(player): releases a skater PinAI stopped.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBEEE0
int UnpinAI(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    const Sk8::BE::PlayersBackEnd *players =
        static_cast<const Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    if (players->GetPlayerType(playerIndex) != Sk8::BE::PT_None)
    {
        Sk8::Challenge::ChallengeOnlineManager &onlineManager = Sk8::TheSimulation::Get().GetChallengeSys().GetOnlineManager();
        Sk8::Actor *actor = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(playerIndex);
        if (actor != NULL)
        {
            if (actor->GetAIController() != NULL)
            {
                actor->ReleaseForceBrake();
                return 0;
            }
            if (!onlineManager.GetIsOnlineMode() || actor->GetPlayerID() == onlineManager.GetLocalPlayerIndex())
            {
                cMsgPinPlayer pin(false);
                Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(pin);
            }
        }
    }
    return 0;
}

/**
  \brief AI.ClearBehavior(player): clears an AI skater's behavior and resets its path controller.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB78A8
int ClearBehavior(lua_State *lua)
{
    int skaterIndex = Binding::GetInt(lua, 1);
    Sk8::Actor *actor = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(skaterIndex);
    if (actor != NULL && actor->GetAIController() != NULL)
    {
        actor->GetAIController()->ClearBehavior();
        actor->GetAIController()->ResetPathController();
    }
    return 0;
}

/**
  \brief AI.FollowTrickPattern(player, spins): makes an AI skater follow a path matching the first mission trick
         pattern with a number of spins, within the challenge's paths; without a match it follows the challenge's
         path.
  \param lua  The Lua state.
  \return     1: whether a matching path was found (nothing is pushed when the skater does not exist).
*/
// 0x82FB7980
int FollowTrickPattern(lua_State *lua)
{
    int skaterIndex = Binding::GetInt(lua, 1);
    int numSpins = Binding::GetInt(lua, 2);
    Sk8::Actor *actor = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(skaterIndex);
    if (actor != NULL)
    {
        Sk8::AIPath::PathManager &pathManager = Sk8::AIPath::ThePathManager::Get();
        Sk8::Score::TrickPattern trickPattern(Sk8::BE::MissionBackEndManager::GetTrickPattern(0));
        Sk8::AIPath::AIPathID pathID;
        Sk8::Challenge::Sk8ChallengeSystem &challengeSys = Sk8::TheSimulation::Get().GetChallengeSys();
        Sk8::AI::FollowPathBehavior *behavior = static_cast<Sk8::AI::FollowPathBehavior *>(
            actor->GetAIController()->SetBehavior<Sk8::AI::FollowPathBehavior>());
        if (pathManager.GetAIPathIDMatchingTrickPattern(trickPattern, numSpins, pathID,
                                                        &challengeSys.GetAIManager().GetAIPathID(), true))
        {
            behavior->SetTrickPattern(trickPattern);
            behavior->SetBranchMode(Sk8::AI::PathFollowing::eBranchMode_DoNotBranch);
            behavior->SetTrickSwapMode(Sk8::AI::PathFollowing::eTrickSwapMode_FollowTrickPattern);
            behavior->SetPathID(pathID);
            Binding::PushBool(lua, true);
        }
        else
        {
            behavior->SetPathID(Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().GetAIPathID());
            Binding::PushBool(lua, false);
        }
    }
    return 1;
}

/**
  \brief AI.SelectCharacters(activity, noAssetLoad = false): picks the challenge's AI characters for an activity.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB7C08
int SelectCharacters(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::Challenge::ChallengeAIManager &aiManager = Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager();
    aiManager.SelectCharacters(activity, Binding::GetBool(lua, 2, false));
    return 0;
}

/**
  \brief AI.ShuffleCharacters(activity): shuffles the challenge's AI characters.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB7D40
int ShuffleCharacters(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().ShuffleCharacters(activity);
    return 0;
}

/**
  \brief AI.CAIBackToAmbient(): does nothing (an empty stub in this build).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA4C30
int CAIBackToAmbient(lua_State *lua)
{
    return 0;
}

/**
  \brief AI.GetCharacterName(ai): the name of a challenge AI character (scripts count from 1).
  \param lua  The Lua state.
  \return     1: the name.
*/
// 0x82FB7E30
int GetCharacterName(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    Binding::PushString(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().GetCharacterName(aiID - 1));
    return 1;
}

/**
  \brief AI.GetCharacterModel(ai): the model of a challenge AI character (scripts count from 1).
  \param lua  The Lua state.
  \return     1: the model name.
*/
// 0x82FB7EF8
int GetCharacterModel(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    Binding::PushString(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().GetCharacterModel(aiID - 1));
    return 1;
}

/**
  \brief AI.GetCharacterMegarampWipeoutChance(ai): a challenge AI character's megaramp wipeout chance.
  \param lua  The Lua state.
  \return     1: the chance.
*/
// 0x82FB7FC0
int GetCharacterMegarampWipeoutChance(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    Binding::PushInt(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().GetCharacterMegarampWipeoutChance(aiID - 1));
    return 1;
}

/**
  \brief AI.GetCharacterMegarampScoreMax(ai): a challenge AI character's highest megaramp score.
  \param lua  The Lua state.
  \return     1: the score.
*/
// 0x82FB80A8
int GetCharacterMegarampScoreMax(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    Binding::PushFloat(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().GetCharacterMegarampScoreMax(aiID - 1));
    return 1;
}

/**
  \brief AI.GetCharacterMegarampScoreMin(ai): a challenge AI character's lowest megaramp score.
  \param lua  The Lua state.
  \return     1: the score.
*/
// 0x82FB8170
int GetCharacterMegarampScoreMin(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    Binding::PushFloat(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().GetCharacterMegarampScoreMin(aiID - 1));
    return 1;
}

/**
  \brief AI.EnterAiBasedChallenge(): tells the AI skater manager an AI challenge starts.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB8238
int EnterAiBasedChallenge(lua_State *lua)
{
    Sk8::AI::TheAISkaterManager::Get().EnterAiBasedChallenge();
    return 0;
}

/**
  \brief AI.ExitAiBasedChallenge(): does nothing (an empty stub in this build).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA4C40
int ExitAiBasedChallenge(lua_State *lua)
{
    return 0;
}

/**
  \brief AI.GetCharacterAnnouncerWinningIndex(ai): a challenge AI character's announcer "winning" line index.
  \param lua  The Lua state.
  \return     1: the index.
*/
// 0x82FB82B0
int GetCharacterAnnouncerWinningIndex(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    Binding::PushInt(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().GetCharacterAnnounceWinning(aiID - 1));
    return 1;
}

/**
  \brief AI.GetCharacterAnnouncerWinningPlayerContext(ai): the announcer character ID of a challenge AI
         character's "winning" lines.
  \param lua  The Lua state.
  \return     1: the ID.
*/
// 0x82FB8398
int GetCharacterAnnouncerWinningPlayerContext(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    Binding::PushInt(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().GetAnnouncerCharacterWinningId(aiID - 1));
    return 1;
}

/**
  \brief AI.GetCharacterXGamesWinningIndex(ai): a challenge AI character's X Games "winning" line index.
  \param lua  The Lua state.
  \return     1: the index.
*/
// 0x82FB8480
int GetCharacterXGamesWinningIndex(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    Binding::PushInt(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().GetCharacterXGamesWinning(aiID - 1));
    return 1;
}

/**
  \brief AI.TriggerPositiveGesture(player): makes an AI skater gesture positively.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB8568
int TriggerPositiveGesture(lua_State *lua)
{
    int skaterIndex = Binding::GetInt(lua, 1);
    Sk8::Actor *actor = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(skaterIndex);
    if (actor != NULL)
    {
        Sk8::AI::AIController *controller = actor->GetAIController();
        if (controller != NULL)
            controller->TriggerGesture(Sk8::AI::eGestureTypePositive);
    }
    return 0;
}

/**
  \brief AI.TriggerNegativeGesture(player): makes an AI skater gesture negatively.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB8638
int TriggerNegativeGesture(lua_State *lua)
{
    int skaterIndex = Binding::GetInt(lua, 1);
    Sk8::Actor *actor = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(skaterIndex);
    if (actor != NULL)
    {
        Sk8::AI::AIController *controller = actor->GetAIController();
        if (controller != NULL)
            controller->TriggerGesture(Sk8::AI::eGestureTypeNegative);
    }
    return 0;
}

/**
  \brief AI.SetAIBreadCrumbLocation(ai, location): sets the location an AI character's bread crumbs lead to.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB8708
int SetAIBreadCrumbLocation(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    Sk8::Challenge::tLocationID *locationID = Binding::GetData<Sk8::Challenge::tLocationID>(lua, 2);
    Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().SetAIBreadCrumbLocation(aiID, locationID);
    return 0;
}

/**
  \brief AI.GetCharacterPercentageWillDoABDTrick(ai): the chance that a challenge AI character does a trick
         already done (ABD); this one takes the script's index as is.
  \param lua  The Lua state.
  \return     1: the percentage.
*/
// 0x82FB8818
int GetCharacterPercentageWillDoABDTrick(lua_State *lua)
{
    int aiID = Binding::GetInt(lua, 1);
    Binding::PushInt(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager().GetPercentageWillDoABDTrick(aiID));
    return 1;
}

/**
  \brief AI.EnterAmbientSkaterChallenge(): tells the AI skater manager a challenge with ambient skaters starts.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB8900
int EnterAmbientSkaterChallenge(lua_State *lua)
{
    Sk8::AI::TheAISkaterManager::Get().EnterAmbientSkaterChallenge();
    return 0;
}

/**
  \brief AI.ExitAmbientSkaterChallenge(): tells the AI skater manager the ambient skater challenge ended.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB8978
int ExitAmbientSkaterChallenge(lua_State *lua)
{
    Sk8::AI::TheAISkaterManager::Get().ExitAmbientSkaterChallenge();
    return 0;
}

/**
  \brief AI.GetIfSkaterIsRegularStance(player): whether a skater's natural stance is regular (true when there is
         no such skater).
  \param lua  The Lua state.
  \return     1: the answer.
*/
// 0x82FB89F0
int GetIfSkaterIsRegularStance(lua_State *lua)
{
    int skaterIndex = Binding::GetInt(lua, 1);
    bool isRegular = true;
    Sk8::Actor *actor = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(skaterIndex);
    if (actor != NULL)
        isRegular = actor->GetNaturalStance() == Sk8::Skater::REGULAR;
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptRegularStance, skaterIndex, isRegular);)
    Binding::PushBool(lua, isRegular);
    return 1;
}

/**
  \brief AI.SpawnSkaterRegular(player, regular): sets the foot forward a skater spawns with: directly for an AI
         skater, through cMsgSetSpawnStance otherwise.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBF108
int SpawnSkaterRegular(lua_State *lua)
{
    int skaterIndex = Binding::GetInt(lua, 1);
    bool regular = Binding::GetBool(lua, 2);
    Sk8::Actor *actor = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(skaterIndex);
    if (actor != NULL)
    {
        if (actor->GetAIController() != NULL)
        {
            actor->SpawnFootForwardStance(regular ? Sk8::Skater::FOOTFORWARD_LEFT : Sk8::Skater::FOOTFORWARD_RIGHT);
            return 0;
        }
        cMsgSetSpawnStance msg(regular ? Sk8::Skater::FOOTFORWARD_LEFT : Sk8::Skater::FOOTFORWARD_RIGHT);
        Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }
    return 0;
}

} // namespace ModuleAI

/**
  \brief Registers the AI module's functions in the global table AI.
  \param lua  The Lua state.
*/
// 0x82FC0DD8
void BindModuleAI(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "SpawnAI", ModuleAI::SpawnAI },
        { Binding::BIND::TYPE_FUNC, "SpawnAIAtLocation", ModuleAI::SpawnAIAtLocation },
        { Binding::BIND::TYPE_FUNC, "UnspawnAI", ModuleAI::UnspawnAI },
        { Binding::BIND::TYPE_FUNC, "GetPathCount", ModuleAI::GetPathCount },
        { Binding::BIND::TYPE_FUNC, "LoadPaths", ModuleAI::LoadPaths },
        { Binding::BIND::TYPE_FUNC, "LoadSKATEProPaths", ModuleAI::LoadSKATEProPaths },
        { Binding::BIND::TYPE_FUNC, "UnloadPaths", ModuleAI::UnloadPaths },
        { Binding::BIND::TYPE_FUNC, "FilterPaths", ModuleAI::FilterPaths },
        { Binding::BIND::TYPE_FUNC, "FilterReset", ModuleAI::FilterReset },
        { Binding::BIND::TYPE_FUNC, "StartPath", ModuleAI::StartPath },
        { Binding::BIND::TYPE_FUNC, "StreamTeleportLocalPlayer", ModuleAI::StreamTeleportLocalPlayer },
        { Binding::BIND::TYPE_FUNC, "RepositionAI", ModuleAI::RepositionAI },
        { Binding::BIND::TYPE_FUNC, "RepositionAIAtOneOrOther", ModuleAI::RepositionAIAtOneOrOther },
        { Binding::BIND::TYPE_FUNC, "ResetPlayersPosition", ModuleAI::ResetPlayersPosition },
        { Binding::BIND::TYPE_FUNC, "ForceLocalPlayerStop", ModuleAI::ForceLocalPlayerStop },
        { Binding::BIND::TYPE_FUNC, "ForceLocalPlayerAndAIStop", ModuleAI::ForceLocalPlayerAndAIStop },
        { Binding::BIND::TYPE_FUNC, "SwitchOffFollowMeRubberBanding", ModuleAI::SwitchOffFollowMeRubberBanding },
        { Binding::BIND::TYPE_FUNC, "PinAI", ModuleAI::PinAI },
        { Binding::BIND::TYPE_FUNC, "UnpinAI", ModuleAI::UnpinAI },
        { Binding::BIND::TYPE_FUNC, "ClearBehavior", ModuleAI::ClearBehavior },
        { Binding::BIND::TYPE_FUNC, "FollowTrickPattern", ModuleAI::FollowTrickPattern },
        { Binding::BIND::TYPE_FUNC, "SelectCharacters", ModuleAI::SelectCharacters },
        { Binding::BIND::TYPE_FUNC, "ShuffleCharacters", ModuleAI::ShuffleCharacters },
        { Binding::BIND::TYPE_FUNC, "CAIBackToAmbient", ModuleAI::CAIBackToAmbient },
        { Binding::BIND::TYPE_FUNC, "GetCharacterName", ModuleAI::GetCharacterName },
        { Binding::BIND::TYPE_FUNC, "GetCharacterModel", ModuleAI::GetCharacterModel },
        { Binding::BIND::TYPE_FUNC, "GetCharacterMegarampWipeoutChance", ModuleAI::GetCharacterMegarampWipeoutChance },
        { Binding::BIND::TYPE_FUNC, "GetCharacterMegarampScoreMax", ModuleAI::GetCharacterMegarampScoreMax },
        { Binding::BIND::TYPE_FUNC, "GetCharacterMegarampScoreMin", ModuleAI::GetCharacterMegarampScoreMin },
        { Binding::BIND::TYPE_FUNC, "GetCharacterPercentageWillDoABDTrick", ModuleAI::GetCharacterPercentageWillDoABDTrick },
        { Binding::BIND::TYPE_FUNC, "EnterAiBasedChallenge", ModuleAI::EnterAiBasedChallenge },
        { Binding::BIND::TYPE_FUNC, "ExitAiBasedChallenge", ModuleAI::ExitAiBasedChallenge },
        { Binding::BIND::TYPE_FUNC, "GetCharacterAnnouncerWinningIndex", ModuleAI::GetCharacterAnnouncerWinningIndex },
        { Binding::BIND::TYPE_FUNC, "GetCharacterAnnouncerWinningPlayerContext", ModuleAI::GetCharacterAnnouncerWinningPlayerContext },
        { Binding::BIND::TYPE_FUNC, "GetCharacterXGamesWinningIndex", ModuleAI::GetCharacterXGamesWinningIndex },
        { Binding::BIND::TYPE_FUNC, "TriggerPositiveGesture", ModuleAI::TriggerPositiveGesture },
        { Binding::BIND::TYPE_FUNC, "TriggerNegativeGesture", ModuleAI::TriggerNegativeGesture },
        { Binding::BIND::TYPE_FUNC, "SetAIBreadCrumbLocation", ModuleAI::SetAIBreadCrumbLocation },
        { Binding::BIND::TYPE_FUNC, "EnterAmbientSkaterChallenge", ModuleAI::EnterAmbientSkaterChallenge },
        { Binding::BIND::TYPE_FUNC, "ExitAmbientSkaterChallenge", ModuleAI::ExitAmbientSkaterChallenge },
        { Binding::BIND::TYPE_FUNC, "GetIfSkaterIsRegularStance", ModuleAI::GetIfSkaterIsRegularStance },
        { Binding::BIND::TYPE_FUNC, "SpawnSkaterRegular", ModuleAI::SpawnSkaterRegular },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "AI", binding);
}

} // namespace Lua
