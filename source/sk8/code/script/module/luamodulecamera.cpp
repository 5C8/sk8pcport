// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Camera module: lets scripts override the gameplay camera.

#include "camera/cameramanager.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace ModuleCamera {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

/**
  \brief Camera.SetGameplayCamera(index): overrides the gameplay camera with camera index.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBBF78
int SetGameplayCamera(lua_State *lua)
{
    int index = Binding::GetInt(lua, 1);
    TheSimulation::Get().GetCameraManager().StartCameraIndexOverride(index);
    return 0;
}

/**
  \brief Camera.ResetGameplayCamera(): ends the override of SetGameplayCamera.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBC028
int ResetGameplayCamera(lua_State *lua)
{
    TheSimulation::Get().GetCameraManager().EndCameraIndexOverride();
    return 0;
}

} // namespace ModuleCamera

/**
  \brief Registers the Camera module's functions in the global table Camera.
  \param lua  The Lua state.
*/
// 0x82FBC0E0
void BindModuleCamera(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "SetGameplayCamera", ModuleCamera::SetGameplayCamera },
        { Binding::BIND::TYPE_FUNC, "ResetGameplayCamera", ModuleCamera::ResetGameplayCamera },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Camera", binding);
}

} // namespace Lua
