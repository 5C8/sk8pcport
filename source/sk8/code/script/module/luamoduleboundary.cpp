// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua ChallengeBoundary module: challenge boundaries (World Painter layers or trigger volumes the players
/// must stay inside) and the out-of-bounds effect, through the challenge system's boundary manager.

#include "challenge/sk8challengesystem.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"
#include "trigger/triggervolumemanager.h"

namespace Lua {
namespace ModuleChallengeBoundary {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

/**
  \brief ChallengeBoundary.CreateWPBoundary(layer): creates a boundary made of World Painter areas of a layer.
  \param lua  The Lua state.
  \return     1: the new boundary's ID.
*/
// 0x82FB9CB8
int CreateWPBoundary(lua_State *lua)
{
    WorldPainter::eLayerID layerID = static_cast<WorldPainter::eLayerID>(Binding::GetInt(lua, 1));
    Binding::PushInt(lua, TheSimulation::Get().GetChallengeSys().GetBoundaryManager().CreateWPBoundary(layerID));
    return 1;
}

/**
  \brief ChallengeBoundary.CreateVTBoundary(): creates a boundary made of trigger volumes.
  \param lua  The Lua state.
  \return     1: the new boundary's ID.
*/
// 0x82FB9DA0
int CreateVTBoundary(lua_State *lua)
{
    Binding::PushInt(lua, TheSimulation::Get().GetChallengeSys().GetBoundaryManager().CreateVTBoundary());
    return 1;
}

/**
  \brief ChallengeBoundary.DestoryBoundary(boundary): destroys a boundary.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB9E70
int DestoryBoundary(lua_State *lua)
{
    int boundaryID = Binding::GetInt(lua, 1);
    TheSimulation::Get().GetChallengeSys().GetBoundaryManager().DestoryBoundary(boundaryID);
    return 0;
}

/**
  \brief ChallengeBoundary.SetBoundaryActive(boundary, active): turns a boundary's checks on or off.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB9F28
int SetBoundaryActive(lua_State *lua)
{
    int boundaryID = Binding::GetInt(lua, 1);
    bool active = Binding::GetBool(lua, 2);
    TheSimulation::Get().GetChallengeSys().GetBoundaryManager().SetBoundaryActive(boundaryID, active);
    return 0;
}

/**
  \brief ChallengeBoundary.AddPlayerToBoundary(boundary, player): makes a boundary apply to a player.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBA040
int AddPlayerToBoundary(lua_State *lua)
{
    int boundaryID = Binding::GetInt(lua, 1);
    int playerID = Binding::GetInt(lua, 2);
    TheSimulation::Get().GetChallengeSys().GetBoundaryManager().AddPlayerToBoundary(boundaryID, playerID);
    return 0;
}

/**
  \brief ChallengeBoundary.RemovePlayerFromBoundary(boundary, player): stops a boundary applying to a player.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBA118
int RemovePlayerFromBoundary(lua_State *lua)
{
    int boundaryID = Binding::GetInt(lua, 1);
    int playerID = Binding::GetInt(lua, 2);
    TheSimulation::Get().GetChallengeSys().GetBoundaryManager().RemovePlayerFromBoundary(boundaryID, playerID);
    return 0;
}

/**
  \brief ChallengeBoundary.AddWPBoundaryArea(boundary, area): adds a World Painter area, by name, to a boundary.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBA1F0
int AddWPBoundaryArea(lua_State *lua)
{
    int boundaryID = Binding::GetInt(lua, 1);
    const char *areaName = Binding::GetString(lua, 2);
    Sk8::Challenge::Sk8ChallengeSystem &challengeSys = TheSimulation::Get().GetChallengeSys();
    if (areaName != NULL)
        challengeSys.GetBoundaryManager().AddWPBoundaryArea(boundaryID, Attrib::StringToKey(areaName));
    return 0;
}

/**
  \brief ChallengeBoundary.RemoveWPBoundaryArea(boundary, area): removes a World Painter area, by name, from a
         boundary.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBA318
int RemoveWPBoundaryArea(lua_State *lua)
{
    int boundaryID = Binding::GetInt(lua, 1);
    const char *areaName = Binding::GetString(lua, 2);
    Sk8::Challenge::Sk8ChallengeSystem &challengeSys = TheSimulation::Get().GetChallengeSys();
    if (areaName != NULL)
        challengeSys.GetBoundaryManager().RemoveWPBoundaryArea(boundaryID, Attrib::StringToKey(areaName));
    return 0;
}

/**
  \brief ChallengeBoundary.AddVTBoundaryArea(boundary, volume): adds a trigger volume, by its volume ID, to a
         boundary (stored by the trigger instance's local GUID).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBA440
int AddVTBoundaryArea(lua_State *lua)
{
    int boundaryID = Binding::GetInt(lua, 1);
    float volumeID = Binding::GetFloat(lua, 2);
    const pegasus::tTriggerInstance *triggerInstance =
        TheSimulation::Get().GetTriggerVolumeManager().GetTriggerInstance(volumeID);
    if (triggerInstance != NULL)
        TheSimulation::Get().GetChallengeSys().GetBoundaryManager().AddVTBoundaryArea(boundaryID, triggerInstance->m_uiGuidLocal);
    return 0;
}

/**
  \brief ChallengeBoundary.RemoveVTBoundaryArea(boundary, volumeAsset): removes a trigger volume from a boundary.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBA5E0
int RemoveVTBoundaryArea(lua_State *lua)
{
    int boundaryID = Binding::GetInt(lua, 1);
    // The ID arrives as a Lua number: a sign-extended int, not the full 64-bit GUID AddVTBoundaryArea stores.
    unsigned __int64 volumeAssetID = Binding::GetInt(lua, 2);
    Sk8::Challenge::Sk8ChallengeSystem &challengeSys = TheSimulation::Get().GetChallengeSys();
    if (volumeAssetID != 0)
        challengeSys.GetBoundaryManager().RemoveVTBoundaryArea(boundaryID, volumeAssetID);
    return 0;
}

/**
  \brief ChallengeBoundary.StartOOBEffect(player, timer, totalTime): starts the out-of-bounds effect for a player.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBA6C0
int StartOOBEffect(lua_State *lua)
{
    int playerID = Binding::GetInt(lua, 1);
    int timerID = Binding::GetInt(lua, 2);
    float totalTime = Binding::GetFloat(lua, 3);
    TheSimulation::Get().GetChallengeSys().GetBoundaryManager().StartOOBEffect(playerID, timerID, totalTime);
    return 0;
}

/**
  \brief ChallengeBoundary.ResetOOBEffect(): stops the out-of-bounds effect.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBA7F0
int ResetOOBEffect(lua_State *lua)
{
    TheSimulation::Get().GetChallengeSys().GetBoundaryManager().ResetOOBEffect();
    return 0;
}

/**
  \brief ChallengeBoundary.GetIfLocalPlayerIsInNoSkateZone(): whether the local skater is in a no-skate zone (asked
         of the film manager).
  \param lua  The Lua state.
  \return     1: the answer.
*/
// 0x82FBA8B0
int GetIfLocalPlayerIsInNoSkateZone(lua_State *lua)
{
    Binding::PushBool(lua, TheSimulation::Get().GetChallengeSys().GetActivityManager().GetFilmManager().SkaterIsInNoSkateZone());
    return 1;
}

} // namespace ModuleChallengeBoundary

/**
  \brief Registers the ChallengeBoundary module's functions in the global table ChallengeBoundary.
  \param lua  The Lua state.
*/
// 0x82FBA970
void BindModuleChallengeBoundary(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "CreateWPBoundary", ModuleChallengeBoundary::CreateWPBoundary },
        { Binding::BIND::TYPE_FUNC, "DestoryBoundary", ModuleChallengeBoundary::DestoryBoundary },
        { Binding::BIND::TYPE_FUNC, "SetBoundaryActive", ModuleChallengeBoundary::SetBoundaryActive },
        { Binding::BIND::TYPE_FUNC, "AddPlayerToBoundary", ModuleChallengeBoundary::AddPlayerToBoundary },
        { Binding::BIND::TYPE_FUNC, "RemovePlayerFromBoundary", ModuleChallengeBoundary::RemovePlayerFromBoundary },
        { Binding::BIND::TYPE_FUNC, "AddWPBoundaryArea", ModuleChallengeBoundary::AddWPBoundaryArea },
        { Binding::BIND::TYPE_FUNC, "RemoveWPBoundaryArea", ModuleChallengeBoundary::RemoveWPBoundaryArea },
        { Binding::BIND::TYPE_FUNC, "CreateVTBoundary", ModuleChallengeBoundary::CreateVTBoundary },
        { Binding::BIND::TYPE_FUNC, "AddVTBoundaryArea", ModuleChallengeBoundary::AddVTBoundaryArea },
        { Binding::BIND::TYPE_FUNC, "RemoveVTBoundaryArea", ModuleChallengeBoundary::RemoveVTBoundaryArea },
        { Binding::BIND::TYPE_FUNC, "StartOOBEffect", ModuleChallengeBoundary::StartOOBEffect },
        { Binding::BIND::TYPE_FUNC, "ResetOOBEffect", ModuleChallengeBoundary::ResetOOBEffect },
        { Binding::BIND::TYPE_FUNC, "GetIfLocalPlayerIsInNoSkateZone", ModuleChallengeBoundary::GetIfLocalPlayerIsInNoSkateZone },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "ChallengeBoundary", binding);
}

} // namespace Lua
