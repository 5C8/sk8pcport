// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua HUD module: HUD and back-end state changes, mission results and cash for the results screens, the
/// online event log, the active mission, tutorial and film objectives, and the HUD enumerations.

#include "be/be_fe.h"
#include "be/be_profile.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_filmmission.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_ownthespotmission.h"
#include "be/missions/be_photomission.h"
#include "be/missions/be_tutorialmission.h"
#include "challenge/stategraph/activity.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgchallengeobjectivecomplete.h"
#include "scaffold/util/singletonholder.h"
#include "score/trickpattern.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace Binding {

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9C718
// (#line: the assert reports line 47, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 47
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Idle", Sk8::FE::eSk8HUDState_Idle);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FreeSkate", Sk8::FE::eSk8HUDState_FreeSkate);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NIS", Sk8::FE::eSk8HUDState_NIS);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MapScreenMain", Sk8::FE::eSk8HUDState_MapScreenMain);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LogBookFront", Sk8::FE::eSk8HUDState_LogBookFront);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SpotBibleFront", Sk8::FE::eSk8HUDState_SpotBibleFront);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SkateShopClerk", Sk8::FE::eSk8HUDState_SkateShopClerk);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SkateShopLounge", Sk8::FE::eSk8HUDState_SkateShopLounge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SkateShopStore", Sk8::FE::eSk8HUDState_SkateShopStore);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SkateShopCoffeeTable", Sk8::FE::eSk8HUDState_SkateShopCoffeeTable);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SkateShopSponsers", Sk8::FE::eSk8HUDState_SkateShopSponsers);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SkateShopMagazines", Sk8::FE::eSk8HUDState_SkateShopMagazines);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Sidekick", Sk8::FE::eSk8HUDState_Sidekick);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SidekickVideo", Sk8::FE::eSk8HUDState_SidekickVideo);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ReadMessage", Sk8::FE::eSk8HUDState_ReadMessage);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionFilmChallenge", Sk8::FE::eSk8HUDState_MissionFilmChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionSpotChallenge", Sk8::FE::eSk8HUDState_MissionSpotChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionPhotoChallenge", Sk8::FE::eSk8HUDState_MissionPhotoChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionSkateChallenge", Sk8::FE::eSk8HUDState_MissionSkateChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionTutorialChallenge", Sk8::FE::eSk8HUDState_MissionTutorialChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Backpack", Sk8::FE::eSk8HUDState_Backpack);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TermsOfService", Sk8::FE::eSk8HUDState_TermsOfService);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Options", Sk8::FE::eSk8HUDState_Options);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "EndChallengeOptions", Sk8::FE::eSk8HUDState_EndChallengeOptions);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MedicalBill", Sk8::FE::eSk8HUDState_MedicalBill);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "UnlockOverlay", Sk8::FE::eSk8HUDState_UnlockOverlay);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Replay", Sk8::FE::eSk8HUDState_Replay);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PhotoSave", Sk8::FE::eSk8HUDState_PhotoSave);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ReplaySave", Sk8::FE::eSk8HUDState_ReplaySave);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "OnlinePhotoSave", Sk8::FE::eSk8HUDState_OnlinePhotoSave);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "OnlineFootageSave", Sk8::FE::eSk8HUDState_OnlineFootageSave);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RatingMenu", Sk8::FE::eSk8HUDState_RatingMenu);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Cheats", Sk8::FE::eSk8HUDState_Cheats);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TrickTutorial", Sk8::FE::eSk8HUDState_TrickTutorial);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionDeathRaceChallenge", Sk8::FE::eSk8HUDState_MissionDeathRaceChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionSpotRaceChallenge", Sk8::FE::eSk8HUDState_MissionSpotRaceChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionBestTrickChallenge", Sk8::FE::eSk8HUDState_MissionBestTrickChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionProChallenge", Sk8::FE::eSk8HUDState_MissionProChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionJamChallenge", Sk8::FE::eSk8HUDState_MissionJamChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionDemoChallenge", Sk8::FE::eSk8HUDState_MissionDemoChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionXGamesMegarampChallenge", Sk8::FE::eSk8HUDState_MissionXGamesMegarampChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionXGamesStreetSkatingChallenge", Sk8::FE::eSk8HUDState_MissionXGamesStreetSkatingChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "CaC", Sk8::FE::eSk8HUDState_CaC);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "CaCDetails", Sk8::FE::eSk8HUDState_CaCDetails);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ExtrasMenu", Sk8::FE::eSk8HUDState_ExtrasMenu);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "BonusVideo", Sk8::FE::eSk8HUDState_BonusVideo);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Credits", Sk8::FE::eSk8HUDState_Credits);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MainMenu", Sk8::FE::eSk8HUDState_MainMenu);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "BootFlow", Sk8::FE::eSk8HUDState_BootFlow);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeaderBoard", Sk8::FE::eSk8HUDState_LeaderBoard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "XGamesLeaderBoard", Sk8::FE::eSk8HUDState_XGamesLeaderBoard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MoviePlayer", Sk8::FE::eSk8HUDState_MoviePlayer);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MoviePlayerROP", Sk8::FE::eSk8HUDState_MoviePlayerROP);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MoviePlayerNoTransition", Sk8::FE::eSk8HUDState_MoviePlayerNoTransition);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LoadingTips", Sk8::FE::eSk8HUDState_LoadingTips);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LoadingController", Sk8::FE::eSk8HUDState_LoadingController);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LoadingQuick", Sk8::FE::eSk8HUDState_LoadingQuick);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LoadingBlank", Sk8::FE::eSk8HUDState_LoadingBlank);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LoadingWelcome", Sk8::FE::eSk8HUDState_LoadingWelcome);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Intro", Sk8::FE::eSk8HUDState_Intro);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "HowToPlaySubscreen", Sk8::FE::eSk8HUDState_HowToPlaySubscreen);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "HowToPlay", Sk8::FE::eSk8HUDState_HowToPlay);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "AdidasPromotion", Sk8::FE::eSk8HUDState_AdidasPromotion);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TransitMap", Sk8::FE::eSk8HUDState_TransitMap);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Profile", Sk8::FE::eSk8HUDState_Profile);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SignUpPoster", Sk8::FE::eSk8HUDState_SignUpPoster);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Popup", Sk8::FE::eSk8HUDState_Popup);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissionFollowMeChallenge", Sk8::FE::eSk8HUDState_MissionFollowMeChallenge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "VirtualKeyboard", Sk8::FE::eSk8HUDState_VirtualKeyboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ComingSoon", Sk8::FE::eSk8HUDState_ComingSoon);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PartyPlay", Sk8::FE::eSk8HUDState_PartyPlay);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Challenge101", Sk8::FE::eSk8HUDState_Challenge101);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ChallengeInfo", Sk8::FE::eSk8HUDState_ChallengeInfo);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TutorialComplete", Sk8::FE::eSk8HUDState_TutorialComplete);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PressA", Sk8::FE::eSk8HUDState_PressA);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FreeSkateOption", Sk8::FE::eSk8HUDState_FreeSkateOption);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Teleporter", Sk8::FE::eSk8HUDState_Teleporter);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "JackedOverlay", Sk8::FE::eSk8HUDState_JackedOverlay);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "UnlockCoverageOverlay", Sk8::FE::eSk8HUDState_UnlockCoverageOverlay);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MainMenuOptions", Sk8::FE::eSk8HUDState_MainMenuOptions);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ESRB", Sk8::FE::eSk8HUDState_ESRB);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDGeneralState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9D758
// (#line: the assert reports line 66, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDGeneralState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 66
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Clear", Sk8::FE::eSk8HUDGeneralState_Clear);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SkateShop", Sk8::FE::eSk8HUDGeneralState_SkateShop);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TrainStation", Sk8::FE::eSk8HUDGeneralState_TrainStation);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "IncomingCall", Sk8::FE::eSk8HUDGeneralState_IncomingCall);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SignupRequest", Sk8::FE::eSk8HUDGeneralState_SignupRequest);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SignupPoster", Sk8::FE::eSk8HUDGeneralState_SignupPoster);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Teleporter", Sk8::FE::eSk8HUDGeneralState_Teleporter);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDSpotState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9D920
// (#line: the assert reports line 85, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDSpotState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 85
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NIS", Sk8::FE::eSk8HUDSpotState_NIS);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Information", Sk8::FE::eSk8HUDSpotState_Information);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Active", Sk8::FE::eSk8HUDSpotState_Active);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Success", Sk8::FE::eSk8HUDSpotState_Success);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftArea", Sk8::FE::eSk8HUDSpotState_LeftArea);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Failed", Sk8::FE::eSk8HUDSpotState_Failed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "OwnedIntro", Sk8::FE::eSk8HUDSpotState_OwnedIntro);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "OwnedOutro", Sk8::FE::eSk8HUDSpotState_OwnedOutro);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Magazine", Sk8::FE::eSk8HUDSpotState_Magazine);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Cash", Sk8::FE::eSk8HUDSpotState_Cash);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Leaderboard", Sk8::FE::eSk8HUDSpotState_Leaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Countdown", Sk8::FE::eSk8HUDSpotState_Countdown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Options", Sk8::FE::eSk8HUDSpotState_Options);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "OnlineBoundaryWarning", Sk8::FE::eSk8HUDSpotState_OnlineBoundaryWarning);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Setup", Sk8::FE::eSk8HUDSpotState_Setup);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "CountdownBeatABD", Sk8::FE::eSk8HUDSpotState_CountdownBeatABD);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PressAToContinue", Sk8::FE::eSk8HUDSpotState_PressAToContinue);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDSpotState_Load);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FirstNewSpotFound", Sk8::FE::eSk8HUDSpotState_FirstNewSpotFound);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDProState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9DD40
// (#line: the assert reports line 104, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDProState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 104
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDProState_Load);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SignUpPoster", Sk8::FE::eSk8HUDProState_SignUpPoster);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Hide", Sk8::FE::eSk8HUDProState_Hide);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ChallengeInfo", Sk8::FE::eSk8HUDProState_ChallengeInfo);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Active", Sk8::FE::eSk8HUDProState_Active);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Success", Sk8::FE::eSk8HUDProState_Success);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftArea", Sk8::FE::eSk8HUDProState_LeftArea);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Failed", Sk8::FE::eSk8HUDProState_Failed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Options", Sk8::FE::eSk8HUDProState_Options);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "UpdateObjectives", Sk8::FE::eSk8HUDProState_UpdateObjectives);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDFilmState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9DFA0
// (#line: the assert reports line 124, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDFilmState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 124
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDFilmState_Load);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SelectFilm", Sk8::FE::eSk8HUDFilmState_SelectFilm);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Record", Sk8::FE::eSk8HUDFilmState_Record);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Success", Sk8::FE::eSk8HUDFilmState_Success);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Failed", Sk8::FE::eSk8HUDFilmState_Failed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ShowReplay", Sk8::FE::eSk8HUDFilmState_ShowReplay);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Options", Sk8::FE::eSk8HUDFilmState_Options);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Hide", Sk8::FE::eSk8HUDFilmState_Hide);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Countdown", Sk8::FE::eSk8HUDFilmState_Countdown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "UpdateObjectives", Sk8::FE::eSk8HUDFilmState_UpdateObjectives);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "UpdateObjectivesForReal", Sk8::FE::eSk8HUDFilmState_UpdateObjectivesForReal);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDPhotoState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9E230
// (#line: the assert reports line 144, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDPhotoState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 144
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDPhotoState_Load);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SignUpPoster", Sk8::FE::eSk8HUDPhotoState_SignUpPoster);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Active", Sk8::FE::eSk8HUDPhotoState_Active);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Success", Sk8::FE::eSk8HUDPhotoState_Success);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftArea", Sk8::FE::eSk8HUDPhotoState_LeftArea);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Failed", Sk8::FE::eSk8HUDPhotoState_Failed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TakePicture", Sk8::FE::eSk8HUDPhotoState_TakePicture);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ViewPhotos", Sk8::FE::eSk8HUDPhotoState_ViewPhotos);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Options", Sk8::FE::eSk8HUDPhotoState_Options);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Hide", Sk8::FE::eSk8HUDPhotoState_Hide);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MedicalBill", Sk8::FE::eSk8HUDPhotoState_MedicalBill);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDFollowMeState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9E4C0
// (#line: the assert reports line 163, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDFollowMeState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 163
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDFollowMeState_Load);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ActionOverlay", Sk8::FE::eSk8HUDFollowMeState_ActionOverlay);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Intro", Sk8::FE::eSk8HUDFollowMeState_Intro);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "InProgress", Sk8::FE::eSk8HUDFollowMeState_InProgress);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Success", Sk8::FE::eSk8HUDFollowMeState_Success);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Failed", Sk8::FE::eSk8HUDFollowMeState_Failed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Outro", Sk8::FE::eSk8HUDFollowMeState_Outro);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Countdown", Sk8::FE::eSk8HUDFollowMeState_Countdown);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDSkateState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9E6C0
// (#line: the assert reports line 182, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDSkateState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 182
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDSkateState_Load);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Setup", Sk8::FE::eSk8HUDSkateState_Setup);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SignUpPoster", Sk8::FE::eSk8HUDSkateState_SignUpPoster);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "StartRound", Sk8::FE::eSk8HUDSkateState_StartRound);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "StartLeader", Sk8::FE::eSk8HUDSkateState_StartLeader);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeaderSuccess", Sk8::FE::eSk8HUDSkateState_LeaderSuccess);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeaderFail", Sk8::FE::eSk8HUDSkateState_LeaderFail);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "StartFollower", Sk8::FE::eSk8HUDSkateState_StartFollower);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FollowerSuccess", Sk8::FE::eSk8HUDSkateState_FollowerSuccess);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FollowerFail", Sk8::FE::eSk8HUDSkateState_FollowerFail);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Options", Sk8::FE::eSk8HUDSkateState_Options);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Leaderboard", Sk8::FE::eSk8HUDSkateState_Leaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PressAToContinue", Sk8::FE::eSk8HUDSkateState_PressAToContinue);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RefreshTrickDisplay", Sk8::FE::eSk8HUDSkateState_RefreshTrickDisplay);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageSetTrick", Sk8::FE::eSk8HUDSkateState_MessageSetTrick);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageTrickSet", Sk8::FE::eSk8HUDSkateState_MessageTrickSet);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageCopyTrick", Sk8::FE::eSk8HUDSkateState_MessageCopyTrick);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageTrickCopied", Sk8::FE::eSk8HUDSkateState_MessageTrickCopied);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageTrickWrong", Sk8::FE::eSk8HUDSkateState_MessageTrickWrong);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageTrickABD", Sk8::FE::eSk8HUDSkateState_MessageTrickABD);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageLeftArea", Sk8::FE::eSk8HUDSkateState_MessageLeftArea);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageRanOutOfTime", Sk8::FE::eSk8HUDSkateState_MessageRanOutOfTime);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageBailed", Sk8::FE::eSk8HUDSkateState_MessageBailed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageTrickNotSet", Sk8::FE::eSk8HUDSkateState_MessageTrickNotSet);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageTrickNotCopied", Sk8::FE::eSk8HUDSkateState_MessageTrickNotCopied);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDDeathRaceState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9EC10
// (#line: the assert reports line 202, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDDeathRaceState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 202
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Introduce", Sk8::FE::eSk8HUDDeathRaceState_Introduce);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RaceInfoActive", Sk8::FE::eSk8HUDDeathRaceState_RaceInfoActive);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Countdown", Sk8::FE::eSk8HUDDeathRaceState_Countdown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Active", Sk8::FE::eSk8HUDDeathRaceState_Active);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RoundSuccessLeaderboard", Sk8::FE::eSk8HUDDeathRaceState_RoundSuccessLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RaceSuccessLeaderboard", Sk8::FE::eSk8HUDDeathRaceState_RaceSuccessLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RaceFailedLeaderboard", Sk8::FE::eSk8HUDDeathRaceState_RaceFailedLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Hide", Sk8::FE::eSk8HUDDeathRaceState_Hide);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ActiveAndRaceComplete", Sk8::FE::eSk8HUDDeathRaceState_ActiveAndRaceComplete);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ActiveAndRaceFailed", Sk8::FE::eSk8HUDDeathRaceState_ActiveAndRaceFailed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ActiveAndGateMissed", Sk8::FE::eSk8HUDDeathRaceState_ActiveAndGateMissed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftArea", Sk8::FE::eSk8HUDDeathRaceState_LeftArea);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ActiveAndHideLeavingArea", Sk8::FE::eSk8HUDDeathRaceState_ActiveAndHideLeavingArea);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ActiveAndTimeExpiring", Sk8::FE::eSk8HUDDeathRaceState_ActiveAndTimeExpiring);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDDeathRaceState_Load);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "GateComplete", Sk8::FE::eSk8HUDDeathRaceState_GateComplete);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "CrossFinishLine", Sk8::FE::eSk8HUDDeathRaceState_CrossFinishLine);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Spectator", Sk8::FE::eSk8HUDDeathRaceState_Spectator);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDSpotRaceState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9F000
// (#line: the assert reports line 221, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDSpotRaceState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 221
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Introduce", Sk8::FE::eSk8HUDSpotRaceState_Introduce);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RaceInfoActive", Sk8::FE::eSk8HUDSpotRaceState_RaceInfoActive);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Countdown", Sk8::FE::eSk8HUDSpotRaceState_Countdown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Active", Sk8::FE::eSk8HUDSpotRaceState_Active);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RoundSuccessLeaderboard", Sk8::FE::eSk8HUDSpotRaceState_RoundSuccessLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RaceSuccessLeaderboard", Sk8::FE::eSk8HUDSpotRaceState_RaceSuccessLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RaceFailedLeaderboard", Sk8::FE::eSk8HUDSpotRaceState_RaceFailedLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Hide", Sk8::FE::eSk8HUDSpotRaceState_Hide);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ActiveAndRaceComplete", Sk8::FE::eSk8HUDSpotRaceState_ActiveAndRaceComplete);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ActiveAndRaceFailed", Sk8::FE::eSk8HUDSpotRaceState_ActiveAndRaceFailed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ActiveAndGateMissed", Sk8::FE::eSk8HUDSpotRaceState_ActiveAndGateMissed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftArea", Sk8::FE::eSk8HUDSpotRaceState_LeftArea);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ActiveAndSpotComplete", Sk8::FE::eSk8HUDSpotRaceState_ActiveAndSpotComplete);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ActiveAndTimeExpiring", Sk8::FE::eSk8HUDSpotRaceState_ActiveAndTimeExpiring);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDSpotRaceState_Load);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "CrossFinishLine", Sk8::FE::eSk8HUDSpotRaceState_CrossFinishLine);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Spectator", Sk8::FE::eSk8HUDSpotRaceState_Spectator);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDBestTrickState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9F3C0
// (#line: the assert reports line 240, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDBestTrickState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 240
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Introduce", Sk8::FE::eSk8HUDBestTrickState_Introduce);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Active", Sk8::FE::eSk8HUDBestTrickState_Active);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RoundLeaderboard", Sk8::FE::eSk8HUDBestTrickState_RoundLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Hide", Sk8::FE::eSk8HUDBestTrickState_Hide);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "OverallLeaderboard", Sk8::FE::eSk8HUDBestTrickState_OverallLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FinalLeaderboard", Sk8::FE::eSk8HUDBestTrickState_FinalLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SignUpPoster", Sk8::FE::eSk8HUDBestTrickState_SignUpPoster);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TrickCallout", Sk8::FE::eSk8HUDBestTrickState_TrickCallout);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Setup", Sk8::FE::eSk8HUDBestTrickState_Setup);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftArea", Sk8::FE::eSk8HUDBestTrickState_LeftArea);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Countdown", Sk8::FE::eSk8HUDBestTrickState_Countdown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "DisplayTimeLeft", Sk8::FE::eSk8HUDBestTrickState_DisplayTimeLeft);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Forfeit", Sk8::FE::eSk8HUDBestTrickState_Forfeit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDBestTrickState_Load);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageChallengeForfeit", Sk8::FE::eSk8HUDBestTrickState_MessageChallengeForfeit);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDJamState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9F718
// (#line: the assert reports line 259, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDJamState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 259
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Introduce", Sk8::FE::eSk8HUDJamState_Introduce);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Active", Sk8::FE::eSk8HUDJamState_Active);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Poster", Sk8::FE::eSk8HUDJamState_Poster);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Hide", Sk8::FE::eSk8HUDJamState_Hide);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Success", Sk8::FE::eSk8HUDJamState_Success);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Failed", Sk8::FE::eSk8HUDJamState_Failed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RoundBegin", Sk8::FE::eSk8HUDJamState_RoundBegin);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RoundComplete", Sk8::FE::eSk8HUDJamState_RoundComplete);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RoundLeaderboard", Sk8::FE::eSk8HUDJamState_RoundLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FinalLeaderboard", Sk8::FE::eSk8HUDJamState_FinalLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "OverallLeaderboard", Sk8::FE::eSk8HUDJamState_OverallLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Setup", Sk8::FE::eSk8HUDJamState_Setup);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Countdown", Sk8::FE::eSk8HUDJamState_Countdown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftArea", Sk8::FE::eSk8HUDJamState_LeftArea);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "DisplayTimeLeft", Sk8::FE::eSk8HUDJamState_DisplayTimeLeft);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SignUpPoster", Sk8::FE::eSk8HUDJamState_SignUpPoster);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TrickCallout", Sk8::FE::eSk8HUDJamState_TrickCallout);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Forfeit", Sk8::FE::eSk8HUDJamState_Forfeit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDJamState_Load);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageChallengeForfeit", Sk8::FE::eSk8HUDJamState_MessageChallengeForfeit);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDDemoState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9FB70
// (#line: the assert reports line 278, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDDemoState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 278
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Introduce", Sk8::FE::eSk8HUDDemoState_Introduce);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Active", Sk8::FE::eSk8HUDDemoState_Active);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Hide", Sk8::FE::eSk8HUDDemoState_Hide);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Success", Sk8::FE::eSk8HUDDemoState_Success);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Failed", Sk8::FE::eSk8HUDDemoState_Failed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Leaderboard", Sk8::FE::eSk8HUDDemoState_Leaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Poster", Sk8::FE::eSk8HUDDemoState_Poster);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Setup", Sk8::FE::eSk8HUDDemoState_Setup);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Countdown", Sk8::FE::eSk8HUDDemoState_Countdown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftArea", Sk8::FE::eSk8HUDDemoState_LeftArea);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "DisplayTimeLeft", Sk8::FE::eSk8HUDDemoState_DisplayTimeLeft);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Forfeit", Sk8::FE::eSk8HUDDemoState_Forfeit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDDemoState_Load);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDMegarampState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9FE68
// (#line: the assert reports line 297, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDMegarampState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 297
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Introduce", Sk8::FE::eSk8HUDMegarampState_Introduce);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Active", Sk8::FE::eSk8HUDMegarampState_Active);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Hide", Sk8::FE::eSk8HUDMegarampState_Hide);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Standings", Sk8::FE::eSk8HUDMegarampState_Standings);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "IntroCompetitors", Sk8::FE::eSk8HUDMegarampState_IntroCompetitors);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RoundLeaderboard", Sk8::FE::eSk8HUDMegarampState_RoundLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "OverallLeaderboard", Sk8::FE::eSk8HUDMegarampState_OverallLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FinalLeaderboard", Sk8::FE::eSk8HUDMegarampState_FinalLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SignUpPoster", Sk8::FE::eSk8HUDMegarampState_SignUpPoster);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Setup", Sk8::FE::eSk8HUDMegarampState_Setup);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Countdown", Sk8::FE::eSk8HUDMegarampState_Countdown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "CurrentPlayerStandings", Sk8::FE::eSk8HUDMegarampState_CurrentPlayerStandings);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDMegarampState_Load);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDStreetSkatingState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA0160
// (#line: the assert reports line 316, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDStreetSkatingState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 316
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Introduce", Sk8::FE::eSk8HUDStreetSkatingState_Introduce);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Active", Sk8::FE::eSk8HUDStreetSkatingState_Active);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Hide", Sk8::FE::eSk8HUDStreetSkatingState_Hide);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Standings", Sk8::FE::eSk8HUDStreetSkatingState_Standings);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "IntroCompetitors", Sk8::FE::eSk8HUDStreetSkatingState_IntroCompetitors);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RoundLeaderboard", Sk8::FE::eSk8HUDStreetSkatingState_RoundLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "OverallLeaderboard", Sk8::FE::eSk8HUDStreetSkatingState_OverallLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FinalLeaderboard", Sk8::FE::eSk8HUDStreetSkatingState_FinalLeaderboard);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SignUpPoster", Sk8::FE::eSk8HUDStreetSkatingState_SignUpPoster);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Setup", Sk8::FE::eSk8HUDStreetSkatingState_Setup);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Countdown", Sk8::FE::eSk8HUDStreetSkatingState_Countdown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "CurrentPlayerStandings", Sk8::FE::eSk8HUDStreetSkatingState_CurrentPlayerStandings);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftArea", Sk8::FE::eSk8HUDStreetSkatingState_LeftArea);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "DisplayTimeLeft", Sk8::FE::eSk8HUDStreetSkatingState_DisplayTimeLeft);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Forfeit", Sk8::FE::eSk8HUDStreetSkatingState_Forfeit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDStreetSkatingState_Load);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::FE::eSk8HUDTutorialState.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA04F0
// (#line: the assert reports line 335, as in the original file.)
template <>
int BindEnum<Sk8::FE::eSk8HUDTutorialState>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 335
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Load", Sk8::FE::eSk8HUDTutorialState_Load);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SignUpPoster", Sk8::FE::eSk8HUDTutorialState_SignUpPoster);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Active", Sk8::FE::eSk8HUDTutorialState_Active);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftArea", Sk8::FE::eSk8HUDTutorialState_LeftArea);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "EnterArea", Sk8::FE::eSk8HUDTutorialState_EnterArea);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ShowController", Sk8::FE::eSk8HUDTutorialState_ShowController);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "HideController", Sk8::FE::eSk8HUDTutorialState_HideController);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "UpdateController", Sk8::FE::eSk8HUDTutorialState_UpdateController);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "UpdateObjectives", Sk8::FE::eSk8HUDTutorialState_UpdateObjectives);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ShowObjectives", Sk8::FE::eSk8HUDTutorialState_ShowObjectives);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "HideObjectives", Sk8::FE::eSk8HUDTutorialState_HideObjectives);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Congratulations", Sk8::FE::eSk8HUDTutorialState_Congratulations);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Failed", Sk8::FE::eSk8HUDTutorialState_Failed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TutorialComplete", Sk8::FE::eSk8HUDTutorialState_TutorialComplete);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FailedObjectives", Sk8::FE::eSk8HUDTutorialState_FailedObjectives);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ShowTimer", Sk8::FE::eSk8HUDTutorialState_ShowTimer);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "HideTimer", Sk8::FE::eSk8HUDTutorialState_HideTimer);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "CompleteOverlay", Sk8::FE::eSk8HUDTutorialState_CompleteOverlay);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MarkObjectivesComplete", Sk8::FE::eSk8HUDTutorialState_MarkObjectivesComplete);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ShowDistanceMeter", Sk8::FE::eSk8HUDTutorialState_ShowDistanceMeter);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "HideDistanceMeter", Sk8::FE::eSk8HUDTutorialState_HideDistanceMeter);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ShowIndicator", Sk8::FE::eSk8HUDTutorialState_ShowIndicator);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "HideIndicator", Sk8::FE::eSk8HUDTutorialState_HideIndicator);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ShowRetryDialog", Sk8::FE::eSk8HUDTutorialState_ShowRetryDialog);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MessageGatePassed", Sk8::FE::eSk8HUDTutorialState_MessageGatePassed);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::BE::eSk8ControllerSequence.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA0A40
// (#line: the assert reports line 354, as in the original file.)
template <>
int BindEnum<Sk8::BE::eSk8ControllerSequence>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 354
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "None", Sk8::BE::eSk8ControllerSequence_None);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftButton", Sk8::BE::eSk8ControllerSequence_LeftButton);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "BottomButton", Sk8::BE::eSk8ControllerSequence_BottomButton);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftAndBottomButton", Sk8::BE::eSk8ControllerSequence_LeftAndBottomButton);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftAnalog", Sk8::BE::eSk8ControllerSequence_LeftAnalog);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftAnalogQuick", Sk8::BE::eSk8ControllerSequence_LeftAnalogQuick);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RightAnalog", Sk8::BE::eSk8ControllerSequence_RightAnalog);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RightAnalogTrigger", Sk8::BE::eSk8ControllerSequence_RightAnalogTrigger);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RightAnalogGesture", Sk8::BE::eSk8ControllerSequence_RightAnalogGesture);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ChristAir", Sk8::BE::eSk8ControllerSequence_ChristAir);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftTrigger", Sk8::BE::eSk8ControllerSequence_LeftTrigger);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "RightTrigger", Sk8::BE::eSk8ControllerSequence_RightTrigger);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "BothTriggers", Sk8::BE::eSk8ControllerSequence_BothTriggers);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::BE::eSk8ControllerGesture.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA0D38
// (#line: the assert reports line 374, as in the original file.)
template <>
int BindEnum<Sk8::BE::eSk8ControllerGesture>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 374
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "None", Sk8::BE::eSk8ControllerGesture_None);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Flip360", Sk8::BE::eSk8ControllerGesture_Flip360);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PopShuvit360", Sk8::BE::eSk8ControllerGesture_PopShuvit360);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Directions", Sk8::BE::eSk8ControllerGesture_Directions);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "DPadUp", Sk8::BE::eSk8ControllerGesture_DPadUp);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FSNoseSlide", Sk8::BE::eSk8ControllerGesture_FSNoseSlide);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "HeelFlip", Sk8::BE::eSk8ControllerGesture_HeelFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "KickFlip", Sk8::BE::eSk8ControllerGesture_KickFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LBDPadLeft", Sk8::BE::eSk8ControllerGesture_LBDPadLeft);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LBDPadRight", Sk8::BE::eSk8ControllerGesture_LBDPadRight);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LBHold", Sk8::BE::eSk8ControllerGesture_LBHold);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Manual", Sk8::BE::eSk8ControllerGesture_Manual);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ManualToFlip", Sk8::BE::eSk8ControllerGesture_ManualToFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Nollie", Sk8::BE::eSk8ControllerGesture_Nollie);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Nollie360HardFlip", Sk8::BE::eSk8ControllerGesture_Nollie360HardFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Nollie360Shuvit", Sk8::BE::eSk8ControllerGesture_Nollie360Shuvit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NollieKickFlip", Sk8::BE::eSk8ControllerGesture_NollieKickFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NoseManual", Sk8::BE::eSk8ControllerGesture_NoseManual);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Ollie", Sk8::BE::eSk8ControllerGesture_Ollie);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "OllieHold", Sk8::BE::eSk8ControllerGesture_OllieHold);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FSPopShuvit", Sk8::BE::eSk8ControllerGesture_FSPopShuvit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PopShuvit", Sk8::BE::eSk8ControllerGesture_PopShuvit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Pumping", Sk8::BE::eSk8ControllerGesture_Pumping);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PushAHold", Sk8::BE::eSk8ControllerGesture_PushAHold);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PushLight", Sk8::BE::eSk8ControllerGesture_PushLight);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PushXHold", Sk8::BE::eSk8ControllerGesture_PushXHold);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TriggerDirections", Sk8::BE::eSk8ControllerGesture_TriggerDirections);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TriggerLeft", Sk8::BE::eSk8ControllerGesture_TriggerLeft);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TriggerRight", Sk8::BE::eSk8ControllerGesture_TriggerRight);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TriggerSB", Sk8::BE::eSk8ControllerGesture_TriggerSB);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ChristAir", Sk8::BE::eSk8ControllerGesture_ChristAir);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Spin", Sk8::BE::eSk8ControllerGesture_Spin);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Tweak", Sk8::BE::eSk8ControllerGesture_Tweak);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "360HardFlip", Sk8::BE::eSk8ControllerGesture_360HardFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "360HeelFlip", Sk8::BE::eSk8ControllerGesture_360HeelFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "360InwardHeel", Sk8::BE::eSk8ControllerGesture_360InwardHeel);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "360FSPopShuvit", Sk8::BE::eSk8ControllerGesture_360FSPopShuvit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "HardFlip", Sk8::BE::eSk8ControllerGesture_HardFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "InwardHeel", Sk8::BE::eSk8ControllerGesture_InwardHeel);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "VarialHeelFlip", Sk8::BE::eSk8ControllerGesture_VarialHeelFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "VarialKickFlip", Sk8::BE::eSk8ControllerGesture_VarialKickFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FSNolliePopShuvit", Sk8::BE::eSk8ControllerGesture_FSNolliePopShuvit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Nollie360flip", Sk8::BE::eSk8ControllerGesture_Nollie360flip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Nollie360HeelFlip", Sk8::BE::eSk8ControllerGesture_Nollie360HeelFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Nollie360PopShuv", Sk8::BE::eSk8ControllerGesture_Nollie360PopShuv);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NollieFS360PopShuv", Sk8::BE::eSk8ControllerGesture_NollieFS360PopShuv);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NollieHardFlip", Sk8::BE::eSk8ControllerGesture_NollieHardFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NollieHeel", Sk8::BE::eSk8ControllerGesture_NollieHeel);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NollieInwardHeel", Sk8::BE::eSk8ControllerGesture_NollieInwardHeel);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NolliePopShuvit", Sk8::BE::eSk8ControllerGesture_NolliePopShuvit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NollieVarialHeelFlip", Sk8::BE::eSk8ControllerGesture_NollieVarialHeelFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NollieVarialKickFlip", Sk8::BE::eSk8ControllerGesture_NollieVarialKickFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Nollie360InwardHeelFlip", Sk8::BE::eSk8ControllerGesture_Nollie360InwardHeelFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TriggerLeftLarge", Sk8::BE::eSk8ControllerGesture_TriggerLeftLarge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TriggerRightLarge", Sk8::BE::eSk8ControllerGesture_TriggerRightLarge);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TriggerBothLarge", Sk8::BE::eSk8ControllerGesture_TriggerBothLarge);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::BE::FilmMissionBackEnd::eFilmMissionFailed.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA1898
// (#line: the assert reports line 393, as in the original file.)
template <>
int BindEnum<Sk8::BE::FilmMissionBackEnd::eFilmMissionFailed>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 393
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Unknown", Sk8::BE::FilmMissionBackEnd::eFilmMissionFailed_Unknown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Bailed", Sk8::BE::FilmMissionBackEnd::eFilmMissionFailed_Bailed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NoLine", Sk8::BE::FilmMissionBackEnd::eFilmMissionFailed_NoLine);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LeftNoSkateZone", Sk8::BE::FilmMissionBackEnd::eFilmMissionFailed_LeftNoSkateZone);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NotEnoughPoints", Sk8::BE::FilmMissionBackEnd::eFilmMissionFailed_NotEnoughPoints);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::BE::PhotoMissionBackEnd::ePhotoMissionFailed.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA1A00
// (#line: the assert reports line 412, as in the original file.)
template <>
int BindEnum<Sk8::BE::PhotoMissionBackEnd::ePhotoMissionFailed>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 412
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Unknown", Sk8::BE::PhotoMissionBackEnd::ePhotoMissionFailed_Unknown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Bailed", Sk8::BE::PhotoMissionBackEnd::ePhotoMissionFailed_Bailed);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "DidntGrindRail", Sk8::BE::PhotoMissionBackEnd::ePhotoMissionFailed_DidntGrindRail);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "DidntClearWishbone", Sk8::BE::PhotoMissionBackEnd::ePhotoMissionFailed_DidntClearWishbone);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NotEnoughPoints", Sk8::BE::PhotoMissionBackEnd::ePhotoMissionFailed_NotEnoughPoints);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::BE::OwnTheSpotMissionBackEnd::eSpotMissionFailed.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA1B68
// (#line: the assert reports line 431, as in the original file.)
template <>
int BindEnum<Sk8::BE::OwnTheSpotMissionBackEnd::eSpotMissionFailed>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 431
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Unknown", Sk8::BE::OwnTheSpotMissionBackEnd::eSpotMissionFailed_Unknown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "WipedOut", Sk8::BE::OwnTheSpotMissionBackEnd::eSpotMissionFailed_WipedOut);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "DidntBeatABD", Sk8::BE::OwnTheSpotMissionBackEnd::eSpotMissionFailed_DidntBeatABD);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MissedTheSpot", Sk8::BE::OwnTheSpotMissionBackEnd::eSpotMissionFailed_MissedTheSpot);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "WrongTrick", Sk8::BE::OwnTheSpotMissionBackEnd::eSpotMissionFailed_WrongTrick);
    return 0;
}

} // namespace Binding

