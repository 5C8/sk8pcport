// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Trick module: what a skater is doing and has just done (air, grind, sequence state, metrics of the last
/// trick and air), the trick patterns the skate missions match, trick type multipliers and trick lookups.

#include "be/be_tricks.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_skatemission.h"
#include "challenge/challengestatus.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/attribsys/classes/scoring_trick.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_scoring2.h"
#include "scaffold/util/singletonholder.h"
#include "score/score2/types/publictypes.h"
#include "score/scoringinterface.h"
#include "score/trickdatabase.h"
#include "score/trickpattern.h"
#include "score/trickscoringsettings.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"






namespace Lua {
namespace Binding {

/**
  \brief Fills the enum table of Sk8::Score::ETrickType.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82F9A600
// (#line: the assert reports line 35, as in the original file.)
template <>
int BindEnum<Sk8::Score::ETrickType>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 35
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "None", Sk8::Score::eTrickTypeNone);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Air", Sk8::Score::eTrickTypeAir);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Flip", Sk8::Score::eTrickTypeFlip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Gap", Sk8::Score::eTrickTypeGap);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Grab", Sk8::Score::eTrickTypeGrab);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Grind", Sk8::Score::eTrickTypeGrind);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Invert", Sk8::Score::eTrickTypeInvert);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Lip", Sk8::Score::eTrickTypeLip);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Manual", Sk8::Score::eTrickTypeManual);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Slide", Sk8::Score::eTrickTypeSlide);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Spin", Sk8::Score::eTrickTypeSpin);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Revert", Sk8::Score::eTrickTypeRevert);
    return 0;
}

} // namespace Binding

namespace ModuleTrick {

typedef SingletonHolder<Sk8::Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Sk8::Score::TrickDatabase> > TheTrickDatabase;

/**
  \brief The physics output of a skater.
  \param lua  The Lua state, with the skater index as argument 1.
  \return     The skater's physics output, or NULL when there is no skater with that index.
*/
// 0x82FAFD88
const Sk8::Physics::PhysOut *GetPlayerPhysOut(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    const Sk8::Actor *skater = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(playerIndex);
    if (skater != NULL)
        return skater->GetPhysOut();
    return NULL;
}

/**
  \brief Trick.GetNumTrickType(skaterIndex, trickType): how many tricks of a type the skater's last completed
         sequence had.
  \param lua  The Lua state, with the skater index and the ETrickType as arguments.
  \return     1 (the count; nothing is pushed when there is no skater with that index).
*/
// 0x82FAFE60
int GetNumTrickType(lua_State *lua)
{
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
    {
        Sk8::Score::ETrickType trickType = Binding::GetEnum<Sk8::Score::ETrickType>(lua, 2);
        lua_pushnumber(lua, Sk8::Score::GetCompletedSequence_TrickTypeCount(physOut, trickType));
    }

    return 1;
}

/**
  \brief Trick.IsSkaterInAirOrGrinding(skaterIndex): whether the skater's board is airborne or grinding.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the result; false when there is no skater with that index).
*/
// 0x82FAFF00
int IsSkaterInAirOrGrinding(lua_State *lua)
{
    bool inAir = false;
    bool grinding = false;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
    {
        inAir = physOut->GetAir()->GetIsSkateboardAirborne();
        grinding = Sk8::Score::IsSkaterGrinding(physOut);
    }
    bool airOrGrinding = inAir || grinding;
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptInAirOrGrinding, Binding::GetInt(lua, 1), airOrGrinding);)
    lua_pushboolean(lua, airOrGrinding ? true : false);
    return 1;
}

/**
  \brief Trick.IsSkaterInAir(skaterIndex): whether the skater's board is airborne.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the result; false when there is no skater with that index).
*/
// 0x82FAFF88
int IsSkaterInAir(lua_State *lua)
{
    bool inAir = false;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
        inAir = physOut->GetAir()->GetIsSkateboardAirborne();
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptInAir, Binding::GetInt(lua, 1), inAir);)
    lua_pushboolean(lua, inAir);
    return 1;
}

/**
  \brief Trick.IsInSequence(skaterIndex): whether the skater is in a trick sequence.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the result; false when there is no skater with that index).
*/
// 0x82FAFFF8
int IsInSequence(lua_State *lua)
{
    bool inSequence = false;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
        inSequence = Sk8::Score::IsInACurrentSequence(physOut);
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptInSequence, Binding::GetInt(lua, 1), inSequence);)
    lua_pushboolean(lua, inSequence);
    return 1;
}

