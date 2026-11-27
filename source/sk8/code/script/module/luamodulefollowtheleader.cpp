// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua FollowTheLeader module: the leader/follower distance (real-time stats), the follow mission's warning
/// speech settings and AI skater distance callbacks.

#include "ai/skater/aiskatermanager.h"
#include "be/missions/be_followmemission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/challengestatus.h"
#include "challenge/sk8challengesystem.h"
#include "entity/SkaterManager.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace ModuleFollowTheLeader {

/**
  \brief FollowTheLeader.SetActorIDs(leaderID): measures the distance between that actor and the local skater.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB8AD0
int SetActorIDs(lua_State *lua)
{
    int leaderID = Binding::GetInt(lua, 1);
    int localIndex = Sk8::TheSimulation::Get().GetSkaterManager().GetLocalIndex();
    Sk8::TheSimulation::Get().GetChallengeSys().GetRealTimeStatsManager().SetDistanceActorIDs(leaderID, localIndex);
    return 0;
}

/**
  \brief FollowTheLeader.StartDistanceUpdates(): starts measuring the separation distance every update.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB8C00
int StartDistanceUpdates(lua_State *lua)
{
    Sk8::TheSimulation::Get().GetChallengeSys().GetRealTimeStatsManager().StartGetSeparationDistance();
    return 0;
}

/**
  \brief FollowTheLeader.StopDistanceUpdates(): stops measuring the separation distance.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB8CC8
int StopDistanceUpdates(lua_State *lua)
{
    Sk8::TheSimulation::Get().GetChallengeSys().GetRealTimeStatsManager().StopGetSeparationDistance();
    return 0;
}

/**
  \brief FollowTheLeader.GetDistance(): the follow mission's current distance.
  \param lua  The Lua state.
  \return     1: the distance.
*/
// 0x82FA4C50
int GetDistance(lua_State *lua)
{
    Binding::PushFloat(lua, Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetDistance());
    return 1;
}

/**
  \brief FollowTheLeader.SetWarningInfo(warningInfo): copies a tFollowTheLeaderWarningInfo attribute into the follow
         mission (distances, warning and recovery speech, timing).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FABA90
int SetWarningInfo(lua_State *lua)
{
    const Sk8::Challenge::tFollowTheLeaderWarningInfo *warningInfo =
        Binding::GetData<const Sk8::Challenge::tFollowTheLeaderWarningInfo>(lua, 1);
    Sk8::BE::MissionBackEndManager::GetFollowMeMission()->SetMinDistance(warningInfo->minDistance);
    Sk8::BE::MissionBackEndManager::GetFollowMeMission()->SetMaxDistance(warningInfo->maxDistance);
    Sk8::BE::MissionBackEndManager::GetFollowMeMission()->SetWarningCharacter(warningInfo->warningSpeechInfo.speakingCharacter);
    Sk8::BE::MissionBackEndManager::GetFollowMeMission()->SetWarningFollowee(warningInfo->warningSpeechInfo.followee);
    Sk8::BE::MissionBackEndManager::GetFollowMeMission()->SetWarningSpeechID(warningInfo->warningSpeechInfo.speechID);
    Sk8::BE::MissionBackEndManager::GetFollowMeMission()->SetRecoveryCharacter(warningInfo->recoverySpeechInfo.character);
    Sk8::BE::MissionBackEndManager::GetFollowMeMission()->SetRecoverySpeechID(warningInfo->recoverySpeechInfo.speechID);
    Sk8::BE::MissionBackEndManager::GetFollowMeMission()->SetTimeBeforeWarningPlayed(warningInfo->timeBeforeWarningPlayed);
    Sk8::BE::MissionBackEndManager::GetFollowMeMission()->SetRepeatTime(warningInfo->repeatTime);
    return 0;
}

/**
  \brief FollowTheLeader.GetMinDistance(): the follow mission's minimum distance.
  \param lua  The Lua state.
  \return     1: the distance.
*/
// 0x82FA4CA0
int GetMinDistance(lua_State *lua)
{
    Binding::PushInt(lua, Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetMinDistance());
    return 1;
}

/**
  \brief FollowTheLeader.GetMaxDistance(): the follow mission's maximum distance.
  \param lua  The Lua state.
  \return     1: the distance.
*/
// 0x82FA4D10
int GetMaxDistance(lua_State *lua)
{
    Binding::PushInt(lua, Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetMaxDistance());
    return 1;
}

/**
  \brief FollowTheLeader.GetWarningSpeechID(): the warning line's speech ID.
  \param lua  The Lua state.
  \return     1: the ID.
*/
// 0x82FA4D80
int GetWarningSpeechID(lua_State *lua)
{
    Binding::PushInt(lua, Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetWarningSpeechID());
    return 1;
}

/**
  \brief FollowTheLeader.GetRecoverySpeechID(): the recovery line's speech ID.
  \param lua  The Lua state.
  \return     1: the ID.
*/
// 0x82FA4DF0
int GetRecoverySpeechID(lua_State *lua)
{
    Binding::PushInt(lua, Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetRecoverySpeechID());
    return 1;
}

/**
  \brief FollowTheLeader.GetTimeBeforeWarningPlayed(): the delay before the warning line plays.
  \param lua  The Lua state.
  \return     1: the time.
*/
// 0x82FA4E60
int GetTimeBeforeWarningPlayed(lua_State *lua)
{
    Binding::PushInt(lua, Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetTimeBeforeWarningPlayed());
    return 1;
}

