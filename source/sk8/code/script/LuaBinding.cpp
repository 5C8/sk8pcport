// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lua binding helpers: registering a module's binding table, and moving bools, numbers, strings, functions and
/// pointers between C++ and the Lua stack.

#include "LuaBinding.h"

namespace Lua {
namespace Binding {

/**
  \brief Registers a binding table: each entry is set, under its name, in a new global table named module (or in
         the globals when module is NULL) as a number, a C function or an enum table that the entry's func fills.
  \param lua      The Lua state.
  \param module   The name of the module's global table, or NULL.
  \param binding  The entries, ending with one whose name is NULL.
*/
// 0x82F99358
void BindModule(lua_State *lua, const char *module, const BIND binding[])
{
    int table;
    if (module != NULL)
    {
        lua_newtable(lua);
        lua_pushvalue(lua, -1);
        lua_setglobal(lua, module);
        table = lua_gettop(lua);
    }
    else
    {
        table = LUA_GLOBALSINDEX;
    }

    for (int i = 0; binding[i].name != NULL; ++i)
    {
        const BIND &entry = binding[i];
        lua_pushstring(lua, entry.name);
        switch (entry.type)
        {
        case BIND::TYPE_FLOAT:
            lua_pushnumber(lua, entry.value);
            break;
        case BIND::TYPE_FUNC:
            lua_pushcfunction(lua, entry.func);
            break;
        case BIND::TYPE_ENUM:
            lua_newtable(lua);
            entry.func(lua);    // fills the table with the enumerators
            break;
        default:
            // (#line: the assert reports line 51, as in the original file.)
#line 51
            XCORE_ASSERT(0);
            return;
        }
        lua_settable(lua, table);
    }

    if (module != NULL)
        lua_pop(lua, 1);    // the module table
}

/**
  \brief Pushes a bool onto the Lua stack.
  \param lua    The Lua state.
  \param value  The value.
*/
// 0x82F994E8
void PushBool(lua_State *lua, bool value)
{
    lua_pushboolean(lua, value);
}

/**
  \brief Reads a bool from the Lua stack; the value must be a boolean.
  \param lua    The Lua state.
  \param index  The stack index.
  \return       The value.
*/
// 0x82F994F8
// (#line: the brace and the assert on lines 73 and 74, as in the original file.)
bool GetBool(lua_State *lua, int index)
#line 73
{
    LUA_BINDING_ASSERT(lua_isboolean(lua, index));
    return lua_toboolean(lua, index) != 0;
}

/**
  \brief Reads a bool from the Lua stack.
  \param lua       The Lua state.
  \param index     The stack index.
  \param defvalue  The result when the value is not a boolean.
  \return          The value, or defvalue.
*/
// 0x82F99588
bool GetBool(lua_State *lua, int index, bool defvalue)
{
    if (!lua_isboolean(lua, index))
        return defvalue;
    return lua_toboolean(lua, index) != 0;
}

/**
  \brief Pushes an int onto the Lua stack as a number.
  \param lua    The Lua state.
  \param value  The value.
*/
// 0x82F995F0
void PushInt(lua_State *lua, int value)
{
    lua_pushnumber(lua, static_cast<lua_Number>(value));
}

/**
  \brief Rounds a float to the nearest int, halves away from zero.
  \param value  The value.
  \return       The rounded value.
*/
// 0x82F99638
int RoundInt(float value)
{
    if (value >= 0.0f)
        return static_cast<int>(value + 0.5f);
    return static_cast<int>(value - 0.5f);
}

/**
  \brief Reads an int from the Lua stack; the value must be a number, which is rounded (RoundInt).
  \param lua    The Lua state.
  \param index  The stack index.
  \return       The value.
*/
// 0x82F99698
// (#line: the brace and the assert on lines 101 and 102, as in the original file.)
int GetInt(lua_State *lua, int index)
#line 101
{
    LUA_BINDING_ASSERT(lua_isnumber( lua, index ));
    return RoundInt(lua_tonumber(lua, index));
}

/**
  \brief Reads an int from the Lua stack, rounding the number (RoundInt).
  \param lua       The Lua state.
  \param index     The stack index.
  \param defvalue  The result when the value is not a number.
  \return          The value, or defvalue.
*/
// 0x82F99758
int GetInt(lua_State *lua, int index, int defvalue)
{
    if (!lua_isnumber(lua, index))
        return defvalue;
    return RoundInt(lua_tonumber(lua, index));
}

/**
  \brief Pushes a float onto the Lua stack.
  \param lua    The Lua state.
  \param value  The value.
*/
// 0x82F99808
void PushFloat(lua_State *lua, float value)
{
    lua_pushnumber(lua, value);
}

/**
  \brief Reads a float from the Lua stack; the value must be a number.
  \param lua    The Lua state.
  \param index  The stack index.
  \return       The value.
*/
// 0x82F99810
// (#line: the brace and the assert on lines 121 and 122, as in the original file.)
float GetFloat(lua_State *lua, int index)
#line 121
{
    LUA_BINDING_ASSERT(lua_isnumber( lua, index ));
    return lua_tonumber(lua, index);
}

/**
  \brief Reads a float from the Lua stack.
  \param lua       The Lua state.
  \param index     The stack index.
  \param defvalue  The result when the value is not a number.
  \return          The value, or defvalue.
*/
// 0x82F99890
float GetFloat(lua_State *lua, int index, float defvalue)
{
    if (!lua_isnumber(lua, index))
        return defvalue;
    return lua_tonumber(lua, index);
}

/**
  \brief Pushes a string onto the Lua stack (Lua keeps its own copy).
  \param lua    The Lua state.
  \param value  The string.
*/
// 0x82F99908
void PushString(lua_State *lua, const char *value)
{
    lua_pushstring(lua, value);
}

/**
  \brief Reads a string from the Lua stack; the value must be a string or a number (which is converted in place).
  \param lua    The Lua state.
  \param index  The stack index.
  \return       The string, owned by Lua.
*/
// 0x82F99910
// (#line: the brace and the assert on lines 141 and 142, as in the original file.)
const char *GetString(lua_State *lua, int index)
#line 141
{
    LUA_BINDING_ASSERT(lua_isstring( lua, index ));
    return lua_tostring(lua, index);
}

/**
  \brief Reads a string from the Lua stack.
  \param lua       The Lua state.
  \param index     The stack index.
  \param defvalue  The result when the value is neither a string nor a number.
  \return          The string (owned by Lua), or defvalue.
*/
// 0x82F99998
const char *GetString(lua_State *lua, int index, const char *defvalue)
{
    if (!lua_isstring(lua, index))
        return defvalue;
    return lua_tostring(lua, index);
}

/**
  \brief Reads a function from the Lua stack as a handle for the current script.
  \param lua    The Lua state.
  \param index  The stack index.
  \return       A handle to the function, or Function::INVALID when the value is nil.
*/
// 0x82FC1F00
Lua::Function GetFunction(lua_State *lua, int index)
{
    if (lua_isnil(lua, index))
        return Function::INVALID;
    return Function(lua, index);
}

/**
  \brief Pushes a pointer onto the Lua stack as a light userdata.
  \param lua   The Lua state.
  \param data  The pointer.
*/
// 0x82F999F8
void PushVoid(lua_State *lua, void *data)
{
    lua_pushlightuserdata(lua, data);
}

/**
  \brief Reads a pointer from the Lua stack; the value must be a light userdata.
  \param lua    The Lua state.
  \param index  The stack index.
  \return       The pointer.
*/
// 0x82F99A00
// (#line: the brace and the assert on lines 168 and 169, as in the original file.)
void *GetVoid(lua_State *lua, int index)
#line 168
{
    LUA_BINDING_ASSERT(lua_islightuserdata(lua, index));
    return lua_touserdata(lua, index);
}

/**
  \brief Reads a pointer from the Lua stack.
  \param lua       The Lua state.
  \param index     The stack index.
  \param defvalue  The result when the value is not a light userdata.
  \return          The pointer, or defvalue.
*/
// 0x82F99A80
void *GetVoid(lua_State *lua, int index, void *defvalue)
{
    if (!lua_islightuserdata(lua, index))
        return defvalue;
    return lua_touserdata(lua, index);
}

/**
  \brief Pushes nil onto the Lua stack.
  \param lua  The Lua state.
*/
// 0x82F99AD8
void PushNil(lua_State *lua)
{
    lua_pushnil(lua);
}

} // namespace Binding
} // namespace Lua
