// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Map module: the challenge icons of the map back end.

#include "be/be.h"
#include "be/map/be_mapmanager.h"
#include "script/LuaBinding.h"

namespace Lua {
namespace ModuleMap {

/**
  \brief Map.AddChallengeIcon(activity): adds the map icon of a challenge activity.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAB3A0
int AddChallengeIcon(lua_State *lua)
{
    Sk8::BE::MapBackEndManager *mapManager =
        static_cast<Sk8::BE::MapBackEndManager *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_MAP));
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    mapManager->AddChallengeIcon(activity, false);
    return 0;
}

/**
  \brief Map.CheckMapIcons(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA4C20
int CheckMapIcons(lua_State *lua)
{
    return 0;
}

/**
  \brief Map.ShowChallengeIcon(activity): shows the map icon of a challenge activity.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAB450
int ShowChallengeIcon(lua_State *lua)
{
    Sk8::BE::MapBackEndManager *mapManager =
        static_cast<Sk8::BE::MapBackEndManager *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_MAP));
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    mapManager->SetChallengeIconFEOnly(activity, false);
    return 0;
}

/**
  \brief Map.HideChallengeIcon(activity): hides the map icon of a challenge activity (front end only).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAB500
int HideChallengeIcon(lua_State *lua)
{
    Sk8::BE::MapBackEndManager *mapManager =
        static_cast<Sk8::BE::MapBackEndManager *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_MAP));
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    mapManager->SetChallengeIconFEOnly(activity, true);
    return 0;
}

/**
  \brief Map.RemoveAllChallengeIcons(activity): removes the map icons of a challenge activity.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAB5B0
int RemoveAllChallengeIcons(lua_State *lua)
{
    Sk8::BE::MapBackEndManager *mapManager =
        static_cast<Sk8::BE::MapBackEndManager *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_MAP));
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    mapManager->RemoveAllChallengeIcon(activity);
    return 0;
}

} // namespace ModuleMap

/**
  \brief Registers the Map module's functions in the global table Map.
  \param lua  The Lua state.
*/
// 0x82FAB658
void BindModuleMap(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "AddChallengeIcon", ModuleMap::AddChallengeIcon },
        { Binding::BIND::TYPE_FUNC, "CheckMapIcons", ModuleMap::CheckMapIcons },
        { Binding::BIND::TYPE_FUNC, "ShowChallengeIcon", ModuleMap::ShowChallengeIcon },
        { Binding::BIND::TYPE_FUNC, "HideChallengeIcon", ModuleMap::HideChallengeIcon },
        { Binding::BIND::TYPE_FUNC, "RemoveAllChallengeIcons", ModuleMap::RemoveAllChallengeIcons },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Map", binding);
}

} // namespace Lua
