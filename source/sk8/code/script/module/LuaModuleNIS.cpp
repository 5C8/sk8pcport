// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua NIS module: starts the challenges' non-interactive sequences (cutscenes, replays, flythroughs) and maps
/// their challenge transitions to the transition that follows the sequence.

#include "scaffold/util/singletonholder.h"
#include "sk8extern/scene/scenenotificationids.h"
#include "script/LuaBinding.h"
#include "sim/nismanager.h"
#include "sim/sim.h"

namespace Lua {
namespace Binding {

/**
  \brief Fills the enum table of Sk8::Scene::eSceneType.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA46D0
// (#line: the assert reports line 22, as in the original file.)
template <>
int BindEnum<Sk8::Scene::eSceneType>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 22
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_NONE", Sk8::Scene::SCENE_TYPE_NONE);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_FLYTHROUGH", Sk8::Scene::SCENE_TYPE_FLYTHROUGH);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_CHALLENGE_WIN", Sk8::Scene::SCENE_TYPE_CHALLENGE_WIN);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_SKATE_INTRO_OFFER", Sk8::Scene::SCENE_TYPE_SKATE_INTRO_OFFER);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_SKATE_INTRO_ACCEPT", Sk8::Scene::SCENE_TYPE_SKATE_INTRO_ACCEPT);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_SKATE_INTRO_DECLINE", Sk8::Scene::SCENE_TYPE_SKATE_INTRO_DECLINE);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_SKATE_OUTRO_WIN", Sk8::Scene::SCENE_TYPE_SKATE_OUTRO_WIN);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_SKATE_OUTRO_LOSE", Sk8::Scene::SCENE_TYPE_SKATE_OUTRO_LOSE);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_SPOT_INTRO", Sk8::Scene::SCENE_TYPE_SPOT_INTRO);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_SPOT_OUTRO", Sk8::Scene::SCENE_TYPE_SPOT_OUTRO);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_PRO_INTRO", Sk8::Scene::SCENE_TYPE_PRO_INTRO);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_PRO_CHALLENGE_INTRO", Sk8::Scene::SCENE_TYPE_PRO_CHALLENGE_INTRO);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_PRO_CHALLENGE_OUTRO", Sk8::Scene::SCENE_TYPE_PRO_CHALLENGE_OUTRO);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_RIGHT_OF_PASSAGE", Sk8::Scene::SCENE_TYPE_RIGHT_OF_PASSAGE);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_TUTORIAL_INTRO", Sk8::Scene::SCENE_TYPE_TUTORIAL_INTRO);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_TUTORIAL_OUTRO_SUCCESS", Sk8::Scene::SCENE_TYPE_TUTORIAL_OUTRO_SUCCESS);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_TUTORIAL_OUTRO_FAILURE", Sk8::Scene::SCENE_TYPE_TUTORIAL_OUTRO_FAILURE);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SCENE_TYPE_VIEW_MODE", Sk8::Scene::SCENE_TYPE_VIEW_MODE);
    return 0;
}

/**
  \brief Fills the enum table of Sk8::Scene::eNISChallengeNotification.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA4AC0
// (#line: the assert reports line 40, as in the original file.)
template <>
int BindEnum<Sk8::Scene::eNISChallengeNotification>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 40
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NIS_CHALLENGE_NOTIFY_NONE", Sk8::Scene::NIS_CHALLENGE_NOTIFY_NONE);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NIS_CHALLENGE_NOTIFY_COMPLETED", Sk8::Scene::NIS_CHALLENGE_NOTIFY_COMPLETED);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NIS_FE_NOTIFY_ENTER_PHOTOVIEW", Sk8::Scene::NIS_FE_NOTIFY_ENTER_PHOTOVIEW);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "NIS_FE_NOTIFY_PLAYING_KILLABLE", Sk8::Scene::NIS_FE_NOTIFY_PLAYING_KILLABLE);
    return 0;
}

} // namespace Binding

namespace ModuleNIS {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

/**
  \brief The transition that follows an NIS for a challenge transition type: a load screen into gameplay or into
         the challenge's asset load, none otherwise.
  \param transitionType  The challenge transition type.
  \return                The transition.
*/
// 0x82FA4BF8
Sk8::eTransitionType MapChallengeTransitionsToNISTransitions(Sk8::Challenge::eChallengeTransitionType transitionType)
{
    switch (transitionType)
    {
    case Sk8::Challenge::eChallengeTransitionType_ToGameplayLoadScreen:
    case Sk8::Challenge::eChallengeTransitionType_ToChallengeAssetLoad:
        return Sk8::TRANSITION_TYPE_LOADSCREEN;
    default:
        return Sk8::TRANSITION_TYPE_NONE;
    }
}

/**
  \brief Runs a basic NIS (a scene) followed by the transition of a challenge transition type.
  \param sceneName       The scene.
  \param transitionType  The challenge transition type.
*/
// 0x82FB5E30
void PlayBasicNIS(const char *sceneName, Sk8::Challenge::eChallengeTransitionType transitionType)
{
    Sk8::eTransitionType completionTransitionType = MapChallengeTransitionsToNISTransitions(transitionType);
    TheSimulation::Get().GetNISManager().RunBasicNIS(sceneName, completionTransitionType);
}

/**
  \brief NIS.EnterBasicNIS(activity, sceneName, transitionType): runs a basic NIS (the first argument is unused).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB5EF0
int EnterBasicNIS(lua_State *lua)
{
    const char *sceneName = Binding::GetString(lua, 2);
    Sk8::Challenge::eChallengeTransitionType transitionType =
        Binding::GetEnum(lua, 3, Sk8::Challenge::eChallengeTransitionType_Normal);
    PlayBasicNIS(sceneName, transitionType);
    return 0;
}

/**
  \brief NIS.EnterReplayNIS(sceneName, startFrame, endFrame, transitionType): plays back a stretch of the replay.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB5FA0
int EnterReplayNIS(lua_State *lua)
{
    const char *sceneName = Binding::GetString(lua, 1);
    unsigned int startFrameNumber = Binding::GetInt(lua, 2);
    unsigned int endFrameNumber = Binding::GetInt(lua, 3);
    Sk8::Challenge::eChallengeTransitionType transitionType =
        Binding::GetEnum(lua, 4, Sk8::Challenge::eChallengeTransitionType_Normal);
    TheSimulation::Get().GetNISManager().RunReplayNIS(sceneName, startFrameNumber, endFrameNumber,
                                                      MapChallengeTransitionsToNISTransitions(transitionType));
    return 0;
}

/**
  \brief NIS.SetupFlythroughNIS(sceneName): requests the camera info of a flythrough scene.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB60F0
int SetupFlythroughNIS(lua_State *lua)
{
    const char *sceneName = Binding::GetString(lua, 1);
    TheSimulation::Get().GetNISManager().CameraInfoRequest(sceneName);
    return 0;
}

/**
  \brief NIS.EnterFlythroughNIS(sceneName, transitionType): runs a flythrough scene as a basic NIS.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB61E0
int EnterFlythroughNIS(lua_State *lua)
{
    const char *sceneName = Binding::GetString(lua, 1);
    Sk8::Challenge::eChallengeTransitionType transitionType =
        Binding::GetEnum(lua, 2, Sk8::Challenge::eChallengeTransitionType_Normal);
    PlayBasicNIS(sceneName, transitionType);
    return 0;
}

/**
  \brief NIS.EnterIntroOfferNIS(sceneName, transitionType): runs a challenge offer intro as a basic NIS.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB6290
int EnterIntroOfferNIS(lua_State *lua)
{
    const char *sceneName = Binding::GetString(lua, 1);
    Sk8::Challenge::eChallengeTransitionType transitionType =
        Binding::GetEnum(lua, 2, Sk8::Challenge::eChallengeTransitionType_Normal);
    PlayBasicNIS(sceneName, transitionType);
    return 0;
}

/**
  \brief NIS.EnterIntroAcceptNIS(sceneName, transitionType): runs a challenge accept intro as a basic NIS.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB6340
int EnterIntroAcceptNIS(lua_State *lua)
{
    const char *sceneName = Binding::GetString(lua, 1);
    Sk8::Challenge::eChallengeTransitionType transitionType =
        Binding::GetEnum(lua, 2, Sk8::Challenge::eChallengeTransitionType_Normal);
    PlayBasicNIS(sceneName, transitionType);
    return 0;
}

/**
  \brief NIS.EnterIntroDeclineNIS(sceneName, transitionType): runs a challenge decline intro as a basic NIS.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB63F0
int EnterIntroDeclineNIS(lua_State *lua)
{
    const char *sceneName = Binding::GetString(lua, 1);
    Sk8::Challenge::eChallengeTransitionType transitionType =
        Binding::GetEnum(lua, 2, Sk8::Challenge::eChallengeTransitionType_Normal);
    PlayBasicNIS(sceneName, transitionType);
    return 0;
}

/**
  \brief NIS.EnterOutroWinNIS(sceneName, transitionType): runs a challenge win outro as a basic NIS.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB64A0
int EnterOutroWinNIS(lua_State *lua)
{
    const char *sceneName = Binding::GetString(lua, 1);
    Sk8::Challenge::eChallengeTransitionType transitionType =
        Binding::GetEnum(lua, 2, Sk8::Challenge::eChallengeTransitionType_Normal);
    PlayBasicNIS(sceneName, transitionType);
    return 0;
}

/**
  \brief NIS.EnterOutroLoseNIS(sceneName, transitionType): runs a challenge lose outro as a basic NIS.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB6550
int EnterOutroLoseNIS(lua_State *lua)
{
    const char *sceneName = Binding::GetString(lua, 1);
    Sk8::Challenge::eChallengeTransitionType transitionType =
        Binding::GetEnum(lua, 2, Sk8::Challenge::eChallengeTransitionType_Normal);
    PlayBasicNIS(sceneName, transitionType);
    return 0;
}

/**
  \brief NIS.EnterExtendedNIS(activity, sceneName, transitionType): runs an extended scene as a basic NIS (the first
         argument is unused).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB6600
int EnterExtendedNIS(lua_State *lua)
{
    const char *sceneName = Binding::GetString(lua, 2);
    Sk8::Challenge::eChallengeTransitionType transitionType =
        Binding::GetEnum(lua, 3, Sk8::Challenge::eChallengeTransitionType_Normal);
    PlayBasicNIS(sceneName, transitionType);
    return 0;
}

/**
  \brief NIS.KillNIS(): stops the NIS that is playing.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB66B0
int KillNIS(lua_State *lua)
{
    TheSimulation::Get().GetNISManager().KillNIS();
    return 0;
}

} // namespace ModuleNIS

/**
  \brief Registers the NIS module in the global table NIS: the enum tables eSceneType and eNISChallengeNotification
         and the functions.
  \param lua  The Lua state.
*/
// 0x82FB6768
void BindModuleNIS(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_ENUM, "eSceneType", Binding::BindEnum<Sk8::Scene::eSceneType> },
        { Binding::BIND::TYPE_ENUM, "eNISChallengeNotification", Binding::BindEnum<Sk8::Scene::eNISChallengeNotification> },
        { Binding::BIND::TYPE_FUNC, "EnterBasicNIS", ModuleNIS::EnterBasicNIS },
        { Binding::BIND::TYPE_FUNC, "EnterReplayNIS", ModuleNIS::EnterReplayNIS },
        { Binding::BIND::TYPE_FUNC, "SetupFlythroughNIS", ModuleNIS::SetupFlythroughNIS },
        { Binding::BIND::TYPE_FUNC, "EnterFlythroughNIS", ModuleNIS::EnterFlythroughNIS },
        { Binding::BIND::TYPE_FUNC, "EnterIntroOfferNIS", ModuleNIS::EnterIntroOfferNIS },
        { Binding::BIND::TYPE_FUNC, "EnterIntroAcceptNIS", ModuleNIS::EnterIntroAcceptNIS },
        { Binding::BIND::TYPE_FUNC, "EnterIntroDeclineNIS", ModuleNIS::EnterIntroDeclineNIS },
        { Binding::BIND::TYPE_FUNC, "EnterOutroWinNIS", ModuleNIS::EnterOutroWinNIS },
        { Binding::BIND::TYPE_FUNC, "EnterOutroLoseNIS", ModuleNIS::EnterOutroLoseNIS },
        { Binding::BIND::TYPE_FUNC, "EnterExtendedNIS", ModuleNIS::EnterExtendedNIS },
        { Binding::BIND::TYPE_FUNC, "KillNIS", ModuleNIS::KillNIS },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "NIS", binding);
}

} // namespace Lua