namespace ModuleHUD {

/// The front end manager and the back-end state manager singletons (no typedefs in their headers).
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> >
    TheFrontEndManager;
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> >
    TheStateManager;

/// Number of objectives a mission back end holds (BaseMissionBackEnd::mObjectiveInfo).
#define MAX_OBJECTIVES 3

/// Sub-state argument that leaves the HUD state's sub-state unset.
#define NO_HUD_SUBSTATE -1

/**
  \brief HUD.LaunchPopup(): opens the action overlay screen.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD2A8
int LaunchPopup(lua_State *lua)
{
    Sk8::FE::FrontEndManager &frontEnd = TheFrontEndManager::Instance();
    frontEnd.OpenScreen(Sk8::FE::eSk8FEScreenState_ActionOverlay, NULL, Sk8::FE::DEFAULT_SCREEN_LAYER);
    return 0;
}

/**
  \brief HUD.ShowFilmChallengeGeneralHUD(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1CD0
int ShowFilmChallengeGeneralHUD(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.StartFilmChallengeCountdown(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1CE0
int StartFilmChallengeCountdown(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.ExtendLineTimerBar(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1CF0
int ExtendLineTimerBar(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.ShowFilmChallengeWonHUD(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1D00
int ShowFilmChallengeWonHUD(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.ShowFilmChallengeLostHUD(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1D10
int ShowFilmChallengeLostHUD(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.ShowFilmChallengePostReplayHUD(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1D20
int ShowFilmChallengePostReplayHUD(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.ShowFilmChallengePlayAgainHUD(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1D30
int ShowFilmChallengePlayAgainHUD(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.RemoveFilmChallengeGeneralHUD(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1D40
int RemoveFilmChallengeGeneralHUD(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.ShowPhotoChallengeGeneralHUD(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1D50
int ShowPhotoChallengeGeneralHUD(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.ShowPhotoChallengePhotosTakenHUD(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1D60
int ShowPhotoChallengePhotosTakenHUD(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.RemovePhotoChallengeGeneralHUD(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1D70
int RemovePhotoChallengeGeneralHUD(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.ShowCashEarningsOverlay(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1D80
int ShowCashEarningsOverlay(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.ShowPhotoChallengeLeavingHUD(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1D90
int ShowPhotoChallengeLeavingHUD(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.ShowPhotoChallengeFailedHUD(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1DA0
int ShowPhotoChallengeFailedHUD(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.PrepareCashState(eventCash, sponsorCash): stores the cash the active mission earned for the results
         screen and adds both amounts to the profile's cash.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1DB0
int PrepareCashState(lua_State *lua)
{
    if (!Sk8::BE::MissionBackEndManager::IsMissionInactive())
    {
        int eventCash = Binding::GetInt(lua, 1);
        int sponsorCash = Binding::GetInt(lua, 2);
        Sk8::BE::MissionBackEndManager::GetActiveMission()->SetEventCash(eventCash);
        Sk8::BE::MissionBackEndManager::GetActiveMission()->SetSponsorCash(sponsorCash);
        static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))
            ->AddToCash(eventCash + sponsorCash);
    }

    return 0;
}

/**
  \brief HUD.PrepareFilmFailState(reason): reads the failure reason and does nothing with it in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAAEC0
int PrepareFilmFailState(lua_State *lua)
{
    Binding::GetInt(lua, 1);
    return 0;
}

/**
  \brief HUD.PreparePhotoFailState(reason): stores why the photo challenge failed (ePhotoMissionFailed).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAAEF8
int PreparePhotoFailState(lua_State *lua)
{
    Sk8::BE::PhotoMissionBackEnd::ePhotoMissionFailed reason =
        static_cast<Sk8::BE::PhotoMissionBackEnd::ePhotoMissionFailed>(Binding::GetInt(lua, 1));
    Sk8::BE::MissionBackEndManager::GetPhotoMission()->SetFailedResult(reason);
    return 0;
}

/**
  \brief HUD.PrepareOwnSpotFailState(reason): stores why the own-the-spot challenge failed (eSpotMissionFailed).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAAF48
int PrepareOwnSpotFailState(lua_State *lua)
{
    Sk8::BE::OwnTheSpotMissionBackEnd::eSpotMissionFailed reason =
        static_cast<Sk8::BE::OwnTheSpotMissionBackEnd::eSpotMissionFailed>(Binding::GetInt(lua, 1));
    Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->SetFailedResult(reason);
    return 0;
}

/**
  \brief HUD.UpdateCurrentScore(score): sets the active mission's current score.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1E68
int UpdateCurrentScore(lua_State *lua)
{
    if (!Sk8::BE::MissionBackEndManager::IsMissionInactive())
    {
        int score = Binding::GetInt(lua, 1);
        Sk8::BE::MissionBackEndManager::GetActiveMission()->SetCurrentScore(score);
    }

    return 0;
}

/**
  \brief HUD.UpdateScoreToBeat(score): sets the active mission's score to beat.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1ED8
int UpdateScoreToBeat(lua_State *lua)
{
    if (!Sk8::BE::MissionBackEndManager::IsMissionInactive())
    {
        int score = Binding::GetInt(lua, 1);
        Sk8::BE::MissionBackEndManager::GetActiveMission()->SetScoreToBeat(score);
    }

    return 0;
}

/**
  \brief HUD.ChangeHUDState(state [, subState]): switches the HUD to an eSk8HUDState (sub-state -1 when not given).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD2F0
int ChangeHUDState(lua_State *lua)
{
    Sk8::FE::eSk8HUDState hudState = static_cast<Sk8::FE::eSk8HUDState>(Binding::GetInt(lua, 1));
    int subState = NO_HUD_SUBSTATE;
    if (lua_isnumber(lua, 2) != 0)
        subState = Binding::GetInt(lua, 2);
    TheStateManager::Instance().SetHUDState(hudState, subState);
    return 0;
}

/**
  \brief HUD.ChangeSkateShopHUDState(activity, state [, subState]): tells the front end which skate shop the
         activity is (its SkateShopType), then switches to the state: the free-skate HUD state, or else the
         back-end state (sub-state -1 when not given).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD368
int ChangeSkateShopHUDState(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::FE::eSk8HUDState hudState = static_cast<Sk8::FE::eSk8HUDState>(Binding::GetInt(lua, 2));
    Sk8::BE::FEBackEnd *feBackEnd =
        static_cast<Sk8::BE::FEBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE));
    if (activity->SkateShopType() == Sk8::FE::eSk8HUDSkateShopType_Hero)
        feBackEnd->SetSkateShopType(Sk8::BE::eFESkateShopTypes_Street);
    else if (activity->SkateShopType() == Sk8::FE::eSk8HUDSkateShopType_AntiHero)
        feBackEnd->SetSkateShopType(Sk8::BE::eFESkateShopTypes_Punk);
    else if (activity->SkateShopType() == Sk8::FE::eSk8HUDSkateShopType_Addidas)
        feBackEnd->SetSkateShopType(Sk8::BE::eFESkateShopTypes_Adidas);

    int subState = NO_HUD_SUBSTATE;
    if (lua_isnumber(lua, 3) != 0)
        subState = Binding::GetInt(lua, 3);
    if (hudState == Sk8::FE::eSk8HUDState_FreeSkate)
        TheStateManager::Instance().SetHUDState(Sk8::FE::eSk8HUDState_FreeSkate, subState);
    else
        TheStateManager::Instance().SetState(hudState, subState);
    return 0;
}

/**
  \brief HUD.ChangeTeleportHUDState(activity, state [, subState]): as ChangeSkateShopHUDState with the street skate
         shop (the activity is not read).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD570
int ChangeTeleportHUDState(lua_State *lua)
{
    Sk8::FE::eSk8HUDState hudState = static_cast<Sk8::FE::eSk8HUDState>(Binding::GetInt(lua, 2));
    static_cast<Sk8::BE::FEBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE))
        ->SetSkateShopType(Sk8::BE::eFESkateShopTypes_Street);

    int subState = NO_HUD_SUBSTATE;
    if (lua_isnumber(lua, 3) != 0)
        subState = Binding::GetInt(lua, 3);
    if (hudState == Sk8::FE::eSk8HUDState_FreeSkate)
        TheStateManager::Instance().SetHUDState(Sk8::FE::eSk8HUDState_FreeSkate, subState);
    else
        TheStateManager::Instance().SetState(hudState, subState);
    return 0;
}

/**
  \brief HUD.AddEventLog(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1F48
int AddEventLog(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.AddChallengeStartMessage(): adds the challenge start message to the HUD's online event log.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD630
int AddChallengeStartMessage(lua_State *lua)
{
    TheFrontEndManager::Instance().GetHudManager().GetOnlineEventLog().AddChallengeStartMessage();
    return 0;
}

/**
  \brief HUD.AddChallengeFinishMessage(): adds the challenge finish message to the HUD's online event log.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD668
int AddChallengeFinishMessage(lua_State *lua)
{
    TheFrontEndManager::Instance().GetHudManager().GetOnlineEventLog().AddChallengeFinishMessage();
    return 0;
}

/**
  \brief HUD.AddChallengeWinnerMessage(playerId): adds the challenge winner message to the HUD's online event log.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD6A0
int AddChallengeWinnerMessage(lua_State *lua)
{
    int playerId = Binding::GetInt(lua, 1);
    TheFrontEndManager::Instance().GetHudManager().GetOnlineEventLog().AddChallengeWinnerMessage(playerId);
    return 0;
}

/**
  \brief HUD.SetMissionKey(activity): makes the activity's challenge type and collection the active mission.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAAF98
int SetMissionKey(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::BE::MissionBackEndManager::SetActiveMissionType(activity->ChallengeType());
    Sk8::BE::MissionBackEndManager::SetActiveMissionKey(activity->GetBase().GetCollection());
    return 0;
}

/**
  \brief HUD.SetActiveMission(activity): makes the activity's challenge type the active mission type.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAB070
int SetActiveMission(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::BE::MissionBackEndManager::SetActiveMissionType(activity->ChallengeType());
    return 0;
}

/**
  \brief HUD.ResetActiveMission(activity): resets the active mission type of the activity's collection to unknown.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAB138
int ResetActiveMission(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::BE::MissionBackEndManager::ResetActiveMissionType(activity->GetBase().GetCollection(),
        Sk8::Challenge::eChallengeTypes_Unknown);
    return 0;
}

/**
  \brief HUD.SetActivePlayerIndex(index): sets the active mission's active player.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1F58
int SetActivePlayerIndex(lua_State *lua)
{
    if (!Sk8::BE::MissionBackEndManager::IsMissionInactive())
    {
        int playerIndex = Binding::GetInt(lua, 1);
        Sk8::BE::MissionBackEndManager::GetActiveMission()->SetActivePlayerIndex(playerIndex);
        SK8_ONLINE(Sk8Online::ScriptActivePlayer(playerIndex);)   // a Spot Battle turn's player runs the online game
    }

    return 0;
}

/**
  \brief HUD.SetupPlayers(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1FC8
int SetupPlayers(lua_State *lua)
{
    return 0;
}

/**
  \brief HUD.SetCompletedJumpDistanceObjective(): only checks for an active mission in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA1FD8
int SetCompletedJumpDistanceObjective(lua_State *lua)
{
    if (!Sk8::BE::MissionBackEndManager::IsMissionInactive())
    {
        // Nothing to do in this build.
    }

    return 0;
}

/**
  \brief HUD.SetCompletedGeneralTrickObjective(): only checks for an active mission in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA2008
int SetCompletedGeneralTrickObjective(lua_State *lua)
{
    if (!Sk8::BE::MissionBackEndManager::IsMissionInactive())
    {
        // Nothing to do in this build.
    }

    return 0;
}

/**
  \brief HUD.IncrementRequiredTrickTypeNumDone(activity, trickType): counts one more trick of a type (ETrickType)
         for the active mission.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAB1D0
int IncrementRequiredTrickTypeNumDone(lua_State *lua)
{
    if (!Sk8::BE::MissionBackEndManager::IsMissionInactive())
    {
        Sk8::Score::ETrickType trickType = static_cast<Sk8::Score::ETrickType>(Binding::GetInt(lua, 2));
        Sk8::BE::MissionBackEndManager::GetActiveMission()->IncrementTrickType(trickType);
    }

    return 0;
}

/**
  \brief HUD.SetTutorialObjective(index, halID [, points]): sets a tutorial objective's text (objectives count from
         1) and clears its completion.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA2038
int SetTutorialObjective(lua_State *lua)
{
    int objectiveIndex = Binding::GetInt(lua, 1);
    const char *halID = Binding::GetString(lua, 2);
    int points = Binding::GetInt(lua, 3, 0);
    Sk8::BE::MissionBackEndManager::GetTutorialMission()->SetObjectiveHALString(objectiveIndex - 1, halID, points, true);
    return 0;
}

/**
  \brief HUD.SetNollieTutorialObjective(index, distance): sets the pro tutorial's first nollie objective.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA20F8
int SetNollieTutorialObjective(lua_State *lua)
{
    int index = Binding::GetInt(lua, 1);
    int distance = Binding::GetInt(lua, 2);
    Sk8::BE::MissionBackEndManager::GetTutorialMission()->SetProTutorialNollieObjective1(index, distance);
    return 0;
}

/**
  \brief HUD.ShowController(sequence, gesture): shows the tutorial HUD's controller with a controller sequence and
         gesture (eSk8ControllerSequence, eSk8ControllerGesture).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD6F8
int ShowController(lua_State *lua)
{
    Sk8::BE::eSk8ControllerSequence sequence = static_cast<Sk8::BE::eSk8ControllerSequence>(Binding::GetInt(lua, 1));
    Sk8::BE::eSk8ControllerGesture gesture = static_cast<Sk8::BE::eSk8ControllerGesture>(Binding::GetInt(lua, 2));
    TheStateManager::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionTutorialChallenge,
        Sk8::FE::eSk8HUDTutorialState_ShowController);
    Sk8::BE::MissionBackEndManager::GetTutorialMission()->SetControllerSequence(sequence);
    Sk8::BE::MissionBackEndManager::GetTutorialMission()->SetControllerGesture(gesture);
    TheStateManager::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionTutorialChallenge,
        Sk8::FE::eSk8HUDTutorialState_UpdateController);
    return 0;
}

/**
  \brief HUD.MarkTutorialObjectiveComplete(index): marks one of the active mission's objectives complete (objectives
         count from 1), shows it on the tutorial HUD and tells the simulation (cMsgChallengeObjectiveComplete).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD7A8
int MarkTutorialObjectiveComplete(lua_State *lua)
{
    if (!Sk8::BE::MissionBackEndManager::IsMissionInactive())
    {
        int objectiveIndex = Binding::GetInt(lua, 1) - 1;
        Sk8::BE::MissionBackEndManager::GetActiveMission()->GetObjective(objectiveIndex).SetObjectiveComplete(true);
        TheStateManager::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionTutorialChallenge,
            Sk8::FE::eSk8HUDTutorialState_MarkObjectivesComplete);
        cMsgChallengeObjectiveComplete msg;
        Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }

    return 0;
}

/**
  \brief HUD.SetSpecificObjective(objective, index): sets up one of the film mission's objectives (objectives count
         from 1) from a film measurement objective (light userdata): its count, metric and trick pattern.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAB240
// (#line: the assert reports line 1023, as in the original file.)
int SetSpecificObjective(lua_State *lua)
{
    const Sk8::Challenge::tFilmMeasurementObjective *objective =
        Binding::GetData<Sk8::Challenge::tFilmMeasurementObjective>(lua, 1);
    int objectiveIndex = Binding::GetInt(lua, 2) - 1;
#line 1023
    XCORE_ASSERT(objectiveIndex >= 0 && objectiveIndex < MAX_OBJECTIVES);
    Sk8::BE::ChallengeObjectiveItem &objectiveItem =
        Sk8::BE::MissionBackEndManager::GetFilmMission()->GetObjective(objectiveIndex);
    objectiveItem.SetObjectiveMaxValue(objective->intMeasurementNum);
    objectiveItem.SetObjectiveCurrentValue(0);
    objectiveItem.SetObjectiveMetric(static_cast<Sk8::BE::ObjectiveMetricUnit>(objective->metricType));

    // The trick pattern: the first trick of the sequence, matched as an exact trick or a trick type.
    if (Sk8::Score::GetMatchTypeEnum(objective->trickSequenceInfo.intIsType1) == Sk8::Score::eTrickPatterMatchTypeExactTrick)
        objectiveItem.SetTrickMatchType(0, Sk8::Score::eTrickPatterMatchTypeExactTrick);
    else if (Sk8::Score::GetMatchTypeEnum(objective->trickSequenceInfo.intIsType1) == Sk8::Score::eTrickPatterMatchTypeTrickType)
        objectiveItem.SetTrickMatchType(0, Sk8::Score::eTrickPatterMatchTypeTrickType);
    Sk8::Score::TrickPatternItemValue trickValue =
        Sk8::Score::GetTrickPatternItemValue(objective->trickSequenceInfo.intIsType1,
            objective->trickSequenceInfo.TrickName1);
    objectiveItem.SetTrickPatternItemValue(0, trickValue);
    return 0;
}

/**
  \brief HUD.SetWinState(won): sets the active mission's win state.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA2170
// (#line: the assert reports line 1062, as in the original file.)
int SetWinState(lua_State *lua)
{
    if (!Sk8::BE::MissionBackEndManager::IsMissionInactive())
    {
        bool won = Binding::GetBool(lua, 1);
#line 1062
        XCORE_ASSERT(Sk8::BE::MissionBackEndManager::GetActiveMission());
        Sk8::BE::MissionBackEndManager::GetActiveMission()->SetWinState(won);
    }

    return 0;
}

} // namespace ModuleHUD

/**
  \brief Registers the HUD module's enumerations and functions with a Lua state.
  \param lua  The Lua state.
*/
// 0x82FBD8E0
void BindModuleHUD(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_ENUM, "eSk8HUDState", Binding::BindEnum<Sk8::FE::eSk8HUDState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDGeneralState", Binding::BindEnum<Sk8::FE::eSk8HUDGeneralState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDSpotState", Binding::BindEnum<Sk8::FE::eSk8HUDSpotState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDPhotoState", Binding::BindEnum<Sk8::FE::eSk8HUDPhotoState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDDeathRaceState", Binding::BindEnum<Sk8::FE::eSk8HUDDeathRaceState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDSpotRaceState", Binding::BindEnum<Sk8::FE::eSk8HUDSpotRaceState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDBestTrickState", Binding::BindEnum<Sk8::FE::eSk8HUDBestTrickState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDJamState", Binding::BindEnum<Sk8::FE::eSk8HUDJamState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDDemoState", Binding::BindEnum<Sk8::FE::eSk8HUDDemoState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDMegarampState", Binding::BindEnum<Sk8::FE::eSk8HUDMegarampState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDStreetSkatingState", Binding::BindEnum<Sk8::FE::eSk8HUDStreetSkatingState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDFollowMeState", Binding::BindEnum<Sk8::FE::eSk8HUDFollowMeState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDSkateState", Binding::BindEnum<Sk8::FE::eSk8HUDSkateState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDFilmFailedState",
            Binding::BindEnum<Sk8::BE::FilmMissionBackEnd::eFilmMissionFailed> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDPhotoFailedState",
            Binding::BindEnum<Sk8::BE::PhotoMissionBackEnd::ePhotoMissionFailed> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDSpotFailedState",
            Binding::BindEnum<Sk8::BE::OwnTheSpotMissionBackEnd::eSpotMissionFailed> },
        { Binding::BIND::TYPE_ENUM, "eSk8ControllerSequence", Binding::BindEnum<Sk8::BE::eSk8ControllerSequence> },
        { Binding::BIND::TYPE_ENUM, "eSk8ControllerGesture", Binding::BindEnum<Sk8::BE::eSk8ControllerGesture> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDTutorialState", Binding::BindEnum<Sk8::FE::eSk8HUDTutorialState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDProState", Binding::BindEnum<Sk8::FE::eSk8HUDProState> },
        { Binding::BIND::TYPE_ENUM, "eSk8HUDFilmState", Binding::BindEnum<Sk8::FE::eSk8HUDFilmState> },
        { Binding::BIND::TYPE_FUNC, "ShowCashEarningsOverlay", ModuleHUD::ShowCashEarningsOverlay },
        { Binding::BIND::TYPE_FUNC, "PrepareCashState", ModuleHUD::PrepareCashState },
        { Binding::BIND::TYPE_FUNC, "PrepareFilmFailState", ModuleHUD::PrepareFilmFailState },
        { Binding::BIND::TYPE_FUNC, "PreparePhotoFailState", ModuleHUD::PreparePhotoFailState },
        { Binding::BIND::TYPE_FUNC, "PrepareOwnSpotFailState", ModuleHUD::PrepareOwnSpotFailState },
        { Binding::BIND::TYPE_FUNC, "UpdateCurrentScore", ModuleHUD::UpdateCurrentScore },
        { Binding::BIND::TYPE_FUNC, "UpdateScoreToBeat", ModuleHUD::UpdateScoreToBeat },
        { Binding::BIND::TYPE_FUNC, "ChangeHUDState", ModuleHUD::ChangeHUDState },
        { Binding::BIND::TYPE_FUNC, "ChangeSkateShopHUDState", ModuleHUD::ChangeSkateShopHUDState },
        { Binding::BIND::TYPE_FUNC, "ChangeTeleportHUDState", ModuleHUD::ChangeTeleportHUDState },
        { Binding::BIND::TYPE_FUNC, "AddEventLog", ModuleHUD::AddEventLog },
        { Binding::BIND::TYPE_FUNC, "AddChallengeStartMessage", ModuleHUD::AddChallengeStartMessage },
        { Binding::BIND::TYPE_FUNC, "AddChallengeFinishMessage", ModuleHUD::AddChallengeFinishMessage },
        { Binding::BIND::TYPE_FUNC, "AddChallengeWinnerMessage", ModuleHUD::AddChallengeWinnerMessage },
        { Binding::BIND::TYPE_FUNC, "SetMissionKey", ModuleHUD::SetMissionKey },
        { Binding::BIND::TYPE_FUNC, "SetActiveMission", ModuleHUD::SetActiveMission },
        { Binding::BIND::TYPE_FUNC, "ResetActiveMission", ModuleHUD::ResetActiveMission },
        { Binding::BIND::TYPE_FUNC, "SetActivePlayerIndex", ModuleHUD::SetActivePlayerIndex },
        { Binding::BIND::TYPE_FUNC, "SetupPlayers", ModuleHUD::SetupPlayers },
        { Binding::BIND::TYPE_FUNC, "SetCompletedJumpDistanceObjective", ModuleHUD::SetCompletedJumpDistanceObjective },
        { Binding::BIND::TYPE_FUNC, "SetCompletedGeneralTrickObjective", ModuleHUD::SetCompletedGeneralTrickObjective },
        { Binding::BIND::TYPE_FUNC, "IncrementRequiredTrickTypeNumDone", ModuleHUD::IncrementRequiredTrickTypeNumDone },
        { Binding::BIND::TYPE_FUNC, "SetTutorialObjective", ModuleHUD::SetTutorialObjective },
        { Binding::BIND::TYPE_FUNC, "SetNollieTutorialObjective", ModuleHUD::SetNollieTutorialObjective },
        { Binding::BIND::TYPE_FUNC, "MarkTutorialObjectiveComplete", ModuleHUD::MarkTutorialObjectiveComplete },
        { Binding::BIND::TYPE_FUNC, "ShowController", ModuleHUD::ShowController },
        { Binding::BIND::TYPE_FUNC, "SetWinState", ModuleHUD::SetWinState },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "HUD", binding);
}

} // namespace Lua
