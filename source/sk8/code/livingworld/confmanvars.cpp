// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Console variables of the living world (spawner, census, navigation rig, debug draw), first source of
/// livingworld_lib: the other sources of the unit read them as file statics.
#include "livingworldmanager.h"

namespace Sk8 {
namespace LivingWorld {



















static cVarCallbackRef __DebugSpawn_SpawnNinetySeven("AI_Spawner", "DebugSpawn_SpawnNinetySeven", "DebugSpawn X Pedestrians", DebugSpawn_SpawnNinetySeven, NULL);
static cVarCallbackRef __DebugSpawnAllCharacterTypes("AI_Spawner", "DebugSpawnAllCharacterTypes", "DebugSpawn One Of Each Entity Type", DebugSpawnAllCharacterTypes, NULL);
static cVarIntRef kNumEntitiesToSpawn("AI_Spawner", "kNumEntitiesToSpawn", "DebugSpawn Num Entities to Spawn", 50, 1, 128, NULL);
static cVarEnumRef DebugSpawn_SpawnType("AI_Spawner", "DebugSpawn_SpawnType", "DebugSpawn SpawnType", 2, "BizMan, BizWoman, Jock 01, Jock 02, Jock 03, Granny, Security, Teen Male 01, Teen Female 01, Teen Female 02, Adult M" "ale 01, Adult Male 02, Adult Female 01, Adult Female 02", NULL);
static cVarFloatRef kTargetFrameTime("AI_Spawner", "kTargetFrameTime", "FrameSaver Target Frame Time", 4.0, 1.0, 16.0, NULL);

static cVarBoolRef kDebugNavMeshWaypoint("AI_Prop", "kDebugNavMeshWaypoint", "EnableDebugNavMeshWaypoint", false, NULL);

static cVarCallbackRef __RequestAllCull("AI_Spawner", "RequestAllCull", "Request cull of all entities", RequestAllCull, NULL);
static cVarCallbackRef __ReloadEntities("AI_Spawner", "ReloadEntities", "Request reload of all Entities", ReloadEntities, NULL);
static cVarIntRef kHiFiFrameCount("AI_LivingWorld_Sys", "kHiFiFrameCount", "FrameRate For HiFi Peds", 30, 0, 60, NULL);
static cVarIntRef kLoFiFrameCount("AI_LivingWorld_Sys", "kLoFiFrameCount", "FrameRate For NoFi Peds", 10, 0, 60, NULL);
static cVarIntRef kNoFiFrameCount("AI_LivingWorld_Sys", "kNoFiFrameCount", "FrameRate For LoFi Peds", 3, 0, 60, NULL);

static cVarBoolRef kDebugPrintWaypointStreamBlockContents("AI_Prop", "kDebugPrintWaypointStreamBlockContents", "Debug Print Waypoint Stream Contents", false, NULL);

static cVarBoolRef kDrawCurrentNavCell("AI_Navigation", "kDrawCurrentNavCell", "Draw Current NavCell", false, NULL);
static cVarBoolRef kDrawPhysicsLineTests("AI_Navigation", "kDrawPhysicsLineTests", "Draw Physics Line Tests", false, NULL);

static cVarBoolRef kPhysicsDoPhysicsTests("AI_Pathogen_NavRig", "kPhysicsDoPhysicsTests", "Func: Do NavRig Physics Tests", true, NULL);
static cVarBoolRef kNavRigValidateAgainstPeds("AI_Pathogen_NavRig", "kNavRigValidateAgainstPeds", "Func: Do NavRig Ped Tests", true, NULL);
static cVarBoolRef kNavRigValidateAgainstVehicles("AI_Pathogen_NavRig", "kNavRigValidateAgainstVehicles", "Func: Do NavRig Vehicle Tests", true, NULL);
static cVarBoolRef kNavRigOrientToWorldTopology("AI_Pathogen_NavRig", "kNavRigOrientToWorldTopology", "Func: Orient NavRigs to World Topology", true, NULL);

static cVarBoolRef kDoPathValidation("AI_Pathogen_NavRig", "kDoPathValidation", "Func: Do NavRig PathValidation", true, NULL);
static cVarBoolRef kDebugNavRigPhysics("AI_Pathogen_NavRig", "kDebugNavRigPhysics", "Debug NavRig Physics", false, NULL);

static cVarBoolRef kPlotFrameTimeAvg("AI_LivingWorld", "kPlotFrameTimeAvg", "Plot FrameTime Avg", true, NULL);

static cVarBoolRef kDrawLWPosTest("AI_LivingWorld", "kDrawLWPosTest", "Debug draw pos test", false, NULL);

static cVarBoolRef kDebugChaseManager("AI", "kDebugChaseManager", "Debug Chase Manager", false, NULL);

static cVarBoolRef kNavRigPhysics_ShowFatness("AI_Pathogen_NavRig", "kNavRigPhysics_ShowFatness", "Physics: Show Physics Line Fatness", false, NULL);

static cVarBoolRef kEnableLWSpikeForcedProfiling("AI_LivingWorld", "kEnableLWSpikeForcedProfiling", "Enable LW Perf Spike Profiling", false, NULL);

static cVarBoolRef kEnableActorTracker("AI_LivingWorld", "kEnableActorTracker", "Enable Actor Tracker", true, NULL);

static cVarBoolRef kDrawInsideVehicleTest("AI_LivingWorld_Physics", "kDrawInsideVehicleTest", "Draw inside vehicle test", false, NULL);
static cVarFloatRef kInsideVehicleTest_X("AI_LivingWorld_Physics", "kInsideVehicleTest_X", "X-size", 0.4f, -2.0, 2.0, NULL);
static cVarFloatRef kInsideVehicleTest_YSize("AI_LivingWorld_Physics", "kInsideVehicleTest_YSize", "Y-Size", 0.65f, 0.1f, 1.0, NULL);
static cVarFloatRef kInsideVehicleTest_Z("AI_LivingWorld_Physics", "kInsideVehicleTest_Z", "Z-size", 0.5, -2.0, 2.0, NULL);
static cVarFloatRef kInsideVehicleTest_YOffset("AI_LivingWorld_Physics", "kInsideVehicleTest_YOffset", "Y offset", 0.0, -2.0, 2.0, NULL);

static cVarIntRef kMAXVEHICLES("AI_Spawner", "kMAXVEHICLES", "1. Maximum Vehicles Allowed", 24, 1, 24, NULL);
static cVarIntRef kMAXPEDESTRIANS("AI_Spawner", "kMAXPEDESTRIANS", "2. Maximum Pedestrians\tAllowed", 60, 1, 60, NULL);
static cVarBoolRef kEnableCull("AI_Spawner", "kEnableCull", "3. Enable Cull", true, NULL);
static cVarBoolRef kEnableSpawn("AI_Spawner", "kEnableSpawn", "4. Enable Spawn", true, NULL);
static cVarBoolRef kEnableSpawn_Vehicles("AI_Spawner", "kEnableSpawn_Vehicles", "5. Enable Spawn Vehicles", true, NULL);
static cVarBoolRef kEnableSpawn_Pedestrians("AI_Spawner", "kEnableSpawn_Pedestrians", "6. Enable Spawn Pedestrians", true, NULL);
static cVarBoolRef kEnableSpawn_Props("AI_Spawner", "kEnableSpawn_Props", "7. Enable Spawn Props", true, NULL);


static cVarIntRef kPedestrianCensusOverride("AI_Spawner", "kPedestrianCensusOverride", "CensusOverride for Pedestrians", -1, -1, 128, NULL);
static cVarIntRef kVehicleCensusOverride("AI_Spawner", "kVehicleCensusOverride", "CensusOverride for Vehicles", -1, -1, 64, NULL);
static cVarFloatRef kPedestrianSpawnDensity("AI_Spawner", "kPedestrianSpawnDensity", "Pedestrian Spawn Empty Radius", 8.0, 0.1f, 1000.0, NULL);

static cVarBoolRef kEnableAdaptiveLivingWorldCensus("AI_Spawner", "kEnableAdaptiveLivingWorldCensus", "FrameSaver Enable Adaptiving Census", true, NULL);
static cVarFloatRef kFRAMESAVER_VehiclePedRatio("AI_Spawner", "kFRAMESAVER_VehiclePedRatio", "FrameSaver Vehicle Ped Ratio", 30.0, 0.0, 100.0, NULL);
static cVarIntRef kFRAMESAVER_MinVehicleTarget("AI_Spawner", "kFRAMESAVER_MinVehicleTarget", "FrameSaver Min Vehicle Target", 15, 0, 24, NULL);
static cVarIntRef kInitialSpawnVehicleCount("AI_Spawner", "kInitialSpawnVehicleCount", "FrameSaver Initial Spawn Vehicle Allowance", 15, 0, 24, NULL);
static cVarIntRef kInitialSpawnPedestrianCount("AI_Spawner", "kInitialSpawnPedestrianCount", "FrameSaver Initial Spawn Pedestrian Allowance", 12, 0, 36, NULL);


static cVarBoolRef kIgnoreMinDistForPropSpawn("AI_Spawner", "kIgnoreMinDistForPropSpawn", "Override minimim distance for prop spawn", false, NULL);

static cVarBoolRef kIgnoreFECensusSliders("AI_Spawner", "kIgnoreFECensusSliders", "Ignore FE Census Sliders", false, NULL);

static cVarBoolRef kEnablePatrolPointSpawn("AI_Prop", "kEnablePatrolPointSpawn", "Enable Patrol Point Waypoint Registry", true, NULL);
static cVarBoolRef kEnableSitPointSpawn("AI_Prop", "kEnableSitPointSpawn", "Enable Sit Point Waypoint Registry", false, NULL);
static cVarBoolRef kEnableLookAtPointSpawn("AI_Prop", "kEnableLookAtPointSpawn", "Enable LookAt Point Waypoint Registry", true, NULL);
static cVarBoolRef kEnableSpectatorPointSpawn("AI_Prop", "kEnableSpectatorPointSpawn", "Enable Spectator Point Waypoint Registry", true, NULL);
static cVarBoolRef kEnableGatherPointSpawn("AI_Prop", "kEnableGatherPointSpawn", "Enable GatherPoint Waypoint Registry", true, NULL);
static cVarBoolRef kEnableAreaLockSpawn("AI_Prop", "kEnableAreaLockSpawn", "Enable Area Lock Registry", true, NULL);
/// Console callback: toggles kEnableAdaptiveLivingWorldCensus.
// 0x82AD3E78
void ToggleEnableAdaptiveLivingWorldCensus()
{
    kEnableAdaptiveLivingWorldCensus.Set(!kEnableAdaptiveLivingWorldCensus);
}

} // namespace LivingWorld
} // namespace Sk8