/**
  \brief Trick.IsInAirWithValidLaunchTrick(skaterIndex): whether the skater is in the air from an air or flip trick
         (the air's first scorable).
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the result; false when there is no skater with that index).
*/
// 0x82FB0068
int IsInAirWithValidLaunchTrick(lua_State *lua)
{
    bool validLaunch = false;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL && physOut->GetScoring2()->GetIsInState_Air())
    {
        Sk8::Score::EScorableID launchScorable = physOut->GetScoring2()->GetAirFirstScorableID();
        if (Sk8::Score::IsValidScorableID(launchScorable))
        {
            Sk8::Score::ETrickType trickType = Sk8::Score::GetTrickType(launchScorable);
            if (trickType == Sk8::Score::eTrickTypeAir || trickType == Sk8::Score::eTrickTypeFlip)
                validLaunch = true;
        }
    }

    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptInAirWithValidLaunchTrick, Binding::GetInt(lua, 1), validLaunch);)
    lua_pushboolean(lua, validLaunch);
    return 1;
}

/**
  \brief Trick.IsDoingTrickType(skaterIndex, trickType): whether the skater is doing a trick of a type.
  \param lua  The Lua state, with the skater index and the ETrickType as arguments.
  \return     1 (the result; false when there is no skater with that index).
*/
// 0x82FB0108
int IsDoingTrickType(lua_State *lua)
{
    bool doingType = false;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
    {
        Sk8::Score::ETrickType trickType = Binding::GetEnum<Sk8::Score::ETrickType>(lua, 2);
        doingType = Sk8::Score::IsDoingATrickOfType(physOut, trickType);
    }
    SK8_ONLINE(Sk8Online::ScriptAnswerTrickType(Binding::GetInt(lua, 1), static_cast<int>(Binding::GetEnum<Sk8::Score::ETrickType>(lua, 2)), doingType);)
    lua_pushboolean(lua, doingType);
    return 1;
}

/**
  \brief Trick.IsDoingTrick(skaterIndex): whether the skater is in a trick.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the result; false when there is no skater with that index).
*/
// 0x82FB0178
int IsDoingTrick(lua_State *lua)
{
    bool doingTrick = false;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
        doingTrick = Sk8::Score::IsInACurrentTrick(physOut);
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptDoingTrick, Binding::GetInt(lua, 1), doingTrick);)
    lua_pushboolean(lua, doingTrick);
    return 1;
}

/**
  \brief Pushes a metric of the skater's last completed trick.
  \param lua     The Lua state, with the skater index as argument 1.
  \param metric  The metric.
  \return        1 (the metric; 0 when there is no skater with that index or no completed trick).
*/
// 0x82FB01E8
int GetMetricLuaHelper(lua_State *lua, Sk8::Score::ETrickMetricType metric)
{
    float value = 0.0f;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL && Sk8::Score::WasTrickCompleted(physOut))
        Sk8::Score::GetCompletedTrick_Metric(physOut, metric, value);
    lua_pushnumber(lua, value);
    return 1;
}

/**
  \brief Trick.GetTweak(skaterIndex): whether the skater's last finished air had a tweak.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the result; false when there is no skater with that index or no finished air).
*/
// 0x82FB0270
int GetTweak(lua_State *lua)
{
    bool tweaked = false;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL && physOut->GetScoring2()->GetAirFinished())
        tweaked = physOut->GetScoring2()->GetAirFinishedData().mTweakOccured;
    lua_pushboolean(lua, tweaked);
    return 1;
}

/**
  \brief Trick.GetDegreesOfSpin(skaterIndex): the player yaw metric of the skater's last completed trick.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the metric).
*/
// 0x82FB02F0
int GetDegreesOfSpin(lua_State *lua)
{
    return GetMetricLuaHelper(lua, Sk8::Score::eTrickMetricTypePlayerYaw);
}

/**
  \brief Trick.GetCompletedAirDegreesOfSpin(skaterIndex): the degrees of spin of the skater's last completed air.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the degrees; 0 when there is no skater with that index).
*/
// 0x82FB0390
int GetCompletedAirDegreesOfSpin(lua_State *lua)
{
    float degrees = 0.0f;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
        degrees = static_cast<float>(Sk8::Score::GetCompletedAirDegreesOfSpin(physOut));
    lua_pushnumber(lua, degrees);
    return 1;
}

