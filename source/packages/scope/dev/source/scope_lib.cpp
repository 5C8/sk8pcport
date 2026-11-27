// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The scope package's bulk-build unit (scope_lib.obj): compiles scope.cpp. Below: the
/// compiler-generated functions the PDB attributes to the unit.

// The original is packages\scope\dev\source\scope_lib.cpp (PDB). The include order is the one the
// binary shows (function addresses and dynamic initializer order; Rewrite\bulkunits.tsv).
#include "packages/scope/dev/source/scope.cpp"

// The functions below were emitted by the compiler (PDB: compiler generated, no source line): the
// implicit members of the xcore::xhash_map from Util::PooledString to unsigned int that maps names to
// indices (cParamBlock::mParamNameMap, cScope::mParamBlockNameMap; the hash node destructor releases
// the node's pooled string).
// 0x83776268: eastl::hash_node<eastl::pair<Util::PooledString const ,unsigned int>,0>::~hash_node (compiler-generated)
// 0x83776EB0: eastl::hash_map<Util::PooledString,unsigned int,eastl::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,xcore::eastl_allocator<40,0>,0>::~hash_map (compiler-generated)
// 0x83776F50: xcore::xhash_map<Util::PooledString,unsigned int,40,0,eastl::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0>::xhash_map (compiler-generated)
// 0x83776F90: xcore::xhash_map<Util::PooledString,unsigned int,40,0,eastl::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0>::~xhash_map (compiler-generated)
// The unit's other compiler output: the scalar deleting destructors of Scope::cParam,
// Scope::cParamBlock and the hash node, and the atexit destructor of Scope::gParamTypesStringTable.
