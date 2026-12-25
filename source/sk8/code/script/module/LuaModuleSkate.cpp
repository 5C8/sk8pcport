// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Skate module: skate (trick and trick sequence) challenges: trick pattern matching, the scratch-pad
/// pattern, player ranks/scores/orders and the AI skater's path.

#include "ai/skater/aicontroller.h"
#include "ai/skater/behaviors/followpathbehavior.h"
#include "be/be_players.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_skatemission.h"
#include "challenge/ai/challengeaimanager.h"
#include "challenge/sk8challengesystem.h"
#include "command/commanddata.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "scaffold/util/singletonholder.h"
#include "score/scoringinterface.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

#include <stdlib.h>
#include <time.h>






namespace Lua {
namespace Binding {

/**
  \brief Fills the enum table of Sk8::Challenge::eSkateChallengeType.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA3DC0
// (#line: the assert reports line 42, as in the original file.)
template <>
int BindEnum<Sk8::Challenge::eSkateChallengeType>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 42
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Trick", Sk8::Challenge::eSkateChallengeType_Trick);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TrickSequence", Sk8::Challenge::eSkateChallengeType_TrickSequence);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TrickType", Sk8::Challenge::eSkateChallengeType_TrickType);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TrickTypeSequence", Sk8::Challenge::eSkateChallengeType_TrickTypeSequence);
    return 0;
}

} // namespace Binding

namespace ModuleSkate {

typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

/// Percent chances (out of 100) that an NPC and the user land a trick (NPCAttemptTrick, UserAttemptTrick).
enum
{
    kNPCTrickSuccessThreshold = 50,
    kUserTrickSuccessThreshold = 25
};

/**
  \brief Skate.NPCAttemptTrick(): rolls whether an NPC lands its trick (50%).
  \param lua  The Lua state.
  \return     1 (whether the trick succeeds).
*/
// 0x82FA3EF8
int NPCAttemptTrick(lua_State *lua)
{
    srand(static_cast<unsigned int>(time(NULL)));
    lua_pushboolean(lua, rand() % 100 + 1 > kNPCTrickSuccessThreshold ? true : false);
    return 1;
}

/**
  \brief Skate.UserAttemptTrick(): rolls whether the user lands a trick (75%).
  \param lua  The Lua state.
  \return     1 (whether the trick succeeds).
*/
// 0x82FA3F98
int UserAttemptTrick(lua_State *lua)
{
    srand(static_cast<unsigned int>(time(NULL)));
    lua_pushboolean(lua, rand() % 100 + 1 > kUserTrickSuccessThreshold ? true : false);
    return 1;
}

/**
  \brief Skate.ResetSkateTrackers(): clears the skate mission's tracked tricks and sequences.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA4038
int ResetSkateTrackers(lua_State *lua)
{
    Sk8::BE::MissionBackEndManager::GetSkateMission()->ResetSkateTrackers();
    SK8_ONLINE(Sk8Online::ScriptActivePlayer(0);)
    return 0;
}

/**
  \brief Skate.MatchedPattern(playerID, challengeType): whether the last air of a player's skater matched the
         skate mission's pattern; for single tricks (Trick, TrickType) its 180 spin count must also equal the
         one the pattern was completed with.
  \param lua  The Lua state, with the player id and the eSkateChallengeType as arguments.
  \return     1 (whether the pattern matched; false when no skater has that player id).
*/
// 0x82FB5768
int MatchedPattern(lua_State *lua)
{
    int playerID = Binding::GetInt(lua, 1);
    int challengeType = Binding::GetInt(lua, 2);
    bool matched = false;
#line 109
    XCORE_PRINT("Challenge", "MatchedPattern - Looking for actor with id %i\n", playerID);
    const Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
    for (unsigned int skaterIndex = 0; skaterIndex < skaterManager.GetCount(); ++skaterIndex)
    {
        const Sk8::Actor *skater = skaterManager.GetActor(skaterIndex);
        if (skater->GetPlayerID() != playerID)
            continue;

#line 119
        XCORE_PRINT("Challenge", "MatchedPattern - Found actor\n");
        const Sk8::Physics::PhysOut *physOut = skater->GetPhysOut();
#line 124
        XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, AirFinished));
        const Sk8::Score::AirPeriodData &airData = physOut->GetScoring2()->GetAirFinishedData();
        int spin180Count = airData.mPlayerSpin180Count >= 0 ? airData.mPlayerSpin180Count : -airData.mPlayerSpin180Count;
        switch (challengeType)
        {
            case Sk8::Challenge::eSkateChallengeType_Trick:
            case Sk8::Challenge::eSkateChallengeType_TrickType:
                matched = Sk8::Score::HasPatternMatched(physOut, 0);
                if (matched)
                {
                    Sk8::BE::SkateMissionBackEnd *mission = Sk8::BE::MissionBackEndManager::GetSkateMission();
                    if (mission->GetPatternModifiers()[Sk8::BE::MissionBackEndManager::GetSkateMission()->GetAlreadyBeenDoneIndex()]
                            .GetCompletedAir180Count()
                        != spin180Count)
                        matched = false;
                }
                break;

            case Sk8::Challenge::eSkateChallengeType_TrickSequence:
            case Sk8::Challenge::eSkateChallengeType_TrickTypeSequence:
                matched = Sk8::Score::HasPatternMatched(physOut, 0);
                break;

            default:
                break;
        }
        break;
    }

