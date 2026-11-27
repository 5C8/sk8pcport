// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The physics skeleton library's bulk-build unit (skeleton_lib.obj): the skeleton sources compiled as one translation unit,
/// and the compiler-generated functions the PDB attributes to it.

// The original is sk8\code\physics\skeleton\skeleton_lib.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/physics/skeleton/physicsskeletoncollision.cpp"
#include "sk8/code/physics/skeleton/physicsskeletondata.cpp"
#include "sk8/code/physics/skeleton/physicsskeleton.cpp"
#include "sk8/code/physics/skeleton/physicsskeletonbody.cpp"
#include "sk8/code/physics/skeleton/physicsskeletondrives.cpp"
#include "sk8/code/physics/skeleton/physicsskeletonstate.cpp"
#include "sk8/code/physics/skeleton/physicsskeletonbonedata.cpp"
#include "sk8/code/physics/skeleton/physicsbonedrives.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82D8C700: Sk8::Physics::SkeletonState::~SkeletonState (compiler-generated)
// 0x82D8C708: Sk8::Physics::HeadTracking::~HeadTracking (compiler-generated)
// 0x82D8C928: rw::physics::JointFrames::JointFrames(const rw::physics::JointFrames &) (compiler-generated)
// 0x82D8D390: Sk8::ValueSyncTokenArray<float>::~ValueSyncTokenArray (compiler-generated)
// 0x82D8E028: Sk8::ValueSyncToken<rw::math::vpu::Quaternion>::~ValueSyncToken (compiler-generated)
// 0x82D8E1A8: Sk8::Physics::SpecificBodyParts::SpecificBodyParts (compiler-generated)
// 0x82DAA078: Anim::ContactAttr::ContactAttr(const Anim::ContactAttr &) (compiler-generated)
