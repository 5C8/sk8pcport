// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The physics systems library's bulk-build unit (systems_lib.obj): constants the PDB gives no
/// source line, and the compiler-generated functions it attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module systems_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in systems_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/physics/systems/physicstrajectoryselector.cpp"
#include "sk8/code/physics/systems/surfacephysics.cpp"
#include "sk8/code/physics/systems/grindbalance.cpp"
#include "sk8/code/physics/systems/grindengagement.cpp"
#include "sk8/code/physics/systems/grindinvestigator.cpp"
#include "sk8/code/physics/systems/grindmaterials.cpp"
#include "sk8/code/physics/systems/grindcontrols.cpp"
#include "sk8/code/physics/systems/grindmanager.cpp"
#include "sk8/code/physics/systems/statechanger.cpp"
#include "sk8/code/physics/systems/physicsreckoning.cpp"
#include "sk8/code/physics/systems/physicspumping.cpp"
#include "sk8/code/physics/systems/physicswipeout.cpp"
#include "sk8/code/physics/systems/grindairadjust.cpp"
#include "sk8/code/physics/systems/headtracking.cpp"
#include "sk8/code/physics/systems/physicsdebug.cpp"   // no code in the final build
#include "sk8/code/physics/systems/grindexits.cpp"

// The definitions the PDB gives this unit without a source line are in their sources: PumpingMinRadius and
// PumpingMaxRadius to sk8/code/physics/systems/physicspumping.cpp; kBoardSlideAngle, kTipSlideAngle,
// k50_50Angle and k5_0Angle to sk8/code/physics/systems/grindairadjust.cpp.

// Constants the PDB puts in this unit with no source line. Unreferenced: no code in the binary
// reads their .rdata copies (values checked).

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82DD0490: Sk8::Physics::GrindAirAdjustOut::GrindAirAdjustOut (compiler-generated)
// 0x82DD0498: Sk8::Physics::GrindAirAdjustOut::GrindAirAdjustOut(const Sk8::Physics::GrindAirAdjustOut &) (compiler-generated)
// 0x82DD1D68: Sk8::Physics::TrajectoryLaunchInfo::operator=(const Sk8::Physics::TrajectoryLaunchInfo &) (compiler-generated)
// 0x82DD21B8: Sk8::Physics::TrajectorySelector::TrajectoryData::operator=(const Sk8::Physics::TrajectorySelector::TrajectoryData &) (compiler-generated)
// 0x82DD27E8: Sk8::Physics::TrajectorySelector::GrindTrajectoryResults::operator=(const Sk8::Physics::TrajectorySelector::GrindTrajectoryResults &) (compiler-generated)
// 0x82DD30E8: Sk8::Physics::GrindGeometry::operator=(const Sk8::Physics::GrindGeometry &) (compiler-generated)
// 0x82DDD4F8: Sk8::Physics::GrindInvestigation::GrindInvestigation(const Sk8::Physics::GrindInvestigation &) (compiler-generated)
// 0x82DDD708: Sk8::Physics::GrindInvestigation::operator=(const Sk8::Physics::GrindInvestigation &) (compiler-generated)
// 0x82DDD918: Sk8::Physics::GrindCollTestResult::operator=(const Sk8::Physics::GrindCollTestResult &) (compiler-generated)
// 0x82DE8D88: Sk8::Physics::GrindCollTestResultPair::operator=(const Sk8::Physics::GrindCollTestResultPair &) (compiler-generated)
