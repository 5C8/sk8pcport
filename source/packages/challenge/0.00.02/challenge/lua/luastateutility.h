// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ChallengeRuntime::ILuaStateUtility: the game-side hooks that create and bind the challenge Lua state.

#ifndef CHALLENGE_LUA_LUASTATEUTILITY_H
#define CHALLENGE_LUA_LUASTATEUTILITY_H

#if defined _MSC_VER
    #pragma once
#endif

struct lua_State;

namespace ChallengeRuntime {

struct tLuaAccessorBinding;

/// Implemented by the game (Sk8's LuaManager): creates the challenge Lua state and binds the game's C functions, globals
/// and challenge functions into it; GetLuaAccessorBindingTable hands cLuaAttributes the game's attribute accessors.
class ILuaStateUtility
{
public:
    ILuaStateUtility()
    {
    }

    virtual ~ILuaStateUtility()
    {
    }

    virtual lua_State *CreateLuaState() = 0;

    virtual void PerformLuaCBinding(lua_State *state) = 0;

    virtual void PerformLuaGlobalBinding(lua_State *state) = 0;

    virtual void PerformChallengeBinding(lua_State *state) = 0;

    virtual int GetLuaAccessorBindingTable(tLuaAccessorBinding **gameBindTable)
    {
        return 0;
    }
};

} // namespace ChallengeRuntime

#endif // CHALLENGE_LUA_LUASTATEUTILITY_H