/**
  \brief Trick.GetCompletedAirHeight(skaterIndex): the height of the skater's last completed air.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the height; 0 when there is no skater with that index).
*/
// 0x82FB0418
int GetCompletedAirHeight(lua_State *lua)
{
    float height = 0.0f;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
        height = Sk8::Score::GetCompletedAirHeight(physOut);
    lua_pushnumber(lua, height);
    return 1;
}

/**
  \brief Trick.GetHeight(skaterIndex): the height metric of the skater's last completed trick.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the metric).
*/
// 0x82FB0490
int GetHeight(lua_State *lua)
{
    return GetMetricLuaHelper(lua, Sk8::Score::eTrickMetricTypeHeight);
}

/**
  \brief Trick.GetTime(skaterIndex): the time metric of the skater's last completed trick.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the metric).
*/
// 0x82FB0530
int GetTime(lua_State *lua)
{
    return GetMetricLuaHelper(lua, Sk8::Score::eTrickMetricTypeTime);
}

/**
  \brief Trick.GetCompletedAirTime(skaterIndex): the duration of the skater's last completed air.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the time; 0 when there is no skater with that index).
*/
// 0x82FB05D0
int GetCompletedAirTime(lua_State *lua)
{
    float airTime = 0.0f;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
        airTime = Sk8::Score::GetCompletedAirTime(physOut);
    lua_pushnumber(lua, airTime);
    return 1;
}

/**
  \brief Trick.GetCompletedAirGrabTime(skaterIndex): the grab time of the skater's last completed air.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the time; 0 when there is no skater with that index).
*/
// 0x82FB0648
int GetCompletedAirGrabTime(lua_State *lua)
{
    float grabTime = 0.0f;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
        grabTime = Sk8::Score::GetCompletedAirGrabTime(physOut);
    lua_pushnumber(lua, grabTime);
    return 1;
}

/**
  \brief Trick.GetCompletedAirGrabOccured(skaterIndex): whether the skater's last finished air had a grab.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the result; false when there is no skater with that index).
*/
// 0x82FB06C0
int GetCompletedAirGrabOccured(lua_State *lua)
{
    bool grabbed = false;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
    {
#line 408
        XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, AirFinished));
        grabbed = physOut->GetScoring2()->GetAirFinishedData().mGrabOccured;
    }
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptAirGrab, Binding::GetInt(lua, 1), grabbed);)

    lua_pushboolean(lua, grabbed);
    return 1;
}

/**
  \brief Trick.GetAirGrabTime(skaterIndex): the grab time of the skater's current air.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the time; 0 when there is no skater with that index or it is not in the air).
*/
// 0x82FB0748
int GetAirGrabTime(lua_State *lua)
{
    float grabTime = 0.0f;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL && physOut->GetScoring2()->GetIsInState_Air())
        grabTime = physOut->GetScoring2()->GetAirGrabTime();
    lua_pushnumber(lua, grabTime);
    return 1;
}

/**
  \brief Trick.GetCompletedAirHorizontalDistance(skaterIndex): the horizontal distance of the skater's last
         completed air.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the distance; 0 when there is no skater with that index).
*/
// 0x82FB07D0
int GetCompletedAirHorizontalDistance(lua_State *lua)
{
    float distance = 0.0f;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
        distance = Sk8::Score::GetCompletedAirHorizontalDistance(physOut);
    lua_pushnumber(lua, distance);
    return 1;
}

/**
  \brief Trick.GetOverallTrickDistance(skaterIndex): the overall distance metric of the skater's last completed
         trick.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the metric).
*/
// 0x82FB0848
int GetOverallTrickDistance(lua_State *lua)
{
    return GetMetricLuaHelper(lua, Sk8::Score::eTrickMetricTypeDistanceOverall);
}

/**
  \brief Trick.GetGrindDistance(skaterIndex): the grind distance of the skater's last completed trick.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the distance; 0 when there is no skater with that index).
*/
// 0x82FB08E8
int GetGrindDistance(lua_State *lua)
{
    float distance = 0.0f;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
        distance = Sk8::Score::GetCompletedTrick_GrindDistance(physOut);
    lua_pushnumber(lua, distance);
    return 1;
}

