// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChallengeRuntime::ILuaStateHolder: interface of whatever owns the challenge runtime's Lua state.

#ifndef CHALLENGE_LUA_LUASTATEHOLDER_H
#define CHALLENGE_LUA_LUASTATEHOLDER_H

#if defined _MSC_VER
    #pragma once
#endif

struct lua_State;

namespace ChallengeRuntime {

/// Gives access to the Lua state the challenge scripts run in (implemented by cLuaStateManager).
class ILuaStateHolder
{
public:
    ILuaStateHolder()
    {
    }

    virtual ~ILuaStateHolder()
    {
    }

    virtual lua_State *GetLuaState() = 0;
};

} // namespace ChallengeRuntime

#endif // CHALLENGE_LUA_LUASTATEHOLDER_H