    SK8_ONLINE(Sk8Online::ScriptAnswerPattern(playerID, challengeType, matched);)
    lua_pushboolean(lua, matched);
    return 1;
}

/**
  \brief Skate.SetPlayerRank(playerID, rank): sets a player's rank in the players back end.
  \param lua  The Lua state, with the player id and the rank as arguments.
  \return     0 (no results).
*/
// 0x82FA4070
int SetPlayerRank(lua_State *lua)
{
    int playerID = Binding::GetInt(lua, 1);
#line 182
    XCORE_ASSERT(playerID < Sk8::Net::MAX_GAME_PLAYERS);
    int rank = Binding::GetInt(lua, 2);
    static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS))
        ->SetPlayerRank(playerID, rank);
    return 0;
}

/**
  \brief Skate.SetPlayerStatus(playerID, score): sets a player's score in the players back end.
  \param lua  The Lua state, with the player id and the score as arguments.
  \return     0 (no results).
*/
// 0x82FA4118
int SetPlayerStatus(lua_State *lua)
{
    int playerID = Binding::GetInt(lua, 1);
#line 198
    XCORE_ASSERT(playerID < Sk8::Net::MAX_GAME_PLAYERS);
    int score = Binding::GetInt(lua, 2);
    static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS))
        ->SetPlayerScore(playerID, score);
    return 0;
}

/**
  \brief Skate.SetPlayerOrder(playerID, order): sets a player's order in the players back end.
  \param lua  The Lua state, with the player id and the order as arguments.
  \return     0 (no results).
*/
// 0x82FA41C0
int SetPlayerOrder(lua_State *lua)
{
    int playerID = Binding::GetInt(lua, 1);
#line 214
    XCORE_ASSERT(playerID < Sk8::Net::MAX_GAME_PLAYERS);
    int order = Binding::GetInt(lua, 2);
    static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS))
        ->SetPlayerOrder(playerID, order);
    return 0;
}

/**
  \brief Skate.UpdateCurrentPlayerIndex(playerID): makes a player the skate mission's active player.
  \param lua  The Lua state, with the player id as argument.
  \return     0 (no results).
*/
// 0x82FA4268
int UpdateCurrentPlayerIndex(lua_State *lua)
{
    int currentPlayerID = Binding::GetInt(lua, 1);
#line 229
    XCORE_ASSERT(currentPlayerID < Sk8::Net::MAX_GAME_PLAYERS && currentPlayerID >= 0);
    Sk8::BE::MissionBackEndManager::GetSkateMission()->SetActivePlayerIndex(currentPlayerID);
    SK8_ONLINE(Sk8Online::ScriptActivePlayer(currentPlayerID);)
    return 0;
}

/**
  \brief Skate.GetPlayerSpeed(playerID): the deck speed of a player's skater.
  \param lua  The Lua state, with the player id as argument.
  \return     1 (the speed; 0 when no skater has that player id, the last one's when several have).
*/
// 0x82FB5A38
int GetPlayerSpeed(lua_State *lua)
{
    int playerID = Binding::GetInt(lua, 1);
    float speed = 0.0f;
    const Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
    for (unsigned int skaterIndex = 0; skaterIndex < skaterManager.GetCount(); ++skaterIndex)
    {
        const Sk8::Actor *skater = skaterManager.GetActor(skaterIndex);
        if (skater->GetPlayerID() == playerID)
            speed = skater->GetPhysOut()->GetSkateboardMotion()->GetDeckSpeed();
    }
    SK8_ONLINE(Sk8Online::RemoteSkaterSpeed(playerID, &speed);)
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptPlayerSpeed, playerID, speed);)

    lua_pushnumber(lua, speed);
    return 1;
}