/**
  \brief Trick.GetCompletedGrindDistance(skaterIndex): the distance of the skater's last completed grind.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the distance; 0 when there is no skater with that index).
*/
// 0x82FB0960
int GetCompletedGrindDistance(lua_State *lua)
{
    float distance = 0.0f;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
        distance = Sk8::Score::GetCompletedGrindDistance(physOut);
    lua_pushnumber(lua, distance);
    return 1;
}

/**
  \brief Trick.MatchedPattern(skaterIndex): whether the skater's tricks matched trick pattern 0.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the result; false when there is no skater with that index).
*/
// 0x82FB09D8
int MatchedPattern(lua_State *lua)
{
    bool matched = false;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
        matched = Sk8::Score::HasPatternMatched(physOut, 0);
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptTrickPattern, Binding::GetInt(lua, 1), matched);)
    lua_pushboolean(lua, matched);
    return 1;
}

/**
  \brief Trick.SetPattern(sequenceInfo): activates trick pattern 0 as the trick sequence of a challenge attribute
         (up to four tricks, each an exact trick or a trick type).
  \param lua  The Lua state, with the tTrickSequenceInfo attribute (light userdata) as argument.
  \return     0 (no results).
*/
// 0x82FAA060
int SetPattern(lua_State *lua)
{
    Sk8::Score::TrickPattern newTrickPatten;
    const Sk8::Challenge::tTrickSequenceInfo *sequenceInfo = Binding::GetData<Sk8::Challenge::tTrickSequenceInfo>(lua, 1);
#line 545
    XCORE_SPAM("trick1: %s  trick2: %s   trick3: %s   trick4: %s\n", sequenceInfo->TrickName1, sequenceInfo->TrickName2, sequenceInfo->TrickName3, sequenceInfo->TrickName4);
    newTrickPatten.SetLength(sequenceInfo->intTrickNum);
    if (sequenceInfo->intTrickNum > 0)
    {
        newTrickPatten.SetItem(0, Sk8::Score::GetMatchTypeEnum(sequenceInfo->intIsType1),
                               Sk8::Score::GetTrickPatternItemValue(sequenceInfo->intIsType1, sequenceInfo->TrickName1));
    }

    if (sequenceInfo->intTrickNum > 1)
    {
        newTrickPatten.SetItem(1, Sk8::Score::GetMatchTypeEnum(sequenceInfo->intIsType2),
                               Sk8::Score::GetTrickPatternItemValue(sequenceInfo->intIsType2, sequenceInfo->TrickName2));
    }

    if (sequenceInfo->intTrickNum > 2)
    {
        newTrickPatten.SetItem(2, Sk8::Score::GetMatchTypeEnum(sequenceInfo->intIsType3),
                               Sk8::Score::GetTrickPatternItemValue(sequenceInfo->intIsType3, sequenceInfo->TrickName3));
    }

    if (sequenceInfo->intTrickNum > 3)
    {
        newTrickPatten.SetItem(3, Sk8::Score::GetMatchTypeEnum(sequenceInfo->intIsType4),
                               Sk8::Score::GetTrickPatternItemValue(sequenceInfo->intIsType4, sequenceInfo->TrickName4));
    }

    Sk8::BE::MissionBackEndManager::ActivateTrickPattern(0);
    Sk8::BE::MissionBackEndManager::SetTrickPattern(0, newTrickPatten);
    return 0;
}

/**
  \brief Trick.SetPatternLastTrick(trickIndex, playerID): tracks a trick in the skate mission; a trick not done
         before becomes a new pattern.
  \param lua  The Lua state, with the trick index and the player id as arguments.
  \return     1 (whether the trick was new).
*/
// 0x82F9A8C8
int SetPatternLastTrick(lua_State *lua)
{
    int trickIndex = Binding::GetInt(lua, 1);
    int playerID = Binding::GetInt(lua, 2);
    bool newTrick;
    if (Sk8::BE::MissionBackEndManager::GetSkateMission()->AddSkateTrick(trickIndex, playerID))
    {
#line 584
        XCORE_PRINT("Challenge", "SetPatternLastTrick - New trick, adding new pattern\n");
        XCORE_PRINT("Challenge", "SetPatternLastTrick - The trick index was %i\n", trickIndex);
        newTrick = true;
    }
    else
    {
#line 591
        XCORE_PRINT("Challenge", "SetPatternLastTrick - Not a new trick\n");
        newTrick = false;
    }

    lua_pushboolean(lua, newTrick);
    return 1;
}

