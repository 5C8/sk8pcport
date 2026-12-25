// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua ChallengeTimer module: the challenge system's countdown and count-up timers for scripts.

#include "challenge/challengetimermanager.h"
#include "challenge/sk8challengesystem.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace ModuleChallengeTimer {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

/**
  \brief ChallengeTimer.AddCountdownTimer(time): starts a countdown timer.
  \param lua  The Lua state.
  \return     1: the timer's ID.
*/
// 0x82FAF578
int AddCountdownTimer(lua_State *lua)
{
    float time = Binding::GetFloat(lua, 1);
    Binding::PushInt(lua, TheSimulation::Get().GetChallengeSys().GetTimerManager().AddCountdownTimer(time));
    return 1;
}

/**
  \brief ChallengeTimer.AddHUDCountdownTimer(time): starts a countdown timer shown on the HUD.
  \param lua  The Lua state.
  \return     1: the timer's ID.
*/
// 0x82FAF6A0
int AddHUDCountdownTimer(lua_State *lua)
{
    float time = Binding::GetFloat(lua, 1);
    Binding::PushInt(lua, TheSimulation::Get().GetChallengeSys().GetTimerManager().AddHUDCountdownTimer(time));
    return 1;
}

/**
  \brief ChallengeTimer.AddCountupTimer(): starts a count-up timer.
  \param lua  The Lua state.
  \return     1: the timer's ID.
*/
// 0x82FAF7C8
int AddCountupTimer(lua_State *lua)
{
    Binding::PushInt(lua, TheSimulation::Get().GetChallengeSys().GetTimerManager().AddCountupTimer());
    return 1;
}

/**
  \brief ChallengeTimer.RemoveCountdownTimer(id): removes a countdown timer.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAF898
int RemoveCountdownTimer(lua_State *lua)
{
    int timerId = Binding::GetInt(lua, 1);
    TheSimulation::Get().GetChallengeSys().GetTimerManager().RemoveCountdownTimer(timerId);
    return 0;
}

/**
  \brief ChallengeTimer.RemoveHUDCountdownTimer(id): removes a HUD countdown timer (as any countdown timer).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAF950
int RemoveHUDCountdownTimer(lua_State *lua)
{
    int timerId = Binding::GetInt(lua, 1);
    TheSimulation::Get().GetChallengeSys().GetTimerManager().RemoveCountdownTimer(timerId);
    return 0;
}

/**
  \brief ChallengeTimer.RemoveCountupTimer(id): removes a count-up timer.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAFA08
int RemoveCountupTimer(lua_State *lua)
{
    int timerId = Binding::GetInt(lua, 1);
    TheSimulation::Get().GetChallengeSys().GetTimerManager().RemoveCountupTimer(timerId);
    return 0;
}

/**
  \brief ChallengeTimer.ResetCountdownTimer(id, time): restarts a countdown timer with a new time.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAFAC0
int ResetCountdownTimer(lua_State *lua)
{
    int timerId = Binding::GetInt(lua, 1);
    float time = Binding::GetFloat(lua, 2);
    TheSimulation::Get().GetChallengeSys().GetTimerManager().ResetCountdownTimer(timerId, time);
    return 0;
}

/**
  \brief ChallengeTimer.GetCountupTime(id): the time of a count-up timer.
  \param lua  The Lua state.
  \return     1: the time.
*/
// 0x82FAFBD8
int GetCountupTime(lua_State *lua)
{
    int timerId = Binding::GetInt(lua, 1);
    float time = TheSimulation::Get().GetChallengeSys().GetTimerManager().GetCountupTime(timerId);
    SK8_ONLINE(Sk8Online::ScriptAnswerTimer(Sk8Online::kScriptCountupTime, timerId, time);)
    Binding::PushFloat(lua, time);
    return 1;
}

/**
  \brief ChallengeTimer.GetCountdownTime(id): the time left on a countdown timer.
  \param lua  The Lua state.
  \return     1: the time.
*/
// 0x82FAFCA0
int GetCountdownTime(lua_State *lua)
{
    int timerId = Binding::GetInt(lua, 1);
    float time = TheSimulation::Get().GetChallengeSys().GetTimerManager().GetCountdownTime(timerId);
    SK8_ONLINE(Sk8Online::ScriptAnswerTimer(Sk8Online::kScriptCountdownTime, timerId, time);)
    Binding::PushFloat(lua, time);
    return 1;
}

} // namespace ModuleChallengeTimer

/**
  \brief Registers the ChallengeTimer module's functions in the global table ChallengeTimer (AddCountupTimer is
         listed twice, as in the original).
  \param lua  The Lua state.
*/
// 0x82FAFD68
void BindModuleChallengeTimer(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "AddCountdownTimer", ModuleChallengeTimer::AddCountdownTimer },
        { Binding::BIND::TYPE_FUNC, "AddCountupTimer", ModuleChallengeTimer::AddCountupTimer },
        { Binding::BIND::TYPE_FUNC, "AddHUDCountdownTimer", ModuleChallengeTimer::AddHUDCountdownTimer },
        { Binding::BIND::TYPE_FUNC, "RemoveHUDCountdownTimer", ModuleChallengeTimer::RemoveHUDCountdownTimer },
        { Binding::BIND::TYPE_FUNC, "RemoveCountdownTimer", ModuleChallengeTimer::RemoveCountdownTimer },
        { Binding::BIND::TYPE_FUNC, "RemoveCountupTimer", ModuleChallengeTimer::RemoveCountupTimer },
        { Binding::BIND::TYPE_FUNC, "ResetCountdownTimer", ModuleChallengeTimer::ResetCountdownTimer },
        { Binding::BIND::TYPE_FUNC, "AddCountupTimer", ModuleChallengeTimer::AddCountupTimer },
        { Binding::BIND::TYPE_FUNC, "GetCountupTime", ModuleChallengeTimer::GetCountupTime },
        { Binding::BIND::TYPE_FUNC, "GetCountdownTime", ModuleChallengeTimer::GetCountdownTime },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "ChallengeTimer", binding);
}

} // namespace Lua