/**
  \brief Skate.SetScratchPadPatternItem(position, trickIndex, spin180Count, switchedStance): sets the trick at a
         1-based position of the skate mission's scratch-pad pattern, which then ends there, and the pattern's
         modifiers.
  \param lua  The Lua state, with the arguments.
  \return     0 (no results).
*/
// 0x82FA42F0
int SetScratchPadPatternItem(lua_State *lua)
{
    int index = Binding::GetInt(lua, 1) - 1;
    int trickIndex = Binding::GetInt(lua, 2);
    int completedAir180Count = Binding::GetInt(lua, 3);
    bool switchedStance = Binding::GetBool(lua, 4);
    Sk8::BE::MissionBackEndManager::GetSkateMission()->SetScratchPadPatternLength(static_cast<unsigned char>(index + 1));
    Sk8::BE::MissionBackEndManager::GetSkateMission()->SetScratchPadPatternItem(static_cast<unsigned char>(index),
                                                                         static_cast<unsigned char>(trickIndex));
    Sk8::BE::MissionBackEndManager::GetSkateMission()->GetScratchPadPatternModifiers().SetCompletedAir180Count(
        completedAir180Count);
    Sk8::BE::MissionBackEndManager::GetSkateMission()->GetScratchPadPatternModifiers().SetSwitchedStance(switchedStance);
    return 0;
}

/**
  \brief Skate.SetScratchPadPatternIndex(position): sets the 1-based position the scratch-pad pattern is at.
  \param lua  The Lua state, with the position as argument.
  \return     0 (no results).
*/
// 0x82FA4428
int SetScratchPadPatternIndex(lua_State *lua)
{
    unsigned char index = static_cast<unsigned char>(Binding::GetInt(lua, 1) - 1);
    Sk8::BE::MissionBackEndManager::GetSkateMission()->SetScratchPadPatternIndex(index);
    return 0;
}

/**
  \brief Skate.CompareScratchPadPatternItem(position, trickIndex, spin180Count, startedSwitch): whether a trick
         matches the one at a 1-based position of the scratch-pad pattern.
  \param lua  The Lua state, with the arguments.
  \return     1 (whether it matches).
*/
// 0x82FA44B8
int CompareScratchPadPatternItem(lua_State *lua)
{
    int index = Binding::GetInt(lua, 1) - 1;
    int trickIndex = Binding::GetInt(lua, 2);
    int spin180Count = Binding::GetInt(lua, 3);
    bool startedSwitch = Binding::GetBool(lua, 4);
    lua_pushboolean(lua, Sk8::BE::MissionBackEndManager::GetSkateMission()->CompareScratchPadPatternItem(
                             static_cast<unsigned char>(index), static_cast<unsigned char>(trickIndex), spin180Count,
                             startedSwitch));
    return 1;
}

/**
  \brief Skate.PrepareForExactTrick(): prepares the skate mission to track one exact trick.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA45A0
int PrepareForExactTrick(lua_State *lua)
{
    Sk8::BE::MissionBackEndManager::GetSkateMission()->PrepareForExactTrick();
    return 0;
}

/**
  \brief Skate.PrepareForTrickType(): prepares the skate mission to track a trick type.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA45D8
int PrepareForTrickType(lua_State *lua)
{
    Sk8::BE::MissionBackEndManager::GetSkateMission()->PrepareForTrickType();
    return 0;
}

/**
  \brief Skate.SetRoundTime(playerID, time): sets a player's split time in the players back end.
  \param lua  The Lua state, with the player id and the time (an integer) as arguments.
  \return     0 (no results).
*/
// 0x82FA4610
int SetRoundTime(lua_State *lua)
{
    int playerID = Binding::GetInt(lua, 1);
#line 339
    XCORE_ASSERT(playerID < Sk8::Net::MAX_GAME_PLAYERS);
    int time = Binding::GetInt(lua, 2);
    static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS))
        ->SetPlayerSplitTime(playerID, static_cast<float>(time));
    return 0;
}

