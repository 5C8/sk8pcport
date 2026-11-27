// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lua::Manager: owns the running Lua scripts and creates the Lua state the challenge system binds its functions into.

#ifndef SCRIPT_LUAMANAGER_H
#define SCRIPT_LUAMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "challenge/lua/luastateutility.h"
#include "EASTL/allocator.h"
#include "EASTL/vector.h"

namespace ChallengeRuntime {

struct tLuaAccessorBinding;

} // namespace ChallengeRuntime

namespace Lua {

class Script;

/// Flags of Manager::Launch and LaunchBuffer: terminate the running scripts of the same name first, and run the
/// script to completion at once on a temporary Script without a fiber instead of adding a Script to the manager.
enum LaunchFlags
{
    Launch_TerminateExisting = 1,
    Launch_NonTask = 2,
};

/// The Lua script manager (20 bytes). Launch and LaunchBuffer run a file or buffer as a Script (then
/// library/startup.lua), Terminate flags the scripts of that name (case-insensitive) for termination, Update updates
/// every script each frame and destroys the terminated ones, Destroy removes a script from the list. As the
/// ILuaStateUtility of the challenge runtime it creates the lua_State (lua_newstate with the Lua allocator, the panic
/// handler and the standard libraries) and performs the C, global and challenge bindings.
class Manager : public ChallengeRuntime::ILuaStateUtility
{
    eastl::vector<Script *,eastl::allocator> mScriptList;

public:
    Manager();

    virtual ~Manager();

    void LaunchBuffer(const char *name, const char *buffer, unsigned int flags);

    void Launch(const char *filename, unsigned int flags);

    void Terminate(const char *name);

    void Destroy(Script *script);

    void Update(float dT);

    virtual lua_State *CreateLuaState();

    virtual void PerformLuaCBinding(lua_State *state);

    virtual void PerformLuaGlobalBinding(lua_State *state);

    virtual void PerformChallengeBinding(lua_State *state);

    virtual int GetLuaAccessorBindingTable(ChallengeRuntime::tLuaAccessorBinding **gameBindTable);
};

} // namespace Lua

#endif // SCRIPT_LUAMANAGER_H
