// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Objectives module: the active mission's objectives, their completion, and the measurement objectives
/// (grind, air, manual and powerslide metrics of the skater's last trick).

#include <math.h>

#include "be/be_online.h"
#include "be/missions/be_basemission.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_missionobjectives.h"
#include "entity/actor.h"
#include "physics/output/data/physout.h"
#include "scaffold/util/singletonholder.h"
#include "score/scoringinterface.h"
#include "score/trickpattern.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace Binding {

/**
  \brief Fills the enum table of Sk8::BE::ObjectiveType.
  \param lua  The Lua state, with the table on the top of the stack.
  \return     0.
*/
// 0x82FA53C0
// (#line: the assert reports line 25, as in the original file.)
template <>
int BindEnum<Sk8::BE::ObjectiveType>(lua_State *lua)
{
    int enumTable = lua_gettop(lua);
#line 25
    LUA_BINDING_ASSERT(lua_istable(lua, enumTable));
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Unknown", Sk8::BE::eObjective_Unknown);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Points", Sk8::BE::eObjective_Points);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "TrickType", Sk8::BE::eObjective_TrickType);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "Tutorial", Sk8::BE::eObjective_Tutorial);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "JumpDistance", Sk8::BE::eObjective_JumpDistance);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MeasurementSpecificTrickType", Sk8::BE::eObjective_MeasurementSpecificTrickType);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MeasurementSpecificTrick", Sk8::BE::eObjective_MeasurementSpecificTrick);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MeasurementCumulativeTrickType", Sk8::BE::eObjective_MeasurementCumulativeTrickType);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "MeasurementCumulativeTrick", Sk8::BE::eObjective_MeasurementCumulativeTrick);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "GeneralTrickObjective", Sk8::BE::eObjective_GeneralTrickObjective);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SecurityChase", Sk8::BE::eObjective_SecurityChase);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "EnterObstacle", Sk8::BE::eObjective_EnterObstacle);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "EnterGap", Sk8::BE::eObjective_EnterGap);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "JumpGap", Sk8::BE::eObjective_JumpGap);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "GrindRail", Sk8::BE::eObjective_GrindRail);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "HitEachSpot", Sk8::BE::eObjective_HitEachSpot);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LineTimerPoints", Sk8::BE::eObjective_LineTimerPoints);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LineTimerXofYPoints", Sk8::BE::eObjective_LineTimerXofYPoints);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "SpecificNumberOfAnyTricks", Sk8::BE::eObjective_SpecificNumberOfAnyTricks);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FilmTime", Sk8::BE::eObjective_FilmTime);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FollowDistance", Sk8::BE::eObjective_FollowDistance);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "FollowDestination", Sk8::BE::eObjective_FollowDestination);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "GeneralTrickObjectiveSingle", Sk8::BE::eObjective_GeneralTrickObjectiveSingle);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "BreakBones", Sk8::BE::eObjective_BreakBones);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "GetIntoALine", Sk8::BE::eObjective_GetIntoALine);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "InANoSkateZone", Sk8::BE::eObjective_InANoSkateZone);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "InAChase", Sk8::BE::eObjective_InAChase);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "PhotoCustom", Sk8::BE::eObjective_PhotoCustom);
    LUA_BIND_ENUM_VALUE(lua, enumTable, "LinePoints", Sk8::BE::eObjective_LinePoints);
    return 0;
}

} // namespace Binding

