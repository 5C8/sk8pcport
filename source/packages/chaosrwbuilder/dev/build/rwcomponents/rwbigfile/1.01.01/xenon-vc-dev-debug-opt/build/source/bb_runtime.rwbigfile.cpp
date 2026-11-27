// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The rwbigfile bulk-build unit (BB_runtime.rwbigfile.cpp): compiles rwbigfile.cpp and
/// rwbighandler.cpp as one translation unit. Below: the compiler-generated functions the PDB
/// attributes to it.

// The original is
// packages\chaosrwbuilder\dev\build\rwcomponents\rwbigfile\1.01.01\xenon-vc-dev-debug-opt\build\source\bb_runtime.rwbigfile.cpp
// (PDB). The include order is the one the binary shows (function addresses and dynamic initializer
// order; Rewrite\bulkunits.tsv).
#include "packages/rwbigfile/1.01.01/source/rwbigfile.cpp"
#include "packages/rwbigfile/1.01.01/source/rwbighandler.cpp"

// The functions below were emitted by the compiler from the class declaration (PDB: compiler
// generated, no source line), so they have no source and RefpackBuf does not declare them: the
// constructor stores the RefpackBuf vftable, the destructor the IBufCodec one.
// 0x833D3528: rw::core::codec::RefpackBuf::RefpackBuf (compiler-generated)
// 0x833D3538: rw::core::codec::RefpackBuf::~RefpackBuf (compiler-generated)
// The unit's other compiler output: the vector deleting destructors of IBufCodec (0x833D3168) and
// BigHandler (0x833D3F90) and the scalar deleting destructor of RefpackBuf (0x833D3548).
