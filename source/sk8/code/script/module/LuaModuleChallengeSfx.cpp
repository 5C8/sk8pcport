// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua ChallengeSFX module: mission sound effects for the challenge scripts.

#include "challenge/audio/challengeaudiomanager.h"
#include "challenge/sk8challengesystem.h"
#include "challenge/stategraph/activity.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace Binding {

/**
  \brief Fills the enum table of Sk8::Audio::eSk8MissionSFX.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA39B8
// (#line: the assert reports line 15, as in the original file.)
template <>
int BindEnum<Sk8::Audio::eSk8MissionSFX>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 15
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "CameraShutter", Sk8::Audio::eSk8MissionSFX_CameraShutter);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "OwnSpot", Sk8::Audio::eSk8MissionSFX_OwnSpot);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ContestLoad", Sk8::Audio::eSk8MissionSFX_ContestLoad);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ContestStart", Sk8::Audio::eSk8MissionSFX_ContestStart);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ContestEnd", Sk8::Audio::eSk8MissionSFX_ContestEnd);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "ContestUnload", Sk8::Audio::eSk8MissionSFX_ContestUnload);
    return 0;
}

} // namespace Binding

namespace ModuleChallengeSFX {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

/**
  \brief ChallengeSFX.PlaySFX(sfx): plays a mission sound effect without a challenge.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB4B38
int PlaySFX(lua_State *lua)
{
    Sk8::Audio::eSk8MissionSFX sfx = Binding::GetEnum<Sk8::Audio::eSk8MissionSFX>(lua, 1);
    TheSimulation::Get().GetChallengeSys().GetAudioManager().PlaySFX(sfx, 0);
    return 0;
}

/**
  \brief ChallengeSFX.PlayChallengeSFX(activity, sfx): plays a mission sound effect for a challenge activity.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB4BF8
int PlayChallengeSFX(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    unsigned __int64 challengeID = activity->GetBase().GetCollection();
    Sk8::Audio::eSk8MissionSFX sfx = Binding::GetEnum<Sk8::Audio::eSk8MissionSFX>(lua, 2);
    TheSimulation::Get().GetChallengeSys().GetAudioManager().PlaySFX(sfx, challengeID);
    return 0;
}

/**
  \brief ChallengeSFX.PlayOTSSFX(): plays the own-the-spot sound effect.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB4D10
int PlayOTSSFX(lua_State *lua)
{
    TheSimulation::Get().GetChallengeSys().GetAudioManager().PlaySFX(Sk8::Audio::eSk8MissionSFX_OwnSpot, 0);
    return 0;
}

} // namespace ModuleChallengeSFX

/**
  \brief Registers the ChallengeSFX module in the global table ChallengeSFX: the enum table eSk8MissionSFX and the
         functions.
  \param lua  The Lua state.
*/
// 0x82FB4DD8
void BindModuleChallengeSFX(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_ENUM, "eSk8MissionSFX", Binding::BindEnum<Sk8::Audio::eSk8MissionSFX> },
        { Binding::BIND::TYPE_FUNC, "PlaySFX", ModuleChallengeSFX::PlaySFX },
        { Binding::BIND::TYPE_FUNC, "PlayChallengeSFX", ModuleChallengeSFX::PlayChallengeSFX },
        { Binding::BIND::TYPE_FUNC, "PlayOTSSFX", ModuleChallengeSFX::PlayOTSSFX },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "ChallengeSFX", binding);
}

} // namespace Lua
