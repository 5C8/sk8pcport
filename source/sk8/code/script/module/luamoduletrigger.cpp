// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Trigger module: trigger volume functions for scripts.

#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"
#include "trigger/triggervolumemanager.h"

namespace Lua {
namespace ModuleTrigger {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

/**
  \brief Trigger.ResetTriggerVolumeState(volumeID): resets the collision state of a trigger volume.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAE728
int ResetTriggerVolumeState(lua_State *lua)
{
    float volumeID = Binding::GetFloat(lua, 1);
    TheSimulation::Get().GetTriggerVolumeManager().ResetTriggerVolumeCollisionState(volumeID);
    return 0;
}

} // namespace ModuleTrigger

/**
  \brief Registers the Trigger module's functions in the global table Trigger.
  \param lua  The Lua state.
*/
// 0x82FAE838
void BindModuleTrigger(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "ResetTriggerVolumeState", ModuleTrigger::ResetTriggerVolumeState },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Trigger", binding);
}

} // namespace Lua