/**
  \brief Trick.SetPatternLastTrickType(skaterIndex): tracks the type of the skater's last completed trick in the
         skate mission; a type not done before activates trick pattern 0 as that one trick type.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (whether the trick type was new; false when there is no skater or no completed trick).
*/
// 0x82FB0A50
int SetPatternLastTrickType(lua_State *lua)
{
    bool newTrickType = false;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL && Sk8::Score::WasTrickCompleted(physOut))
    {
        Sk8::Score::ETrickType trickType = Sk8::Score::GetCompletedTrick_TrickType(physOut);
        if (Sk8::BE::MissionBackEndManager::GetSkateMission()->AddSkateTrickType(trickType))
        {
            Sk8::Score::TrickPattern newTrickPatten;
            newTrickType = true;
            newTrickPatten.SetLength(1);
            newTrickPatten.SetItem(0, Sk8::Score::eTrickPatterMatchTypeTrickType, trickType);
            Sk8::BE::MissionBackEndManager::ActivateTrickPattern(0);
            Sk8::BE::MissionBackEndManager::SetTrickPattern(0, newTrickPatten);
        }
        else
        {
            newTrickType = false;
        }
    }

    lua_pushboolean(lua, newTrickType);
    return 1;
}

/**
  \brief Trick.SetPatternLastSequence(skaterIndex): tracks the skater's last completed sequence in the skate
         mission.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (whether the sequence was new; false when there is no skater or no completed sequence).
*/
// 0x82FB0B40
int SetPatternLastSequence(lua_State *lua)
{
    bool newSequence = false;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    SK8_ONLINE(if (Sk8Online::ScriptPatternSequence(Binding::GetInt(lua, 1), physOut, false, newSequence)) { lua_pushboolean(lua, newSequence); return 1; })
    if (physOut != NULL && Sk8::Score::WasSequenceCompleted(physOut))
        newSequence = Sk8::Score::AddCompletedSkateSequence(physOut);
    lua_pushboolean(lua, newSequence);
    return 1;
}

/**
  \brief Trick.SetPatternLastSequenceType(skaterIndex): tracks the trick types of the skater's last completed
         sequence in the skate mission.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (whether the sequence type was new; false when there is no skater or no completed sequence).
*/
// 0x82FB0BB0
int SetPatternLastSequenceType(lua_State *lua)
{
    bool newSequenceType = false;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    SK8_ONLINE(if (Sk8Online::ScriptPatternSequence(Binding::GetInt(lua, 1), physOut, true, newSequenceType)) { lua_pushboolean(lua, newSequenceType); return 1; })
    if (physOut != NULL && Sk8::Score::WasSequenceCompleted(physOut))
        newSequenceType = Sk8::Score::AddCompletedSkateSequenceType(physOut);
    lua_pushboolean(lua, newSequenceType);
    return 1;
}

/**
  \brief Trick.DeactivatePattern(): deactivates trick pattern 0.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82F9A9E8
int DeactivatePattern(lua_State *lua)
{
    Sk8::BE::MissionBackEndManager::DeactivateTrickPattern(0);
    return 0;
}

/**
  \brief Trick.SetTrickTypeMultiplier(bonus): sets the score multiplier of a trick type from a challenge
         attribute and keeps the multipliers from being reset.
  \param lua  The Lua state, with the tTrickTypeBonus attribute (light userdata) as argument.
  \return     0 (no results).
*/
// 0x82FAA418
int SetTrickTypeMultiplier(lua_State *lua)
{
    const Sk8::Challenge::tTrickTypeBonus *bonus = Binding::GetData<Sk8::Challenge::tTrickTypeBonus>(lua, 1);
#line 707
    XCORE_SPAM("tricktype: %s  multiplier: %d\n", bonus->TrickTypeName, bonus->intPointMultiplier);
    Sk8::BE::MissionBackEndManager::SetTrickMultiplierResetFlag(false);
    Sk8::BE::MissionBackEndManager::SetTrickTypeMultiplier(Sk8::Score::GetTypeTrickPatternEnum(bonus->TrickTypeName),
                                                            bonus->intPointMultiplier);
    return 0;
}

