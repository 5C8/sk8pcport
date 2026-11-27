// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The rwcodec package's bulk-build unit (BB_runtime.rwcodec.cpp): compiles the package's .cpp
/// files as one translation unit. Below: the compiler output the PDB attributes to it.

// The original is
// packages\chaosrwbuilder\dev\build\rwcomponents\rwcodec\dev\xenon-vc-dev-debug-opt\build\source\bb_runtime.rwcodec.cpp
// (PDB). The include order is the one the binary shows (function addresses and dynamic initializer
// order; Rewrite\bulkunits.tsv).
#include "packages/rwcodec/dev/source/rwcodec.cpp"
#include "packages/rwcodec/dev/source/rwrefpackdeflate.cpp"
#include "packages/rwcodec/dev/source/rwrefpackinflate.cpp"
#include "packages/rwcodec/dev/source/rwrefpackinflatebuf.cpp"
#include "packages/rwcodec/dev/source/zlibdeflate.cpp"
#include "packages/rwcodec/dev/source/zlibinflate.cpp"

// The unit's compiler output: the scalar/vector deleting destructors of rw::core::codec::ICodec
// (0x833F8870), RefpackDeflate (0x833F9510), RefpackInflate (0x833F9560), ZlibDeflate (0x833F9650)
// and ZlibInflate (0x833F96A0).
