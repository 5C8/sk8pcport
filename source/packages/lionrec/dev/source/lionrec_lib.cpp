// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionREC_lib: the Lion particle renderer sources (allocator, buffers, builder, manager, material,
/// render, vertex formats) compiled as one translation unit.

// The original is packages\lionrec\dev\source\lionrec_lib.cpp (PDB). The include order is the one
// the binary shows (.rdata order of the sources' __FILE__ strings, dynamic initializer order,
// function addresses; Rewrite\bulkunits.tsv).
#include "packages/lionrec/dev/source/lionrecallocator.cpp"
#include "packages/lionrec/dev/source/lionrecbuffers.cpp"
#include "packages/lionrec/dev/source/lionrecbuilder.cpp"
#include "packages/lionrec/dev/source/LionRECManager.cpp"
#include "packages/lionrec/dev/source/lionrecmaterial.cpp"
#include "packages/lionrec/dev/source/LionRECRender.cpp"
#include "packages/lionrec/dev/source/lionrecvertexformats.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x837AC758: tParticleRenderJobData::~tParticleRenderJobData (compiler-generated)
// 0x837AD468: iParticleRender::iParticleRender (compiler-generated)
// 0x837AD478: tParticleRenderJobData::tParticleRenderJobData (compiler-generated)
// 0x837AEDF8: LionRECBuilder::LionRECBuilder (compiler-generated)
// 0x837B15F8: CParticleBuildJob::CParticleBuildJob (compiler-generated)
