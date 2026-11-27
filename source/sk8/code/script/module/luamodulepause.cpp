// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Pause module: pausing the simulation and disabling the pause menu and backpack from scripts.

#include "be/bestates/bestate_manager.h"
#include "challenge/pause/challengepausemanager.h"
#include "challenge/sk8challengesystem.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace ModulePause {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

/**
  \brief Pause.PauseSimulation(): pauses the simulation through the challenge system's pause manager.
  \param lua  The Lua state.
  \return     1, though nothing is pushed (as in the original).
*/
// 0x82FB29E0
int PauseSimulation(lua_State *lua)
{
    TheSimulation::Get().GetChallengeSys().GetPauseManager().PauseSimulation();
    return 1;
}

/**
  \brief Pause.UnpauseSimulation(): resumes the simulation PauseSimulation paused.
  \param lua  The Lua state.
  \return     1, though nothing is pushed (as in the original).
*/
// 0x82FB2AA0
int UnpauseSimulation(lua_State *lua)
{
    TheSimulation::Get().GetChallengeSys().GetPauseManager().UnpauseSimulation();
    return 1;
}

/**
  \brief Pause.DisablePauseMenuAndBackpack(): keeps the player from opening the pause menu and the backpack.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD208
int DisablePauseMenuAndBackpack(lua_State *lua)
{
    TheStateManagerBackEnd::Instance().SetDisableBackpackAndPauseMenu(true);
    return 0;
}

/**
  \brief Pause.EnablePauseMenuAndBackpack(): allows the pause menu and the backpack again.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD248
int EnablePauseMenuAndBackpack(lua_State *lua)
{
    TheStateManagerBackEnd::Instance().SetDisableBackpackAndPauseMenu(false);
    return 0;
}

} // namespace ModulePause

/**
  \brief Registers the Pause module's functions in the global table Pause.
  \param lua  The Lua state.
*/
// 0x82FBD288
void BindModulePause(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "PauseSimulation", ModulePause::PauseSimulation },
        { Binding::BIND::TYPE_FUNC, "UnpauseSimulation", ModulePause::UnpauseSimulation },
        { Binding::BIND::TYPE_FUNC, "DisablePauseMenuAndBackpack", ModulePause::DisablePauseMenuAndBackpack },
        { Binding::BIND::TYPE_FUNC, "EnablePauseMenuAndBackpack", ModulePause::EnablePauseMenuAndBackpack },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Pause", binding);
}

} // namespace Lua
