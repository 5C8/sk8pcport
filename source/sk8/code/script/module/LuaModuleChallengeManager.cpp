// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua ChallengeManager module: mission back end results and times, the challenge status (skaters, waypoints,
/// laps, finish states, rounds), player options and spawning.

#include "be/be.h"
#include "be/be_players.h"
#include "be/missions/be_filmmission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/challengestatus.h"
#include "challenge/sk8challengesystem.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgsetplayer.h"
#include "generated/eventsys/messages/cmsgspawnplayer.h"
#include "generated/eventsys/messages/cmsgunspawnplayer.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/sk8appman.h"
#include "net/NetUtil.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace ModuleChallengeManager {

/// Player slots GetNumHumanSkaters checks (the binary's loop bound).
enum { kNumPlayerSlots = 6 };

/**
  \brief ChallengeManager.UpdateBackEndScore(score): sets the active mission's current score.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA3350
// (#line: the print reports line 46, as in the original file.)
int UpdateBackEndScore(lua_State *lua)
{
    int score = Binding::GetInt(lua, 1);
    if (Sk8::BE::MissionBackEndManager::GetActiveMission() != NULL)
    {
        Sk8::BE::MissionBackEndManager::GetActiveMission()->SetCurrentScore(score);
    }
    else
    {
#line 46
        XCORE_PRINT("Challenge", "UpdateBackEndScore called when no active mission present! Check the order of setup in neutrino script!\n");
    }
    return 0;
}

/**
  \brief ChallengeManager.TellBackEndInReplay(): tells the film mission a replay is running.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA33E8
int TellBackEndInReplay(lua_State *lua)
{
    Sk8::BE::MissionBackEndManager::GetFilmMission()->SetInReplay(true);
    return 0;
}

/**
  \brief ChallengeManager.TellBackEndNotInReplay(): tells the film mission the replay has ended.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA3420
int TellBackEndNotInReplay(lua_State *lua)
{
    Sk8::BE::MissionBackEndManager::GetFilmMission()->SetInReplay(false);
    return 0;
}

/**
  \brief ChallengeManager.TellBackEndChallengeWon(): sets the active mission's result to a win.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA3458
int TellBackEndChallengeWon(lua_State *lua)
{
    Sk8::BE::MissionBackEndManager::GetActiveMission()->SetEndResult(true);
    return 0;
}

/**
  \brief ChallengeManager.TellBackEndChallengeLost(): sets the active mission's result to a loss.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA3490
int TellBackEndChallengeLost(lua_State *lua)
{
    Sk8::BE::MissionBackEndManager::GetActiveMission()->SetEndResult(false);
    return 0;
}

/**
  \brief ChallengeManager.SetManualsAreConnectors(enable, playerIndex): whether manuals connect a player's combos.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA34C8
int SetManualsAreConnectors(lua_State *lua)
{
    bool manualsAreConnectors = Binding::GetBool(lua, 1);
    int playerIndex = Binding::GetInt(lua, 2);
    Sk8::BE::PlayersBackEnd *players =
        static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    players->SetManualsAreConnectors(playerIndex, manualsAreConnectors);
    return 0;
}

/**
  \brief ChallengeManager.SetResetSequence(enable, playerIndex): whether a player's trick sequence resets.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA3580
int SetResetSequence(lua_State *lua)
{
    bool resetSequence = Binding::GetBool(lua, 1);
    int playerIndex = Binding::GetInt(lua, 2);
    Sk8::BE::PlayersBackEnd *players =
        static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    players->SetResetSequence(playerIndex, resetSequence);
    return 0;
}

/**
  \brief ChallengeManager.SetResetScoring(enable, playerIndex): whether a player's scoring resets.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA3638
int SetResetScoring(lua_State *lua)
{
    bool resetScoring = Binding::GetBool(lua, 1);
    int playerIndex = Binding::GetInt(lua, 2);
    Sk8::BE::PlayersBackEnd *players =
        static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    players->SetResetScoring(playerIndex, resetScoring);
    return 0;
}

/**
  \brief ChallengeManager.SetTriggeredFilmTutorial(triggered): records whether the film tutorial was triggered.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA36F0
int SetTriggeredFilmTutorial(lua_State *lua)
{
    bool triggered = Binding::GetBool(lua, 1);
    Sk8::BE::MissionBackEndManager::GetFilmMission()->SetTriggeredFilmTutorial(triggered);
    return 0;
}

/**
  \brief ChallengeManager.GetTriggeredFilmTutorial(): whether the film tutorial was triggered.
  \param lua  The Lua state.
  \return     1: the flag.
*/
// 0x82FA3788
int GetTriggeredFilmTutorial(lua_State *lua)
{
    Binding::PushBool(lua, Sk8::BE::MissionBackEndManager::GetFilmMission()->GetTriggeredFilmTutorial());
    return 1;
}

