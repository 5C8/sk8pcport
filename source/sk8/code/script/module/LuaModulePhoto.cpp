// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Photo module: the photo challenge's photo type and its session marker tutorial.

#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_photomission.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"

namespace Lua {
namespace Binding {

/**
  \brief Fills the enum table of Sk8::Challenge::ePhotoChallengePhotoType.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA52C0
// (#line: the assert reports line 14, as in the original file.)
template <>
int BindEnum<Sk8::Challenge::ePhotoChallengePhotoType>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 14
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Default", Sk8::Challenge::ePhotoChallengePhotoType_Default);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Coverage", Sk8::Challenge::ePhotoChallengePhotoType_Coverage);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "HiddenCoverage", Sk8::Challenge::ePhotoChallengePhotoType_HiddenCoverage);
    return 0;
}

} // namespace Binding

namespace ModulePhoto {

typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

/**
  \brief Photo.SetPhotoType(photoType): sets the photo type of the photo mission.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAD0F8
// (#line: the assert reports line 40, as in the original file.)
int SetPhotoType(lua_State *lua)
{
    Sk8::Challenge::ePhotoChallengePhotoType photoType = Binding::GetEnum<Sk8::Challenge::ePhotoChallengePhotoType>(lua, 1);
#line 40
    XCORE_ASSERT(photoType != Sk8::Challenge::ePhotoChallengePhotoType_Count);
    Sk8::BE::MissionBackEndManager::GetPhotoMission()->SetPhotoType(photoType);
    return 0;
}

/**
  \brief Photo.TriggerSessionMarker101(): shows the session marker tutorial message.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBF9B0
int TriggerSessionMarker101(lua_State *lua)
{
    Sk8::sBEStateInfo beInfo;
    beInfo.mSubState = Sk8::eChallenge101_SessionMarker;
    Sk8::StateManagerBackEnd *stateManager = &TheStateManagerBackEnd::Instance();
    stateManager->PushState(Sk8::FE::eSk8HUDState_Challenge101, beInfo);
    return 0;
}

} // namespace ModulePhoto

/**
  \brief Registers the Photo module in the global table Photo: the enum table ePhotoChallengePhotoType and the
         functions.
  \param lua  The Lua state.
*/
// 0x82FBFA18
void BindModulePhoto(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_ENUM, "ePhotoChallengePhotoType", Binding::BindEnum<Sk8::Challenge::ePhotoChallengePhotoType> },
        { Binding::BIND::TYPE_FUNC, "SetPhotoType", ModulePhoto::SetPhotoType },
        { Binding::BIND::TYPE_FUNC, "TriggerSessionMarker101", ModulePhoto::TriggerSessionMarker101 },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Photo", binding);
}

} // namespace Lua
