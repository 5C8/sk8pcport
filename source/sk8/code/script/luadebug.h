// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lua::Debug: prints Lua values, tables, call stacks and globals to the Lua print channel, and the error and panic handlers.

#ifndef SCRIPT_LUADEBUG_H
#define SCRIPT_LUADEBUG_H

#if defined _MSC_VER
    #pragma once
#endif

struct lua_State;

namespace Lua {
namespace Debug {

void FormatValue(lua_State *lua, int index, char *valstr, int valsize);

void PrintTableValues(lua_State *lua, int index, int depth);

void PrintCallstack(lua_State *lua, int start_level);

void PrintGlobals(lua_State *lua);

void PrintStack(lua_State *lua);

int OnError(lua_State *lua);

int OnPanic(lua_State *lua);

} // namespace Debug
} // namespace Lua

#endif // SCRIPT_LUADEBUG_H
