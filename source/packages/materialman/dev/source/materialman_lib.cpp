// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Bulk build of materialman_lib.obj: compiles the materialman sources (material keys, the material
/// manager and the attribute material resolver) as one translation unit. Below: the
/// compiler-generated functions the PDB attributes to it.

// The original is packages\materialman\dev\source\materialman_lib.cpp (PDB). The include order is
// the one the binary shows (.rdata order of the sources' __FILE__ strings, dynamic initializer
// order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/materialman/dev/source/attribmaterialresolver.cpp"
#include "packages/materialman/dev/source/materialkey.cpp"
#include "packages/materialman/dev/source/materialman.cpp"

// The functions below were emitted by the compiler (PDB: compiler generated, no source line): the
// implicit constructor of IMaterialResolver, the implicit virtual destructor of
// cAttribMaterialResolver, the implicit copy constructors of cMaterialKey and cMaterialScopeHash, and
// the implicit members of the scope hash tables (xcore::xfixed_hash_map over eastl::fixed_hash_map,
// keyed by cMaterialScopeHash for the material scopes and by Util::PooledString for the effect scopes).
// 0x8392DBA0: IMaterialResolver::IMaterialResolver (compiler-generated)
// 0x8392DBB0: cAttribMaterialResolver::~cAttribMaterialResolver (compiler-generated)
// 0x8392DDD8: cMaterialKey::cMaterialKey(const cMaterialKey &) (compiler-generated)
// 0x8392E0B8: eastl::pair<cMaterialScopeHash const ,cMaterialScope *>::~pair (compiler-generated)
// 0x8392E348: cMaterialScopeHash::cMaterialScopeHash(const cMaterialScopeHash &) (compiler-generated)
// 0x8392E768: eastl::pair<cMaterialScopeHash const ,cMaterialScope *>::pair(const eastl::pair<cMaterialScopeHash const ,cMaterialScope *> &) (compiler-generated)
// 0x8392E7A0: eastl::hash_node<eastl::pair<cMaterialScopeHash const ,cMaterialScope *>,0>::~hash_node (compiler-generated)
// 0x8392F3C0: eastl::pair<Util::PooledString const ,cEffectScope *>::~pair (compiler-generated)
// 0x8392F910: eastl::hash_node<eastl::pair<Util::PooledString const ,cEffectScope *>,0>::~hash_node (compiler-generated)
// 0x83930360: eastl::pair<Util::PooledString const ,cEffectScope *>::pair(const eastl::pair<Util::PooledString const ,cEffectScope *> &) (compiler-generated)
// 0x83930AF8: eastl::hash_map<cMaterialScopeHash,cMaterialScope *,tMaterialScopeHash_hash,eastl::equal_to<cMaterialScopeHash>,eastl::fixed_hashtable_allocator<514,48,512,8,0,0,xcore::eastl_allocator<40,0> >,0>::~hash_map (compiler-generated)
// 0x839311E8: eastl::fixed_hash_map<cMaterialScopeHash,cMaterialScope *,512,513,0,tMaterialScopeHash_hash,eastl::equal_to<cMaterialScopeHash>,0,xcore::eastl_allocator<40,0> >::~fixed_hash_map (compiler-generated)
// 0x83931658: xcore::xfixed_hash_map<cMaterialScopeHash,cMaterialScope *,40,0,512,513,0,tMaterialScopeHash_hash,eastl::equal_to<cMaterialScopeHash>,0>::xfixed_hash_map (compiler-generated)
// 0x83931690: xcore::xfixed_hash_map<cMaterialScopeHash,cMaterialScope *,40,0,512,513,0,tMaterialScopeHash_hash,eastl::equal_to<cMaterialScopeHash>,0>::~xfixed_hash_map (compiler-generated)
// 0x83931698: eastl::hash_map<Util::PooledString,cEffectScope *,eastl::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,eastl::fixed_hashtable_allocator<158,12,156,4,0,0,xcore::eastl_allocator<40,0> >,0>::~hash_map (compiler-generated)
// 0x839317C0: eastl::fixed_hash_map<Util::PooledString,cEffectScope *,156,157,0,eastl::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0,xcore::eastl_allocator<40,0> >::~fixed_hash_map (compiler-generated)
// 0x83931AF0: xcore::xfixed_hash_map<Util::PooledString,cEffectScope *,40,0,156,157,0,eastl::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0>::xfixed_hash_map (compiler-generated)
// 0x83931B28: xcore::xfixed_hash_map<Util::PooledString,cEffectScope *,40,0,156,157,0,eastl::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0>::~xfixed_hash_map (compiler-generated)
// The unit's other compiler output: the scalar and vector deleting destructors of IMaterialResolver,
// cAttribMaterialResolver, cMaterialScope, cInstanceScope, cEffectScope, cMaterialManager and two
// hash_node instances, and the atexit destructors of cAttribMaterialResolver::Get's static resolver,
// cMaterialKey::mNullKey and cMaterialSystemScope::sScopes.
