// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The renderengine image operation adapter's bulk-build unit
/// (BB_runtime.renderengine_imageopadapter.obj): compiles rwgtextureformatinfo.cpp and
/// rwgimageoptexturehelper.cpp as one translation unit. Below: the compiler output the PDB
/// attributes to it.

// The original is
// packages\chaosrwbuilder\dev\build\rwcomponents\renderengine_base\1.01.04\xenon-vc-dev-debug-opt\build\source\bb_runtime.renderengine_imageopadapter.cpp
// (PDB). The include order is the one the binary shows: alphabetical, as the .rdata order of the
// sources' __FILE__ strings says (bulk4; Rewrite\bulkunits.tsv).
#include "packages/renderengine_base/1.01.04/source/imageopadapter/rwgimageoptexturehelper.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/imageopadapter/target/xbox2/rwgtextureformatinfo.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/renderengine_base/1.01.04/source/imageopadapter/target/pc/rwgtextureformatinfo.cpp"
#else
#error "renderengine_imageopadapter: no device target for this platform"
#endif

// Emitted by the compiler from the class declaration (PDB: compiler generated, no source line), so it
// has no source and the class does not declare it.
// 0x8340BC10: rw::graphics::imageoperate::ISupportedFormats::ISupportedFormats (compiler-generated)
