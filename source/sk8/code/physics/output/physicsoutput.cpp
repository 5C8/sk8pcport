// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysicsOutput and PhysOutConditioners: create, update, reset and delete the physics output modules (shared by all
/// skaters) and the output conditioners of one skater's PhysOut, each set as a list macro over its members.

#include "physicsoutput.h"

#include "physics/output/conditioners/animconditioner.h"
#include "physics/output/conditioners/audioconditioner.h"
#include "physics/output/conditioners/camconditioner.h"
#include "physics/output/conditioners/grindconditioner.h"
#include "physics/output/conditioners/intentsconditioner.h"
#include "physics/output/conditioners/missionconditioner.h"
#include "physics/output/conditioners/pathrecordingconditioner.h"
#include "physics/output/conditioners/physicsconditioner.h"
#include "physics/output/conditioners/physoutcamconditioner.h"
#include "physics/output/conditioners/scoringconditioner.h"
#include "physics/output/conditioners/statsconditioner.h"
#include "physics/output/data/physout.h"
#include "physics/output/modules/audio.h"
#include "physics/output/modules/camera.h"
#include "physics/output/modules/hud.h"
#include "physics/output/modules/juicephys.h"
#include "physics/output/modules/mayainput.h"
#include "physics/output/modules/missionsystem.h"
#include "physics/output/modules/pathrecordingsystem.h"
#include "physics/output/modules/statskeeper.h"

/// The output modules in member order: X(name) is PhysOutModule_##name, held in mPhysOutModule_##name.
#define PHYSICS_OUTPUT_MODULES(X) X(StatsKeeper) X(MissionSystem) X(Audio) X(Hud) X(Camera) X(MayaInput) X(PathRecording) X(Juice)

/// The output conditioners in member order: X(name) is PhysOutConditioner_##name, held in mPhysOutConditioner_##name.
#define PHYSOUT_CONDITIONERS(X) \
    X(Intents) X(Grinds) X(MissionSystem) X(Audio) X(Camera) X(Physics) X(Animation) X(Scoring) X(Stats) X(PathRecording) X(GameCam)

// The allocation names are the literal text "PhysOutModule_ ## A" / "PhysOutConditioner_ ## A" in the binary: the
// original macros pasted inside a string literal, where ## does nothing; kept.
#define PHYSICS_OUTPUT_NEW_MODULE(A) mPhysOutModule_##A = new (kMemCategory_Physics, "PhysOutModule_ ## A", EA::Allocator::MEM_PERM) PhysOutModule_##A;
#define PHYSICS_OUTPUT_DELETE_MODULE(A) delete mPhysOutModule_##A; mPhysOutModule_##A = NULL;
#define PHYSICS_OUTPUT_UPDATE_MODULE(A) mPhysOutModule_##A->Update(updateMask);
#define PHYSOUT_NEW_CONDITIONER(A) mPhysOutConditioner_##A = new (kMemCategory_Physics, "PhysOutConditioner_ ## A", EA::Allocator::MEM_PERM) PhysOutConditioner_##A(physOut);
#define PHYSOUT_DELETE_CONDITIONER(A) delete mPhysOutConditioner_##A; mPhysOutConditioner_##A = NULL;
#define PHYSOUT_UPDATE_CONDITIONER(A) mPhysOutConditioner_##A->Update(externalInput);
#define PHYSOUT_RESET_CONDITIONER(A) mPhysOutConditioner_##A->Reset();

namespace Sk8 {
namespace Physics {

/**
  \brief Creates the output modules.
*/
// 0x82D62A00
#line 46
PhysicsOutput::PhysicsOutput()
{
    // One statement per entry of the list (PHYSICS_OUTPUT_NEW_MODULE).

    PHYSICS_OUTPUT_MODULES(PHYSICS_OUTPUT_NEW_MODULE)

}

/**
  \brief Deletes the output modules.
*/
// 0x82D56EA8
#line 56
PhysicsOutput::~PhysicsOutput()
{
    // One statement per entry of the list (PHYSICS_OUTPUT_DELETE_MODULE).

    PHYSICS_OUTPUT_MODULES(PHYSICS_OUTPUT_DELETE_MODULE)

}

/**
  \brief Updates every output module, in member order.
  \param updateMask  The simulation flags of the actors to update.
*/
// 0x82D57058
#line 67
void PhysicsOutput::UpdateAll(Sk8::SimulationFlags updateMask)
{
    // One statement per entry of the list (PHYSICS_OUTPUT_UPDATE_MODULE).

    PHYSICS_OUTPUT_MODULES(PHYSICS_OUTPUT_UPDATE_MODULE)

}

/**
  \brief Creates the output conditioners of one skater's physics output.
  \param physOut  The physics output they write.
*/
// 0x82D6D0F8
#line 85
PhysOutConditioners::PhysOutConditioners(PhysOut *physOut)
{
    // One statement per entry of the list (PHYSOUT_NEW_CONDITIONER).

    PHYSOUT_CONDITIONERS(PHYSOUT_NEW_CONDITIONER)

}

/**
  \brief Deletes the output conditioners.
*/
// 0x82D57188
#line 96
PhysOutConditioners::~PhysOutConditioners()
{
    // One statement per entry of the list (PHYSOUT_DELETE_CONDITIONER).

    PHYSOUT_CONDITIONERS(PHYSOUT_DELETE_CONDITIONER)

}

/**
  \brief Updates every output conditioner, in member order.
  \param externalInput  The conditioners' external input.
*/
// 0x82D573B8
#line 107
void PhysOutConditioners::UpdateAll(const PhysOutConditionerExternalInput &externalInput)
{
    // One statement per entry of the list (PHYSOUT_UPDATE_CONDITIONER).

    PHYSOUT_CONDITIONERS(PHYSOUT_UPDATE_CONDITIONER)

}

/**
  \brief Resets every output conditioner, in member order.
*/
// 0x82D57540
#line 117
void PhysOutConditioners::ResetAll()
{
    // One statement per entry of the list (PHYSOUT_RESET_CONDITIONER).

    PHYSOUT_CONDITIONERS(PHYSOUT_RESET_CONDITIONER)

}

} // namespace Physics
} // namespace Sk8