namespace ModuleObjectives {

/**
  \brief The physics output of a skater.
  \param lua  The Lua state, with the skater index as argument 1.
  \return     The skater's physics output, or NULL when there is no skater with that index.
*/
// 0x82FBA990
const Sk8::Physics::PhysOut *GetPlayerPhysOut(lua_State *lua)
{
    int playerIndex = Binding::GetInt(lua, 1);
    Sk8::Actor *skater = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(playerIndex);
    if (skater != NULL)
        return skater->GetPhysOut();
    return NULL;
}

/**
  \brief Sets the completion of the active mission's first objective of a type.
  \param objectiveType  The objective type.
  \param completed      Whether the objective is complete.
  \return               0 (no Lua results).
*/
// 0x82FA59D8
int ObjectiveStatusHelper(Sk8::BE::ObjectiveType objectiveType, bool completed)
{
    Sk8::BE::BaseMissionBackEnd *mission = Sk8::BE::MissionBackEndManager::GetActiveMission();
    for (int objectiveIndex = 0; objectiveIndex < Sk8::BE::MissionBackEndManager::GetActiveMission()->GetObjectiveCount();
         ++objectiveIndex)
    {
        Sk8::BE::ChallengeObjectiveItem &objective = mission->GetObjective(objectiveIndex);
        if (objective.GetObjectiveType() == objectiveType)
        {
            objective.SetObjectiveComplete(completed);
            break;
        }
    }

    return 0;
}

/**
  \brief Objectives.GetTrickMeasurementObjectivesSatisfied(): counts one more trick for each open "any tricks"
         objective of the active mission and completes those that reach their target.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA5A80
int GetTrickMeasurementObjectivesSatisfied(lua_State *lua)
{
    Sk8::BE::BaseMissionBackEnd *mission = Sk8::BE::MissionBackEndManager::GetActiveMission();
    for (int objectiveIndex = 0; objectiveIndex < mission->GetObjectiveCount(); ++objectiveIndex)
    {
        Sk8::BE::ChallengeObjectiveItem &objective = mission->GetObjective(objectiveIndex);
        // The binary tests the status twice.
        if (!objective.GetObjectiveStatus()
            && objective.GetObjectiveType() == Sk8::BE::eObjective_SpecificNumberOfAnyTricks
            && !objective.GetObjectiveStatus())
        {
            objective.SetObjectiveCurrentValue(objective.GetObjectiveCurrentValue() + 1);
            if (objective.GetObjectiveCurrentValue() >= objective.GetObjectiveMaxValue())
                objective.SetObjectiveComplete(true);
        }
    }

    return 0;
}

/**
  \brief Whether an objective type measures one trick (a trick or a trick type).
  \param objectiveType  The objective type.
  \return               true for eObjective_MeasurementSpecificTrickType and eObjective_MeasurementSpecificTrick.
*/
// 0x82FA5B80
bool IsSpecificMetricObjectiveType(Sk8::BE::ObjectiveType objectiveType)
{
    return objectiveType == Sk8::BE::eObjective_MeasurementSpecificTrickType
        || objectiveType == Sk8::BE::eObjective_MeasurementSpecificTrick;
}

/**
  \brief Whether an objective type adds up a measurement over tricks (of a trick or a trick type).
  \param objectiveType  The objective type.
  \return               true for eObjective_MeasurementCumulativeTrickType and eObjective_MeasurementCumulativeTrick.
*/
// 0x82FA5BA8
bool IsCumulativeMetricObjectiveType(Sk8::BE::ObjectiveType objectiveType)
{
    return objectiveType == Sk8::BE::eObjective_MeasurementCumulativeTrickType
        || objectiveType == Sk8::BE::eObjective_MeasurementCumulativeTrick;
}

/**
  \brief Whether an objective type is a measurement objective (specific or cumulative).
  \param objectiveType  The objective type.
  \return               true for the four measurement objective types.
*/
// 0x82FA5BD0
bool IsMetricObjectiveType(Sk8::BE::ObjectiveType objectiveType)
{
    return IsSpecificMetricObjectiveType(objectiveType) || IsCumulativeMetricObjectiveType(objectiveType);
}

/**
  \brief Applies a trick's measurement to a measurement objective: a specific objective completes when the value
         (rounded to the nearest integer) reaches the target, a cumulative one adds the value and completes when the
         total reaches it. A negative target asks for values at or below it (and only negative values count).
  \param specificObjective  The measurement objective.
  \param floatMetricValue   The trick's measurement.
*/
// 0x82FA5C40
// (#line: the assert reports line 159, as in the original file.)
void UpdateMetricObjective(Sk8::BE::ChallengeObjectiveItem &specificObjective, float floatMetricValue)
{
    // Rounded to the nearest integer, halves away from zero.
    int roundedMetricValue;
    if (floatMetricValue > 0.0f)
        roundedMetricValue = static_cast<int>(floatMetricValue + 0.5f);
    else
        roundedMetricValue = static_cast<int>(floatMetricValue - 0.5f);
    Sk8::BE::ObjectiveType objectiveType = specificObjective.GetObjectiveType();
    if (IsSpecificMetricObjectiveType(objectiveType))
    {
        int targetValue = specificObjective.GetObjectiveMaxValue();
        if ((targetValue >= 0 && roundedMetricValue >= targetValue)
            || (targetValue < 0 && roundedMetricValue <= targetValue))
        {
            specificObjective.SetObjectiveComplete(true);
        }
        return;
    }

#line 159
    XCORE_ASSERT(IsCumulativeMetricObjectiveType(objectiveType));
    int targetValue = specificObjective.GetObjectiveMaxValue();
    // Only values in the direction of the target count.
    if ((targetValue >= 0 && roundedMetricValue > 0) || (targetValue < 0 && roundedMetricValue < 0))
    {
        int totalValue = specificObjective.GetObjectiveCurrentValue() + roundedMetricValue;
        specificObjective.SetObjectiveCurrentValue(totalValue);
        if ((targetValue >= 0 && totalValue >= targetValue) || (targetValue < 0 && totalValue <= targetValue))
            specificObjective.SetObjectiveComplete(true);
    }
}

/**
  \brief Objectives.GetGrindMeasurementObjectivesSatisfied(skater): applies the skater's completed grind measurement
         to each open measurement objective of the active mission whose trick pattern is the grind trick type.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBAA68
int GetGrindMeasurementObjectivesSatisfied(lua_State *lua)
{
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
    {
        Sk8::BE::BaseMissionBackEnd *mission = Sk8::BE::MissionBackEndManager::GetActiveMission();
        for (int objectiveIndex = 0; objectiveIndex < mission->GetObjectiveCount(); ++objectiveIndex)
        {
            Sk8::BE::ChallengeObjectiveItem &objective = mission->GetObjective(objectiveIndex);
            if (!objective.GetObjectiveStatus() && IsMetricObjectiveType(objective.GetObjectiveType())
                && objective.GetTrickMatchType(0) == Sk8::Score::eTrickPatterMatchTypeTrickType
                && objective.GetTrickPatternItemValue(0).mTrickType == Sk8::Score::eTrickTypeGrind)
            {
                Sk8::Score::ETrickMetricType metric = objective.GetObjectiveTrickMetricType();
                UpdateMetricObjective(objective, Sk8::Score::GetCompletedGrindMetric(physOut, metric));
            }
        }
    }

    return 0;
}

/**
  \brief Objectives.GetAirMeasurementObjectivesSatisfied(skater): applies the skater's completed air measurement
         (yaw and pitch as magnitudes) to each open measurement objective of the active mission whose trick pattern
         is the flip or air trick type.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBABD0
int GetAirMeasurementObjectivesSatisfied(lua_State *lua)
{
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
    {
        Sk8::BE::BaseMissionBackEnd *mission = Sk8::BE::MissionBackEndManager::GetActiveMission();
        for (int objectiveIndex = 0; objectiveIndex < mission->GetObjectiveCount(); ++objectiveIndex)
        {
            Sk8::BE::ChallengeObjectiveItem &objective = mission->GetObjective(objectiveIndex);
            if (!objective.GetObjectiveStatus() && IsMetricObjectiveType(objective.GetObjectiveType())
                && objective.GetTrickMatchType(0) == Sk8::Score::eTrickPatterMatchTypeTrickType
                && (objective.GetTrickPatternItemValue(0).mTrickType == Sk8::Score::eTrickTypeFlip
                    || objective.GetTrickPatternItemValue(0).mTrickType == Sk8::Score::eTrickTypeAir))
            {
                Sk8::Score::ETrickMetricType metric = objective.GetObjectiveTrickMetricType();
                float metricValue = Sk8::Score::GetCompletedAirMetric(physOut, metric);
                if (metric == Sk8::Score::eTrickMetricTypePlayerYaw || metric == Sk8::Score::eTrickMetricTypePlayerPitch)
                    metricValue = fabsf(metricValue);
                UpdateMetricObjective(objective, metricValue);
            }
        }
    }

    return 0;
}

/**
  \brief Objectives.GetManualMeasurementObjectivesSatisfied(skater): applies the skater's completed manual measurement
         to each open measurement objective of the active mission whose trick pattern is the manual trick type.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBAD80
int GetManualMeasurementObjectivesSatisfied(lua_State *lua)
{
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
    {
        Sk8::BE::BaseMissionBackEnd *mission = Sk8::BE::MissionBackEndManager::GetActiveMission();
        for (int objectiveIndex = 0; objectiveIndex < mission->GetObjectiveCount(); ++objectiveIndex)
        {
            Sk8::BE::ChallengeObjectiveItem &objective = mission->GetObjective(objectiveIndex);
            if (!objective.GetObjectiveStatus() && IsMetricObjectiveType(objective.GetObjectiveType())
                && objective.GetTrickMatchType(0) == Sk8::Score::eTrickPatterMatchTypeTrickType
                && objective.GetTrickPatternItemValue(0).mTrickType == Sk8::Score::eTrickTypeManual)
            {
                Sk8::Score::ETrickMetricType metric = objective.GetObjectiveTrickMetricType();
                UpdateMetricObjective(objective, Sk8::Score::GetCompletedManualMetric(physOut, metric));
            }
        }
    }

    return 0;
}

/**
  \brief Objectives.GetPowerslideMeasurementObjectivesSatisfied(skater): applies the skater's completed powerslide
         measurement to each open measurement objective of the active mission whose trick pattern is the slide trick
         type.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBAEE8
int GetPowerslideMeasurementObjectivesSatisfied(lua_State *lua)
{
    const Sk8::Physics::PhysOut *physOut = GetPlayerPhysOut(lua);
    if (physOut != NULL)
    {
        Sk8::BE::BaseMissionBackEnd *mission = Sk8::BE::MissionBackEndManager::GetActiveMission();
        for (int objectiveIndex = 0; objectiveIndex < mission->GetObjectiveCount(); ++objectiveIndex)
        {
            Sk8::BE::ChallengeObjectiveItem &objective = mission->GetObjective(objectiveIndex);
            if (!objective.GetObjectiveStatus() && IsMetricObjectiveType(objective.GetObjectiveType())
                && objective.GetTrickMatchType(0) == Sk8::Score::eTrickPatterMatchTypeTrickType
                && objective.GetTrickPatternItemValue(0).mTrickType == Sk8::Score::eTrickTypeSlide)
            {
                Sk8::Score::ETrickMetricType metric = objective.GetObjectiveTrickMetricType();
                UpdateMetricObjective(objective, Sk8::Score::GetCompletedPowerslideMetric(physOut, metric));
            }
        }
    }

    return 0;
}

/**
  \brief Objectives.GetStatusAllObjectives(): tells whether every objective of the active mission is complete
         (false when there is no active mission).
  \param lua  The Lua state.
  \return     1 (the boolean result).
*/
// 0x82FA5DF0
int GetStatusAllObjectives(lua_State *lua)
{
    bool allComplete = true;
    Sk8::BE::BaseMissionBackEnd *mission = Sk8::BE::MissionBackEndManager::GetActiveMission();
    if (mission == NULL)
    {
        allComplete = false;
    }
    else
    {
        for (int objectiveIndex = 0;
             objectiveIndex < Sk8::BE::MissionBackEndManager::GetActiveMission()->GetObjectiveCount(); ++objectiveIndex)
        {
            if (!mission->GetObjective(objectiveIndex).GetObjectiveStatus())
            {
                allComplete = false;
                break;
            }
        }
    }

    Binding::PushBool(lua, allComplete);
    return 1;
}

/**
  \brief Objectives.SetObjectiveComplete(type): completes the active mission's first objective of a type.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAD170
int SetObjectiveComplete(lua_State *lua)
{
    return ObjectiveStatusHelper(static_cast<Sk8::BE::ObjectiveType>(Binding::GetInt(lua, 1)), true);
}

/**
  \brief Objectives.SetObjectiveStatus(type, completed): sets the completion of the active mission's first objective
         of a type.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAD1A8
int SetObjectiveStatus(lua_State *lua)
{
    Sk8::BE::ObjectiveType objectiveType = static_cast<Sk8::BE::ObjectiveType>(Binding::GetInt(lua, 1));
    return ObjectiveStatusHelper(objectiveType, Binding::GetBool(lua, 2));
}

/**
  \brief Objectives.GetTotalNumObjectives(): the active mission's objective count.
  \param lua  The Lua state.
  \return     1 (the count).
*/
// 0x82FA5EA0
int GetTotalNumObjectives(lua_State *lua)
{
    Binding::PushInt(lua, Sk8::BE::MissionBackEndManager::GetActiveMission()->GetObjectiveCount());
    return 1;
}

/**
  \brief Objectives.GetCurrentNumCompletedObjectives(): how many of the active mission's objectives are complete
         (0 when there is no active mission).
  \param lua  The Lua state.
  \return     1 (the count).
*/
// 0x82FA5F10
int GetCurrentNumCompletedObjectives(lua_State *lua)
{
    Sk8::BE::BaseMissionBackEnd *mission = Sk8::BE::MissionBackEndManager::GetActiveMission();
    int completedCount = 0;
    if (mission != NULL)
    {
        for (int objectiveIndex = 0;
             objectiveIndex < Sk8::BE::MissionBackEndManager::GetActiveMission()->GetObjectiveCount(); ++objectiveIndex)
        {
            if (mission->GetObjective(objectiveIndex).GetObjectiveStatus())
                ++completedCount;
        }
    }

    Binding::PushInt(lua, completedCount);
    return 1;
}

} // namespace ModuleObjectives

