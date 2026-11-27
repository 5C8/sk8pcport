// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua ChallengeSpeech module: cameraman, photographer, announcer, NPC, pro and skater speech for challenges,
/// and the speech enumerations.

#include "audio/audiosystem.h"
#include "challenge/audio/challengeaudiomanager.h"
#include "challenge/challengestatus.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "generated/eventsys/messages/cmsgiscameramanspeaking.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace Binding {

/**
  \brief Fills the enum table of Sk8::Audio::eSk8Characters.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA2220
// (#line: the assert reports line 23, as in the original file.)
template <>
int BindEnum<Sk8::Audio::eSk8Characters>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 23
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Player", Sk8::Audio::eSk8Character_Player);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Ladd", Sk8::Audio::eSk8Character_Ladd);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Rodriquez", Sk8::Audio::eSk8Character_Rodriquez);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Duffy", Sk8::Audio::eSk8Character_Duffy);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Cole", Sk8::Audio::eSk8Character_Cole);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dill", Sk8::Audio::eSk8Character_Dill);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Caroll", Sk8::Audio::eSk8Character_Caroll);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Gonzales", Sk8::Audio::eSk8Character_Gonzales);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Way", Sk8::Audio::eSk8Character_Way);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Haslam", Sk8::Audio::eSk8Character_Haslam);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Chalmers", Sk8::Audio::eSk8Character_Chalmers);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Gallant", Sk8::Audio::eSk8Character_Gallant);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Mackay", Sk8::Audio::eSk8Character_Mackay);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Smith", Sk8::Audio::eSk8Character_Smith);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Kennedy", Sk8::Audio::eSk8Character_Kennedy);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Hsu", Sk8::Audio::eSk8Character_Hsu);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dyrdek", Sk8::Audio::eSk8Character_Dyrdek);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Boykin", Sk8::Audio::eSk8Character_Boykin);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Rattray", Sk8::Audio::eSk8Character_Rattray);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Boulala", Sk8::Audio::eSk8Character_Boulala);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Busenitz", Sk8::Audio::eSk8Character_Busenitz);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Joel", Sk8::Audio::eSk8Character_Joel);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Fabio", Sk8::Audio::eSk8Character_Fabio);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Eric", Sk8::Audio::eSk8Character_Eric);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Shingo", Sk8::Audio::eSk8Character_Shingo);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Slappy", Sk8::Audio::eSk8Character_Slappy);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Freeway", Sk8::Audio::eSk8Character_Freeway);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Sammy", Sk8::Audio::eSk8Character_Sammy);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MikeHawk", Sk8::Audio::eSk8Character_MikeHawk);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Photographer1", Sk8::Audio::eSk8Character_Photographer1);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Photographer2", Sk8::Audio::eSk8Character_Photographer2);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "CameraMan", Sk8::Audio::eSk8Character_CameraMan);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Announcer", Sk8::Audio::eSk8Character_Announcer);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ESPN", Sk8::Audio::eSk8Character_ESPN);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Post", Sk8::Audio::eSk8Character_Post);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Unknown", Sk8::Audio::eSk8Character_Unknown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TeenMale1", Sk8::Audio::eSk8Character_TeenMale1);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TeenMale2", Sk8::Audio::eSk8Character_TeenMale2);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TeenMale3", Sk8::Audio::eSk8Character_TeenMale3);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TeenFemale1", Sk8::Audio::eSk8Character_TeenFemale1);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TeenFemale2", Sk8::Audio::eSk8Character_TeenFemale2);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TeenFemale3", Sk8::Audio::eSk8Character_TeenFemale3);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::Audio::eSk8Spch_Follow_ID.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA2AC0
// (#line: the assert reports line 41, as in the original file.)
template <>
int BindEnum<Sk8::Audio::eSk8Spch_Follow_ID>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 41
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Invalid", Sk8::Audio::eSk8Spch_Follow_ID_Invalid);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Gen", Sk8::Audio::eSk8Spch_Follow_ID_Gen);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Gonz", Sk8::Audio::eSk8Spch_Follow_ID_Gonz);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Free", Sk8::Audio::eSk8Spch_Follow_ID_Free);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::Audio::eSk8Spch_Announcer_ID.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA2BF8
// (#line: the assert reports line 59, as in the original file.)
template <>
int BindEnum<Sk8::Audio::eSk8Spch_Announcer_ID>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 59
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Invalid", Sk8::Audio::eSk8Spch_Announcer_ID_Invalid);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Ladd", Sk8::Audio::eSk8Spch_Announcer_ID_Ladd);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Prod", Sk8::Audio::eSk8Spch_Announcer_ID_Prod);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Duff", Sk8::Audio::eSk8Spch_Announcer_ID_Duff);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Cole", Sk8::Audio::eSk8Spch_Announcer_ID_Cole);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dill", Sk8::Audio::eSk8Spch_Announcer_ID_Dill);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MCar", Sk8::Audio::eSk8Spch_Announcer_ID_MCar);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Gonz", Sk8::Audio::eSk8Spch_Announcer_ID_Gonz);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dway", Sk8::Audio::eSk8Spch_Announcer_ID_Dway);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "CHas", Sk8::Audio::eSk8Spch_Announcer_ID_CHas);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Alex", Sk8::Audio::eSk8Spch_Announcer_ID_Alex);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Gall", Sk8::Audio::eSk8Spch_Announcer_ID_Gall);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "CMac", Sk8::Audio::eSk8Spch_Announcer_ID_CMac);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Smit", Sk8::Audio::eSk8Spch_Announcer_ID_Smit);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TKen", Sk8::Audio::eSk8Spch_Announcer_ID_TKen);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "JHsu", Sk8::Audio::eSk8Spch_Announcer_ID_JHsu);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Dyrd", Sk8::Audio::eSk8Spch_Announcer_ID_Dyrd);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Black", Sk8::Audio::eSk8Spch_Announcer_ID_Black);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Ratt", Sk8::Audio::eSk8Spch_Announcer_ID_Ratt);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Ali", Sk8::Audio::eSk8Spch_Announcer_ID_Ali);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Buse", Sk8::Audio::eSk8Spch_Announcer_ID_Buse);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Fabio", Sk8::Audio::eSk8Spch_Announcer_ID_Fabio);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Eric", Sk8::Audio::eSk8Spch_Announcer_ID_Eric);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Shin", Sk8::Audio::eSk8Spch_Announcer_ID_Shin);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Samm", Sk8::Audio::eSk8Spch_Announcer_ID_Samm);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Player", Sk8::Audio::eSk8Spch_Announcer_ID_Player);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Mike", Sk8::Audio::eSk8Spch_Announcer_ID_Mike);
    return 0;
}

} // namespace Binding

namespace ModuleChallengeSpeech {

/// The audio system singleton (no typedef in its header).
typedef SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> > TheAudioSystem;

/**
  \brief ChallengeSpeech.PlayCameramanSpeech(speechID): plays a cameraman line.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB2B60
int PlayCameramanSpeech(lua_State *lua)
{
    int speechID = Binding::GetInt(lua, 1);
    Sk8::TheSimulation::Get().GetChallengeSys().GetAudioManager().PlayCameramanSpeech(speechID);
    return 0;
}

/**
  \brief ChallengeSpeech.PlayFollowMeWarningSpeech(character, speechID, param): plays a Follow the Leader warning line.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB2C28
int PlayFollowMeWarningSpeech(lua_State *lua)
{
    Sk8::Audio::eSk8Characters character = Binding::GetEnum<Sk8::Audio::eSk8Characters>(lua, 1);
    int speechID = Binding::GetInt(lua, 2);
    int param = Binding::GetInt(lua, 3);
    Sk8::TheSimulation::Get().GetChallengeSys().GetAudioManager().PlaySpeech(character, speechID, param);
    return 0;
}

/**
  \brief ChallengeSpeech.PlayPhotographerSpeech(speechID): plays a photographer line.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB2D18
int PlayPhotographerSpeech(lua_State *lua)
{
    int speechID = Binding::GetInt(lua, 1);
    Sk8::TheSimulation::Get().GetChallengeSys().GetAudioManager().PlayPhotographerSpeech(speechID);
    return 0;
}

/**
  \brief ChallengeSpeech.PlayAnnouncerSpeech(speechID): plays an announcer line (none for ID 0).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB2DE0
int PlayAnnouncerSpeech(lua_State *lua)
{
    int speechID = Binding::GetInt(lua, 1);
    if (speechID != 0)
        Sk8::TheSimulation::Get().GetChallengeSys().GetAudioManager().PlayAnnouncerSpeech(speechID);
    return 0;
}

/**
  \brief ChallengeSpeech.PlayContextedAnnouncerSpeech(speechID, context): plays an announcer line with a context.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB2EB0
// (#line: the print reports line 153, as in the original file.)
int PlayContextedAnnouncerSpeech(lua_State *lua)
{
    int speechID = Binding::GetInt(lua, 1);
#line 153
    XCORE_PRINT("Lua", "%d is int\n", speechID);
    Sk8::Audio::eSk8Spch_Announcer_ID context = Binding::GetEnum<Sk8::Audio::eSk8Spch_Announcer_ID>(lua, 2);
    Sk8::TheSimulation::Get().GetChallengeSys().GetAudioManager().PlayAnnouncerSpeech(speechID, context);
    return 0;
}

#if defined(SK8_PC)
// PC: whether argument 1 of a ...UsingAttribute call holds speech data. A challenge whose collection lacks the speech
// attribute passes nil (the activity's __index pushes nil for a missing field) and the console read through NULL.
// Reached from the debug menu: an online challenge (ol_*) started offline runs the "not vars.IsOnline" countdown /
// start lines, and online challenges have no CountDownSpeech / StartingLineSpeech. No speech then, as online.
static bool HasSpeechArg(lua_State *lua, const char *function)
{
    if (lua_islightuserdata(lua, 1) && lua_touserdata(lua, 1) != NULL)
        return true;
    XCORE_PRINT("Default", "ChallengeSpeech.%s: no speech attribute (%s), skipped\n", function, lua_typename(lua, lua_type(lua, 1)));
    return false;
}
#endif

/**
  \brief ChallengeSpeech.PlayNPCSpeechUsingAttribute(speechInfo): plays the line a tSpeechInfo attribute names.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB2FC8
int PlayNPCSpeechUsingAttribute(lua_State *lua)
{
#if defined(SK8_PC)
    if (!HasSpeechArg(lua, "PlayNPCSpeechUsingAttribute"))
        return 0;
#endif
    const Sk8::Challenge::tSpeechInfo *speechInfo = Binding::GetData<const Sk8::Challenge::tSpeechInfo>(lua, 1);
    Sk8::Audio::eSk8Characters character = speechInfo->character;
    int speechID = speechInfo->speechID;
    Sk8::TheSimulation::Get().GetChallengeSys().GetAudioManager().PlayNPCSpeech(character, speechID);
    return 0;
}

/**
  \brief ChallengeSpeech.PlayOwnSpotSpeechUsingAttribute(speechInfo): plays the line a tOwnSpotSpeechInfo attribute
         names, with its spot as the parameter.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB30D0
int PlayOwnSpotSpeechUsingAttribute(lua_State *lua)
{
#if defined(SK8_PC)
    if (!HasSpeechArg(lua, "PlayOwnSpotSpeechUsingAttribute"))
        return 0;
#endif
    const Sk8::Challenge::tOwnSpotSpeechInfo *speechInfo = Binding::GetData<const Sk8::Challenge::tOwnSpotSpeechInfo>(lua, 1);
    Sk8::Audio::eSk8Characters character = speechInfo->speakingCharacter;
    int speechID = speechInfo->speechID;
    Sk8::Audio::eSk8Spch_Own_Spots spotOwned = speechInfo->spotOwned;
    Sk8::TheSimulation::Get().GetChallengeSys().GetAudioManager().PlaySpeech(character, speechID, spotOwned);
    return 0;
}

/**
  \brief ChallengeSpeech.PlayContextSpeechUsingAttribute(speechInfo): plays the line a tContextSpeechInfo attribute
         names, with its context as the parameter.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB31E0
int PlayContextSpeechUsingAttribute(lua_State *lua)
{
#if defined(SK8_PC)
    if (!HasSpeechArg(lua, "PlayContextSpeechUsingAttribute"))
        return 0;
#endif
    const Sk8::Challenge::tContextSpeechInfo *speechInfo = Binding::GetData<const Sk8::Challenge::tContextSpeechInfo>(lua, 1);
    Sk8::Audio::eSk8Characters character = speechInfo->speakingCharacter;
    int speechID = speechInfo->speechID;
    Sk8::Audio::eSk8Spch_CharID context = speechInfo->context;
    Sk8::TheSimulation::Get().GetChallengeSys().GetAudioManager().PlaySpeech(character, speechID, context);
    return 0;
}

/**
  \brief ChallengeSpeech.PlayNPCSpeech(character, speechID): plays a line of a character.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB32F0
int PlayNPCSpeech(lua_State *lua)
{
    Sk8::Audio::eSk8Characters character = Binding::GetEnum<Sk8::Audio::eSk8Characters>(lua, 1);
    int speechID = Binding::GetInt(lua, 2);
    Sk8::TheSimulation::Get().GetChallengeSys().GetAudioManager().PlayNPCSpeech(character, speechID);
    return 0;
}

/**
  \brief ChallengeSpeech.PlayProSpeech(activity, speechID): plays a line of the activity's pro (ProChallengePros, read
         as the speaking character).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB33C8
int PlayProSpeech(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int speechID = Binding::GetInt(lua, 2);
    Sk8::Audio::eSk8Characters pro = static_cast<Sk8::Audio::eSk8Characters>(activity->ProChallengePros());
    Sk8::TheSimulation::Get().GetChallengeSys().GetAudioManager().PlayNPCSpeech(pro, speechID);
    return 0;
}

/**
  \brief ChallengeSpeech.PlaySkaterSpeech(playerIndex, speechID): plays a line of a player's skater.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB3520
int PlaySkaterSpeech(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    int speechID = Binding::GetInt(lua, 2);
    Sk8::TheSimulation::Get().GetChallengeSys().GetAudioManager().PlaySkaterSpeech(playerIndex, speechID);
    return 0;
}

/**
  \brief ChallengeSpeech.StopCameramanSpeech(): stops the cameraman's speech channel.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB35F8
int StopCameramanSpeech(lua_State *lua)
{
    TheAudioSystem::Get().StopSpeechByChannel(Sk8::Audio::eSpeechChannel_CameraMan);
    return 0;
}

/**
  \brief ChallengeSpeech.StopMainCastSpeech(): stops the main cast's speech channel.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB3670
int StopMainCastSpeech(lua_State *lua)
{
    TheAudioSystem::Get().StopSpeechByChannel(Sk8::Audio::eSpeechChannel_Main_Cast);
    return 0;
}

/**
  \brief ChallengeSpeech.AskIfCameramanIsSpeaking(): asks the audio system whether the cameraman is speaking
         (cMsgIsCameramanSpeaking; the answer comes back as a message).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD900
int AskIfCameramanIsSpeaking(lua_State *lua)
{
    cMsgIsCameramanSpeaking msg;
    TheAudioSystem::Get().GetBroadcaster().SendMsg(msg);
    return 0;
}

} // namespace ModuleChallengeSpeech

/**
  \brief Registers the ChallengeSpeech module's enumerations and functions in the global table ChallengeSpeech.
  \param lua  The Lua state.
*/
// 0x82FBD9D8
void BindModuleChallengeSpeech(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_ENUM, "eSk8Characters", Binding::BindEnum<Sk8::Audio::eSk8Characters> },
        { Binding::BIND::TYPE_ENUM, "eSk8Spch_Follow_ID", Binding::BindEnum<Sk8::Audio::eSk8Spch_Follow_ID> },
        { Binding::BIND::TYPE_ENUM, "eSk8Spch_Announcer_ID", Binding::BindEnum<Sk8::Audio::eSk8Spch_Announcer_ID> },
        { Binding::BIND::TYPE_FUNC, "PlayCameramanSpeech", ModuleChallengeSpeech::PlayCameramanSpeech },
        { Binding::BIND::TYPE_FUNC, "PlayFollowMeWarningSpeech", ModuleChallengeSpeech::PlayFollowMeWarningSpeech },
        { Binding::BIND::TYPE_FUNC, "PlayPhotographerSpeech", ModuleChallengeSpeech::PlayPhotographerSpeech },
        { Binding::BIND::TYPE_FUNC, "PlayAnnouncerSpeech", ModuleChallengeSpeech::PlayAnnouncerSpeech },
        { Binding::BIND::TYPE_FUNC, "PlayContextedAnnouncerSpeech", ModuleChallengeSpeech::PlayContextedAnnouncerSpeech },
        { Binding::BIND::TYPE_FUNC, "PlayNPCSpeechUsingAttribute", ModuleChallengeSpeech::PlayNPCSpeechUsingAttribute },
        { Binding::BIND::TYPE_FUNC, "PlayOwnSpotSpeechUsingAttribute", ModuleChallengeSpeech::PlayOwnSpotSpeechUsingAttribute },
        { Binding::BIND::TYPE_FUNC, "PlayContextSpeechUsingAttribute", ModuleChallengeSpeech::PlayContextSpeechUsingAttribute },
        { Binding::BIND::TYPE_FUNC, "PlayNPCSpeech", ModuleChallengeSpeech::PlayNPCSpeech },
        { Binding::BIND::TYPE_FUNC, "PlayProSpeech", ModuleChallengeSpeech::PlayProSpeech },
        { Binding::BIND::TYPE_FUNC, "PlaySkaterSpeech", ModuleChallengeSpeech::PlaySkaterSpeech },
        { Binding::BIND::TYPE_FUNC, "StopCameramanSpeech", ModuleChallengeSpeech::StopCameramanSpeech },
        { Binding::BIND::TYPE_FUNC, "StopMainCastSpeech", ModuleChallengeSpeech::StopMainCastSpeech },
        { Binding::BIND::TYPE_FUNC, "AskIfCameramanIsSpeaking", ModuleChallengeSpeech::AskIfCameramanIsSpeaking },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "ChallengeSpeech", binding);
}

} // namespace Lua
