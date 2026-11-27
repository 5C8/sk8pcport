// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lua::Script: one running Lua script with its own lua_State, and the stack of scripts being executed.

#ifndef SCRIPT_LUASCRIPT_H
#define SCRIPT_LUASCRIPT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"
#include "EASTL/vector.h"

struct lua_State;

namespace Lua {

class Function;
class Manager;

/// A Lua script run by the Lua::Manager (292 bytes): its name, its own lua_State (created and bound by the manager)
/// and the Function handles that refer into it, which it resets when it is destroyed. A script is pushed on a static
/// script stack while it executes (Begin/End), so code called from Lua finds it with GetCurrentScript; Update runs the
/// Lua fiber library's Thread.UpdateAll each frame, and Terminate flags it for the manager to destroy.
class Script
{
    typedef eastl::vector<Function *,eastl::allocator> FunctionList;
    Manager &mManager;
    char mName[256];
    lua_State *mLuaState;
    eastl::vector<Function *,eastl::allocator> mFunctionList;
    float mDeltaTime;
    bool mTerminate;

public:
    Script(Manager &manager, const char *name, bool includeFiber);

    virtual ~Script();

    // 0x82F99318
    const char *GetName() const
    {
        return mName;
    }

    void Update(float dt);

    void ExecuteBuffer(const char *buffer);

    void ExecuteFile(const char *filename);

    // 0x82F99328
    void Terminate()
    {
        mTerminate = true;
    }

    // 0x82F99338
    bool IsTerminating() const
    {
        return mTerminate;
    }

    static Script *GetCurrentScript();

    void Begin();

    void End();

    void AddFunction(Function *func);

    void ReleaseFunction(Function *func);

    void ResetAllFunctions();

    // 0x82F99348
    float GetDeltaTime() const
    {
        return mDeltaTime;
    }
};

} // namespace Lua

#endif // SCRIPT_LUASCRIPT_H
