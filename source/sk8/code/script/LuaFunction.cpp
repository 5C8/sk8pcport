// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lua::Function: handles to Lua functions held in the Lua registry, tracked by the script they belong to.

#include "luafunction.h"

#include "luascript.h"
#include "xcore/impl/assert.h"

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace Lua {

/// The unset handle; Binding::GetFunction returns it for a nil argument.
Function Function::INVALID;

/**
  \brief Creates an unset handle.
*/
// 0x82FA8908
Function::Function()
{
    SetDefaults();
}

/**
  \brief Creates a handle to the function at a Lua stack index, for the current script.
  \param lua    The Lua state.
  \param index  The stack index of the function.
*/
// 0x82FC1A10
Function::Function(lua_State *lua, int index)
{
    SetDefaults();
    Set(lua, index);
}

/**
  \brief Creates a handle to the same function as another handle.
  \param other  The handle to copy.
*/
// 0x82FC1A68
Function::Function(const Function &other)
{
    SetDefaults();
    Set(other);
}

/**
  \brief Destroys the handle, removing it from its script's list.
*/
// 0x82FC10D8
Function::~Function()
{
    Reset();
}

/**
  \brief Makes the handle refer to the same function as another handle.
  \param other  The handle to copy.
  \return       This handle.
*/
// 0x82FC1AC0
Function &Function::operator=(const Function &other)
{
    Set(other);
    return *this;
}

/**
  \brief Compares two handles.
  \param other  The handle to compare with.
  \return       True if both have the same script, Lua state and registry reference.
*/
// 0x82F99C98
bool Function::operator==(const Function &other) const
{
    if (mScript != other.mScript)
        return false;
    if (mLuaState != other.mLuaState)
        return false;
    if (mReference != other.mReference)
        return false;
    return true;
}

/**
  \brief Compares two handles.
  \param other  The handle to compare with.
  \return       True if they differ in script, Lua state or registry reference.
*/
// 0x82F99CE8
bool Function::operator!=(const Function &other) const
{
    return !(*this == other);
}

/**
  \brief Checks whether the handle refers to a function.
  \return  True if it has a script, a Lua state and a registry reference that is neither unset nor nil.
*/
// 0x82F99D58
bool Function::IsValid() const
{
    if (mScript == NULL)
        return false;
    if (mLuaState == NULL)
        return false;
    if (mReference == LUA_NOREF || mReference == LUA_REFNIL)
        return false;
    return true;
}

/**
  \brief Clears the handle's script, Lua state and registry reference.
*/
// 0x82F99DA0
void Function::SetDefaults()
{
    mScript = NULL;
    mLuaState = NULL;
    mReference = LUA_NOREF;
}

/**
  \brief Removes the handle from its script's list and clears it. The registry reference is not released.
*/
// 0x82FC0E88
void Function::Reset()
{
    ReleaseScriptReference();
    SetDefaults();
}

/**
  \brief Makes the handle refer to the function at a Lua stack index: the function is stored in the registry
         (luaL_ref) and the handle is added to the list of the script being executed.
  \param lua    The Lua state.
  \param index  The stack index of the function.
*/
// 0x82FC1520
// (#line: body on lines 79-92 as in the original file; the asserts report lines 83 and 86.)
void Function::Set(lua_State *lua, int index)
#line 79
{
    ReleaseScriptReference();

    mScript = Script::GetCurrentScript();
    XCORE_ASSERT(mScript != NULL);

    mLuaState = lua;
    XCORE_ASSERT(mLuaState != NULL);

    lua_pushvalue(lua, index);
    mReference = luaL_ref(lua, LUA_REGISTRYINDEX);

    AddScriptReference();
}

/**
  \brief Makes the handle refer to the same function as another handle, moving it to that handle's script.
  \param other  The handle to copy.
*/
// 0x82FC1670
void Function::Set(const Function &other)
{
    if (*this != other)
    {
        ReleaseScriptReference();

        mScript = other.mScript;
        mLuaState = other.mLuaState;
        mReference = other.mReference;

        AddScriptReference();
    }
}

/**
  \brief Adds the handle to its script's list of handles.
*/
// 0x82FC10E0
void Function::AddScriptReference()
{
    if (mScript != NULL)
        mScript->AddFunction(this);
}

/**
  \brief Removes the handle from its script's list of handles.
*/
// 0x82FC02A0
void Function::ReleaseScriptReference()
{
    if (mScript != NULL)
        mScript->ReleaseFunction(this);
}

} // namespace Lua
