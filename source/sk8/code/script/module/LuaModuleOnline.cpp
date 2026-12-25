// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Online module: network game state, the online skaters (names, scores, disconnections, the local player),
/// spawning and warping the local skater, and leaving or completing an online challenge.

#include "be/be_players.h"
#include "challenge/challengestatus.h"
#include "challenge/locationmanager.h"
#include "challenge/online/challengeonlinemanager.h"
#include "challenge/sk8challengesystem.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgspawnplayer.h"
#include "generated/eventsys/messages/cmsgteleport.h"
#include "generated/eventsys/messages/cmsgunspawnplayer.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/sk8appman.h"
#include "net/NetUtil.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace ModuleOnline {

/// Player slots of the players back end that GetNumOnlineSkaters checks.
#define ONLINE_PLAYER_SLOTS 6
/// Peer id of an empty player slot.
#define INVALID_PEER_ID -1

/**
  \brief Online.IsOnline(): tells whether this is a network game.
  \param lua  The Lua state.
  \return     1 (the boolean result).
*/
// 0x82FB4FF0
int IsOnline(lua_State *lua)
{
    Binding::PushBool(lua, Sk8::TheSimulation::Get().IsNetworkGame());
    return 1;
}

/**
  \brief Online.GetSkaterName(index): the network name of a player.
  \param lua  The Lua state.
  \return     1 (the name).
*/
// 0x82FA3D18
// (#line: the print reports line 46, as in the original file.)
int GetSkaterName(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    const char *name = Sk8::Net::GetPeerName(
        static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS))
            ->GetPlayerPeerID(playerIndex));
    Binding::PushString(lua, name);
#line 46
    XCORE_SPAM("skater %i name: %s %% \n", playerIndex, name);
    return 1;
}

/**
  \brief Online.LeaveGame(): tells the game flow to leave the online game of the current challenge.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FC0538
int LeaveGame(lua_State *lua)
{
    Sk8::Net::Ptr<Sk8::Flow::StateMessage> msg = new Sk8::Flow::StateMessage_ChallengeLeaveGame();
    Sk8::SK8App->GetFlowMan().SendMessage(msg);
    return 0;
}

/**
  \brief Online.SwitchCamera(index): makes a skater the local one (the one the camera follows).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB5088
int SwitchCamera(lua_State *lua)
{
    int skaterIndex = Binding::GetInt(lua, 1);
    Sk8::TheSimulation::Get().GetSkaterManager().SetLocalIndex(skaterIndex);
    return 0;
}

/**
  \brief Online.GetLocalPlayerID(): the local player's index: the online manager's in a network game, else the
         skater manager's local skater.
  \param lua  The Lua state.
  \return     1 (the index).
*/
// 0x82FB5138
int GetLocalPlayerID(lua_State *lua)
{
    int localPlayerID = Sk8::TheSimulation::Get().GetSkaterManager().GetLocalIndex();
    if (Sk8::TheSimulation::Get().IsNetworkGame())
        localPlayerID = Sk8::TheSimulation::Get().GetChallengeSys().GetOnlineManager().GetLocalPlayerIndex();
    Binding::PushInt(lua, localPlayerID);
    return 1;
}

