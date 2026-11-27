// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The rwarena bulk-build unit (BB_runtime.rwarena.obj): compiles the arena sources of rwarena_base
/// as one translation unit. Below: the compiler-generated functions the PDB attributes to it.

// The original is
// packages\chaosrwbuilder\dev\build\rwcomponents\rwarena_base\1.00.01\xenon-vc-dev-debug-opt\build\source\bb_runtime.rwarena.cpp
// (PDB). The include order is the one the binary shows: alphabetical, as the .rdata order of the
// sources' __FILE__ strings says (bulk4; Rewrite\bulkunits.tsv).
#include "packages/rwarena_base/1.00.01/source/arena/rwarena.cpp"
#include "packages/rwarena_base/1.00.01/source/arena/rwarenabaseresources.cpp"
#include "packages/rwarena_base/1.00.01/source/arena/rwarenasections.cpp"
#include "packages/rwarena_base/1.00.01/source/arena/rwcoreinitialize.cpp"
#include "packages/rwarena_base/1.00.01/source/arena/rwdynamicarenasubreferencesdata.cpp"
#include "packages/rwarena_base/1.00.01/source/arena/rwtypereg.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// DefaultRuntimeAtomFixup and DefaultRuntimeUnfixRefixAtoms are defined in rwarena.cpp; FixupAtoms
// and UnfixRefixAtoms in rw/core/atom/fixupatoms.h and unfixrefixatoms.h.
// 0x833E05F0: rw::core::arena::DefaultRuntimeAtomFixup::~DefaultRuntimeAtomFixup (compiler-generated)
// 0x833E0600: rw::core::atom::FixupAtoms::FixupAtoms (compiler-generated)
// 0x833E0610: rw::core::arena::DefaultRuntimeUnfixRefixAtoms::~DefaultRuntimeUnfixRefixAtoms (compiler-generated)
// 0x833E0620: rw::core::atom::UnfixRefixAtoms::UnfixRefixAtoms (compiler-generated)
// 0x833E1AC0: rw::core::arena::DefaultRuntimeAtomFixup::DefaultRuntimeAtomFixup (compiler-generated)
// 0x833E1B18: rw::core::arena::DefaultRuntimeUnfixRefixAtoms::DefaultRuntimeUnfixRefixAtoms (compiler-generated)
