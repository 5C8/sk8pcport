// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The asset manager library's bulk-build unit (asset_lib.obj): compiles the assman package's .cpp
/// files as one translation unit. Below: the compiler-generated functions the PDB attributes to the
/// unit.

// The original is packages\assman\dev\source\asset_lib.cpp (PDB). The include order is the one the
// binary shows (function addresses and dynamic initializer order; Rewrite\bulkunits.tsv).
#include "packages/assman/dev/source/asset.cpp"
#include "packages/assman/dev/source/assetmanager.cpp"
#include "packages/assman/dev/source/assetloader.cpp"
#include "packages/assman/dev/source/assetutil.cpp"
#include "packages/assman/dev/source/assetregistry.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x831F8490: assman::RefpackJobInput::RefpackJobInput (compiler-generated)
// 0x831F8600: assman::cAssetLoader::cAssetRequest::~cAssetRequest (compiler-generated)
// 0x831F9110: eastl::array<assman::cAssetLoader::cAssetRequest,128>::~array (compiler-generated)
// 0x831F9168: assman::cAssetLoader::cAssetRequest::cAssetRequest (compiler-generated)
// 0x831F9EE0: assman::cAssetManager::cLoadedAssetInfo::cLoadedAssetInfo (compiler-generated)
// 0x831F9F10: assman::cAssetManager::cLoadedAssetInfo::~cLoadedAssetInfo (compiler-generated)
// 0x831F9F18: assman::cAssetManager::cLoadedAssetInfo::cLoadedAssetInfo(const assman::cAssetManager::cLoadedAssetInfo &) (compiler-generated)
// 0x831F9F60: eastl::pair<assman::cAssetID,assman::cAssetManager::cLoadedAssetInfo>::~pair (compiler-generated)
// 0x831FAA30: eastl::hash_node<eastl::pair<assman::cAssetID const ,assman::cAssetManager::cLoadedAssetInfo>,0>::~hash_node (compiler-generated)
// 0x831FAB70: eastl::hash_map<assman::cAssetID,assman::cAssetManager::cLoadedAsset,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::allocator,0>::~hash_map (compiler-generated)
