// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua ChallengeMusic module: mission music triggers for the challenge scripts.

#include "challenge/audio/challengeaudiomanager.h"
#include "challenge/sk8challengesystem.h"
#include "challenge/stategraph/activity.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace Binding {

/**
  \brief Fills the enum table of Sk8::Audio::eSk8MissionMusicTrigger.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA3B50
// (#line: the assert reports line 15, as in the original file.)
template <>
int BindEnum<Sk8::Audio::eSk8MissionMusicTrigger>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 15
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Countdown", Sk8::Audio::eSk8MissionMusicTrigger_Countdown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Start", Sk8::Audio::eSk8MissionMusicTrigger_Start);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Abort", Sk8::Audio::eSk8MissionMusicTrigger_Abort);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "AlmostOver", Sk8::Audio::eSk8MissionMusicTrigger_AlmostOver);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Over", Sk8::Audio::eSk8MissionMusicTrigger_Over);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Win", Sk8::Audio::eSk8MissionMusicTrigger_Win);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Lose", Sk8::Audio::eSk8MissionMusicTrigger_Lose);
    return 0;
}

} // namespace Binding

namespace ModuleChallengeMusic {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

/**
  \brief ChallengeMusic.PlayMusic(activity, trigger): triggers mission music for a challenge activity.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB4DF8
int PlayMusic(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    unsigned __int64 challengeID = activity->GetBase().GetCollection();
    Sk8::Audio::eSk8MissionMusicTrigger trigger = Binding::GetEnum<Sk8::Audio::eSk8MissionMusicTrigger>(lua, 2);
    TheSimulation::Get().GetChallengeSys().GetAudioManager().TriggerMissionMusic(trigger, challengeID);
    return 0;
}

/**
  \brief ChallengeMusic.TriggerMissionMusic(trigger): triggers mission music without a challenge.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB4F10
int TriggerMissionMusic(lua_State *lua)
{
    Sk8::Audio::eSk8MissionMusicTrigger trigger = Binding::GetEnum<Sk8::Audio::eSk8MissionMusicTrigger>(lua, 1);
    TheSimulation::Get().GetChallengeSys().GetAudioManager().TriggerMissionMusic(trigger, 0);
    return 0;
}

} // namespace ModuleChallengeMusic

/**
  \brief Registers the ChallengeMusic module in the global table ChallengeMusic: the enum table
         eSk8MissionMusicTrigger and the functions.
  \param lua  The Lua state.
*/
// 0x82FB4FD0
void BindModuleChallengeMusic(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_ENUM, "eSk8MissionMusicTrigger", Binding::BindEnum<Sk8::Audio::eSk8MissionMusicTrigger> },
        { Binding::BIND::TYPE_FUNC, "PlayMusic", ModuleChallengeMusic::PlayMusic },
        { Binding::BIND::TYPE_FUNC, "TriggerMissionMusic", ModuleChallengeMusic::TriggerMissionMusic },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "ChallengeMusic", binding);
}

} // namespace Lua
