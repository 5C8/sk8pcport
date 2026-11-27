// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lua::Script: creating and running a Lua script, the stack of executing scripts, and the script's Function handles.

#include "luascript.h"

#include "luadebug.h"
#include "luafunction.h"
#include "luamanager.h"
#include "EASTL/algorithm.h"
#include "rw/core/filesys/async.h"
#include "rw/core/stdc/string.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/memory.h"
#include <string.h>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace Lua {

/// The scripts being executed, innermost last: Begin pushes a script and End pops it again.
static eastl::vector<Script *,eastl::allocator> sScriptStack;

/**
  \brief Creates a script: copies its name, has the manager create and bind its Lua state, and loads the fiber
         library (library/fiber.lua) if asked.
  \param manager       The Lua manager that runs the script.
  \param name          The script's name.
  \param includeFiber  Whether to run library/fiber.lua, which defines the Thread table Update drives.
*/
// 0x82FC1888
Script::Script(Manager &manager, const char *name, bool includeFiber)
    : mManager(manager),
      mTerminate(false)
{
    strcpy(mName, name);
    mLuaState = mManager.CreateLuaState();
    mManager.PerformLuaCBinding(mLuaState);

    if (includeFiber)
        ExecuteFile("library/fiber.lua");
}

/**
  \brief Destroys the script: resets every Function handle that still refers into it, then closes its Lua state.
*/
// 0x82FC1100
Script::~Script()
{
    ResetAllFunctions();
    lua_close(mLuaState);
}

/**
  \brief Runs one frame of the script: calls Thread.UpdateAll, which resumes the script's fibers, with this
         script on the script stack.
  \param dt  The frame time, which GetDeltaTime returns while the script runs.
*/
// 0x82FC1168
void Script::Update(float dt)
{
    mDeltaTime = dt;
    Begin();
    // The Thread table stays on the stack; lua_call pops only the function.
    lua_getglobal(mLuaState, "Thread");
    lua_pushstring(mLuaState, "UpdateAll");
    lua_gettable(mLuaState, -2);
    lua_call(mLuaState, 0, 0);
    End();
}

/**
  \brief Compiles and runs a buffer of Lua code with this script on the script stack; a compile error is ignored.
  \param buffer  The Lua source, NUL-terminated.
*/
// 0x82FC1258
void Script::ExecuteBuffer(const char *buffer)
{
    Begin();
    luaL_dostring(mLuaState, buffer);
    End();
}

/**
  \brief Runs a script file from data\script through the Lua dofile, with Debug::OnError as the error handler.
         A file that does not exist terminates the script.
  \param filename  The file's path under data\script.
*/
// 0x82FC1328
void Script::ExecuteFile(const char *filename)
{
    char pathBuffer[256];
    char szFullPath[256];

    rw::core::stdc::Snprintf(pathBuffer, sizeof(pathBuffer) - 1, "data\\script/%s", filename);
    xcore::ConvertSlashes(pathBuffer, szFullPath);

    if (!rw::core::filesys::Exists(szFullPath))
    {
        mTerminate = true;
        return;
    }

    Begin();
    lua_pushcfunction(mLuaState, Debug::OnError);
    int errfunc = lua_gettop(mLuaState);
    lua_getglobal(mLuaState, "dofile");
    lua_pushstring(mLuaState, szFullPath);
    // (#line: the assert reports line 95, as in the original file.)
#line 95
    XCORE_ASSERT(lua_pcall( mLuaState, 1, 0, errfunc ) == 0);
    lua_pop(mLuaState, 1);    // the error handler
    End();
}

/**
  \brief Gets the script being executed.
  \return  The script on top of the script stack.
*/
// 0x82FA97E0
Script *Script::GetCurrentScript()
{
    return sScriptStack.back();
}

/**
  \brief Pushes the script on the script stack: it is the current script until End.
*/
// 0x82FC0F28
void Script::Begin()
{
    sScriptStack.push_back(this);
}

/**
  \brief Pops the script off the script stack; it must be the current script.
*/
// 0x82FA9848
// (#line: body on lines 116-119 as in the original file; the assert reports line 117.)
void Script::End()
#line 116
{
    XCORE_ASSERT(sScriptStack.back() == this);
    sScriptStack.pop_back();
}

/**
  \brief Adds a Function handle that refers into this script, for ResetAllFunctions.
  \param func  The handle.
*/
// 0x82FC0FB0
void Script::AddFunction(Function *func)
{
    mFunctionList.push_back(func);
}

/**
  \brief Removes a Function handle from the script's list, if it is there.
  \param func  The handle.
*/
// 0x82FBFEE0
void Script::ReleaseFunction(Function *func)
{
    FunctionList::iterator it = eastl::find(mFunctionList.begin(), mFunctionList.end(), func);
    if (it != mFunctionList.end())
        mFunctionList.erase(it);
}

/**
  \brief Resets every Function handle that refers into this script; each Reset removes the handle from the list.
*/
// 0x82FC1030
void Script::ResetAllFunctions()
{
    while (mFunctionList.size() > 0)
        mFunctionList.back()->Reset();
}

} // namespace Lua
