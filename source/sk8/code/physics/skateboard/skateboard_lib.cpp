// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The skateboard library's bulk-build unit (skateboard_lib.obj): the skateboard sources compiled as one
/// translation unit, and the compiler-generated functions the PDB attributes to it.

// The original is sk8\code\physics\skateboard\skateboard_lib.cpp (PDB). The include order is the one the binary
// shows (.rdata order of the sources' __FILE__ strings, function addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/physics/skateboard/physicsskateboard.cpp"
#include "sk8/code/physics/skateboard/toolkit.cpp"
#include "sk8/code/physics/skateboard/mutators.cpp"
#include "sk8/code/physics/skateboard/physicsskateboardbody.cpp"
#include "sk8/code/physics/skateboard/speedwobble.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82D6F250: rw::physics::JointFrames::operator=(const rw::physics::JointFrames &) (compiler-generated)
// 0x82D6F2A0: rw::physics::JointLimits::operator=(const rw::physics::JointLimits &) (compiler-generated)
// 0x82D715B8: Sk8::Physics::Skateboard::SkateboardForce::SkateboardForce(const Sk8::Physics::Skateboard::SkateboardForce &) (compiler-generated)
// 0x82D72200: Sk8::Physics::SkateboardJumpInfo::SkateboardJumpInfo(const Sk8::Physics::SkateboardJumpInfo &) (compiler-generated)
// 0x82D72228: Sk8::Physics::Skateboard::SkateboardForce::operator=(const Sk8::Physics::Skateboard::SkateboardForce &) (compiler-generated)
// 0x82D723D0: Sk8::Physics::Skateboard::SkateboardManualEffect::SkateboardManualEffect(const Sk8::Physics::Skateboard::SkateboardManualEffect &) (compiler-generated)
// 0x82D74198: Sk8::Physics::Skateboard::AppliedSkateboardForce::AppliedSkateboardForce(const Sk8::Physics::Skateboard::AppliedSkateboardForce &) (compiler-generated)
// 0x82D74240: Sk8::ValueSyncTokenArray<rw::math::vpu::Vector3>::~ValueSyncTokenArray (compiler-generated)
// 0x82D74440: Sk8::Physics::Skateboard::AppliedSkateboardForce::operator=(const Sk8::Physics::Skateboard::AppliedSkateboardForce &) (compiler-generated)
// 0x82D74478: eastl::fixed_vector_allocator<48,19,16,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<48,19,16,0,1,eastl::allocator> &) (compiler-generated)
// 0x82D7B218: Sk8::Physics::Skateboard::SkateboardManualEffect::SkateboardManualEffect (compiler-generated)
// 0x82D88918: eastl::fixed_vector<Sk8::Physics::Skateboard::AppliedSkateboardForce,19,1,eastl::allocator>::~fixed_vector (compiler-generated)
