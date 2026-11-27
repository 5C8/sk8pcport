// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The physics output library's bulk-build unit (output_lib.obj): the physics output sources compiled as one
/// translation unit, and the compiler-generated functions the PDB attributes to it.

// The original is sk8\code\physics\output\output_lib.cpp (PDB). The include order is the one the binary shows
// (.rdata order of the sources' __FILE__ strings, function addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/physics/output/conditioners/physicsconditioner.cpp"
#include "sk8/code/physics/output/conditioners/grindconditioner.cpp"
#include "sk8/code/physics/output/conditioners/missionconditioner.cpp"
#include "sk8/code/physics/output/conditioners/audioconditioner.cpp"
#include "sk8/code/physics/output/conditioners/scoringconditioner.cpp"
#include "sk8/code/physics/output/conditioners/physoutcamconditioner.cpp"
#include "sk8/code/physics/output/conditioners/animconditioner.cpp"
#include "sk8/code/physics/output/conditioners/pathrecordingconditioner.cpp"
#include "sk8/code/physics/output/conditioners/camconditioner.cpp"
#include "sk8/code/physics/output/conditioners/statsconditioner.cpp"
#include "sk8/code/physics/output/conditioners/intentsconditioner.cpp"
#include "sk8/code/physics/output/modules/statskeeper.cpp"
#include "sk8/code/physics/output/modules/missionsystem.cpp"
#include "sk8/code/physics/output/modules/audio.cpp"
#include "sk8/code/physics/output/modules/hud.cpp"
#include "sk8/code/physics/output/modules/hud_tweakables.cpp"
#include "sk8/code/physics/output/modules/mayainput.cpp"
#include "sk8/code/physics/output/modules/particles.cpp"
#include "sk8/code/physics/output/modules/pathrecordingsystem.cpp"
#include "sk8/code/physics/output/modules/juicephys.cpp"
#include "sk8/code/physics/output/physicsoutput.cpp"
#include "sk8/code/physics/output/data/physout.cpp"
#include "sk8/code/physics/output/modules/camera.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82D55940: Sk8::Score::AirPeriodData::~AirPeriodData (compiler-generated)
// 0x82D562B0: Sk8::Physics::IPhysOutModule::IPhysOutModule (compiler-generated)
// 0x82D563B8: Sk8::Physics::PhysOutModule_MissionSystem::~PhysOutModule_MissionSystem (compiler-generated)
// 0x82D56DC8: Sk8::Physics::PhysOut_PathRecording::~PhysOut_PathRecording (compiler-generated)
// 0x82D56E18: Sk8::Physics::PhysOutModule_Audio::PhysOutModule_Audio (compiler-generated)
// 0x82D56E30: Sk8::Physics::PhysOutModule_Camera::PhysOutModule_Camera (compiler-generated)
// 0x82D56E48: Sk8::Physics::PhysOutModule_PathRecording::PhysOutModule_PathRecording (compiler-generated)
// 0x82D56E60: Sk8::Physics::PhysOutModule_Audio::~PhysOutModule_Audio (compiler-generated)
// 0x82D56E78: Sk8::Physics::PhysOutModule_Camera::~PhysOutModule_Camera (compiler-generated)
// 0x82D56E90: Sk8::Physics::PhysOutModule_PathRecording::~PhysOutModule_PathRecording (compiler-generated)
// 0x82D591A8: Sk8::Physics::GrindApproachReckoning::operator=(const Sk8::Physics::GrindApproachReckoning &) (compiler-generated)
// 0x82D59A68: Sk8::Physics::PhysOutConditioner_MissionSystem::~PhysOutConditioner_MissionSystem (compiler-generated)
// 0x82D5A388: Sk8::Quicklist<Sk8::Score::Scorable,4>::~Quicklist (compiler-generated)
// 0x82D5A650: Sk8::Physics::PhysOutConditioner_Camera::~PhysOutConditioner_Camera (compiler-generated)
// 0x82D5ADD8: Sk8::Physics::PhysOutConditioner_Stats::~PhysOutConditioner_Stats (compiler-generated)
// 0x82D5AE70: Sk8::Physics::PhysOutConditioner_Intents::~PhysOutConditioner_Intents (compiler-generated)
// 0x82D5AF00: Sk8::Physics::PhysOutModule_StatsKeeper::~PhysOutModule_StatsKeeper (compiler-generated)
// 0x82D5B330: Sk8::Physics::PhysOut_Scoring::~PhysOut_Scoring (compiler-generated)
// 0x82D5B3A0: Sk8::Physics::PhysOut_Scoring2::~PhysOut_Scoring2 (compiler-generated)
// 0x82D5CFC0: Sk8::Physics::PhysOutConditioner_Audio::~PhysOutConditioner_Audio (compiler-generated)
// 0x82D5ECF0: Sk8::Physics::PhysOutConditioner_GameCam::~PhysOutConditioner_GameCam (compiler-generated)
// 0x82D60E28: Sk8::Physics::PhysOutConditioner_Grinds::~PhysOutConditioner_Grinds (compiler-generated)
// 0x82D61CA8: Sk8::Physics::PhysOutModule_Hud::~PhysOutModule_Hud (compiler-generated)
// 0x82D65220: Sk8::Physics::PhysOutConditioner_Physics::~PhysOutConditioner_Physics (compiler-generated)
// 0x82D65E18: Sk8::Physics::AnimOutTrickData::AnimOutTrickData(const Sk8::Physics::AnimOutTrickData &) (compiler-generated)
