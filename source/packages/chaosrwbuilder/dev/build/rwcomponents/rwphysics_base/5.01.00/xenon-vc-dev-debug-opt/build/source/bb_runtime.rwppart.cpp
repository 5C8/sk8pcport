// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BB_runtime.rwppart: the part sources of rwphysics_base (contact generator, driven and jointed
/// pairs, joint helper, inertia utilities, material, part, part definition and part initialization)
/// compiled as one translation unit.

// The original is
// packages\chaosrwbuilder\dev\build\rwcomponents\rwphysics_base\5.01.00\xenon-vc-dev-debug-opt\build\source\bb_runtime.rwppart.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, function addresses; Rewrite\bulkunits.tsv): alphabetical, as the other BB_runtime units.
// rwpmaterial.cpp left nothing in the binary; it is placed alphabetically.
#include "packages/rwphysics_base/5.01.00/source/physics/part/rwpcontactgenerator.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/part/rwpdrivenpair.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/part/rwpinertiautils.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/part/rwpjointedpair.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/part/rwpjointhelper.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/part/rwpmaterial.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/part/rwppart.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/part/rwppartdefinition.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/part/rwppartinitialize.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x8343A580: rw::physics::DriveFrames::operator=(const rw::physics::DriveFrames &) (compiler-generated)
// 0x8343BB20: rw::physics::Inertia::operator=(const rw::physics::Inertia &) (compiler-generated)
