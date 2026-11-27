// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The receffects package's bulk-build unit (receffects_lib.obj): compiles the package's .cpp files
/// as one translation unit. Below: the compiler-generated functions the PDB attributes to the unit.

// The original is packages\receffects\dev\source\receffects_lib.cpp (PDB). The include order is the
// one the binary shows (function addresses and dynamic initializer order; Rewrite\bulkunits.tsv).
#include "packages/receffects/dev/source/stateshadow.cpp"
#include "packages/receffects/dev/source/shaderman.cpp"
#include "packages/receffects/dev/source/statedefinitions.cpp"
#include "packages/receffects/dev/source/stateman.cpp"
#include "packages/receffects/dev/source/effectman.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x83959ED8: cDepthStencilStateHandle::~cDepthStencilStateHandle (compiler-generated)
// 0x83959F20: cBlendStateHandle::~cBlendStateHandle (compiler-generated)
// 0x83959F68: cRasterizerStateHandle::~cRasterizerStateHandle (compiler-generated)
// 0x83959FB0: cSamplerStateHandle::~cSamplerStateHandle (compiler-generated)
// 0x8395A4E0: renderengine::VertexProgramStateFactory::Parameters::~Parameters (compiler-generated)
// 0x8395A4F0: Materials::tBinaryShaderDefinition::tBinaryShaderDefinition (compiler-generated)
// 0x8395E1A0: eastl::fixed_vector<cEffectHandle::Pass *,4,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x8395E1C8: eastl::map<unsigned int,cEffectHandle::Technique *,eastl::less<unsigned int>,eastl::allocator>::~map (compiler-generated)
// 0x8395E260: cEffectHandle::Technique::~Technique (compiler-generated)
