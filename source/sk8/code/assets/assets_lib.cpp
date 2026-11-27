// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The assets library's bulk-build unit (assets_lib.obj): the compiler-generated functions the PDB
/// attributes to the unit (kStallBoxHeight, formerly here, is a const of assets/assetstreamsystem.h).

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module assets_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in assets_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/assets/assettocloader.cpp"
#include "sk8/code/assets/simassetloader.cpp"
#include "sk8/code/assets/simpresassetloader.cpp"
#include "sk8/code/assets/assetactivationmanager.cpp"
#include "sk8/code/assets/presassetloader.cpp"
#include "sk8/code/assets/processtexturemanager.cpp"
#include "sk8/code/assets/loosetexturemanager.cpp"
#include "sk8/code/assets/gameassetmanager.cpp"
#include "sk8/code/assets/assetstreamer.cpp"
#include "sk8/code/assets/assetstreamsystem.cpp"
#include "sk8/code/assets/assetstreammanager.cpp"
#include "sk8/code/assets/processarenaasset.cpp"
#include "sk8/code/assets/collectionrequest.cpp"
#include "sk8/code/assets/gameassets.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82880120: cSimAssetLoaderArenaRegRequestCallback::~cSimAssetLoaderArenaRegRequestCallback (compiler-generated)
// 0x82880158: cSimAssetLoaderArenaDRegRequestCallback::~cSimAssetLoaderArenaDRegRequestCallback (compiler-generated)
// 0x82880308: cLooseTextureManager::tRequestBase::~tRequestBase (compiler-generated)
// 0x82880318: cLooseTextureManager::tRequestLoadBase::~tRequestLoadBase (compiler-generated)
// 0x82880360: cLooseTextureManager::cRequestLoadCallback::~cRequestLoadCallback (compiler-generated)
// 0x82880378: cLooseTextureManager::cRequestProcessCallback::~cRequestProcessCallback (compiler-generated)
// 0x82880390: cLooseTextureManager::cRequestUnloadCallback::~cRequestUnloadCallback (compiler-generated)
// 0x82880438: cPresAssetLoaderArenaRegRequestCallback::~cPresAssetLoaderArenaRegRequestCallback (compiler-generated)
// 0x82880470: cPresAssetLoaderArenaDRegRequestCallback::~cPresAssetLoaderArenaDRegRequestCallback (compiler-generated)
// 0x828804F8: Sk8::Render::SimpleDraw::LineListIndexed::~LineListIndexed (compiler-generated)
// 0x82880518: cLooseTextureManager::tLoadTgaRequest::~tLoadTgaRequest (compiler-generated)
// 0x82880578: cLooseTextureManager::tUnloadTextureRequest::~tUnloadTextureRequest (compiler-generated)
// 0x82880A08: xcore::StopWatch::~StopWatch (compiler-generated)
// 0x82880F58: AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy>::operator=(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &) (compiler-generated)
// 0x828813E8: cPresDRegArenaRequestCallback::cPresDRegArenaRequestCallback (compiler-generated)
// 0x82881400: cPresDRegArenaRequestCallback::~cPresDRegArenaRequestCallback (compiler-generated)
// 0x82881418: cSimDRegArenaRequestCallback::cSimDRegArenaRequestCallback (compiler-generated)
// 0x82881430: cSimDRegArenaRequestCallback::~cSimDRegArenaRequestCallback (compiler-generated)
// 0x828815B0: eastl::pair<assman::cHashedID,assman::cAssetStream>::~pair (compiler-generated)
// 0x82881620: assman::cAssetStreamer::tDecompressRequest::tDecompressRequest (compiler-generated)
// 0x82881650: cAssetStreamSystem::tXMLCollection::tXMLCollection (compiler-generated)
// 0x82881710: tFocusLOD::tFocusLOD (compiler-generated)
// 0x82881718: tFocusLOD::operator=(const tFocusLOD &) (compiler-generated)
// 0x82881768: tStreamFocusInfo::tFocusEntries::tFocusEntries (compiler-generated)
// 0x82881790: tStreamFocusInfo::tFocusStatus::tFocusStatus (compiler-generated)
// 0x82881798: tStreamFocus::~tStreamFocus (compiler-generated)
// 0x82881A68: tStreamFocusInfo::tFocusStatus::tFocusStatus(const tStreamFocusInfo::tFocusStatus &) (compiler-generated)
// 0x82881AE0: tFocusLOD::tFocusLOD(const tFocusLOD &) (compiler-generated)
// 0x82881B30: Sk8::Render::Debug::WireBox::~WireBox (compiler-generated)
// 0x82884080: tOctreeInfo::tOctreeInfo (compiler-generated)
// 0x82885980: eastl::hash_node<eastl::pair<assman::cHashedID const ,assman::cAssetStream>,0>::~hash_node (compiler-generated)
// 0x82886CC0: tOctreeInfo::tOctreeInfo(const tOctreeInfo &) (compiler-generated)
// 0x82887F88: tOctreeInfo::operator=(const tOctreeInfo &) (compiler-generated)
// 0x828895C8: cSimPresAssetLoaderArenaRegRequestCallback::~cSimPresAssetLoaderArenaRegRequestCallback (compiler-generated)
// 0x82889688: cSimPresAssetLoaderArenaDRegRequestCallback::~cSimPresAssetLoaderArenaDRegRequestCallback (compiler-generated)
// 0x8288AC78: tStreamFocusInfo::tFocusEntries::operator=(const tStreamFocusInfo::tFocusEntries &) (compiler-generated)
// 0x8288AE50: tStreamFocusInfo::tStreamFocusInfo (compiler-generated)
// 0x8288B2D8: tStreamFocusInfo::tFocusEntries::tFocusEntries(const tStreamFocusInfo::tFocusEntries &) (compiler-generated)
// 0x8288BC78: rw::core::arena::ArenaExportedObject::~ArenaExportedObject (compiler-generated)
// 0x828909D8: cAssetTocLoader::tAssetTocEntry::tAssetTocEntry (compiler-generated)
// 0x82890A00: cAssetTocLoader::tAssetTocEntry::~tAssetTocEntry (compiler-generated)
// 0x82890A20: assman::cAssetInfo::~cAssetInfo (compiler-generated)
// 0x82890AC8: cAssetList::~cAssetList (compiler-generated)
// 0x828925E8: tStreamFocus::tStreamFocus (compiler-generated)
// 0x82892648: tStreamFocusInfo::tStreamFocusInfo(const tStreamFocusInfo &) (compiler-generated)
// 0x82892890: eastl::array<cGameStream,3>::array (compiler-generated)
// 0x82898DE8: rw::core::arena::Arena::Arena (compiler-generated)
// 0x8289A830: eastl::fixed_vector<assman::cAssetID,32,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x8289FF98: eastl::hash_map<assman::cAssetID,assman::cAssetStreamer::tLoadedCollection,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::fixed_hashtable_allocator<513,32,512,8,0,0,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x828A2EF8: cAssetTocLoader::tAssetTocEntry::tAssetTocEntry(const cAssetTocLoader::tAssetTocEntry &) (compiler-generated)
// 0x828A53F8: eastl::fixed_hash_map<assman::cAssetID,assman::cAssetStreamer::tLoadedCollection,512,512,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// 0x828A83A8: cAssetTocLoader::tAssetTocEntry::operator=(const cAssetTocLoader::tAssetTocEntry &) (compiler-generated)