/**
  \brief Trick.ClearTrickTypeMultiplier(): flags the trick type multipliers to be reset.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82F9AA20
int ClearTrickTypeMultiplier(lua_State *lua)
{
#line 720
    XCORE_SPAM("reset tricktype bonus\n");
    Sk8::BE::MissionBackEndManager::SetTrickMultiplierResetFlag(true);
    return 0;
}

/**
  \brief Trick.IsIndexMatchTrick(trickIndex, trickType, trickRef): whether a trick index is the trick a scoring_trick
         reference names, or else whether the referenced collection is a root one of that trick type.
  \param lua  The Lua state, with the trick index, the ETrickType and the attribute reference (light userdata) as
              arguments.
  \return     1 (the result; false without a reference).
*/
// 0x82FB0C20
int IsIndexMatchTrick(lua_State *lua)
{
    unsigned int trickIndex = Binding::GetInt(lua, 1);
    int trickType = Binding::GetInt(lua, 2);
    const Attrib::RefSpec *trickRef = Binding::GetData<Attrib::RefSpec>(lua, 3);
    bool match = false;
    if (trickRef != NULL)
    {
        unsigned __int64 trickKey = TheTrickDatabase::Get().FindKeyFromTrickIndex(trickIndex);
        if (trickKey == trickRef->GetCollectionKey())
        {
            match = true;
        }
        else
        {
            Attrib::Gen::scoring_trick score(*trickRef, 0);
            if (score.GetBase().GetParent() == 0 && trickType == score.TrickType())
                match = true;
        }
    }

    lua_pushboolean(lua, match);
    return 1;
}

/**
  \brief Trick.GetScorableName(scorableID): the name of a scorable.
  \param lua  The Lua state, with the EScorableID as argument.
  \return     1 (the name).
*/
// 0x82F9AA88
int GetScorableName(lua_State *lua)
{
    Sk8::Score::EScorableID scorableID = Binding::GetEnum<Sk8::Score::EScorableID>(lua, 1);
    lua_pushstring(lua, Sk8::Score::GetScorableIDString(scorableID));
    return 1;
}

/**
  \brief Trick.GetTrickTypeFromScorableID(scorableID): the trick type of a scorable.
  \param lua  The Lua state, with the EScorableID as argument.
  \return     1 (the ETrickType; None for an invalid scorable).
*/
// 0x82FAA500
int GetTrickTypeFromScorableID(lua_State *lua)
{
    Sk8::Score::EScorableID scorableID = Binding::GetEnum<Sk8::Score::EScorableID>(lua, 1);
    Sk8::Score::ETrickType trickType = Sk8::Score::eTrickTypeNone;
    if (Sk8::Score::IsValidScorableID(scorableID))
        trickType = Sk8::Score::GetTrickType(scorableID);
    lua_pushnumber(lua, trickType);
    return 1;
}

/**
  \brief Trick.GetTrickIndexFromScorableID(scorableID): the trick index of the trick a scorable names.
  \param lua  The Lua state, with the EScorableID as argument.
  \return     1 (the trick index; -1 for an invalid scorable or an unknown trick).
*/
// 0x82F9AAE0
int GetTrickIndexFromScorableID(lua_State *lua)
{
    Sk8::Score::EScorableID scorableID = Binding::GetEnum<Sk8::Score::EScorableID>(lua, 1);
    int trickIndex = -1;
    if (Sk8::Score::IsValidScorableID(scorableID))
    {
        Sk8::Score::TrickScoringSettings trickScoringSettings(Sk8::Score::GetScorableIDString(scorableID));
        trickIndex = trickScoringSettings.GetTrickIndexAsInt();
    }

    lua_pushnumber(lua, trickIndex);
    return 1;
}

/**
  \brief Trick.DidCompletedAirStartSwitched(skaterIndex): whether the skater's last finished air started switch.
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the result; false when there is no skater with that index).
*/
// 0x82FB0D98
int DidCompletedAirStartSwitched(lua_State *lua)
{
    bool startedSwitched = false;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
    {
#line 827
        XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, AirFinished));
        startedSwitched = physOut->GetScoring2()->GetAirFinishedData().mStartedSwitched;
    }

    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptCompletedAirStartSwitched, Binding::GetInt(lua, 1), startedSwitched);)
    lua_pushboolean(lua, startedSwitched);
    return 1;
}

