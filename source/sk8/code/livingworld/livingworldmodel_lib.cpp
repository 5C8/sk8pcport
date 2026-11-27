// (c) Electronic Arts. All Rights Reserved.

/// \file
/// livingworldmodel_lib: the living world model sources (LWModel and its pedestrian, security
/// guard, vehicle and prop models) compiled as one translation unit (without the precompiled
/// header).

// The original is sk8\code\livingworld\livingworldmodel_lib.cpp (PDB). The include order is the one
// the binary shows (.rdata order of the sources' __FILE__ strings, dynamic initializer order,
// function addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/livingworld/model/lwmodel.cpp"
#include "sk8/code/livingworld/model/lwpedestrianmodel.cpp"
#include "sk8/code/livingworld/model/lwsecurityguardmodel.cpp"
#include "sk8/code/livingworld/model/lwvehiclemodel.cpp"
#include "sk8/code/livingworld/model/lwpropmodel.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82B56318: eastl::fixed_vector<rw::math::vpu::Vector3,4,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82B56820: eastl::pair<Util::PooledString const ,Schema::tShaderParam>::~pair (compiler-generated)
// 0x82B571E0: eastl::hash_node<eastl::pair<Util::PooledString const ,Schema::tShaderParam>,0>::~hash_node (compiler-generated)
// 0x82B57528: eastl::pair<Util::PooledString const ,Schema::tShaderParam>::pair(const eastl::pair<Util::PooledString const ,Schema::tShaderParam> &) (compiler-generated)
// 0x82B57E40: eastl::hash_map<Util::PooledString,Schema::tShaderParam,xcore::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,eastl::fixed_hashtable_allocator<3,32,4,8,0,1,xcore::eastl_allocator<38,0> >,0>::~hash_map (compiler-generated)
// 0x82B57FA8: eastl::fixed_hash_map<Util::PooledString,Schema::tShaderParam,4,2,1,xcore::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0,xcore::eastl_allocator<38,0> >::~fixed_hash_map (compiler-generated)
// 0x82B57FB0: xcore::xfixed_hash_map<Util::PooledString,Schema::tShaderParam,38,0,4,2,1,xcore::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0>::xfixed_hash_map(const xcore::xfixed_hash_map<Util::PooledString,Schema::tShaderParam,38,0,4,2,1,xcore::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0> &) (compiler-generated)
// 0x82B58178: xcore::xfixed_hash_map<Util::PooledString,Schema::tShaderParam,38,0,4,2,1,xcore::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0>::~xfixed_hash_map (compiler-generated)
// 0x82B58180: Schema::tMaterial::tMaterial(const Schema::tMaterial &) (compiler-generated)
// 0x82B58418: Schema::tMaterial::~tMaterial (compiler-generated)
// 0x82B58420: eastl::pair<assman::cAssetID const ,Schema::tMaterial>::pair(const eastl::pair<assman::cAssetID const ,Schema::tMaterial> &) (compiler-generated)
// 0x82B58480: eastl::pair<assman::cAssetID const ,Schema::tMaterial>::~pair (compiler-generated)
// 0x82B58548: eastl::rbtree_node<eastl::pair<assman::cAssetID const ,Schema::tMaterial> >::~rbtree_node (compiler-generated)
// 0x82B58980: eastl::map<assman::cAssetID,Schema::tMaterial,eastl::less<assman::cAssetID>,xcore::eastl_allocator<38,0> >::~map (compiler-generated)
// 0x82B58990: xcore::xmap<assman::cAssetID,Schema::tMaterial,38,0,eastl::less<assman::cAssetID> >::xmap(const xcore::xmap<assman::cAssetID,Schema::tMaterial,38,0,eastl::less<assman::cAssetID> > &) (compiler-generated)
// 0x82B589D0: xcore::xmap<assman::cAssetID,Schema::tMaterial,38,0,eastl::less<assman::cAssetID> >::~xmap (compiler-generated)
// 0x82B589E0: Schema::tMaterialInstance::tMaterialInstance(const Schema::tMaterialInstance &) (compiler-generated)
// 0x82B58A20: Schema::tMaterialInstance::~tMaterialInstance (compiler-generated)
// 0x82B58D08: xcore::xvector<Schema::tMaterialInstance,38,0>::xvector(const xcore::xvector<Schema::tMaterialInstance,38,0> &) (compiler-generated)
// 0x82B58D48: xcore::xvector<Schema::tMaterialInstance,38,0>::~xvector (compiler-generated)
// 0x82B58D50: Schema::tLod::tLod(const Schema::tLod &) (compiler-generated)
// 0x82B58DD8: Schema::tLod::~tLod (compiler-generated)
// 0x82B58DE8: eastl::pair<unsigned char const ,Schema::tLod>::~pair (compiler-generated)
// 0x82B58DF8: eastl::pair<unsigned char const ,Schema::tLod>::pair(const eastl::pair<unsigned char const ,Schema::tLod> &) (compiler-generated)
// 0x82B58E90: eastl::rbtree_node<eastl::pair<unsigned char const ,Schema::tLod> >::~rbtree_node (compiler-generated)
// 0x82B594A0: eastl::map<unsigned char,Schema::tLod,eastl::less<unsigned char>,xcore::eastl_allocator<38,0> >::~map (compiler-generated)
// 0x82B594F0: xcore::xmap<unsigned char,Schema::tLod,38,0,eastl::less<unsigned char> >::xmap(const xcore::xmap<unsigned char,Schema::tLod,38,0,eastl::less<unsigned char> > &) (compiler-generated)
// 0x82B59530: xcore::xmap<unsigned char,Schema::tLod,38,0,eastl::less<unsigned char> >::~xmap (compiler-generated)
// 0x82B59540: Schema::tModel::tModel(const Schema::tModel &) (compiler-generated)
// 0x82B59580: Schema::tModel::~tModel (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes and the
// atexit destructors of the console variables its sources define.
