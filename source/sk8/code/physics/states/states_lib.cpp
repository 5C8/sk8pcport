// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The skater physics states' bulk-build unit (states_lib.obj): the state sources compiled as one translation
/// unit, and the compiler-generated functions the PDB attributes to it.

// The original is sk8\code\physics\states\states_lib.cpp (PDB). The include order is the one the binary shows
// (dynamic initializer order, .rdata order of the sources' __FILE__ strings, function addresses;
// Rewrite\bulkunits.tsv).
#include "sk8/code/physics/states/iphysicsstate.cpp"
#include "sk8/code/physics/states/groundanimation.cpp"
#include "sk8/code/physics/states/physicsair.cpp"
#include "sk8/code/physics/states/knownair.cpp"
#include "sk8/code/physics/states/physicsground.cpp"
#include "sk8/code/physics/states/slideground.cpp"
#include "sk8/code/physics/states/sleeping.cpp"
#include "sk8/code/physics/states/wipeoutground.cpp"
#include "sk8/code/physics/states/grind_common.cpp"
#include "sk8/code/physics/states/grind_boardslide.cpp"
#include "sk8/code/physics/states/grind_5050.cpp"
#include "sk8/code/physics/states/grind_tipslide.cpp"
#include "sk8/code/physics/states/grind_5_o.cpp"
#include "sk8/code/physics/states/grind_backslash.cpp"
#include "sk8/code/physics/states/nonspecific.cpp"
#include "sk8/code/physics/states/followpath.cpp"
#include "sk8/code/physics/states/teleporting.cpp"
#include "sk8/code/physics/states/revertground.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82DBF638: Sk8::Physics::PhysState_GroundAnimation::~PhysState_GroundAnimation (compiler-generated)
// 0x82DBF848: Sk8::Physics::SkateboardJumpInfo::operator=(const Sk8::Physics::SkateboardJumpInfo &) (compiler-generated)
// 0x82DBFA40: Sk8::Physics::PhysState_PhysicsAir::~PhysState_PhysicsAir (compiler-generated)
// 0x82DC01F0: Sk8::Physics::PossibleGrindOrientations::operator=(const Sk8::Physics::PossibleGrindOrientations &) (compiler-generated)
// 0x82DC03F8: Sk8::Physics::PhysState_KnownAir::~PhysState_KnownAir (compiler-generated)
// 0x82DC04C0: Sk8::Physics::PossibleGrindOrientations::PossibleGrindOrientations (compiler-generated)
// 0x82DC04C8: Sk8::Physics::PossibleGrindOrientations::PossibleGrindOrientations(const Sk8::Physics::PossibleGrindOrientations &) (compiler-generated)
// 0x82DC1578: Sk8::Physics::PhysState_WipeoutGround::~PhysState_WipeoutGround (compiler-generated)
// 0x82DC2B90: Sk8::Physics::PhysState_Teleporting::~PhysState_Teleporting (compiler-generated)
// 0x82DC2F28: Sk8::Physics::PhysState_RevertGround::~PhysState_RevertGround (compiler-generated)
// 0x82DC3910: Sk8::Physics::GrindAirAdjustIn::operator=(const Sk8::Physics::GrindAirAdjustIn &) (compiler-generated)
// 0x82DC3AD0: Sk8::Physics::GrindAirAdjustIn::GrindAirAdjustIn (compiler-generated)
// 0x82DC3AD8: Sk8::Physics::GrindAirAdjustIn::GrindAirAdjustIn(const Sk8::Physics::GrindAirAdjustIn &) (compiler-generated)
// 0x82DC6330: Sk8::Physics::PhysState_PhysicsGround::~PhysState_PhysicsGround (compiler-generated)
// The unit's other compiler output: the scalar deleting destructors of the seven physics states
// above and the atexit destructors (0x8432BA20..0x8432CA20) of the 129 console variables the
// states' sources define (kPhysicsAirJumpFixMaxError ... kDebugDisplay, Sk8::Physics).
