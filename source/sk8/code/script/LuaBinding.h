// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lua binding helpers: BindModule registers a module's C functions, and the Push/Get functions move values between C++ and the Lua stack.

#ifndef SCRIPT_LUABINDING_H
#define SCRIPT_LUABINDING_H

#if defined _MSC_VER
    #pragma once
#endif

extern "C" {
#include "lua.h"
}
#include "luafunction.h"
#include "challenge/challengestatus.h"
#include "challenge/stategraph/activity.h"
#include "xcore/impl/assert.h"

/// Asserts a check on a Lua stack value. The check is macro-expanded before XCORE_ASSERT spells it, so a
/// failure reports lua.h's expansion: lua_islightuserdata(lua, index) reads "(lua_type(lua, (index)) == 2)".
#define LUA_BINDING_ASSERT(expr) XCORE_ASSERT(expr)

namespace Lua {
namespace Binding {

/// Entry of a Lua binding table, which ends with an entry whose name is NULL: BindModule registers each entry under
/// its name in a module table (or the globals) as a float constant (value), a C function (func) or an enum, a new table
/// that func fills.
struct BIND
{
    /// Kind of binding entry: end of table, float constant, function or enum table.
    enum TYPE
    {
        TYPE_END = 0,
        TYPE_FLOAT = 1,
        TYPE_FUNC = 2,
        TYPE_ENUM = 3,
    };

    BIND::TYPE type;
    const char *name;
    int (*func)(lua_State *);
    float value;
};

void BindModule(lua_State *lua, const char *module, const BIND binding[]);

void PushBool(lua_State *lua, bool value);

bool GetBool(lua_State *lua, int index);

bool GetBool(lua_State *lua, int index, bool defvalue);

void PushInt(lua_State *lua, int value);

int RoundInt(float value);

int GetInt(lua_State *lua, int index);

int GetInt(lua_State *lua, int index, int defvalue);

void PushFloat(lua_State *lua, float value);

float GetFloat(lua_State *lua, int index);

float GetFloat(lua_State *lua, int index, float defvalue);

void PushString(lua_State *lua, const char *value);

const char *GetString(lua_State *lua, int index);

const char *GetString(lua_State *lua, int index, const char *defvalue);

Lua::Function GetFunction(lua_State *lua, int index);

void PushVoid(lua_State *lua, void *data);

void *GetVoid(lua_State *lua, int index);

void *GetVoid(lua_State *lua, int index, void *defvalue);

void PushNil(lua_State *lua);

///////////////////////////////////////////////////////////////////////
// Pointers. PushData pushes a pointer as a light userdata, a bare pointer that Lua does not own, and
// GetData reads one back as a T *, asserting that the value at index is a light userdata (the defvalue
// form returns defvalue instead). GetUserData reads a full userdata, a block that Lua owns and whose
// first word points to the object.
///////////////////////////////////////////////////////////////////////

// (#line: the templates sit on their lines in the original file: braces 89-146, asserts on 96 and 112.)
#line 86
// 0x82FA6668: PushData<Sk8::cTriggerVolumeTemporaryGroup>
template <typename T>
void PushData(lua_State *lua, T *data)
{
    lua_pushlightuserdata(lua, data);
}
// 0x82FA6418: GetData<const Sk8::Challenge::tTrickSequenceInfo>
template <typename T>
T *GetData(lua_State *lua, int index)
{
    LUA_BINDING_ASSERT(lua_islightuserdata(lua, index));
    return static_cast<T *>(lua_touserdata(lua, index));
}

// 0x82FA6A60: GetData<Sk8::Challenge::tLocationID>
template <typename T>
T *GetData(lua_State *lua, int index, T *defvalue)
{
    if (!lua_islightuserdata(lua, index))
        return defvalue;
    return static_cast<T *>(lua_touserdata(lua, index));
}
// 0x82FA65E0: GetUserData<ChallengeRuntime::cActivity>
template <typename T>
T *GetUserData(lua_State *lua, int index)
{
    LUA_BINDING_ASSERT(lua_isuserdata( lua, index ));
    return *static_cast<T **>(lua_touserdata(lua, index));
}

///////////////////////////////////////////////////////////////////////
// Enums. Lua has no enum type: an enumerator crosses into a script as a number. PushEnum pushes one
// (the int value converted to lua_Number, a float in this build); GetEnum reads one through GetInt,
// which asserts that the value at index is a number (the defvalue form returns defvalue instead) and
// rounds it to the nearest int, halves away from zero.
//
// The enums that scripts name by enumerator are registered as tables of numbers: BindModule creates
// a table for each BIND::TYPE_ENUM entry of a module's binding table, and the entry's func fills it.
///////////////////////////////////////////////////////////////////////

/**
  \brief Pushes an enumerator onto the Lua stack as a number.
  \param lua    The Lua state.
  \param value  The enumerator.
*/
// 0x82FA6598: PushEnum<Sk8::Score::ETrickType>
template <typename T>
void PushEnum(lua_State *lua, T value)
{
    lua_pushnumber(lua, static_cast<lua_Number>(value));
}
// 0x82FA6410: GetEnum<Sk8::Score::ETrickType>
template <typename T>
T GetEnum(lua_State *lua, int index)
{
    return static_cast<T>(GetInt(lua, index));
}
// 0x82FA6770: GetEnum<Sk8::Challenge::eSk8ChallengeIndicators>
template <typename T>
T GetEnum(lua_State *lua, int index, T defvalue)
{
    return static_cast<T>(GetInt(lua, index, defvalue));
}

/**
  \brief Fills the enum table of an enumeration (a BIND::TYPE_ENUM entry's func): the module files define one
         explicit specialization per enumeration they register, which sets each enumerator under its name.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
template <typename T>
int BindEnum(lua_State *lua);

/// Sets enumTable[name] = value in a BindEnum specialization: the enumerator crosses as a number.
#define LUA_BIND_ENUM_VALUE(lua, enumTable, name, value) \
    (lua_pushstring(lua, name), lua_pushnumber(lua, static_cast<lua_Number>(value)), lua_settable(lua, enumTable))

} // namespace Binding
} // namespace Lua

#endif // SCRIPT_LUABINDING_H
