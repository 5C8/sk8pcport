// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Time module: the script's frame time, the simulation tick and the simulation rate.

#include "generated/eventsys/messages/cmsgsetsimrate.h"
#include "physics/phystypes.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "script/luascript.h"
#include "sim/sim.h"

namespace Lua {
namespace ModuleTime {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

/**
  \brief Time.GetDeltaTime(): the frame time of the script being executed.
  \param lua  The Lua state.
  \return     1: the time.
*/
// 0x82FA9F50
// (#line: the brace on line 18 and the assert on 20, as in the original file.)
int GetDeltaTime(lua_State *lua)
#line 18
{
    Script *script = Script::GetCurrentScript();
    XCORE_ASSERT(script);
    Binding::PushFloat(lua, script->GetDeltaTime());
    return 1;
}

/**
  \brief Time.GetVisualGameTick(): despite the name, the simulation tick (Simulation::GetGameTick).
  \param lua  The Lua state.
  \return     1: the tick.
*/
// 0x82FAF4D0
int GetVisualGameTick(lua_State *lua)
{
    int tick = TheSimulation::Get().GetGameTick();
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptGameTick, -1, tick);)   // online turns: the turn player's tick
    Binding::PushInt(lua, tick);
    return 1;
}

/**
  \brief Time.SetSimRate(simTime): asks the simulation for another rate (the time of a tick); without a positive
         time the normal rate, 60 ticks a second.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBCB90
int SetSimRate(lua_State *lua)
{
    float simTime = Binding::GetFloat(lua, 1, kUpdateTime);
    if (simTime <= 0.0f)
        simTime = kUpdateTime;

    // -1 ticks of slow motion: the rate stays until the next request.
    cMsgSetSimRate msg(simTime, -1);
    TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    return 0;
}

} // namespace ModuleTime

/**
  \brief Registers the Time module's functions in the global table Time.
  \param lua  The Lua state.
*/
// 0x82FBCCC0
void BindModuleTime(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "GetDeltaTime", ModuleTime::GetDeltaTime },
        { Binding::BIND::TYPE_FUNC, "GetVisualGameTick", ModuleTime::GetVisualGameTick },
        { Binding::BIND::TYPE_FUNC, "SetSimRate", ModuleTime::SetSimRate },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Time", binding);
}

} // namespace Lua
