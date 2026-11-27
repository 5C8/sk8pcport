// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Film module: the film challenge types and the session marker a filming player returns to.

#include "be/missions/be_filmmission.h"
#include "be/missions/be_missionmanager.h"
#include "entity/actor.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace Binding {

/**
  \brief Fills the enum table of Sk8::Challenge::eFilmChallengeType.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9C498
// (#line: the assert reports line 23, as in the original file.)
template <>
int BindEnum<Sk8::Challenge::eFilmChallengeType>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 23
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NoLine", Sk8::Challenge::eFilmChallengeType_NoLine);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Regular", Sk8::Challenge::eFilmChallengeType_Regular);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "CompleteLine", Sk8::Challenge::eFilmChallengeType_CompleteLine);
    return 0;
}

} // namespace Binding

namespace ModuleFilm {

/**
  \brief Film.SetSessionMarker(playerID): stores the player's current (effective) transform as the film
         mission's session marker. Nothing happens when no skater has that player ID.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB2810
int SetSessionMarker(lua_State *lua)
{
    int playerID = Binding::GetInt(lua, 1);
    Sk8::SkaterManager &skaters = Sk8::TheSimulation::Get().GetSkaterManager();
    for (unsigned int i = 0; i < skaters.GetCount(); ++i)
    {
        Sk8::Actor *actor = skaters.GetActor(i);
        if (actor->GetPlayerID() == playerID)
        {
            rw::math::vpu::Matrix44Affine sessionMarker = actor->GetEffectiveTransform();
            Sk8::BE::MissionBackEndManager::GetFilmMission()->SetSessionMarker(sessionMarker);
            break;
        }
    }
    return 0;
}

/**
  \brief Film.ReturnPlayerToSessionMarker(playerID): puts the player back at the film mission's session marker.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82F9C598
int ReturnPlayerToSessionMarker(lua_State *lua)
{
    int playerID = Binding::GetInt(lua, 1);
    Sk8::BE::MissionBackEndManager::GetFilmMission()->ReturnPlayerToSessionMarker(playerID);
    return 0;
}

} // namespace ModuleFilm

/**
  \brief Registers the Film module in the global table Film: the enum table eFilmChallengeType and the functions.
  \param lua  The Lua state.
*/
// 0x82FB29C0
void BindModuleFilm(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_ENUM, "eFilmChallengeType", Binding::BindEnum<Sk8::Challenge::eFilmChallengeType> },
        { Binding::BIND::TYPE_FUNC, "SetSessionMarker", ModuleFilm::SetSessionMarker },
        { Binding::BIND::TYPE_FUNC, "ReturnPlayerToSessionMarker", ModuleFilm::ReturnPlayerToSessionMarker },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Film", binding);
}

} // namespace Lua