/**
  \brief Online.WarpPlayerBackToSpawnPostion(spawnIndex): teleports the local skater to a spawn location.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBE170
int WarpPlayerBackToSpawnPostion(lua_State *lua)
{
    int spawnIndex = Binding::GetInt(lua, 1);
    // Bound to a reference (the PDB has no stack local for it): the message copies the returned temporary.
    const rw::math::vpu::Matrix44Affine &spawnTransform =
        Sk8::TheSimulation::Get().GetLocationManager().GetSpawnLocation(spawnIndex);
    cMsgTeleport msg(spawnTransform);
    Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    return 0;
}

/**
  \brief Online.SpawnLocalPlayer(spawn): spawns (true) or unspawns (false) the local skater.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBE318
int SpawnLocalPlayer(lua_State *lua)
{
    if (Binding::GetBool(lua, 1))
    {
        cMsgSpawnPlayer msg;
        Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }
    else
    {
        cMsgUnspawnPlayer msg;
        Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }

    return 0;
}

/**
  \brief Online.SetPlayerScore(index, score): sets a skater's current score in the challenge status and marks the
         ranking for an update.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB52B0
int SetPlayerScore(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    int score = Binding::GetInt(lua, 2);
    Sk8::Challenge::cChallengeStatus &status = Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus();
    status.GetSkaterInfo(playerIndex).SetScore(score);
    status.SetRankingDF(true);
    return 0;
}

/**
  \brief Online.GetNumOnlineSkaters(): how many player slots hold a network peer (0 outside a network game).
  \param lua  The Lua state.
  \return     1 (the count).
*/
// 0x82FB53C8
int GetNumOnlineSkaters(lua_State *lua)
{
    int numSkaters = 0;
    const Sk8::BE::PlayersBackEnd *players =
        static_cast<const Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    if (Sk8::TheSimulation::Get().IsNetworkGame())
    {
        for (int playerIndex = 0; playerIndex < ONLINE_PLAYER_SLOTS; ++playerIndex)
        {
            if (players->GetPlayerPeerID(playerIndex) != INVALID_PEER_ID)
                ++numSkaters;
        }
    }

    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptOnlineSkaters, -1, numSkaters);)
    Binding::PushInt(lua, numSkaters);
    return 1;
}

/**
  \brief Online.OnlineChallengeComplete(): in a network game, tells the game flow that the challenge is complete.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FC06A0
int OnlineChallengeComplete(lua_State *lua)
{
    if (Sk8::TheSimulation::Get().IsNetworkGame())
    {
        Sk8::Net::Ptr<Sk8::Flow::StateMessage> msg = new Sk8::Flow::StateMessage_ChallengeComplete();
        Sk8::SK8App->GetFlowMan().SendMessage(msg);
    }

    return 0;
}

/**
  \brief Online.IsPlayerDisconnected(index): tells whether a player has disconnected (false outside a network game).
  \param lua  The Lua state.
  \return     1 (the boolean result).
*/
// 0x82FB54A8
int IsPlayerDisconnected(lua_State *lua)
{
    bool isDisconnected = false;
    int playerIndex = Binding::GetInt(lua, 1);
    if (Sk8::TheSimulation::Get().IsNetworkGame())
    {
        isDisconnected =
            static_cast<const Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS))
                ->GetPlayerIsDisconnected(playerIndex);
    }

    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptPlayerDisconnected, playerIndex, isDisconnected);)
    Binding::PushBool(lua, isDisconnected);
    return 1;
}

} // namespace ModuleOnline

/**
  \brief Registers the Online module's functions with a Lua state.
  \param lua  The Lua state.
*/
// 0x82FC0858
void BindModuleOnline(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "IsOnline", ModuleOnline::IsOnline },
        { Binding::BIND::TYPE_FUNC, "LeaveGame", ModuleOnline::LeaveGame },
        { Binding::BIND::TYPE_FUNC, "SwitchCamera", ModuleOnline::SwitchCamera },
        { Binding::BIND::TYPE_FUNC, "GetLocalPlayerID", ModuleOnline::GetLocalPlayerID },
        { Binding::BIND::TYPE_FUNC, "WarpPlayerBackToSpawnPostion", ModuleOnline::WarpPlayerBackToSpawnPostion },
        { Binding::BIND::TYPE_FUNC, "SpawnLocalPlayer", ModuleOnline::SpawnLocalPlayer },
        { Binding::BIND::TYPE_FUNC, "GetNumOnlineSkaters", ModuleOnline::GetNumOnlineSkaters },
        { Binding::BIND::TYPE_FUNC, "OnlineChallengeComplete", ModuleOnline::OnlineChallengeComplete },
        { Binding::BIND::TYPE_FUNC, "IsPlayerDisconnected", ModuleOnline::IsPlayerDisconnected },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Online", binding);
}

} // namespace Lua