/**
  \brief ChallengeManager.UpdateBackEndTotalMissionTime(time): sets the active mission's total time.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA37E0
int UpdateBackEndTotalMissionTime(lua_State *lua)
{
    float totalTime = Binding::GetFloat(lua, 1);
    if (Sk8::BE::MissionBackEndManager::GetActiveMission() != NULL)
        Sk8::BE::MissionBackEndManager::GetActiveMission()->SetTotalTime(totalTime);
    return 0;
}

/**
  \brief ChallengeManager.GetSkaterCount(): the number of skaters in the challenge.
  \param lua  The Lua state.
  \return     1: the count.
*/
// 0x82FB3948
int GetSkaterCount(lua_State *lua)
{
    Binding::PushInt(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().GetNumSkaters());
    return 1;
}

/**
  \brief ChallengeManager.GetNumHumanSkaters(): the number of human players.
  \param lua  The Lua state.
  \return     1: the count.
*/
// 0x82FA3888
int GetNumHumanSkaters(lua_State *lua)
{
    int humanCount = 0;
    const Sk8::BE::PlayersBackEnd *players =
        static_cast<const Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    for (int playerIndex = 0; playerIndex < kNumPlayerSlots; ++playerIndex)
    {
        if (players->GetPlayerType(playerIndex) == Sk8::BE::PT_Human)
            ++humanCount;
    }
    Binding::PushInt(lua, humanCount);
    return 1;
}

/**
  \brief ChallengeManager.GetSkaterName(playerIndex): the network peer name of a player.
  \param lua  The Lua state.
  \return     1: the name.
*/
// 0x82FA3918
// (#line: the spam message reports line 203, as in the original file.)
int GetSkaterName(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    const Sk8::BE::PlayersBackEnd *players =
        static_cast<const Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    const char *name = Sk8::Net::GetPeerName(players->GetPlayerPeerID(playerIndex));
    Binding::PushString(lua, name);
#line 203
    XCORE_SPAM("skater %i name: %s %% \n", playerIndex, name);
    return 1;
}

