// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Challenge module: winning, losing and completing challenges, temporary trigger groups, spots and their
/// ABDs, visual indicators, mission boundary states and session markers, and the challenge enumerations.

#include "be/be_game.h"
#include "be/be_profile.h"
#include "be/be_unlockables.h"
#include "be/map/be_mapmanager.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_ownthespotmission.h"
#include "be/missions/be_photomission.h"
#include "be/missions/be_promission.h"
#include "challenge/activitymanager.h"
#include "challenge/activityutils.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "challenge/visualindicatormanager.h"
#include "entity/actor.h"
#include "generated/eventsys/messages/cmsgsetmarker.h"
#include "generated/eventsys/messages/cmsgsetsessionmarker.h"
#include "generated/eventsys/messages/cmsgwinchallenge.h"
#include "juice/juicehookmanager.h"
#include "net/NetUtil.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"
#include "trigger/triggervolumemanager.h"
#include "trigger/triggervolumetemporarygroup.h"

namespace Lua {
namespace Binding {
/**
  \brief Fills the enum table of Sk8::Challenge::eChallengeFlow.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9ACA0
// (#line: the assert reports line 44, as in the original file.)
template <>
int BindEnum<Sk8::Challenge::eChallengeFlow>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 44
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Exit", Sk8::Challenge::eChallengeFlow_Exit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Restart", Sk8::Challenge::eChallengeFlow_Restart);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Win", Sk8::Challenge::eChallengeFlow_Win);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Lose", Sk8::Challenge::eChallengeFlow_Lose);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Kill", Sk8::Challenge::eChallengeFlow_Kill);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::Challenge::eChallengeTypes.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9AE08
// (#line: the assert reports line 62, as in the original file.)
template <>
int BindEnum<Sk8::Challenge::eChallengeTypes>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 62
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Tutorial", Sk8::Challenge::eChallengeTypes_Tutorial);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PointContest", Sk8::Challenge::eChallengeTypes_PointContest);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Demo", Sk8::Challenge::eChallengeTypes_Demo);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Risk", Sk8::Challenge::eChallengeTypes_Risk);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SKATE", Sk8::Challenge::eChallengeTypes_SKATE);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SKATE_Multi", Sk8::Challenge::eChallengeTypes_SKATE_Multi);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Photo", Sk8::Challenge::eChallengeTypes_Photo);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Film", Sk8::Challenge::eChallengeTypes_Film);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "BestTrick", Sk8::Challenge::eChallengeTypes_BestTrick);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "OwnTheSpot", Sk8::Challenge::eChallengeTypes_OwnTheSpot);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Slalom", Sk8::Challenge::eChallengeTypes_Slalom);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Slide", Sk8::Challenge::eChallengeTypes_Slide);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Lap", Sk8::Challenge::eChallengeTypes_Lap);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Gate", Sk8::Challenge::eChallengeTypes_Gate);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Favour", Sk8::Challenge::eChallengeTypes_Favour);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Jam", Sk8::Challenge::eChallengeTypes_Jam);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Crash", Sk8::Challenge::eChallengeTypes_Crash);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Security", Sk8::Challenge::eChallengeTypes_Security);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Point2PointRace", Sk8::Challenge::eChallengeTypes_Point2PointRace);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "DeathRace", Sk8::Challenge::eChallengeTypes_DeathRace);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SpotRace", Sk8::Challenge::eChallengeTypes_SpotRace);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LastManStanding", Sk8::Challenge::eChallengeTypes_LastManStanding);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "OnlineFreeSkate", Sk8::Challenge::eChallengeTypes_OnlineFreeSkate);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Follow", Sk8::Challenge::eChallengeTypes_Follow);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TrainStation", Sk8::Challenge::eChallengeTypes_TrainStation);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SkateShop", Sk8::Challenge::eChallengeTypes_SkateShop);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MegaRamp", Sk8::Challenge::eChallengeTypes_MegaRamp);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "StreetSkating", Sk8::Challenge::eChallengeTypes_StreetSkating);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Pro", Sk8::Challenge::eChallengeTypes_Pro);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Teleporter", Sk8::Challenge::eChallengeTypes_Teleporter);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Goto", Sk8::Challenge::eChallengeTypes_Goto);
    return 0;
}

/**
  \brief Fills the enum table of ChallengePrereq::eChallengePath.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9B480
// (#line: the assert reports line 80, as in the original file.)
template <>
int BindEnum<ChallengePrereq::eChallengePath>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 80
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Hero", ChallengePrereq::eChallengePath_Hero);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "AntiHero", ChallengePrereq::eChallengePath_AntiHero);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ProgressionFree", ChallengePrereq::eChallengePath_ProgressionFree);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDTrainStationType.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9B580
// (#line: the assert reports line 98, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDTrainStationType>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 98
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dist_Financial_Upper", Sk8::FE::eSk8HUDTrainStationType_Dist_Financial_Upper);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dist_Financial_Lower", Sk8::FE::eSk8HUDTrainStationType_Dist_Financial_Lower);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dist_Urban_Res_Upper", Sk8::FE::eSk8HUDTrainStationType_Dist_Urban_Res_Upper);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dist_Urban_Res_Lower", Sk8::FE::eSk8HUDTrainStationType_Dist_Urban_Res_Lower);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dist_Suburbs_Upper", Sk8::FE::eSk8HUDTrainStationType_Dist_Suburbs_Upper);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dist_Suburbs_Middle", Sk8::FE::eSk8HUDTrainStationType_Dist_Suburbs_Middle);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dist_Suburbs_Lower", Sk8::FE::eSk8HUDTrainStationType_Dist_Suburbs_Lower);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dist_Oldtown_Upper", Sk8::FE::eSk8HUDTrainStationType_Dist_Oldtown_Upper);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dist_Oldtown_Middle", Sk8::FE::eSk8HUDTrainStationType_Dist_Oldtown_Middle);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dist_Oldtown_Lower", Sk8::FE::eSk8HUDTrainStationType_Dist_Oldtown_Lower);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dist_Industrial", Sk8::FE::eSk8HUDTrainStationType_Dist_Industrial);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDSkateShopType.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9B810
// (#line: the assert reports line 116, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDSkateShopType>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 116
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Hero", Sk8::FE::eSk8HUDSkateShopType_Hero);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "AntiHero", Sk8::FE::eSk8HUDSkateShopType_AntiHero);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Addidas", Sk8::FE::eSk8HUDSkateShopType_Addidas);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDTeleporterType.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9B910
// (#line: the assert reports line 134, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDTeleporterType>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 134
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ElevatorUp", Sk8::FE::eSk8HUDTeleporterType_ElevatorUp);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ElevatorDown", Sk8::FE::eSk8HUDTeleporterType_ElevatorDown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "XGamesEntry", Sk8::FE::eSk8HUDTeleporterType_XGamesEntry);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "XGamesExit", Sk8::FE::eSk8HUDTeleporterType_XGamesExit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PlanBEntry", Sk8::FE::eSk8HUDTeleporterType_PlanBEntry);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PlanBExit", Sk8::FE::eSk8HUDTeleporterType_PlanBExit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "DannyWayTaxi", Sk8::FE::eSk8HUDTeleporterType_DannyWayTaxi);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::Challenge::eProChallengeType.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9BAD8
// (#line: the assert reports line 152, as in the original file.)
template <>
int BindEnum<Sk8::Challenge::eProChallengeType>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 152
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Goal01_BeatABD", Sk8::Challenge::eProChallengeType_Goal01_BeatABD);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Goal02_GrindDist", Sk8::Challenge::eProChallengeType_Goal02_GrindDist);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Goal03_JumpGap", Sk8::Challenge::eProChallengeType_Goal03_JumpGap);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Goal04_TrickInSpot", Sk8::Challenge::eProChallengeType_Goal04_TrickInSpot);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Goal05_BeatABDSecurity", Sk8::Challenge::eProChallengeType_Goal05_BeatABDSecurity);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Goal06_LineTimerSpots", Sk8::Challenge::eProChallengeType_Goal06_LineTimerSpots);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Goal07_TrickPattern", Sk8::Challenge::eProChallengeType_Goal07_TrickPattern);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Goal08_LineTimerXSpots", Sk8::Challenge::eProChallengeType_Goal08_LineTimerXSpots);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::Challenge::eSk8ChallengeIndicators.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9BCD8
// (#line: the assert reports line 171, as in the original file.)
template <>
int BindEnum<Sk8::Challenge::eSk8ChallengeIndicators>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 171
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "None", Sk8::Challenge::eSk8ChallengeIndicators_None);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Signup_Thrasher", Sk8::Challenge::eSk8ChallengeIndicators_Signup_Thrasher);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Signup_SBM", Sk8::Challenge::eSk8ChallengeIndicators_Signup_SBM);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Signup_Tutorial", Sk8::Challenge::eSk8ChallengeIndicators_Signup_Tutorial);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Obstacle", Sk8::Challenge::eSk8ChallengeIndicators_Obstacle);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RaceNextGate", Sk8::Challenge::eSk8ChallengeIndicators_RaceNextGate);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RaceGates", Sk8::Challenge::eSk8ChallengeIndicators_RaceGates);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RaceFinish", Sk8::Challenge::eSk8ChallengeIndicators_RaceFinish);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SpotNextGates", Sk8::Challenge::eSk8ChallengeIndicators_SpotNextGates);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SpotGates", Sk8::Challenge::eSk8ChallengeIndicators_SpotGates);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SpotFinish", Sk8::Challenge::eSk8ChallengeIndicators_SpotFinish);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ChallengeBoundary", Sk8::Challenge::eSk8ChallengeIndicators_ChallengeBoundary);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FollowMeTarget", Sk8::Challenge::eSk8ChallengeIndicators_FollowMeTarget);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Teleporter", Sk8::Challenge::eSk8ChallengeIndicators_Teleporter);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PinchPoint", Sk8::Challenge::eSk8ChallengeIndicators_PinchPoint);
    return 0;
}

} // namespace Binding

namespace ModuleChallenge {

/// The progression manager and the Juice hook manager singletons (no typedef in their headers).
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > TheProgressionManager;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> >
    TheJuiceHookManager;

/**
  \brief Challenge.WinChallenge(activity): records the win in the progression, re-evaluates which activities are
         available, broadcasts cMsgWinChallenge and logs the win to Juice.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBCCE0
int WinChallenge(lua_State *lua)
{
    const ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    TheProgressionManager::Get().WinChallenge(activity->Name());
    Sk8::TheSimulation::Get().GetChallengeSys().GetActivityManager().ReevaluatePrereqActivities();

    cMsgWinChallenge msg;
    Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(msg);

    TheJuiceHookManager::Get().WinChallengeLogging(activity);
    return 0;
}

/**
  \brief Challenge.LoseChallenge(activity): records the loss in the progression, re-evaluates which activities are
         available and logs the loss to Juice.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB1088
int LoseChallenge(lua_State *lua)
{
    const ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    TheProgressionManager::Get().LoseChallenge(activity->Name());
    Sk8::TheSimulation::Get().GetChallengeSys().GetActivityManager().ReevaluatePrereqActivities();
    TheJuiceHookManager::Get().LoseChallengeLogging(activity);
    return 0;
}

/**
  \brief Challenge.CompleteChallenge(activity): ends the activity, clears the active mission type, closes the
         challenge in the progression and re-evaluates which activities are available.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB1238
int CompleteChallenge(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::TheSimulation::Get().GetChallengeSys().GetActivityManager().CompleteChallenge(activity);
    Sk8::BE::MissionBackEndManager::SetActiveMissionType(Sk8::Challenge::eChallengeTypes_Unknown);
    TheProgressionManager::Get().CloseChallenge();
    Sk8::TheSimulation::Get().GetChallengeSys().GetActivityManager().ReevaluatePrereqActivities();
    return 0;
}

/**
  \brief Challenge.CreateTemporaryTriggerGroup(name): creates a temporary trigger volume group.
  \param lua  The Lua state.
  \return     1: the group, as a light userdata.
*/
// 0x82FB13E8
int CreateTemporaryTriggerGroup(lua_State *lua)
{
    const char *groupName = Binding::GetString(lua, 1);
    Sk8::cTriggerVolumeTemporaryGroup *group = Sk8::TheSimulation::Get().GetTriggerVolumeManager().CreateTemporaryGroup(groupName);
    Binding::PushData(lua, group);
    return 1;
}

/**
  \brief Challenge.DestroyTemporaryTriggerGroup(group): destroys a temporary trigger volume group.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB14E8
int DestroyTemporaryTriggerGroup(lua_State *lua)
{
    Sk8::cTriggerVolumeTemporaryGroup *group = Binding::GetData<Sk8::cTriggerVolumeTemporaryGroup>(lua, 1);
    Sk8::TheSimulation::Get().GetTriggerVolumeManager().DestroyTemporaryGroup(group);
    return 0;
}

/**
  \brief Challenge.AddTriggerVolumeToGroup(group, volumeID): adds a trigger volume to a temporary group.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB15D0
int AddTriggerVolumeToGroup(lua_State *lua)
{
    Sk8::cTriggerVolumeTemporaryGroup *group = Binding::GetData<Sk8::cTriggerVolumeTemporaryGroup>(lua, 1);
    float volumeID = Binding::GetFloat(lua, 2);
    Sk8::TheSimulation::Get().GetTriggerVolumeManager().AddTriggerVolumeToGroup(group, volumeID);
    return 0;
}

/**
  \brief Challenge.RemoveTriggerVolumeFromGroup(group, volumeID): removes a trigger volume from a temporary group.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB1710
int RemoveTriggerVolumeFromGroup(lua_State *lua)
{
    Sk8::cTriggerVolumeTemporaryGroup *group = Binding::GetData<Sk8::cTriggerVolumeTemporaryGroup>(lua, 1);
    float volumeID = Binding::GetFloat(lua, 2);
    Sk8::TheSimulation::Get().GetTriggerVolumeManager().RemoveTriggerVolumeFromGroup(group, volumeID);
    return 0;
}

/**
  \brief Challenge.PostNewABD(activity, score): posts a new best score for an Own the Spot activity online.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAA580
int PostNewABD(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    float score = static_cast<float>(Binding::GetInt(lua, 2));
    Sk8::Net::UpdateOwnTheSpotBestScore(activity->GetBase().GetCollection(), score);
    return 0;
}

/**
  \brief Challenge.OTSNewABD(activity, abd): stores a new ABD (the spot's best score) in the progression.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB1850
int OTSNewABD(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    float newABD = static_cast<float>(Binding::GetInt(lua, 2));
    TheProgressionManager::Get().SetSpotABD(activity->GetBase().GetCollection(), newABD);
    return 0;
}

/**
  \brief Challenge.OTSUpdateObjective(goalABD): sets the Own the Spot mission's objective (the ABD to beat).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82F9C030
int OTSUpdateObjective(lua_State *lua)
{
    int goalABD = Binding::GetInt(lua, 1);
    Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->SetObjectiveValues(goalABD);
    return 0;
}

/**
  \brief Challenge.CheckIfCheatEnabled(): whether the challenge cheat is on.
  \param lua  The Lua state.
  \return     1: 1 or 0.
*/
// 0x82F9C080
int CheckIfCheatEnabled(lua_State *lua)
{
    int cheatEnabled = 0;
    if (Sk8::Challenge::ActivityUtils::IsChallengeCheatEnabled())
        cheatEnabled = 1;
    Binding::PushInt(lua, cheatEnabled);
    return 1;
}

/**
  \brief Challenge.CheckIfTutorialMode(): whether the game runs in tutorial mode.
  \param lua  The Lua state.
  \return     1: 1 or 0.
*/
// 0x82F9C108
int CheckIfTutorialMode(lua_State *lua)
{
    Sk8::BE::GameBackEnd *gameBackEnd =
        static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    int tutorialMode = 0;
    if (gameBackEnd != NULL && gameBackEnd->GetGameInfo().gameMode == Sk8::BE::CommonBackEnd::GM_Tutorial)
        tutorialMode = 1;
    Binding::PushInt(lua, tutorialMode);
    return 1;
}

/**
  \brief Challenge.GetFirstNewSpotFound(): whether the profile has not found its first new spot yet (the first
         spot found still has its hint to show).
  \param lua  The Lua state.
  \return     1: 1 or 0.
*/
// 0x82F9C188
int GetFirstNewSpotFound(lua_State *lua)
{
    const Sk8::BE::ProfileBackEnd *profile =
        static_cast<const Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    int firstNewSpot = 0;
    if (profile != NULL)
        firstNewSpot = !profile->GetFirstNewSpotFound();
    Binding::PushInt(lua, firstNewSpot);
    return 1;
}

/**
  \brief Challenge.SpotFound(activity): marks the activity's spot found and adds its icon to the map.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB1950
int SpotFound(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    TheProgressionManager::Get().SpotFound(activity->Name());
    Sk8::BE::MapBackEndManager *mapBackEnd =
        static_cast<Sk8::BE::MapBackEndManager *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_MAP));
    mapBackEnd->AddChallengeIcon(activity, false);
    return 0;
}

/**
  \brief Challenge.CheckIfSpotFound(activity): whether the activity's spot has been found (found or owned).
  \param lua  The Lua state.
  \return     1: 1 or 0.
*/
// 0x82FB1A60
int CheckIfSpotFound(lua_State *lua)
{
    int spotFound = 1;
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::BE::eSpotStatus spotStatus = TheProgressionManager::Get().GetSpotStatus(activity->GetBase().GetCollection());
    if (spotStatus == Sk8::BE::eSpotStatus_NotFound || spotStatus == Sk8::BE::eSpotStatus_None)
        spotFound = 0;
    Binding::PushInt(lua, spotFound);
    return 1;
}

/**
  \brief Challenge.CheckIfSpotOwned(activity): whether the player owns the activity's spot.
  \param lua  The Lua state.
  \return     1: 1 or 0.
*/
// 0x82FB1B60
int CheckIfSpotOwned(lua_State *lua)
{
    int spotOwned = 0;
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    if (TheProgressionManager::Get().GetSpotStatus(activity->GetBase().GetCollection()) == Sk8::BE::eSpotStatus_Owned)
        spotOwned = 1;
    Binding::PushInt(lua, spotOwned);
    return 1;
}

/**
  \brief Challenge.GetCurrentSpotABD(activity): the score to beat at the activity's spot: the stored ABD, or the
         activity's point requirement when that is higher.
  \param lua  The Lua state.
  \return     1: the score.
*/
// 0x82FB1C58
int GetCurrentSpotABD(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int spotABD = TheProgressionManager::Get().GetSpotABD(activity->GetBase().GetCollection());
    int pointRequirement = activity->PointRequirement();
    Binding::PushInt(lua, spotABD > pointRequirement ? spotABD : pointRequirement);
    return 1;
}

/**
  \brief Challenge.GetLogbookReplayFlag(): whether the challenge is a replay started from the logbook.
  \param lua  The Lua state.
  \return     1: 1 or 0.
*/
// 0x82F9C200
int GetLogbookReplayFlag(lua_State *lua)
{
    int logbookReplay = 0;
    if (Sk8::BE::MissionBackEndManager::GetLogbookReplayFlag())
        logbookReplay = 1;
    Binding::PushInt(lua, logbookReplay);
    return 1;
}

/**
  \brief Challenge.SetLocationVisual(location, indicator): shows a visual indicator at a location, or removes the
         location's indicator for eChallengeIndicators.None.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB1D98
int SetLocationVisual(lua_State *lua)
{
    const Sk8::Challenge::tLocationID *locationID = Binding::GetData<const Sk8::Challenge::tLocationID>(lua, 1);
    Sk8::Challenge::eSk8ChallengeIndicators indicator =
        Binding::GetEnum(lua, 2, Sk8::Challenge::eSk8ChallengeIndicators_None);
    Sk8::Challenge::cVisualIndicatorManager &indicators =
        Sk8::TheSimulation::Get().GetChallengeSys().GetVisualIndicatorManager();
    if (indicator == Sk8::Challenge::eSk8ChallengeIndicators_None)
        indicators.RemoveIndicator(locationID);
    else
        indicators.AddIndicator(locationID, indicator);
    return 0;
}

/**
  \brief Challenge.SetTriggerVisual(volumeID, indicator): shows a visual indicator on a trigger volume, or removes
         the volume's indicator for eChallengeIndicators.None.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB1EC8
int SetTriggerVisual(lua_State *lua)
{
    float volumeID = Binding::GetFloat(lua, 1);
    Sk8::Challenge::eSk8ChallengeIndicators indicator =
        Binding::GetEnum(lua, 2, Sk8::Challenge::eSk8ChallengeIndicators_None);
    Sk8::Challenge::cVisualIndicatorManager &indicators =
        Sk8::TheSimulation::Get().GetChallengeSys().GetVisualIndicatorManager();
    if (indicator == Sk8::Challenge::eSk8ChallengeIndicators_None)
        indicators.RemoveIndicator(volumeID);
    else
        indicators.AddIndicator(volumeID, indicator, 0);
    return 0;
}

/**
  \brief Challenge.SetRaceGateVisual(volumeID, indicator, time): as SetTriggerVisual, with a time for the gate's
         indicator.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB2008
int SetRaceGateVisual(lua_State *lua)
{
    float volumeID = Binding::GetFloat(lua, 1);
    Sk8::Challenge::eSk8ChallengeIndicators indicator =
        Binding::GetEnum(lua, 2, Sk8::Challenge::eSk8ChallengeIndicators_None);
    int gateTime = Binding::GetInt(lua, 3);
    Sk8::Challenge::cVisualIndicatorManager &indicators =
        Sk8::TheSimulation::Get().GetChallengeSys().GetVisualIndicatorManager();
    if (indicator == Sk8::Challenge::eSk8ChallengeIndicators_None)
        indicators.RemoveIndicator(volumeID);
    else
        indicators.AddIndicator(volumeID, indicator, gateTime);
    return 0;
}

/**
  \brief Challenge.ClearVisualIndicatorsByType(indicator): removes every indicator of one type.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB2160
int ClearVisualIndicatorsByType(lua_State *lua)
{
    Sk8::Challenge::eSk8ChallengeIndicators indicator =
        Binding::GetEnum(lua, 1, Sk8::Challenge::eSk8ChallengeIndicators_None);
    Sk8::Challenge::Sk8ChallengeSystem &challengeSystem = Sk8::TheSimulation::Get().GetChallengeSys();
    if (indicator != Sk8::Challenge::eSk8ChallengeIndicators_None)
        challengeSystem.GetVisualIndicatorManager().ClearByType(indicator);
    return 0;
}

/**
  \brief Challenge.SetAllChallengeVisualIndicators(activity): shows all of the activity's visual indicators.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB2228
int SetAllChallengeVisualIndicators(lua_State *lua)
{
    const ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::TheSimulation::Get().GetChallengeSys().GetVisualIndicatorManager().AddChallengeIndicators(activity);
    return 0;
}

/**
  \brief Challenge.RemoveAllChallengeVisualIndicators(activity): removes all of the activity's visual indicators.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB2318
int RemoveAllChallengeVisualIndicators(lua_State *lua)
{
    const ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::TheSimulation::Get().GetChallengeSys().GetVisualIndicatorManager().RemoveChallengeIndicators(activity);
    return 0;
}

/**
  \brief Challenge.SetChallengeVisualIndicatorByIndex(activity, index): shows one of the activity's visual
         indicators (VisualIndicators[index - 1]) on its trigger volume or location; an index past the end does
         nothing.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB2408
int SetChallengeVisualIndicatorByIndex(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    unsigned int index = Binding::GetInt(lua, 2);
    Sk8::Challenge::cVisualIndicatorManager &indicators =
        Sk8::TheSimulation::Get().GetChallengeSys().GetVisualIndicatorManager();
    if (index <= activity->Num_VisualIndicators())
    {
        // Scripts count from 1.
        Sk8::Challenge::tVisualEditorData curIndicatorData = activity->VisualIndicators(index - 1);
        if (curIndicatorData.isTrigger)
        {
            indicators.AddIndicator(static_cast<float>(curIndicatorData.triggerData.VolumeID), curIndicatorData.Indicator, 0);
            return 0;
        }
        indicators.AddIndicator(&curIndicatorData.locationData, curIndicatorData.Indicator);
    }
    return 0;
}

/**
  \brief Challenge.RemoveChallengeVisualIndicatorByIndex(activity, index): removes one of the activity's visual
         indicators (VisualIndicators[index - 1]); an index past the end does nothing.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB2610
int RemoveChallengeVisualIndicatorByIndex(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    unsigned int index = Binding::GetInt(lua, 2);
    Sk8::Challenge::cVisualIndicatorManager &indicators =
        Sk8::TheSimulation::Get().GetChallengeSys().GetVisualIndicatorManager();
    if (index <= activity->Num_VisualIndicators())
    {
        // Scripts count from 1.
        Sk8::Challenge::tVisualEditorData curIndicatorData = activity->VisualIndicators(index - 1);
        if (curIndicatorData.isTrigger)
        {
            indicators.RemoveIndicator(static_cast<float>(curIndicatorData.triggerData.VolumeID));
            return 0;
        }
        indicators.RemoveIndicator(&curIndicatorData.locationData);
    }
    return 0;
}

/**
  \brief Challenge.IsShopUnlocked(activity): whether the activity's skate shop is unlocked (single player only).
  \param lua  The Lua state.
  \return     1: 1 or 0.
*/
// 0x82FAA658
int IsShopUnlocked(lua_State *lua)
{
    int shopUnlocked = 0;
    Sk8::BE::GameBackEnd *gameBackEnd =
        static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    if (gameBackEnd->GetGameInfo().gameMode == Sk8::BE::CommonBackEnd::GM_SinglePlayer)
    {
        ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
        Sk8::BE::UnlockablesBackEnd *unlockables =
            static_cast<Sk8::BE::UnlockablesBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
        if (unlockables->IsUnlocked(Sk8::BE::UnlockablesBackEnd::eUNLOCK_SKATE_SHOPS,
                                    Sk8::BE::UnlockablesBackEnd::GetStringHash(activity->Name())))
            shopUnlocked = 1;
    }
    Binding::PushInt(lua, shopUnlocked);
    return 1;
}

/**
  \brief Challenge.UpdateBoundaryState(activity, state): clears the current Own the Spot, Pro and Photo missions
         and their boundary states, then makes the activity the current one of its type with the given boundary
         state.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAA740
int UpdateBoundaryState(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int boundaryState = Binding::GetInt(lua, 2);

    Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->SetCurrentOTS(0);
    Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->SetBoundaryState(0);
    Sk8::BE::MissionBackEndManager::GetProMission()->SetCurrentPro(0);
    Sk8::BE::MissionBackEndManager::GetProMission()->SetBoundaryState(0);
    Sk8::BE::MissionBackEndManager::GetPhotoMission()->SetCurrentPhoto(0);
    Sk8::BE::MissionBackEndManager::GetPhotoMission()->SetBoundaryState(0);

    if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_OwnTheSpot)
    {
        Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->SetCurrentOTS(activity->GetBase().GetCollection());
        Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->SetBoundaryState(boundaryState);
    }
    else if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Pro)
    {
        Sk8::BE::MissionBackEndManager::GetProMission()->SetCurrentPro(activity->GetBase().GetCollection());
        Sk8::BE::MissionBackEndManager::GetProMission()->SetBoundaryState(boundaryState);
    }
    else if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Photo)
    {
        Sk8::BE::MissionBackEndManager::GetPhotoMission()->SetCurrentPhoto(activity->GetBase().GetCollection());
        Sk8::BE::MissionBackEndManager::GetPhotoMission()->SetBoundaryState(boundaryState);
    }
    return 0;
}

/**
  \brief Challenge.ResetBoundaryState(activity): clears the current Pro or Photo mission and its boundary state
         when the activity is of that type.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAA9A8
int ResetBoundaryState(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Pro)
    {
        Sk8::BE::MissionBackEndManager::GetProMission()->SetCurrentPro(0);
        Sk8::BE::MissionBackEndManager::GetProMission()->SetBoundaryState(0);
    }
    else if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Photo)
    {
        Sk8::BE::MissionBackEndManager::GetPhotoMission()->SetCurrentPhoto(0);
        Sk8::BE::MissionBackEndManager::GetPhotoMission()->SetBoundaryState(0);
    }
    return 0;
}

/**
  \brief Challenge.GetSessionOverride(activity): the boundary state of the activity's mission (Own the Spot, Pro
         or Photo) when its session marker override is set.
  \param lua  The Lua state.
  \return     1: the boundary state, or -1.
*/
// 0x82FAAB08
int GetSessionOverride(lua_State *lua)
{
    int boundaryState = -1;
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_OwnTheSpot)
    {
        if (Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->IsSessionMarkerOverrideSet())
            boundaryState = Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->GetBoundaryState();
    }
    else if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Pro)
    {
        if (Sk8::BE::MissionBackEndManager::GetProMission()->IsSessionMarkerOverrideSet())
            boundaryState = Sk8::BE::MissionBackEndManager::GetProMission()->GetBoundaryState();
    }
    else if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Photo)
    {
        if (Sk8::BE::MissionBackEndManager::GetPhotoMission()->IsSessionMarkerOverrideSet())
            boundaryState = Sk8::BE::MissionBackEndManager::GetPhotoMission()->GetBoundaryState();
    }
    Binding::PushInt(lua, boundaryState);
    return 1;
}

