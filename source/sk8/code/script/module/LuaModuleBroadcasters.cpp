// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Broadcasters module: the table Broadcasters.Ports of the game's message broadcaster port names.

#include "script/LuaBinding.h"

namespace Lua {
namespace ModuleBroadcasters {

/// Tag type of the Broadcasters.Ports table: BindEnum<eLuaBroadcasterPort> fills it with the broadcasters' port
/// names. (The PDB has no type record for it, so its enumerators are unknown; none are used.)
enum eLuaBroadcasterPort
{
};

} // namespace ModuleBroadcasters

namespace Binding {

/**
  \brief Fills the Broadcasters.Ports table: short name to port name of each game broadcaster (strings, not numbers).
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9C288
// (#line: the assert reports line 43, as in the original file.)
template <>
int BindEnum<ModuleBroadcasters::eLuaBroadcasterPort>(lua_State *lua)
{
    int stringTable = lua_gettop(lua);
#line 43
    LUA_BINDING_ASSERT(lua_istable(lua, stringTable));
    lua_pushstring(lua, "Sim");
    lua_pushstring(lua, "GameSimulationBroadcaster");
    lua_settable(lua, stringTable);
    lua_pushstring(lua, "SimThread");
    lua_pushstring(lua, "SimThreadBroadcaster");
    lua_settable(lua, stringTable);
    lua_pushstring(lua, "Pres");
    lua_pushstring(lua, "GamePresentationBroadcaster");
    lua_settable(lua, stringTable);
    lua_pushstring(lua, "PresThread");
    lua_pushstring(lua, "PresThreadBroadcaster");
    lua_settable(lua, stringTable);
    lua_pushstring(lua, "FE");
    lua_pushstring(lua, "FrontEnd");
    lua_settable(lua, stringTable);
    lua_pushstring(lua, "Challenge");
    lua_pushstring(lua, "Challenge");
    lua_settable(lua, stringTable);
    lua_pushstring(lua, "Input");
    lua_pushstring(lua, "GameInputBroadcaster");
    lua_settable(lua, stringTable);
    return 0;
}

} // namespace Binding

/**
  \brief Registers the Broadcasters module: the table Broadcasters.Ports.
  \param lua  The Lua state.
*/
// 0x82F9C430
void BindModuleBroadcasters(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_ENUM, "Ports", Binding::BindEnum<ModuleBroadcasters::eLuaBroadcasterPort> },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Broadcasters", binding);
}

} // namespace Lua
