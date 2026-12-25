// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua ChallengeAsset module: loading and unloading a challenge's assets, the asset load screen, accepting a
/// challenge and the streamer focus.

#include "challenge/sk8challengesystem.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"

namespace Lua {
namespace ModuleChallengeAsset {

/**
  \brief ChallengeAsset.LoadDefaultChallengeAssets(activity): starts loading the activity's challenge assets.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBB750
int LoadDefaultChallengeAssets(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::TheSimulation::Get().GetChallengeSys().GetAssetManager().LoadChallengeAssets(activity);
    return 0;
}

/**
  \brief ChallengeAsset.UnloadChallengeAssets(activity): starts unloading the activity's challenge assets.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBB840
int UnloadChallengeAssets(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::TheSimulation::Get().GetChallengeSys().GetAssetManager().UnloadChallengeAssets(activity);
    return 0;
}

/**
  \brief ChallengeAsset.IsChallengeAssetLoadComplete(activity): whether the activity's assets have loaded.
  \param lua  The Lua state.
  \return     1: the result.
*/
// 0x82FBB930
int IsChallengeAssetLoadComplete(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    bool loaded = Sk8::TheSimulation::Get().GetChallengeSys().GetAssetManager().IsAssetLoadComplete(activity);
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptAssetLoaded, -1, loaded);)   // online: the running console's
    Binding::PushBool(lua, loaded);
    return 1;
}

/**
  \brief ChallengeAsset.IsChallengeAssetUnloadComplete(activity): whether the activity's assets have unloaded.
  \param lua  The Lua state.
  \return     1: the result.
*/
// 0x82FBBA30
int IsChallengeAssetUnloadComplete(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Binding::PushBool(lua, Sk8::TheSimulation::Get().GetChallengeSys().GetAssetManager().IsAssetUnloadComplete(activity));
    return 1;
}

/**
  \brief ChallengeAsset.ActivateChallengeAssetLoadScreen(activity, challengeTransitionType): shows the load screen
         while the activity's assets load: the NIS load screen before an NIS, otherwise the load screen; released
         by the caller (external release) for an NIS or the gameplay load screen.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBBB30
int ActivateChallengeAssetLoadScreen(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::Challenge::eChallengeTransitionType challengeType =
        Binding::GetEnum(lua, 2, Sk8::Challenge::eChallengeTransitionType_Normal);

    Sk8::eTransitionEndParam endParam;
    Sk8::eTransitionType transitionType;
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

    Sk8::TheSimulation::Get().GetChallengeSys().GetAssetManager().ActivateChallengeAssetLoadingScreen(activity, endParam,
                                                                                                    transitionType);
    return 0;
}

/**
  \brief ChallengeAsset.DeactivateChallengeAssetLoadScreen(activity): removes the activity's asset load screen.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBBC70
int DeactivateChallengeAssetLoadScreen(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::TheSimulation::Get().GetChallengeSys().GetAssetManager().DeactivateChallengeAssetLoadingScreen(activity);
    return 0;
}

/**
  \brief ChallengeAsset.ChallengeAccepted(activity): tells the challenge system the player accepted the challenge.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBBD60
int ChallengeAccepted(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::TheSimulation::Get().GetChallengeSys().ChallengeAccepted(activity);
    return 0;
}

/**
  \brief ChallengeAsset.LockStreamFocusOnTrigger(activity, volumeIndex): locks the streamer's focus on one of the
         activity's trigger volumes.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBBE48
int LockStreamFocusOnTrigger(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    unsigned int volumeIndex = Binding::GetInt(lua, 2);
    Sk8::TheSimulation::Get().GetChallengeSys().GetActivityManager().ChangeStreamerLockPosition(activity, volumeIndex);
    return 0;
}

} // namespace ModuleChallengeAsset

/**
  \brief Registers the ChallengeAsset module's functions in the global table ChallengeAsset.
  \param lua  The Lua state.
*/
// 0x82FBBF58
void BindModuleChallengeAsset(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "LoadDefaultChallengeAssets", ModuleChallengeAsset::LoadDefaultChallengeAssets },
        { Binding::BIND::TYPE_FUNC, "UnloadChallengeAssets", ModuleChallengeAsset::UnloadChallengeAssets },
        { Binding::BIND::TYPE_FUNC, "IsChallengeAssetLoadComplete", ModuleChallengeAsset::IsChallengeAssetLoadComplete },
        { Binding::BIND::TYPE_FUNC, "IsChallengeAssetUnloadComplete", ModuleChallengeAsset::IsChallengeAssetUnloadComplete },
        { Binding::BIND::TYPE_FUNC, "ActivateChallengeAssetLoadScreen", ModuleChallengeAsset::ActivateChallengeAssetLoadScreen },
        { Binding::BIND::TYPE_FUNC, "DeactivateChallengeAssetLoadScreen", ModuleChallengeAsset::DeactivateChallengeAssetLoadScreen },
        { Binding::BIND::TYPE_FUNC, "ChallengeAccepted", ModuleChallengeAsset::ChallengeAccepted },
        { Binding::BIND::TYPE_FUNC, "LockStreamFocusOnTrigger", ModuleChallengeAsset::LockStreamFocusOnTrigger },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "ChallengeAsset", binding);
}

} // namespace Lua