/**
  \brief Challenge.ResetSessionOverride(activity): clears the session marker override and the boundary state of
         the activity's mission (Own the Spot, Pro or Photo).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAACF8
int ResetSessionOverride(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_OwnTheSpot)
    {
        Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->SetSessionMarkerOverride(false);
        Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->SetBoundaryState(0);
    }
    else if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Pro)
    {
        Sk8::BE::MissionBackEndManager::GetProMission()->SetSessionMarkerOverride(false);
        Sk8::BE::MissionBackEndManager::GetProMission()->SetBoundaryState(0);
    }
    else if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Photo)
    {
        Sk8::BE::MissionBackEndManager::GetPhotoMission()->SetSessionMarkerOverride(false);
        Sk8::BE::MissionBackEndManager::GetPhotoMission()->SetBoundaryState(0);
    }
    return 0;
}

/**
  \brief Challenge.ResetChallengeSessionMarker(playerID): broadcasts cMsgSetMarker for a player.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBCF20
int ResetChallengeSessionMarker(lua_State *lua)
{
    int playerID = Binding::GetInt(lua, 1);
    Sk8::GameSimulationBroadcaster &broadcaster = Sk8::TheSimulation::Get().GetBroadcaster();
    cMsgSetMarker msg(playerID);
    broadcaster.SendMsg(msg);
    return 0;
}

/**
  \brief Challenge.SetNewSessionMarker(playerIndex): sets the player's session marker to its respawn transform and
         current foot forward (cMsgSetSessionMarker).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD010
int SetNewSessionMarker(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    Sk8::Actor *skater = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(playerIndex);
    if (skater != NULL)
    {
        rw::math::vpu::Matrix44Affine sessionMarker = skater->CalcRespawnTransform();
        Sk8::GameSimulationBroadcaster &broadcaster = Sk8::TheSimulation::Get().GetBroadcaster();
        cMsgSetSessionMarker msg2(sessionMarker, skater->GetFootForwardWithFakie());
        broadcaster.SendMsg(msg2);
    }
    return 0;
}

} // namespace ModuleChallenge

/**
  \brief Registers the Challenge module's enumerations and functions in the global table Challenge.
  \param lua  The Lua state.
*/
// 0x82FBD1E8
void BindModuleChallenge(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_ENUM, "eChallengeFlow", Binding::BindEnum<Sk8::Challenge::eChallengeFlow> },
        { Binding::BIND::TYPE_ENUM, "eChallengeTypes", Binding::BindEnum<Sk8::Challenge::eChallengeTypes> },
        { Binding::BIND::TYPE_ENUM, "eChallengePath", Binding::BindEnum<ChallengePrereq::eChallengePath> },
        { Binding::BIND::TYPE_ENUM, "eTrainStationType", Binding::BindEnum<Sk8::FE::eSk8HUDTrainStationType> },
        { Binding::BIND::TYPE_ENUM, "eSkateShopType", Binding::BindEnum<Sk8::FE::eSk8HUDSkateShopType> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDTeleporterType", Binding::BindEnum<Sk8::FE::eSk8HUDTeleporterType> },
        { Binding::BIND::TYPE_ENUM, "eProChallengeType", Binding::BindEnum<Sk8::Challenge::eProChallengeType> },
        { Binding::BIND::TYPE_ENUM, "eChallengeIndicators", Binding::BindEnum<Sk8::Challenge::eSk8ChallengeIndicators> },
        { Binding::BIND::TYPE_FUNC, "WinChallenge", ModuleChallenge::WinChallenge },
        { Binding::BIND::TYPE_FUNC, "LoseChallenge", ModuleChallenge::LoseChallenge },
        { Binding::BIND::TYPE_FUNC, "CompleteChallenge", ModuleChallenge::CompleteChallenge },
        { Binding::BIND::TYPE_FUNC, "CreateTemporaryTriggerGroup", ModuleChallenge::CreateTemporaryTriggerGroup },
        { Binding::BIND::TYPE_FUNC, "DestroyTemporaryTriggerGroup", ModuleChallenge::DestroyTemporaryTriggerGroup },
        { Binding::BIND::TYPE_FUNC, "AddTriggerVolumeToGroup", ModuleChallenge::AddTriggerVolumeToGroup },
        { Binding::BIND::TYPE_FUNC, "RemoveTriggerVolumeFromGroup", ModuleChallenge::RemoveTriggerVolumeFromGroup },
        { Binding::BIND::TYPE_FUNC, "PostNewABD", ModuleChallenge::PostNewABD },
        { Binding::BIND::TYPE_FUNC, "OTSNewABD", ModuleChallenge::OTSNewABD },
        { Binding::BIND::TYPE_FUNC, "OTSUpdateObjective", ModuleChallenge::OTSUpdateObjective },
        { Binding::BIND::TYPE_FUNC, "CheckIfCheatEnabled", ModuleChallenge::CheckIfCheatEnabled },
        { Binding::BIND::TYPE_FUNC, "CheckIfTutorialMode", ModuleChallenge::CheckIfTutorialMode },
        { Binding::BIND::TYPE_FUNC, "SpotFound", ModuleChallenge::SpotFound },
        { Binding::BIND::TYPE_FUNC, "CheckIfSpotFound", ModuleChallenge::CheckIfSpotFound },
        { Binding::BIND::TYPE_FUNC, "CheckIfSpotOwned", ModuleChallenge::CheckIfSpotOwned },
        { Binding::BIND::TYPE_FUNC, "GetCurrentSpotABD", ModuleChallenge::GetCurrentSpotABD },
        { Binding::BIND::TYPE_FUNC, "GetFirstNewSpotFound", ModuleChallenge::GetFirstNewSpotFound },
        { Binding::BIND::TYPE_FUNC, "GetLogbookReplayFlag", ModuleChallenge::GetLogbookReplayFlag },
        { Binding::BIND::TYPE_FUNC, "SetLocationVisual", ModuleChallenge::SetLocationVisual },
        { Binding::BIND::TYPE_FUNC, "SetTriggerVisual", ModuleChallenge::SetTriggerVisual },
        { Binding::BIND::TYPE_FUNC, "SetRaceGateVisual", ModuleChallenge::SetRaceGateVisual },
        { Binding::BIND::TYPE_FUNC, "ClearVisualIndicatorsByType", ModuleChallenge::ClearVisualIndicatorsByType },
        { Binding::BIND::TYPE_FUNC, "SetAllChallengeVisualIndicators", ModuleChallenge::SetAllChallengeVisualIndicators },
        { Binding::BIND::TYPE_FUNC, "RemoveAllChallengeVisualIndicators", ModuleChallenge::RemoveAllChallengeVisualIndicators },
        { Binding::BIND::TYPE_FUNC, "SetChallengeVisualIndicatorByIndex", ModuleChallenge::SetChallengeVisualIndicatorByIndex },
        { Binding::BIND::TYPE_FUNC, "RemoveChallengeVisualIndicatorByIndex", ModuleChallenge::RemoveChallengeVisualIndicatorByIndex },
        { Binding::BIND::TYPE_FUNC, "IsShopUnlocked", ModuleChallenge::IsShopUnlocked },
        { Binding::BIND::TYPE_FUNC, "UpdateBoundaryState", ModuleChallenge::UpdateBoundaryState },
        { Binding::BIND::TYPE_FUNC, "ResetBoundaryState", ModuleChallenge::ResetBoundaryState },
        { Binding::BIND::TYPE_FUNC, "GetSessionOverride", ModuleChallenge::GetSessionOverride },
        { Binding::BIND::TYPE_FUNC, "ResetSessionOverride", ModuleChallenge::ResetSessionOverride },
        { Binding::BIND::TYPE_FUNC, "ResetChallengeSessionMarker", ModuleChallenge::ResetChallengeSessionMarker },
        { Binding::BIND::TYPE_FUNC, "SetNewSessionMarker", ModuleChallenge::SetNewSessionMarker },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Challenge", binding);
}

} // namespace Lua