/**
  \brief FollowTheLeader.GetRepeatTime(): the interval at which the warning line repeats.
  \param lua  The Lua state.
  \return     1: the time.
*/
// 0x82FA4ED0
int GetRepeatTime(lua_State *lua)
{
    Binding::PushInt(lua, Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetRepeatTime());
    return 1;
}

/**
  \brief FollowTheLeader.GetRecoveryCharacter(): the character who speaks the recovery line.
  \param lua  The Lua state.
  \return     1: the character.
*/
// 0x82FABBB0
int GetRecoveryCharacter(lua_State *lua)
{
    Binding::PushInt(lua, Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetRecoveryCharacter());
    return 1;
}

/**
  \brief FollowTheLeader.GetWarningCharacter(): the character who speaks the warning line.
  \param lua  The Lua state.
  \return     1: the character.
*/
// 0x82FABC20
int GetWarningCharacter(lua_State *lua)
{
    Binding::PushInt(lua, Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetWarningCharacter());
    return 1;
}

/**
  \brief FollowTheLeader.GetWarningFollowee(): who the warning line says to follow.
  \param lua  The Lua state.
  \return     1: the followee.
*/
// 0x82FABC90
int GetWarningFollowee(lua_State *lua)
{
    Binding::PushInt(lua, Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetWarningFollowee());
    return 1;
}

/**
  \brief FollowTheLeader.RegisterDistanceCallback(skaterID, distance): asks the AI skater manager for a message when
         the skater comes within the distance.
  \param lua  The Lua state.
  \return     1: the callback ID.
*/
// 0x82FB8D90
int RegisterDistanceCallback(lua_State *lua)
{
    int skaterID = Binding::GetInt(lua, 1);
    float distance = static_cast<float>(Binding::GetInt(lua, 2));
    Binding::PushInt(lua, Sk8::AI::TheAISkaterManager::Get().RegisterSkaterDistanceCallbackMessage(skaterID, distance));
    return 1;
}

/**
  \brief FollowTheLeader.UnregisterDistanceCallback(callbackID): removes a distance callback.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB8E70
int UnregisterDistanceCallback(lua_State *lua)
{
    int callbackID = Binding::GetInt(lua, 1);
    Sk8::AI::TheAISkaterManager::Get().UnregisterSkaterDistanceCallbackMessage(callbackID);
    return 0;
}

/**
  \brief FollowTheLeader.ResetDistance(): sets the follow mission's distance back to 0.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA4F40
int ResetDistance(lua_State *lua)
{
    Sk8::BE::MissionBackEndManager::GetFollowMeMission()->SetDistance(0.0f);
    return 0;
}

} // namespace ModuleFollowTheLeader

/**
  \brief Registers the FollowTheLeader module's functions in the global table FollowTheLeader.
  \param lua  The Lua state.
*/
// 0x82FB8F08
void BindModuleFollowTheLeader(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "SetActorIDs", ModuleFollowTheLeader::SetActorIDs },
        { Binding::BIND::TYPE_FUNC, "StartDistanceUpdates", ModuleFollowTheLeader::StartDistanceUpdates },
        { Binding::BIND::TYPE_FUNC, "StopDistanceUpdates", ModuleFollowTheLeader::StopDistanceUpdates },
        { Binding::BIND::TYPE_FUNC, "GetDistance", ModuleFollowTheLeader::GetDistance },
        { Binding::BIND::TYPE_FUNC, "SetWarningInfo", ModuleFollowTheLeader::SetWarningInfo },
        { Binding::BIND::TYPE_FUNC, "GetMinDistance", ModuleFollowTheLeader::GetMinDistance },
        { Binding::BIND::TYPE_FUNC, "GetMaxDistance", ModuleFollowTheLeader::GetMaxDistance },
        { Binding::BIND::TYPE_FUNC, "GetWarningSpeechID", ModuleFollowTheLeader::GetWarningSpeechID },
        { Binding::BIND::TYPE_FUNC, "GetRecoverySpeechID", ModuleFollowTheLeader::GetRecoverySpeechID },
        { Binding::BIND::TYPE_FUNC, "GetRecoveryCharacter", ModuleFollowTheLeader::GetRecoveryCharacter },
        { Binding::BIND::TYPE_FUNC, "GetWarningCharacter", ModuleFollowTheLeader::GetWarningCharacter },
        { Binding::BIND::TYPE_FUNC, "GetWarningFollowee", ModuleFollowTheLeader::GetWarningFollowee },
        { Binding::BIND::TYPE_FUNC, "GetTimeBeforeWarningPlayed", ModuleFollowTheLeader::GetTimeBeforeWarningPlayed },
        { Binding::BIND::TYPE_FUNC, "GetRepeatTime", ModuleFollowTheLeader::GetRepeatTime },
        { Binding::BIND::TYPE_FUNC, "RegisterDistanceCallback", ModuleFollowTheLeader::RegisterDistanceCallback },
        { Binding::BIND::TYPE_FUNC, "UnregisterDistanceCallback", ModuleFollowTheLeader::UnregisterDistanceCallback },
        { Binding::BIND::TYPE_FUNC, "ResetDistance", ModuleFollowTheLeader::ResetDistance },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "FollowTheLeader", binding);
}

} // namespace Lua