/**
  \brief Skate.StartSkatePath(skaterIndex[, branch[, avoidDoneTricks]]): puts a skater's AI on the challenge AI
         manager's path (FollowPathBehavior), with the manager's filter and trick swap mode when its filter is
         active.
  \param lua  The Lua state, with the skater index, whether to branch (default true) and whether to skip the
              skate mission's already done patterns (default true) as arguments.
  \return     0 (no results).
*/
// 0x82FB5BA0
int StartSkatePath(lua_State *lua)
{
    int skaterIndex = Binding::GetInt(lua, 1);
    bool branch = Binding::GetBool(lua, 2, true);
    bool avoidDoneTricks = Binding::GetBool(lua, 3, true);
    Sk8::Actor *skater = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(skaterIndex);
    Sk8::Challenge::ChallengeAIManager &aiManager = Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager();
    if (skater != NULL)
    {
        Sk8::AI::FollowPathBehavior *followPath =
            static_cast<Sk8::AI::FollowPathBehavior *>(skater->GetAIController()->SetBehavior<Sk8::AI::FollowPathBehavior>());
        followPath->SetPathID(aiManager.GetAIPathID());
        if (branch)
            followPath->SetBranchMode(Sk8::AI::PathFollowing::eBranchMode_BranchRandom);
        else
            followPath->SetBranchMode(Sk8::AI::PathFollowing::eBranchMode_DoNotBranch);
        if (avoidDoneTricks)
        {
            followPath->SetInvalidTrickPatterns(Sk8::BE::MissionBackEndManager::GetSkateMission()->GetABD(),
                                                Sk8::BE::MissionBackEndManager::GetSkateMission()->GetAlreadyBeenDoneNum());
        }

        if (aiManager.isFilterActive())
        {
            followPath->SetFilter(aiManager.GetFilter());
            if (aiManager.isDynamicTrickSelection())
                followPath->SetTrickSwapMode(Sk8::AI::PathFollowing::eTrickSwapMode_RandomSwap);
            else
                followPath->SetTrickSwapMode(Sk8::AI::PathFollowing::eTrickSwapMode_DoNotSwap);
        }
    }

    return 0;
}

/**
  \brief Skate.TriggerSkate101(): shows the repeated trick tutorial message.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBE4D0
int TriggerSkate101(lua_State *lua)
{
    Sk8::sBEStateInfo beInfo;
    beInfo.mSubState = Sk8::eChallenge101_RepeatedTrick;
    Sk8::StateManagerBackEnd *stateManager = &TheStateManagerBackEnd::Instance();
    stateManager->PushState(Sk8::FE::eSk8HUDState_Challenge101, beInfo);
    return 0;
}

} // namespace ModuleSkate

/**
  \brief Registers the Skate module in the global table Skate: the enum table eSkateChallengeType and the
         functions.
  \param lua  The Lua state.
*/
// 0x82FBE538
void BindModuleSkate(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_ENUM, "eSkateChallengeType", Binding::BindEnum<Sk8::Challenge::eSkateChallengeType> },
        { Binding::BIND::TYPE_FUNC, "NPCAttemptTrick", ModuleSkate::NPCAttemptTrick },
        { Binding::BIND::TYPE_FUNC, "UserAttemptTrick", ModuleSkate::UserAttemptTrick },
        { Binding::BIND::TYPE_FUNC, "ResetSkateTrackers", ModuleSkate::ResetSkateTrackers },
        { Binding::BIND::TYPE_FUNC, "MatchedPattern", ModuleSkate::MatchedPattern },
        { Binding::BIND::TYPE_FUNC, "SetPlayerRank", ModuleSkate::SetPlayerRank },
        { Binding::BIND::TYPE_FUNC, "SetPlayerStatus", ModuleSkate::SetPlayerStatus },
        { Binding::BIND::TYPE_FUNC, "SetPlayerOrder", ModuleSkate::SetPlayerOrder },
        { Binding::BIND::TYPE_FUNC, "UpdateCurrentPlayerIndex", ModuleSkate::UpdateCurrentPlayerIndex },
        { Binding::BIND::TYPE_FUNC, "GetPlayerSpeed", ModuleSkate::GetPlayerSpeed },
        { Binding::BIND::TYPE_FUNC, "SetScratchPadPatternItem", ModuleSkate::SetScratchPadPatternItem },
        { Binding::BIND::TYPE_FUNC, "CompareScratchPadPatternItem", ModuleSkate::CompareScratchPadPatternItem },
        { Binding::BIND::TYPE_FUNC, "SetScratchPadPatternIndex", ModuleSkate::SetScratchPadPatternIndex },
        { Binding::BIND::TYPE_FUNC, "PrepareForExactTrick", ModuleSkate::PrepareForExactTrick },
        { Binding::BIND::TYPE_FUNC, "PrepareForTrickType", ModuleSkate::PrepareForTrickType },
        { Binding::BIND::TYPE_FUNC, "SetRoundTime", ModuleSkate::SetRoundTime },
        { Binding::BIND::TYPE_FUNC, "StartSkatePath", ModuleSkate::StartSkatePath },
        { Binding::BIND::TYPE_FUNC, "TriggerSkate101", ModuleSkate::TriggerSkate101 },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Skate", binding);
}

} // namespace Lua
