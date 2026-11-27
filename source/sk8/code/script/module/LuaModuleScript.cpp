// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Script module: importing, launching and terminating scripts, and running script files in the caller's
/// Lua state.

#include "script/LuaBinding.h"
#include "script/luamanager.h"
#include "script/luascript.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

#include <stdio.h>

extern "C" {
#include "lauxlib.h"
}

namespace Lua {
namespace ModuleScript {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

/**
  \brief Script.Import(filename): runs a script file in the script being executed.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FC1450
int Import(lua_State *lua)
{
    const char *filename = Binding::GetString(lua, 1);
    Script::GetCurrentScript()->ExecuteFile(filename);
    return 0;
}

/**
  \brief Script.Launch(filename): launches a script file as a new script of the Lua manager.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FC1DF0
int Launch(lua_State *lua)
{
    const char *filename = Binding::GetString(lua, 1);
    TheSimulation::Get().GetLuaManager().Launch(filename, 0);
    return 0;
}

/**
  \brief Script.Terminate([name]): terminates the scripts of a name, or without a name the script being executed.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAF1A0
int Terminate(lua_State *lua)
{
    const char *name = Binding::GetString(lua, 1, NULL);
    if (name != NULL)
        TheSimulation::Get().GetLuaManager().Terminate(name);
    else
        Script::GetCurrentScript()->Terminate();
    return 0;
}

/**
  \brief Script.LoadExternalScript(filename): loads data\script/filename and runs it in the calling Lua state; a load
         error asserts with Lua's message.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAF2C8
// (#line: the asserts report lines 71 and 77, as in the original file.)
int LoadExternalScript(lua_State *lua)
{
    const char *filename = Binding::GetString(lua, 1);
    char path[256];
    sprintf(path, "data\\script/%s", filename);

    unsigned int bufferSize = 0;
    xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    char *buffer = static_cast<char *>(fileLoader.SyncLoad(path, &bufferSize, 0, 16, &xallocator.GetCoreAllocator(kMemCategory_Lua)));
#line 71
    XCORE_ASSERT(buffer != 0);

    if (luaL_loadbuffer(lua, buffer, bufferSize, path) != 0)
    {
        if (lua_isstring(lua, -1))
        {
#line 77
            XCORE_ASSERT_MSG(false, "LUA PANIC: %s\n", lua_tostring(lua, -1));
        }
    }

    lua_pcall(lua, 0, 0, 0);
    delete[] buffer;
    return 0;
}

} // namespace ModuleScript

/**
  \brief Registers the Script module's functions in the global table Script.
  \param lua  The Lua state.
*/
// 0x82FC1EE0
void BindModuleScript(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "Import", ModuleScript::Import },
        { Binding::BIND::TYPE_FUNC, "Launch", ModuleScript::Launch },
        { Binding::BIND::TYPE_FUNC, "Terminate", ModuleScript::Terminate },
        { Binding::BIND::TYPE_FUNC, "LoadExternalScript", ModuleScript::LoadExternalScript },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Script", binding);
}

} // namespace Lua