/**
  \brief ChallengeManager.SetPlayerScore(playerIndex, score): sets a skater's score and marks the rankings dirty.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB3A10
int SetPlayerScore(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    int score = Binding::GetInt(lua, 2);
    Sk8::Challenge::cChallengeStatus &status = Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus();
    status.SetSkaterScore(playerIndex, score);
    status.SetRankingDF(true);
    return 0;
}

/**
  \brief ChallengeManager.SetExpiringTimer(timerID): the timer whose expiry ends the challenge.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB3AF8
int SetExpiringTimer(lua_State *lua)
{
    int timerID = Binding::GetInt(lua, 1);
    Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().SetExpiringTimer(timerID);
    return 0;
}

/**
  \brief ChallengeManager.NotifyPlayerHitWayPoint(playerIndex, wayPointIndex): a player passed a waypoint.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB3BA8
int NotifyPlayerHitWayPoint(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    int wayPointIndex = Binding::GetInt(lua, 2);
    Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().PlayerHitWayPoint(playerIndex, wayPointIndex);
    return 0;
}

/**
  \brief ChallengeManager.NotifyPlayerNextWayPoint(playerIndex, wayPointIndex): sets a player's next waypoint.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB3C80
int NotifyPlayerNextWayPoint(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    int wayPointIndex = Binding::GetInt(lua, 2);
    Sk8::Challenge::cChallengeStatus &status = Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus();
    status.GetSkaterInfo(playerIndex).SetNextWayPoint(wayPointIndex);
    return 0;
}

/**
  \brief ChallengeManager.NotifyNumMissedWayPoint(playerIndex, count): a player missed waypoints.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB3D90
int NotifyNumMissedWayPoint(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    int missedCount = Binding::GetInt(lua, 2);
    Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().PlayerMissedWayPoints(playerIndex, missedCount);
    return 0;
}

/**
  \brief ChallengeManager.NotifyLapFinished(playerIndex, laps): sets a player's completed lap count.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB3E68
int NotifyLapFinished(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    int lapsCompleted = Binding::GetInt(lua, 2);
    Sk8::Challenge::cChallengeStatus &status = Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus();
    status.GetSkaterInfo(playerIndex).SetLapsCompleted(lapsCompleted);
    return 0;
}

/**
  \brief ChallengeManager.NotifyPlayerDNF(playerIndex): a player did not finish; records the challenge time.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB3F78
int NotifyPlayerDNF(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    Sk8::Challenge::cChallengeStatus &status = Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus();
    Sk8::Challenge::SkaterInfo &skaterInfo = status.GetSkaterInfo(playerIndex);
    skaterInfo.SetIsDNF(true);
    skaterInfo.SetRawChallengeTime(status.GetChallengeTime());
    return 0;
}

/**
  \brief ChallengeManager.NotifyPlayerDQF(playerIndex): a player was disqualified; records the challenge time.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB4080
int NotifyPlayerDQF(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    Sk8::Challenge::cChallengeStatus &status = Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus();
    Sk8::Challenge::SkaterInfo &skaterInfo = status.GetSkaterInfo(playerIndex);
    skaterInfo.SetIsDQF(true);
    skaterInfo.SetRawChallengeTime(status.GetChallengeTime());
    return 0;
}

/**
  \brief ChallengeManager.NotifyPlayerFinished(playerIndex): a player finished; records the challenge time.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB4188
int NotifyPlayerFinished(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    Sk8::Challenge::cChallengeStatus &status = Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus();
    Sk8::Challenge::SkaterInfo &skaterInfo = status.GetSkaterInfo(playerIndex);
    skaterInfo.SetIsFinished(true);
    skaterInfo.SetRawChallengeTime(status.GetChallengeTime());
    return 0;
}

/**
  \brief ChallengeManager.SetupChallengeStatus(): sets the challenge status up for a new challenge.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB4290
int SetupChallengeStatus(lua_State *lua)
{
    Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().SetupChallenge();
    return 0;
}

/**
  \brief ChallengeManager.PurgeChallengeStatus(): clears the challenge status.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB4350
int PurgeChallengeStatus(lua_State *lua)
{
    Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().PurgeChallenge();
    return 0;
}

/**
  \brief ChallengeManager.FinalizeChallengeResult(): finalizes the result; in a network game, also tells the flow
         the challenge is complete (StateMessage_ChallengeComplete).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FC0300
int FinalizeChallengeResult(lua_State *lua)
{
    Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().FinalizeResult();
    if (Sk8::TheSimulation::Get().IsNetworkGame())
    {
        Sk8::Net::Ptr<Sk8::Flow::StateMessage> msg(new Sk8::Flow::StateMessage_ChallengeComplete());
        Sk8::SK8App->GetFlowMan().SendMessage(msg);
    }
    return 0;
}

/**
  \brief ChallengeManager.ChallengeStart(): starts the challenge (status timing).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB4410
int ChallengeStart(lua_State *lua)
{
    Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().ChallengeStart();
    return 0;
}

/**
  \brief ChallengeManager.ChallengeStop(): stops the challenge (status timing).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB44D0
int ChallengeStop(lua_State *lua)
{
    Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().ChallengeStop();
    return 0;
}

/**
  \brief ChallengeManager.ChallengeResetProgress(): resets the skaters' progress in the challenge.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB4590
int ChallengeResetProgress(lua_State *lua)
{
    Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().ResetProgress();
    return 0;
}

/**
  \brief ChallengeManager.GetChallengeTime(): the challenge time (race time plus penalties).
  \param lua  The Lua state.
  \return     1: the time.
*/
// 0x82FB4650
int GetChallengeTime(lua_State *lua)
{
    Binding::PushFloat(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().GetChallengeTime());
    return 1;
}