/**
  \brief Trick.GetCompletedAir180Count(skaterIndex): how many 180s the skater spun in the last finished air
         (either way).
  \param lua  The Lua state, with the skater index as argument.
  \return     1 (the count; 0 when there is no skater with that index).
*/
// 0x82FB0E20
int GetCompletedAir180Count(lua_State *lua)
{
    int spin180Count = 0;
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
    {
#line 847
        XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, AirFinished));
        const Sk8::Score::AirPeriodData &airData = physOut->GetScoring2()->GetAirFinishedData();
        spin180Count = airData.mPlayerSpin180Count >= 0 ? airData.mPlayerSpin180Count : -airData.mPlayerSpin180Count;
    }

    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptCompletedAir180Count, Binding::GetInt(lua, 1), spin180Count);)
    lua_pushnumber(lua, spin180Count);
    return 1;
}

/**
  \brief Trick.GetTrickName(trickIndex): the name of a trick.
  \param lua  The Lua state, with the trick index as argument.
  \return     1 (the name; "" for an unknown trick).
*/
// 0x82F9AB90
int GetTrickName(lua_State *lua)
{
    unsigned int trickIndex = Binding::GetInt(lua, 1);
    Sk8::Score::TrickScoringSettings trickInfo(trickIndex);
    if (trickInfo.IsValid())
        lua_pushstring(lua, trickInfo.GetTrickName());
    else
        lua_pushstring(lua, "");
    return 1;
}

/**
  \brief Trick.IsLineTimerOn(skaterIndex): whether the skater's line timer has points.
  \param lua  The Lua state, with the skater index as argument (the skater must exist).
  \return     1 (the result).
*/
// 0x82FB0ED0
int IsLineTimerOn(lua_State *lua)
{
    bool lineTimerOn = false;
    if (GetPlayerPhysOut(lua)->GetScoring2()->GetLineTimerPoints() > 0)
        lineTimerOn = true;
    lua_pushboolean(lua, lineTimerOn);
    return 1;
}

/**
  \brief Trick.GetLineScore(skaterIndex): the skater's line score.
  \param lua  The Lua state, with the skater index as argument (the skater must exist).
  \return     1 (the score).
*/
// 0x82FB0F48
int GetLineScore(lua_State *lua)
{
    lua_pushnumber(lua, GetPlayerPhysOut(lua)->GetScoring2()->GetLineScore());
    return 1;
}

/**
  \brief Trick.GetFEBonesBrokenCount(): the front end's count of broken bones (tricks back end).
  \param lua  The Lua state.
  \return     1 (the count).
*/
// 0x82F9AC18
int GetFEBonesBrokenCount(lua_State *lua)
{
    lua_pushnumber(lua, static_cast<Sk8::BE::TricksBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS))
                            ->GetFEBrokenBonesCount());
    return 1;
}

/**
  \brief Trick.DisableWipeoutReset(skaterIndex): keeps a skater from respawning by hand after a wipeout.
  \param lua  The Lua state, with the skater index as argument (the skater must exist).
  \return     0 (no results).
*/
// 0x82FB0FB8
int DisableWipeoutReset(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    SK8_ONLINE(if (Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(playerIndex) == NULL) return 0;)   // a remote player's skater: its own console's
    Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(playerIndex)->PreventManualRespawn();
    return 0;
}

} // namespace ModuleTrick

