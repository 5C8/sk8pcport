// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lua::Debug: printing Lua values, tables, call stacks, globals and the stack on the Lua print channel, and the
/// error and panic handlers of the scripts.

#include "luadebug.h"

#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include <stdio.h>
#include <string.h>

extern "C" {
#include "lua.h"
}

/// Asserts a check on a Lua stack value. The check is macro-expanded before XCORE_ASSERT spells it, so a failure
/// reports lua.h's expansion: lua_istable(lua, index) reads "(lua_type(lua, (index)) == 5)".
#define LUA_DEBUG_ASSERT(expr) XCORE_ASSERT(expr)

namespace Lua {
namespace Debug {

/// Deepest table nesting PrintTableValues prints.
enum { kMaxTableDepth = 4 };

/**
  \brief Formats a Lua value for printing: booleans as true or false, numbers with %g, strings in quotes, userdata
         as their address, any other value as its type name.
  \param lua      The Lua state.
  \param index    The stack index of the value.
  \param valstr   The buffer the text goes into.
  \param valsize  The size of the buffer.
*/
// 0x82F99AE0
void FormatValue(lua_State *lua, int index, char *valstr, int valsize)
{
    int type = lua_type(lua, index);
    switch (type)
    {
    case LUA_TNUMBER:
        _snprintf(valstr, valsize, "%g", lua_tonumber(lua, index));
        break;
    case LUA_TBOOLEAN:
        _snprintf(valstr, valsize, "%s", lua_toboolean(lua, index) ? "true" : "false");
        break;
    case LUA_TSTRING:
        _snprintf(valstr, valsize, "\"%s\"", lua_tostring(lua, index));
        break;
    case LUA_TUSERDATA:
    case LUA_TLIGHTUSERDATA:
        _snprintf(valstr, valsize, "0x%p", lua_touserdata(lua, index));
        break;
    default:
        sprintf(valstr, "%s", lua_typename(lua, type));
        break;
    }
}

/**
  \brief Prints the entries of a table, one "key - value" line each, indented by depth, and the entries of tables
         in it to kMaxTableDepth levels; the "_G" entry (the globals table itself) is left out.
  \param lua    The Lua state.
  \param index  The stack index of the table (LUA_GLOBALSINDEX for the globals).
  \param depth  The nesting level of the table (0 for the top level).
*/
// 0x82FA8220
// (#line: body on lines 62-96 as in the original file; the assert reports line 78, the prints lines 83 and 91.)
void PrintTableValues(lua_State *lua, int index, int depth)
#line 62
{
    // Make a relative index absolute: the pushes below move the top.
    int top = lua_gettop(lua);
    if (index != LUA_GLOBALSINDEX && index < 0)
    {
        index = top + index + 1;
    }

    if (!lua_istable(lua, index) || depth > kMaxTableDepth)
    {
        return;
    }

    char key[256];
    char value[256];
    lua_pushnil(lua);    // first key
    LUA_DEBUG_ASSERT(lua_istable(lua, index));
    while (lua_next(lua, index) != 0)
    {
        bool printEntry = true;
        for (int i = 0; i < depth; ++i)
            XCORE_PRINT("Lua", "    ");

        FormatValue(lua, -2, key, sizeof(key));
        FormatValue(lua, -1, value, sizeof(value));
        if (strcmp(key, "\"_G\"") == 0)
            printEntry = false;
        if (printEntry)
        {
            XCORE_PRINT("Lua", "%s - %s\n", key, value);
            PrintTableValues(lua, -1, depth + 1);
        }
        lua_pop(lua, 1);    // the value; the key stays for lua_next
    }
}

/**
  \brief Prints the call stack from a level up: the source, line and name of each function, and its locals.
  \param lua          The Lua state.
  \param start_level  The first level to print (0 is the running function).
*/
// 0x82FA8438
// (#line: the prints report lines 109, 111, 113 and 133, as in the original file.)
void PrintCallstack(lua_State *lua, int start_level)
{
    lua_Debug ar;
    char valstr[256];

    for (int level = start_level; lua_getstack(lua, level, &ar) != 0; ++level)
    {
        if (lua_getinfo(lua, "nSlu", &ar) == 0)
            break;

        if (ar.name != NULL)
#line 109
            XCORE_PRINT("Lua", "\n%s line %d - function %s\n", ar.short_src, ar.currentline, ar.name);
        else if (ar.currentline > 0)
            XCORE_PRINT("Lua", "\n%s line %d\n", ar.short_src, ar.currentline);
        else
            XCORE_PRINT("Lua", "\n%s\n", ar.short_src);

        // The function's locals; Lua names the stack slots of intermediate values "(*temporary)".
        int localIndex = 1;
        const char *localName;
        while ((localName = lua_getlocal(lua, &ar, localIndex)) != NULL)
        {
            if (strcmp(localName, "(*temporary)") != 0)
            {
                FormatValue(lua, -1, valstr, sizeof(valstr));
#line 133
                XCORE_PRINT("Lua", "    local %s = %s\n", localName, valstr);
            }
            lua_pop(lua, 1);    // the local's value, which lua_getlocal pushed
            ++localIndex;
        }
    }
}

/**
  \brief Prints the global variables (PrintTableValues on the globals table).
  \param lua  The Lua state.
*/
// 0x82FA8660
// (#line: the brace and the print on lines 142 and 143, as in the original file.)
void PrintGlobals(lua_State *lua)
#line 142
{
    XCORE_PRINT("Lua", "\n\nGlobals:\n");
    PrintTableValues(lua, LUA_GLOBALSINDEX, 0);
}

/**
  \brief Prints the type of each value on the Lua stack, bottom first.
  \param lua  The Lua state.
*/
// 0x82FA86D8
// (#line: the print reports line 155, as in the original file.)
void PrintStack(lua_State *lua)
{
    int top = lua_gettop(lua);
    for (int i = 1; i <= top; ++i)
    {
        const char *typeName = lua_typename(lua, lua_type(lua, i));
#line 155
        XCORE_PRINT("Lua", "%3d - %s\n", i, typeName);
    }
}

/**
  \brief The error handler of the script calls (lua_pcall): prints the error message, the call stack and the
         globals, then asserts.
  \param lua  The Lua state, with the error message at index 1.
  \return     0: the error message stays as it is.
*/
// 0x82FA8780
// (#line: the prints report lines 163, 172 and 174, the assert line 181, as in the original file.)
int OnError(lua_State *lua)
{
#line 163
    XCORE_PRINT("Lua", "\n\n\n");

    const char *message = NULL;
    if (lua_isstring(lua, 1))
        message = lua_tostring(lua, 1);
    if (message != NULL)
#line 172
        XCORE_PRINT("Lua", "ERROR: %s\n", message);
    else
        XCORE_PRINT("Lua", "ERROR:\n");

    PrintCallstack(lua, 1);
    PrintGlobals(lua);
#line 181
    XCORE_ASSERT(0);
    return 0;
}

/**
  \brief The panic handler of the Lua states (lua_atpanic): reports the error as OnError does.
  \param lua  The Lua state.
  \return     OnError's result.
*/
// 0x82FA8900
int OnPanic(lua_State *lua)
{
    return OnError(lua);
}

} // namespace Debug
} // namespace Lua