/**
  \brief ChallengeManager.GetPlayerWon(): the player ranked first.
  \param lua  The Lua state.
  \return     1: the player ID.
*/
// 0x82FB4700
int GetPlayerWon(lua_State *lua)
{
    Binding::PushInt(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().GetPlayerIDByRank(0));
    return 1;
}

/**
  \brief ChallengeManager.GetAllHumanFinished(): whether every human player has finished.
  \param lua  The Lua state.
  \return     1: the flag.
*/
// 0x82FB4800
int GetAllHumanFinished(lua_State *lua)
{
    Binding::PushBool(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().GetAllHumanFinished());
    return 1;
}

/**
  \brief ChallengeManager.SetCurrentRound(round): sets the challenge's current round.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB48C0
int SetCurrentRound(lua_State *lua)
{
    int round = Binding::GetInt(lua, 1);
    Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().SetCurrentRound(round);
    return 0;
}

/**
  \brief ChallengeManager.SetLastGateTimeBonus(bonus): the time bonus of the last gate passed.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB4970
int SetLastGateTimeBonus(lua_State *lua)
{
    float timeBonus = Binding::GetFloat(lua, 1);
    Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().SetLastGateTimeBonus(timeBonus);
    return 0;
}

/**
  \brief ChallengeManager.SetPlayer(playerIndex): broadcasts cMsgSetPlayer.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBDED0
int SetPlayer(lua_State *lua)
{
    cMsgSetPlayer msg(Binding::GetInt(lua, 1));
    Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    return 0;
}

/**
  \brief ChallengeManager.SpawnPlayer(spawn): spawns (cMsgSpawnPlayer) or unspawns (cMsgUnspawnPlayer) the player.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBDFB8
int SpawnPlayer(lua_State *lua)
{
    if (Binding::GetBool(lua, 1))
    {
        cMsgSpawnPlayer msg;
        Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }
    else
    {
        cMsgUnspawnPlayer unspawnMsg;
        Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(unspawnMsg);
    }
    return 0;
}

/**
  \brief ChallengeManager.SwitchCamera(playerIndex): makes a skater the local (viewed) one.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB4A88
int SwitchCamera(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    Sk8::TheSimulation::Get().GetSkaterManager().SetLocalIndex(playerIndex);
    return 0;
}

} // namespace ModuleChallengeManager

/**
  \brief Registers the ChallengeManager module's functions in the global table ChallengeManager.
  \param lua  The Lua state.
*/
// 0x82FC0518
void BindModuleChallengeManager(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "UpdateBackEndScore", ModuleChallengeManager::UpdateBackEndScore },
        { Binding::BIND::TYPE_FUNC, "TellBackEndInReplay", ModuleChallengeManager::TellBackEndInReplay },
        { Binding::BIND::TYPE_FUNC, "TellBackEndNotInReplay", ModuleChallengeManager::TellBackEndNotInReplay },
        { Binding::BIND::TYPE_FUNC, "TellBackEndChallengeWon", ModuleChallengeManager::TellBackEndChallengeWon },
        { Binding::BIND::TYPE_FUNC, "TellBackEndChallengeLost", ModuleChallengeManager::TellBackEndChallengeLost },
        { Binding::BIND::TYPE_FUNC, "SetManualsAreConnectors", ModuleChallengeManager::SetManualsAreConnectors },
        { Binding::BIND::TYPE_FUNC, "SetResetSequence", ModuleChallengeManager::SetResetSequence },
        { Binding::BIND::TYPE_FUNC, "SetResetScoring", ModuleChallengeManager::SetResetScoring },
        { Binding::BIND::TYPE_FUNC, "UpdateBackEndTotalMissionTime", ModuleChallengeManager::UpdateBackEndTotalMissionTime },
        { Binding::BIND::TYPE_FUNC, "SetTriggeredFilmTutorial", ModuleChallengeManager::SetTriggeredFilmTutorial },
        { Binding::BIND::TYPE_FUNC, "GetTriggeredFilmTutorial", ModuleChallengeManager::GetTriggeredFilmTutorial },
        { Binding::BIND::TYPE_FUNC, "GetSkaterCount", ModuleChallengeManager::GetSkaterCount },
        { Binding::BIND::TYPE_FUNC, "GetSkaterName", ModuleChallengeManager::GetSkaterName },
        { Binding::BIND::TYPE_FUNC, "SetPlayerScore", ModuleChallengeManager::SetPlayerScore },
        { Binding::BIND::TYPE_FUNC, "SetExpiringTimer", ModuleChallengeManager::SetExpiringTimer },
        { Binding::BIND::TYPE_FUNC, "SetupChallengeStatus", ModuleChallengeManager::SetupChallengeStatus },
        { Binding::BIND::TYPE_FUNC, "PurgeChallengeStatus", ModuleChallengeManager::PurgeChallengeStatus },
        { Binding::BIND::TYPE_FUNC, "NotifyPlayerHitWayPoint", ModuleChallengeManager::NotifyPlayerHitWayPoint },
        { Binding::BIND::TYPE_FUNC, "NotifyPlayerNextWayPoint", ModuleChallengeManager::NotifyPlayerNextWayPoint },
        { Binding::BIND::TYPE_FUNC, "NotifyNumMissedWayPoint", ModuleChallengeManager::NotifyNumMissedWayPoint },
        { Binding::BIND::TYPE_FUNC, "NotifyLapFinished", ModuleChallengeManager::NotifyLapFinished },
        { Binding::BIND::TYPE_FUNC, "NotifyPlayerDNF", ModuleChallengeManager::NotifyPlayerDNF },
        { Binding::BIND::TYPE_FUNC, "NotifyPlayerDQF", ModuleChallengeManager::NotifyPlayerDQF },
        { Binding::BIND::TYPE_FUNC, "NotifyPlayerFinished", ModuleChallengeManager::NotifyPlayerFinished },
        { Binding::BIND::TYPE_FUNC, "FinalizeChallengeResult", ModuleChallengeManager::FinalizeChallengeResult },
        { Binding::BIND::TYPE_FUNC, "ChallengeStart", ModuleChallengeManager::ChallengeStart },
        { Binding::BIND::TYPE_FUNC, "ChallengeResetProgress", ModuleChallengeManager::ChallengeResetProgress },
        { Binding::BIND::TYPE_FUNC, "ChallengeStop", ModuleChallengeManager::ChallengeStop },
        { Binding::BIND::TYPE_FUNC, "GetPlayerWon", ModuleChallengeManager::GetPlayerWon },
        { Binding::BIND::TYPE_FUNC, "GetAllHumanFinished", ModuleChallengeManager::GetAllHumanFinished },
        { Binding::BIND::TYPE_FUNC, "SetCurrentRound", ModuleChallengeManager::SetCurrentRound },
        { Binding::BIND::TYPE_FUNC, "SetLastGateTimeBonus", ModuleChallengeManager::SetLastGateTimeBonus },
        { Binding::BIND::TYPE_FUNC, "SetPlayer", ModuleChallengeManager::SetPlayer },
        { Binding::BIND::TYPE_FUNC, "SpawnPlayer", ModuleChallengeManager::SpawnPlayer },
        { Binding::BIND::TYPE_FUNC, "GetNumHumanSkaters", ModuleChallengeManager::GetNumHumanSkaters },
        { Binding::BIND::TYPE_FUNC, "SwitchCamera", ModuleChallengeManager::SwitchCamera },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "ChallengeManager", binding);
}

} // namespace Lua