/**
  \brief Registers the Trick module in the global table Trick: the enum table eTrickType and the functions.
  \param lua  The Lua state.
*/
// 0x82FB1068
void BindModuleTrick(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_ENUM, "eTrickType", Binding::BindEnum<Sk8::Score::ETrickType> },
        { Binding::BIND::TYPE_FUNC, "GetNumTrickType", ModuleTrick::GetNumTrickType },
        { Binding::BIND::TYPE_FUNC, "IsSkaterInAirOrGrinding", ModuleTrick::IsSkaterInAirOrGrinding },
        { Binding::BIND::TYPE_FUNC, "IsSkaterInAir", ModuleTrick::IsSkaterInAir },
        { Binding::BIND::TYPE_FUNC, "IsInSequence", ModuleTrick::IsInSequence },
        { Binding::BIND::TYPE_FUNC, "IsDoingTrick", ModuleTrick::IsDoingTrick },
        { Binding::BIND::TYPE_FUNC, "GetDegreesOfSpin", ModuleTrick::GetDegreesOfSpin },
        { Binding::BIND::TYPE_FUNC, "GetHeight", ModuleTrick::GetHeight },
        { Binding::BIND::TYPE_FUNC, "GetCompletedAirDegreesOfSpin", ModuleTrick::GetCompletedAirDegreesOfSpin },
        { Binding::BIND::TYPE_FUNC, "GetCompletedAirHeight", ModuleTrick::GetCompletedAirHeight },
        { Binding::BIND::TYPE_FUNC, "GetCompletedAirTime", ModuleTrick::GetCompletedAirTime },
        { Binding::BIND::TYPE_FUNC, "GetCompletedAirGrabTime", ModuleTrick::GetCompletedAirGrabTime },
        { Binding::BIND::TYPE_FUNC, "GetCompletedAirGrabOccured", ModuleTrick::GetCompletedAirGrabOccured },
        { Binding::BIND::TYPE_FUNC, "GetAirGrabTime", ModuleTrick::GetAirGrabTime },
        { Binding::BIND::TYPE_FUNC, "GetCompletedAirHorizontalDistance", ModuleTrick::GetCompletedAirHorizontalDistance },
        { Binding::BIND::TYPE_FUNC, "GetTime", ModuleTrick::GetTime },
        { Binding::BIND::TYPE_FUNC, "GetTweak", ModuleTrick::GetTweak },
        { Binding::BIND::TYPE_FUNC, "GetGrindDistance", ModuleTrick::GetGrindDistance },
        { Binding::BIND::TYPE_FUNC, "GetCompletedGrindDistance", ModuleTrick::GetCompletedGrindDistance },
        { Binding::BIND::TYPE_FUNC, "MatchedPattern", ModuleTrick::MatchedPattern },
        { Binding::BIND::TYPE_FUNC, "SetPattern", ModuleTrick::SetPattern },
        { Binding::BIND::TYPE_FUNC, "SetPatternLastTrick", ModuleTrick::SetPatternLastTrick },
        { Binding::BIND::TYPE_FUNC, "SetPatternLastTrickType", ModuleTrick::SetPatternLastTrickType },
        { Binding::BIND::TYPE_FUNC, "SetPatternLastSequence", ModuleTrick::SetPatternLastSequence },
        { Binding::BIND::TYPE_FUNC, "SetPatternLastSequenceType", ModuleTrick::SetPatternLastSequenceType },
        { Binding::BIND::TYPE_FUNC, "DeactivatePattern", ModuleTrick::DeactivatePattern },
        { Binding::BIND::TYPE_FUNC, "SetTrickTypeMultiplier", ModuleTrick::SetTrickTypeMultiplier },
        { Binding::BIND::TYPE_FUNC, "ClearTrickTypeMultiplier", ModuleTrick::ClearTrickTypeMultiplier },
        { Binding::BIND::TYPE_FUNC, "IsIndexMatchTrick", ModuleTrick::IsIndexMatchTrick },
        { Binding::BIND::TYPE_FUNC, "IsDoingTrickType", ModuleTrick::IsDoingTrickType },
        { Binding::BIND::TYPE_FUNC, "GetScorableName", ModuleTrick::GetScorableName },
        { Binding::BIND::TYPE_FUNC, "GetTrickName", ModuleTrick::GetTrickName },
        { Binding::BIND::TYPE_FUNC, "GetOverallTrickDistance", ModuleTrick::GetOverallTrickDistance },
        { Binding::BIND::TYPE_FUNC, "GetTrickTypeFromScorableID", ModuleTrick::GetTrickTypeFromScorableID },
        { Binding::BIND::TYPE_FUNC, "GetTrickIndexFromScorableID", ModuleTrick::GetTrickIndexFromScorableID },
        { Binding::BIND::TYPE_FUNC, "DidCompletedAirStartSwitched", ModuleTrick::DidCompletedAirStartSwitched },
        { Binding::BIND::TYPE_FUNC, "GetCompletedAir180Count", ModuleTrick::GetCompletedAir180Count },
        { Binding::BIND::TYPE_FUNC, "IsLineTimerOn", ModuleTrick::IsLineTimerOn },
        { Binding::BIND::TYPE_FUNC, "GetLineScore", ModuleTrick::GetLineScore },
        { Binding::BIND::TYPE_FUNC, "IsInAirWithValidLaunchTrick", ModuleTrick::IsInAirWithValidLaunchTrick },
        { Binding::BIND::TYPE_FUNC, "GetFEBonesBrokenCount", ModuleTrick::GetFEBonesBrokenCount },
        { Binding::BIND::TYPE_FUNC, "DisableWipeoutReset", ModuleTrick::DisableWipeoutReset },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Trick", binding);
}

} // namespace Lua
