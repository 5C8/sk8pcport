// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Pro module: the pro challenges' type, objectives on the HUD and whether the player has met the pro.

#include "be/be.h"
#include "be/be_nis.h"
#include "be/be_unlockables.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_promission.h"
#include "challenge/stategraph/activity.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"

namespace Lua {
namespace ModulePro {

typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

/**
  \brief Pro.GetProChallengeType(activity): the type of a pro challenge, counted from 1.
  \param lua  The Lua state.
  \return     1: the type.
*/
// 0x82FACEE8
int GetProChallengeType(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Binding::PushInt(lua, activity->ProChallengeType() + 1);
    return 1;
}

/**
  \brief Pro.SetupObjectives(): resets the pro mission's objectives.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA5288
int SetupObjectives(lua_State *lua)
{
    Sk8::BE::MissionBackEndManager::GetProMission()->ResetObjectiveValues();
    return 0;
}

/**
  \brief Pro.UpdateObjective(objective, done): sets an objective (counted from 1) of the pro mission and updates the
         HUD's objectives.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBF778
int UpdateObjective(lua_State *lua)
{
    int objectiveIndex = Binding::GetInt(lua, 1) - 1;
    bool done = Binding::GetBool(lua, 2);
    Sk8::BE::MissionBackEndManager::GetProMission()->SetObjectiveValue(objectiveIndex, done);
    TheStateManagerBackEnd::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionProChallenge,
                                                  Sk8::FE::eSk8HUDProState_UpdateObjectives);
    return 0;
}

/**
  \brief Pro.MarkAllTrickObjectives(done): sets every trick objective of the pro mission and updates the HUD's
         objectives.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBF850
int MarkAllTrickObjectives(lua_State *lua)
{
    bool done = Binding::GetBool(lua, 1);
    Sk8::BE::MissionBackEndManager::GetProMission()->SetTrickObjectives(done);
    TheStateManagerBackEnd::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionProChallenge,
                                                  Sk8::FE::eSk8HUDProState_UpdateObjectives);
    return 0;
}

/**
  \brief Pro.UpdateObjectiveWithNumbers(objective, value, goal): sets an objective (counted from 1) of the pro
         mission with its progress and updates the HUD's objectives.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBF900
int UpdateObjectiveWithNumbers(lua_State *lua)
{
    int objectiveIndex = Binding::GetInt(lua, 1) - 1;
    int value = Binding::GetInt(lua, 2);
    int goalValue = Binding::GetInt(lua, 3);
    Sk8::BE::MissionBackEndManager::GetProMission()->SetObjectiveValueWithNumbers(objectiveIndex, value, goalValue);
    TheStateManagerBackEnd::Instance().SetHUDState(Sk8::FE::eSk8HUDState_MissionProChallenge,
                                                  Sk8::FE::eSk8HUDProState_UpdateObjectives);
    return 0;
}

/**
  \brief Pro.HaveMetPro(activity): whether the pro of a pro challenge is unlocked as a character.
  \param lua  The Lua state.
  \return     1: 1 when met, 0 otherwise.
*/
// 0x82FACFD0
int HaveMetPro(lua_State *lua)
{
    int haveMetPro = 0;
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    const Sk8::BE::NISBackEnd *nisBackEnd =
        static_cast<const Sk8::BE::NISBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_NIS));
    const char *proProfileName = nisBackEnd->GetProProfileName(activity->ProChallengePros());
    Sk8::BE::UnlockablesBackEnd *unlockables =
        static_cast<Sk8::BE::UnlockablesBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
    if (unlockables->IsUnlocked(Sk8::BE::UnlockablesBackEnd::eUNLOCK_CHARACTERS,
                                Sk8::BE::UnlockablesBackEnd::GetStringHash(proProfileName)))
        haveMetPro = 1;
    Binding::PushInt(lua, haveMetPro);
    return 1;
}

} // namespace ModulePro

/**
  \brief Registers the Pro module's functions in the global table Pro.
  \param lua  The Lua state.
*/
// 0x82FBF990
void BindModulePro(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "GetProChallengeType", ModulePro::GetProChallengeType },
        { Binding::BIND::TYPE_FUNC, "SetupObjectives", ModulePro::SetupObjectives },
        { Binding::BIND::TYPE_FUNC, "UpdateObjective", ModulePro::UpdateObjective },
        { Binding::BIND::TYPE_FUNC, "MarkAllTrickObjectives", ModulePro::MarkAllTrickObjectives },
        { Binding::BIND::TYPE_FUNC, "UpdateObjectiveWithNumbers", ModulePro::UpdateObjectiveWithNumbers },
        { Binding::BIND::TYPE_FUNC, "HaveMetPro", ModulePro::HaveMetPro },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Pro", binding);
}

} // namespace Lua
