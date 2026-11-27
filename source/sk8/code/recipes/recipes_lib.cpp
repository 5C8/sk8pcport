// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The recipes library's bulk-build unit (recipes_lib.obj): the list of the compiler-generated functions the PDB attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module recipes_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in recipes_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/recipes/recipehelperfunctions.cpp"
#include "sk8/code/recipes/schemareader.cpp"
#include "sk8/code/recipes/schemamanager.cpp"
#include "sk8/code/recipes/characterschema.cpp"
#include "sk8/code/recipes/characterrecipeloader.cpp"
#include "sk8/code/recipes/marqueeskaterloader.cpp"
#include "sk8/code/recipes/caccharacterrecipeloader.cpp"
#include "sk8/code/recipes/serializedrecipeloader.cpp"
#include "sk8/code/recipes/cacpartsrecipeloader.cpp"

#include "recipes/schemamanager.h"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82EB6910: Schema::tShaderParam::tShaderParam (compiler-generated)
// 0x82EB9A48: eastl::fixed_vector_allocator<4,14,4,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<4,14,4,0,1,eastl::allocator> &) (compiler-generated)
// 0x82EBD010: pegasus::tInstance::tInstance (compiler-generated)
// 0x82EBD018: Schema::tInstanceCloneResources::tInstanceCloneResources (compiler-generated)
// 0x82EBD190: eastl::list<SchemaManager::Request *,eastl::allocator>::~list (compiler-generated)
// 0x82EBFDA8: xcore::xvector<Schema::CharacterSchema *,38,0>::xvector (compiler-generated)
// 0x82EC00E0: eastl::pair<Util::PooledString,assman::cAssetID>::~pair (compiler-generated)
// 0x82EC0E40: eastl::fixed_vector<Schema::CharacterRecipeLoader *,14,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82EC1858: eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator>::~map (compiler-generated)
// 0x82EC2AA0: eastl::rbtree_node<eastl::pair<Util::PooledString const ,eastl::pair<assman::cAssetID,assman::cAssetID> > >::~rbtree_node (compiler-generated)
// 0x82EC2DE8: eastl::hash_map<assman::cAssetID,eastl::pair<renderengine::Texture *,rw::Resource>,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,xcore::eastl_allocator<38,0>,0>::~hash_map (compiler-generated)
// 0x82EC6730: xcore::xhash_map<assman::cAssetID,eastl::pair<renderengine::Texture *,rw::Resource>,38,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0>::xhash_map (compiler-generated)
// 0x82EC9DF0: Sk8::BE::CACMorphParams::MorphScreenData::~MorphScreenData (compiler-generated)
// 0x82ECC798: eastl::hash_node<eastl::pair<enum Sk8::FE::eCaCState const ,Sk8::BE::CACMorphParams::MorphScreenData>,0>::~hash_node (compiler-generated)
// 0x82ECC8F8: SchemaManager::cArenaForSchemaLoader::~cArenaForSchemaLoader (compiler-generated)
// 0x82ECC920: SchemaManager::tUserData::~tUserData (compiler-generated)
// 0x82ECCB28: xcore::xmap<Util::PooledString,Schema::tComponent *,38,0,eastl::less<Util::PooledString> >::xmap (compiler-generated)
// 0x82ECD258: Schema::MarqueeSkaterLoader::~MarqueeSkaterLoader (compiler-generated)
// 0x82ECD3B8: Schema::SerializedRecipeLoader::~SerializedRecipeLoader (compiler-generated)
// 0x82ECD690: Schema::CACPartsRecipeLoader::~CACPartsRecipeLoader (compiler-generated)
// 0x82ECE4C8: SchemaManager::tUserData::tUserData (compiler-generated)
// 0x82ED0120: xcore::xfixed_hash_map<Util::PooledString,Schema::tShaderParam,38,0,4,2,1,xcore::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0>::xfixed_hash_map (compiler-generated)
// 0x82ED0528: Schema::tMaterial::tMaterial (compiler-generated)
// 0x82ED0570: Schema::tMaterial::operator=(const Schema::tMaterial &) (compiler-generated)
// 0x82ED1868: eastl::fixed_hash_map<enum Sk8::FE::eCaCState,Sk8::BE::CACMorphParams::MorphScreenData,5,6,0,Sk8::BE::CACMorphParams::MorphScreenData_hash,eastl::equal_to<enum Sk8::FE::eCaCState>,0,xcore::eastl_allocator<9,1> >::~fixed_hash_map (compiler-generated)
// 0x82ED28F0: Schema::CACCharacterRecipeLoader::~CACCharacterRecipeLoader (compiler-generated)
// 0x82ED2DF0: SchemaReader::~SchemaReader (compiler-generated)
// 0x82ED2EB0: Schema::tMaterialInstance::tMaterialInstance (compiler-generated)
// 0x82ED3210: Schema::tMaterialInstance::operator=(const Schema::tMaterialInstance &) (compiler-generated)
// 0x82ED35B0: Schema::tLod::tLod (compiler-generated)
// 0x82ED44E8: Schema::tLod::operator=(const Schema::tLod &) (compiler-generated)
// 0x82ED4C68: Schema::tModel::tModel (compiler-generated)
// 0x82ED4E78: Schema::tModel::operator=(const Schema::tModel &) (compiler-generated)
// 0x82ED55C0: Schema::tComponent::~tComponent (compiler-generated)
// 0x82ED56C8: Schema::tComponent::tComponent (compiler-generated)
