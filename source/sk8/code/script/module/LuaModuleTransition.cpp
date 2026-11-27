// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Transition module: screen transitions (load screens) for scripts, and the transition enumerations.

#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"
#include "sim/transitionmanager.h"

namespace Lua {
namespace Binding {

/**
  \brief Fills the enum table of Sk8::Challenge::eChallengeTransitionType.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA5FE0
// (#line: the assert reports line 15, as in the original file.)
template <>
int BindEnum<Sk8::Challenge::eChallengeTransitionType>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 15
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Normal", Sk8::Challenge::eChallengeTransitionType_Normal);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ToNIS", Sk8::Challenge::eChallengeTransitionType_ToNIS);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ToGameplay", Sk8::Challenge::eChallengeTransitionType_ToGameplay);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ToGameplayLoadScreen", Sk8::Challenge::eChallengeTransitionType_ToGameplayLoadScreen);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ToChallengeAssetLoad", Sk8::Challenge::eChallengeTransitionType_ToChallengeAssetLoad);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ToFESignup", Sk8::Challenge::eChallengeTransitionType_ToFESignup);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::eTransitionType.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA6178
// (#line: the assert reports line 33, as in the original file.)
template <>
int BindEnum<Sk8::eTransitionType>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 33
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NONE", Sk8::TRANSITION_TYPE_NONE);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ENTER_GAME", Sk8::TRANSITION_TYPE_ENTER_GAME);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LEAVE_GAME", Sk8::TRANSITION_TYPE_LEAVE_GAME);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TELEPORT", Sk8::TRANSITION_TYPE_TELEPORT);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LOADSCREEN", Sk8::TRANSITION_TYPE_LOADSCREEN);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NISLOADSCREEN", Sk8::TRANSITION_TYPE_NISLOADSCREEN);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::eTransitionEndParam.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA6310
// (#line: the assert reports line 51, as in the original file.)
template <>
int BindEnum<Sk8::eTransitionEndParam>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 51
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NORMAL", Sk8::TRANSITION_END_PARAM_NORMAL);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "EXTERNALRELEASE", Sk8::TRANSITION_END_PARAM_EXTERNALRELEASE);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ACTIVATEONLY", Sk8::TRANSITION_END_PARAM_ACTIVATEONLY);
    return 0;
}

} // namespace Binding

namespace ModuleTransition {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

/**
  \brief Transition.BeginTransition(type, endParam): starts a screen transition (both default to 0: none, normal).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBC100
int BeginTransition(lua_State *lua)
{
    Sk8::eTransitionType transitionType = Binding::GetEnum(lua, 1, Sk8::TRANSITION_TYPE_NONE);
    Sk8::eTransitionEndParam endParam = Binding::GetEnum(lua, 2, Sk8::TRANSITION_END_PARAM_NORMAL);
    TheSimulation::Get().GetTransitionManager().BeginTransition(transitionType, endParam);
    return 0;
}

/**
  \brief Transition.BeginChallengeTransition(challengeType): starts the screen transition of a challenge
         transition type: the NIS load screen into an NIS, the load screen into gameplay or otherwise, released by
         the caller (EndTransition) except for the other types.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBC1D8
int BeginChallengeTransition(lua_State *lua)
{
    Sk8::Challenge::eChallengeTransitionType challengeType =
        Binding::GetEnum(lua, 1, Sk8::Challenge::eChallengeTransitionType_Normal);

    Sk8::eTransitionType transitionType;
    Sk8::eTransitionEndParam endParam;
    switch (challengeType)
    {
    case Sk8::Challenge::eChallengeTransitionType_ToNIS:
        endParam = Sk8::TRANSITION_END_PARAM_EXTERNALRELEASE;
        transitionType = Sk8::TRANSITION_TYPE_NISLOADSCREEN;
        break;
    case Sk8::Challenge::eChallengeTransitionType_ToGameplayLoadScreen:
        endParam = Sk8::TRANSITION_END_PARAM_EXTERNALRELEASE;
        transitionType = Sk8::TRANSITION_TYPE_LOADSCREEN;
        break;
    default:
        endParam = Sk8::TRANSITION_END_PARAM_NORMAL;
        transitionType = Sk8::TRANSITION_TYPE_LOADSCREEN;
        break;
    }

    TheSimulation::Get().GetTransitionManager().BeginTransition(transitionType, endParam);
    return 0;
}

/**
  \brief Transition.EndTransition(): releases the screen transition.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBC2B8
int EndTransition(lua_State *lua)
{
    TheSimulation::Get().GetTransitionManager().EndTransition();
    return 0;
}

} // namespace ModuleTransition

/**
  \brief Registers the Transition module in the global table Transition: the enum tables eChallengeTransitionType,
         eTransitionType and eTransitionEndParam and the functions.
  \param lua  The Lua state.
*/
// 0x82FBC370
void BindModuleTransition(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_ENUM, "eChallengeTransitionType", Binding::BindEnum<Sk8::Challenge::eChallengeTransitionType> },
        { Binding::BIND::TYPE_ENUM, "eTransitionType", Binding::BindEnum<Sk8::eTransitionType> },
        { Binding::BIND::TYPE_ENUM, "eTransitionEndParam", Binding::BindEnum<Sk8::eTransitionEndParam> },
        { Binding::BIND::TYPE_FUNC, "BeginTransition", ModuleTransition::BeginTransition },
        { Binding::BIND::TYPE_FUNC, "BeginChallengeTransition", ModuleTransition::BeginChallengeTransition },
        { Binding::BIND::TYPE_FUNC, "EndTransition", ModuleTransition::EndTransition },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Transition", binding);
}

} // namespace Lua