/**
  \brief Registers the Objectives module's enumeration and functions with a Lua state.
  \param lua  The Lua state.
*/
// 0x82FBB050
void BindModuleObjectives(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_ENUM, "eObjective", Binding::BindEnum<Sk8::BE::ObjectiveType> },
        { Binding::BIND::TYPE_FUNC, "GetTrickMeasurementObjectivesSatisfied",
            ModuleObjectives::GetTrickMeasurementObjectivesSatisfied },
        { Binding::BIND::TYPE_FUNC, "GetGrindMeasurementObjectivesSatisfied",
            ModuleObjectives::GetGrindMeasurementObjectivesSatisfied },
        { Binding::BIND::TYPE_FUNC, "GetAirMeasurementObjectivesSatisfied",
            ModuleObjectives::GetAirMeasurementObjectivesSatisfied },
        { Binding::BIND::TYPE_FUNC, "GetManualMeasurementObjectivesSatisfied",
            ModuleObjectives::GetManualMeasurementObjectivesSatisfied },
        { Binding::BIND::TYPE_FUNC, "GetPowerslideMeasurementObjectivesSatisfied",
            ModuleObjectives::GetPowerslideMeasurementObjectivesSatisfied },
        { Binding::BIND::TYPE_FUNC, "GetStatusAllObjectives", ModuleObjectives::GetStatusAllObjectives },
        { Binding::BIND::TYPE_FUNC, "SetObjectiveComplete", ModuleObjectives::SetObjectiveComplete },
        { Binding::BIND::TYPE_FUNC, "SetObjectiveStatus", ModuleObjectives::SetObjectiveStatus },
        { Binding::BIND::TYPE_FUNC, "GetTotalNumObjectives", ModuleObjectives::GetTotalNumObjectives },
        { Binding::BIND::TYPE_FUNC, "GetCurrentNumCompletedObjectives", ModuleObjectives::GetCurrentNumCompletedObjectives },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Objectives", binding);
}

} // namespace Lua
