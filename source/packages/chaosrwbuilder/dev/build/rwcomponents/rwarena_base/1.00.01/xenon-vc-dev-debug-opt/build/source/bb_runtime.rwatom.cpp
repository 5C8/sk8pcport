// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BB_runtime.rwatom: the atom table sources of rwarena_base (static and dynamic atom tables, the
/// local-table fixup and unfix/refix callbacks) compiled as one translation unit.

// The original is
// packages\chaosrwbuilder\dev\build\rwcomponents\rwarena_base\1.00.01\xenon-vc-dev-debug-opt\build\source\bb_runtime.rwatom.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/rwarena_base/1.00.01/source/atom/dynamicatomtable.cpp"
#include "packages/rwarena_base/1.00.01/source/atom/fixuptolocaltable.cpp"
#include "packages/rwarena_base/1.00.01/source/atom/globalatomtable.cpp"
#include "packages/rwarena_base/1.00.01/source/atom/staticatomtable.cpp"
#include "packages/rwarena_base/1.00.01/source/atom/unfixrefixtolocaltable.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// FixupAtomIDToLocalTable and UnfixRefixAtomIDToLocalTable are defined in rwarena_base's
// source/atom/fixuptolocaltable.h and unfixrefixtolocaltable.h. Each destructor only restores the
// base class vtable.
// 0x833EB558: rw::core::atom::FixupAtomIDToLocalTable::~FixupAtomIDToLocalTable (compiler-generated)
// 0x833EB898: rw::core::atom::UnfixRefixAtomIDToLocalTable::~UnfixRefixAtomIDToLocalTable (compiler-generated)
