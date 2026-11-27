// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lua::Function: a counted reference to a Lua function of a running script.

#ifndef SCRIPT_LUAFUNCTION_H
#define SCRIPT_LUAFUNCTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "script/luascript.h"
struct lua_State;

namespace Lua {

class Script;

/// Handle to a function in the Lua registry: the script it belongs to, its Lua state and the registry reference
/// (-2 when unset). The script keeps a list of its handles so it can reset them when it ends; Set takes the
/// function at a stack index (luaL_ref) for the script on top of the script stack, or copies another handle.
class Function
{
public:
    static Function INVALID;
private:
    Script *mScript;
    lua_State *mLuaState;
    int mReference;

public:
    Function(const Function &other);

    Function(lua_State *lua, int index);

    Function();

    ~Function();

    Function &operator=(const Function &other);

    bool operator==(const Function &other) const;

    bool operator!=(const Function &other) const;

    operator bool() const;

    bool IsValid() const;

    void Reset();

    void Set(const Function &other);

    void Set(lua_State *lua, int index);

    void operator()();

private:
    void BeginCall();

    void EndCall(int);

    void SetDefaults();

    void AddScriptReference();

    void ReleaseScriptReference();
};

} // namespace Lua

#endif // SCRIPT_LUAFUNCTION_H
