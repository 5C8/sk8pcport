// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The living world library's bulk-build unit (livingworld_lib.obj): globals the PDB gives no source
/// line, and the compiler-generated functions it attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module livingworld_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in livingworld_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
// confmanvars.cpp and debug/livedev.cpp are not in the final build (its console variables compile
// away), so the PDB does not list them; the cvars are file statics that livingworldmanager.cpp,
// CensusMan.cpp and livedev.cpp read, which places both in this unit: the cvars first (their own
// header calls them the first source of livingworld_lib), the debug source last.
#include "sk8/code/livingworld/confmanvars.cpp"
#include "sk8/code/livingworld/animviewer/livingworldanimviewer.cpp"   // no code in the final build
#include "sk8/code/livingworld/animviewer/livingworldanimviewertestentity.cpp"   // no code in the final build
#include "sk8/code/livingworld/livingworldrecipemanager.cpp"
#include "sk8/code/livingworld/livingworldanimdata.cpp"
#include "sk8/code/livingworld/headtracking/livingworldheadtracking.cpp"
#include "sk8/code/livingworld/livingworldorientationoperations.cpp"
#include "sk8/code/livingworld/datatypes.cpp"
#include "sk8/code/livingworld/util/geotests.cpp"
#include "sk8/code/livingworld/RainMan.cpp"
#include "sk8/code/livingworld/livingworldmanager.cpp"
#include "sk8/code/livingworld/livingworldanimmanager.cpp"
#include "sk8/code/livingworld/MeshMan.cpp"
#include "sk8/code/livingworld/ExecutionGroup.cpp"
#include "sk8/code/livingworld/livingworldwaypointactivationmanager.cpp"
#include "sk8/code/livingworld/censusutils.cpp"
#include "sk8/code/livingworld/CensusMan.cpp"
#include "sk8/code/livingworld/impl/censustargetcache.cpp"
#include "sk8/code/livingworld/ModelMan.cpp"
#include "sk8/code/livingworld/collision/livingworldcollision.cpp"
#include "sk8/code/livingworld/collision/lwvehiclecollision.cpp"
#include "sk8/code/livingworld/collision/lwpedestriancollision.cpp"
#include "sk8/code/livingworld/collision/lwpropcollision.cpp"   // no code in the final build
#include "sk8/code/livingworld/collision/lwsecurityguardcollision.cpp"
#include "sk8/code/livingworld/collision/livingworldcollisionbody.cpp"
#include "sk8/code/livingworld/postadjust/livingworldpostadjust.cpp"
#include "sk8/code/livingworld/spatialadjust/livingworldspatialadjust.cpp"
#include "sk8/code/livingworld/util/doublebuffer_physicslinetestbatch.cpp"
#include "sk8/code/livingworld/livingworldconstants.cpp"
#include "sk8/code/livingworld/debug/livedev.cpp"

// The definitions the PDB gives this unit without a source line are in their sources: MemBase::sAllocator,
// gPointListScratch and gNormalListScratch to sk8/code/livingworld/datatypes.cpp.

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82AC6A48: Sk8::LivingWorld::LivingWorldRecipeManager::cLivingWorldSchemaRequest::~cLivingWorldSchemaRequest (compiler-generated)
// 0x82AC7708: Sk8::LivingWorld::tLWCensusEntry::operator=(const Sk8::LivingWorld::tLWCensusEntry &) (compiler-generated)
// 0x82AC78B8: Sk8::LivingWorld::tLWGroupEntry::operator=(const Sk8::LivingWorld::tLWGroupEntry &) (compiler-generated)
// 0x82AC9058: Sk8::LivingWorld::RAINMemory::RAINMemory (compiler-generated)
// 0x82AC90A8: Sk8::LivingWorld::RAINMemory::~RAINMemory (compiler-generated)
// 0x82ACA3B8: Sk8::LivingWorld::Memory::Memory (compiler-generated)
// 0x82ACA408: Sk8::LivingWorld::Memory::~Memory (compiler-generated)
// 0x82ACA530: Sk8::AI::IPerception::tAudible::tAudible(const Sk8::AI::IPerception::tAudible &) (compiler-generated)
// 0x82ACA550: Sk8::AI::IPerception::tSpectateEvent::tSpectateEvent(const Sk8::AI::IPerception::tSpectateEvent &) (compiler-generated)
// 0x82ACA588: Sk8::LivingWorld::cLivingWorldHeadTracking::tHeadTrackingUpdateParams::tHeadTrackingUpdateParams (compiler-generated)
// 0x82ACAFA0: Sk8::LivingWorld::cLivingWorldWaypointActivationManager::tSpectatorActivationInfo::~tSpectatorActivationInfo (compiler-generated)
// 0x82ACB280: Sk8::LivingWorld::tLWCensusEntry::tLWCensusEntry (compiler-generated)
// 0x82ACB2A0: Sk8::LivingWorld::tLWCensusEntry::~tLWCensusEntry (compiler-generated)
// 0x82ACB2C0: Sk8::LivingWorld::tLWGroupEntry::tLWGroupEntry (compiler-generated)
// 0x82ACB2E0: Sk8::LivingWorld::tLWGroupEntry::~tLWGroupEntry (compiler-generated)
// 0x82ACB300: Sk8::LivingWorld::tAttribCache::tAttribCache (compiler-generated)
// 0x82ACB7E8: Sk8::LivingWorld::cLivingWorldAnimViewer::tPedAnimViewerData::tPedAnimViewerData (compiler-generated)
// 0x82ACB7F0: Sk8::LivingWorld::cLivingWorldAnimViewer::tPedAnimViewerData::operator=(const Sk8::LivingWorld::cLivingWorldAnimViewer::tPedAnimViewerData &) (compiler-generated)
// 0x82ACBA08: Sk8::Physics::ContactInfo::ContactInfo(const Sk8::Physics::ContactInfo &) (compiler-generated)
// 0x82ACBB80: Sk8::LivingWorld::DoubleBuffer_PhysicsLineTestBatch::tBatch::~tBatch (compiler-generated)
// 0x82ACF040: Sk8::LivingWorld::tVehicleVisionCheckingPoint::tVehicleVisionCheckingPoint(const Sk8::LivingWorld::tVehicleVisionCheckingPoint &) (compiler-generated)
// 0x82ACF108: Sk8::LivingWorld::cLivingWorldWaypointActivationManager::tSpectatorActivationInfo::tSpectatorActivationInfo(const Sk8::LivingWorld::cLivingWorldWaypointActivationManager::tSpectatorActivationInfo &) (compiler-generated)
// 0x82AD06B0: Sk8::LivingWorld::cLivingWorldWaypointActivationManager::tSpectatorActivationInfo::operator=(const Sk8::LivingWorld::cLivingWorldWaypointActivationManager::tSpectatorActivationInfo &) (compiler-generated)
// 0x82AD0720: Sk8::LivingWorld::cLivingWorldAnimViewer::tPedAnimViewerData::tPedAnimViewerData(const Sk8::LivingWorld::cLivingWorldAnimViewer::tPedAnimViewerData &) (compiler-generated)
// 0x82AD0768: eastl::ListNode<Sk8::LivingWorld::tCriteriaTarget>::~ListNode (compiler-generated)
// 0x82AD2BE8: eastl::pair<unsigned int const ,Sk8::LivingWorld::cLivingWorldAnimViewer::tPedAnimViewerData>::pair(const eastl::pair<unsigned int const ,Sk8::LivingWorld::cLivingWorldAnimViewer::tPedAnimViewerData> &) (compiler-generated)
// 0x82AD3F80: Sk8::LivingWorld::LivingWorldRecipeManager::cLivingWorldSchemaUnloadRequest::~cLivingWorldSchemaUnloadRequest (compiler-generated)
// 0x82AD64A8: Sk8::LivingWorld::tVehicleVisionCheckingPoint::operator=(const Sk8::LivingWorld::tVehicleVisionCheckingPoint &) (compiler-generated)
// 0x82ADA8E0: eastl::pair<assman::cAssetID const ,eastl::intrusive_ptr<Sk8::LivingWorld::LWModel> >::~pair (compiler-generated)
// 0x82ADC348: eastl::rbtree_node<eastl::pair<assman::cAssetID const ,eastl::intrusive_ptr<Sk8::LivingWorld::LWModel> > >::~rbtree_node (compiler-generated)
// 0x82ADE620: eastl::pair<assman::cAssetID const ,eastl::intrusive_ptr<Sk8::LivingWorld::LWModel> >::pair(const eastl::pair<assman::cAssetID const ,eastl::intrusive_ptr<Sk8::LivingWorld::LWModel> > &) (compiler-generated)
// 0x82AE2080: eastl::map<unsigned __int64,Sk8::LivingWorld::tCriteriaTarget *,eastl::less<unsigned __int64>,eastl::allocator>::~map (compiler-generated)
// 0x82AED4A8: eastl::fixed_vector<unsigned __int64,64,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AED4B0: eastl::map<unsigned int,Sk8::LivingWorld::LivingWorldRecipeManager::tLivingWorldRecipeInfo,eastl::less<unsigned int>,eastl::fixed_node_pool<48,64,8,0,0,eastl::allocator> >::~map (compiler-generated)
// 0x82AEDCC8: eastl::fixed_vector<Sk8::LivingWorld::LivingWorldRecipeManager::tLivingWorldRecipeInfo const *,64,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEDDB8: eastl::fixed_vector<Sk8::LivingWorld::LivingWorldRecipeManager::tLivingWorldRecipeCategoryEntryInfo,5,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEDDC0: eastl::fixed_vector<Sk8::LivingWorld::LivingWorldRecipeManager::tLivingWorldRecipeCategoryEntryInfo,4,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEDDC8: eastl::pair<unsigned __int64,eastl::fixed_vector<Sk8::LivingWorld::LivingWorldRecipeManager::tLivingWorldRecipeCategoryEntryInfo,4,0,eastl::allocator> >::~pair (compiler-generated)
// 0x82AEDDD0: eastl::pair<unsigned __int64 const ,eastl::fixed_vector<Sk8::LivingWorld::LivingWorldRecipeManager::tLivingWorldRecipeCategoryEntryInfo,4,0,eastl::allocator> >::~pair (compiler-generated)
// 0x82AEE550: eastl::list<Sk8::ILivingEntity *,eastl::fixed_node_pool<12,256,4,0,0,eastl::allocator> >::~list (compiler-generated)
// 0x82AEE5A0: eastl::hash_map<assman::cAssetID,pegasus::tRAINData *,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::allocator,0>::~hash_map (compiler-generated)
// 0x82AEE608: eastl::fixed_vector<Sk8::LivingWorld::RAIN::Road *,256,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEE610: eastl::fixed_vector<Sk8::LivingWorld::RAIN::Intersection *,256,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEEBB0: eastl::fixed_vector<Sk8::LivingWorld::tExecutionTarget,256,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEEBB8: eastl::list<Sk8::ILivingEntity *,eastl::fixed_node_pool<12,340,4,0,0,eastl::allocator> >::~list (compiler-generated)
// 0x82AEEC08: eastl::list<Sk8::Pedestrian *,eastl::fixed_node_pool<12,60,4,0,0,eastl::allocator> >::~list (compiler-generated)
// 0x82AEEE98: eastl::fixed_vector<Sk8::Pedestrian *,60,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEEEA0: eastl::fixed_vector<Sk8::util::tListProxy<Sk8::LivingWorld::ExecutionGroup::tBucket>,256,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEEF20: eastl::fixed_vector<Sk8::LivingWorld::cLivingWorldWaypointActivationManager::tSpectatorActivationInfo,32,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEEF58: eastl::fixed_vector<rw::math::vpu::VecFloat,16,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEF048: eastl::map<unsigned int,Sk8::LivingWorld::cLivingWorldAnimViewer::tPedAnimViewerData,eastl::less<unsigned int>,eastl::allocator>::~map (compiler-generated)
// 0x82AEF840: eastl::fixed_vector<float,4,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEF848: eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEFCD0: eastl::fixed_vector<KDNode<Sk8::util::tListProxy<Sk8::LivingWorld::tRAINItemData>,rw::math::vpu::Vector2,2> const *,256,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEFD00: eastl::fixed_vector<float,256,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AEFD30: eastl::fixed_vector<KDNode<Sk8::util::tListProxy<Sk8::ILivingEntity>,rw::math::vpu::Vector2,2> const *,256,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82AF2F80: eastl::hash_node<eastl::pair<unsigned __int64 const ,eastl::fixed_vector<Sk8::LivingWorld::LivingWorldRecipeManager::tLivingWorldRecipeCategoryEntryInfo,4,0,eastl::allocator> >,0>::~hash_node (compiler-generated)
// 0x82AF3BF8: eastl::fixed_map<unsigned int,Sk8::LivingWorld::LivingWorldRecipeManager::tLivingWorldRecipeInfo,64,0,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x82AF4078: eastl::map<unsigned __int64,Sk8::LivingWorld::tAttribCache *,eastl::less<unsigned __int64>,eastl::fixed_node_pool<32,256,8,0,0,eastl::allocator> >::~map (compiler-generated)
// 0x82AF4420: eastl::list<Sk8::LivingWorld::tCriteriaTarget,eastl::allocator>::~list (compiler-generated)
// 0x82AF4428: eastl::fixed_list<Sk8::ILivingEntity *,256,0,eastl::allocator>::~fixed_list (compiler-generated)
// 0x82AF47C8: eastl::fixed_list<Sk8::ILivingEntity *,340,0,eastl::allocator>::~fixed_list (compiler-generated)
// 0x82AF4818: eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator>::~fixed_list (compiler-generated)
// 0x82AF4868: eastl::hash_map<unsigned int,Sk8::Pedestrian *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::fixed_hashtable_allocator<62,12,60,4,0,0,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x82AF4870: eastl::hash_map<unsigned int,Sk8::ILivingEntity *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::fixed_hashtable_allocator<342,12,340,4,0,0,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x82AF4878: eastl::hash_map<unsigned __int64,Sk8::Prop *,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,eastl::fixed_hashtable_allocator<258,24,256,8,0,0,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x82AF4880: eastl::hash_map<assman::cAssetID,pegasus::tWayPointData const *,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::fixed_hashtable_allocator<130,24,128,8,0,0,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x82AF9870: Sk8::LivingWorld::ExecutionGroup::tBucket::~tBucket (compiler-generated)
// 0x82AF9980: eastl::hash_map<unsigned __int64,Sk8::ILivingEntity * (__cdecl*)(char *,unsigned __int64,unsigned __int64,Sk8::tPedestrianAnimConstructInfo const *),eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,eastl::allocator,0>::~hash_map (compiler-generated)
// 0x82AF99E8: Sk8::LivingWorld::tPopulationCriteria::~tPopulationCriteria (compiler-generated)
// 0x82AFB2B8: eastl::set<KDObjDist<Sk8::util::tListProxy<Sk8::LivingWorld::tRAINItemData> >,eastl::less<KDObjDist<Sk8::util::tListProxy<Sk8::LivingWorld::tRAINItemData> > >,eastl::fixed_node_pool<24,256,4,0,1,eastl::allocator> >::~set (compiler-generated)
// 0x82AFB2C8: eastl::set<KDObjDist<Sk8::util::tListProxy<Sk8::ILivingEntity> >,eastl::less<KDObjDist<Sk8::util::tListProxy<Sk8::ILivingEntity> > >,eastl::fixed_node_pool<24,256,4,0,1,eastl::allocator> >::~set (compiler-generated)
// 0x82B010D0: eastl::fixed_map<unsigned __int64,Sk8::LivingWorld::tAttribCache *,256,0,eastl::less<unsigned __int64>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x82B011A0: eastl::hash_map<unsigned __int64,Sk8::LivingWorld::RAIN::Intersection *,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,eastl::fixed_hashtable_allocator<74,24,72,8,0,1,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x82B011A8: eastl::hash_map<unsigned __int64,Sk8::LivingWorld::RAIN::Road *,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,eastl::fixed_hashtable_allocator<146,24,144,8,0,1,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x82B011B0: eastl::hash_map<unsigned __int64,Sk8::LivingWorld::RAIN::SuperRoad *,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,eastl::fixed_hashtable_allocator<146,24,144,8,0,1,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x82B02CC0: eastl::fixed_hash_map<unsigned int,Sk8::Pedestrian *,60,61,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// 0x82B02CC8: eastl::fixed_hash_map<unsigned int,Sk8::ILivingEntity *,340,341,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// 0x82B02CD0: eastl::fixed_hash_map<unsigned __int64,Sk8::Prop *,256,257,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// 0x82B02CD8: eastl::fixed_hash_map<assman::cAssetID,pegasus::tWayPointData const *,128,129,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// 0x82B03978: eastl::map<assman::cAssetID,eastl::intrusive_ptr<Sk8::LivingWorld::LWModel>,eastl::less<assman::cAssetID>,eastl::fixed_node_pool<32,128,8,0,0,eastl::allocator> >::~map (compiler-generated)
// 0x82B06608: eastl::fixed_set<KDObjDist<Sk8::util::tListProxy<Sk8::LivingWorld::tRAINItemData> >,256,1,eastl::less<KDObjDist<Sk8::util::tListProxy<Sk8::LivingWorld::tRAINItemData> > > >::~fixed_set (compiler-generated)
// 0x82B06618: eastl::fixed_set<KDObjDist<Sk8::util::tListProxy<Sk8::ILivingEntity> >,256,1,eastl::less<KDObjDist<Sk8::util::tListProxy<Sk8::ILivingEntity> > > >::~fixed_set (compiler-generated)
// 0x82B08398: eastl::fixed_hash_map<unsigned __int64,Sk8::LivingWorld::RAIN::Intersection *,72,73,1,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// 0x82B083A0: eastl::fixed_hash_map<unsigned __int64,Sk8::LivingWorld::RAIN::Road *,144,145,1,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// 0x82B083A8: eastl::fixed_hash_map<unsigned __int64,Sk8::LivingWorld::RAIN::SuperRoad *,144,145,1,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// 0x82B086B8: eastl::hash_map<assman::cAssetID,pegasus::tRAINData *,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::allocator,0>::operator=(const eastl::hash_map<assman::cAssetID,pegasus::tRAINData *,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::allocator,0> &) (compiler-generated)
// 0x82B0BC08: eastl::fixed_map<assman::cAssetID,eastl::intrusive_ptr<Sk8::LivingWorld::LWModel>,128,0,eastl::less<assman::cAssetID>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x82B12840: eastl::pair<unsigned __int64 const ,eastl::fixed_vector<Sk8::LivingWorld::LivingWorldRecipeManager::tLivingWorldRecipeCategoryEntryInfo,4,0,eastl::allocator> >::pair(const eastl::pair<unsigned __int64 const ,eastl::fixed_vector<Sk8::LivingWorld::LivingWorldRecipeManager::tLivingWorldRecipeCategoryEntryInfo,4,0,eastl::allocator> > &) (compiler-generated)
// 0x82B128B8: eastl::hash_map<unsigned __int64,eastl::fixed_vector<Sk8::LivingWorld::LivingWorldRecipeManager::tLivingWorldRecipeCategoryEntryInfo,4,0,eastl::allocator>,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,eastl::fixed_hashtable_allocator<66,96,64,8,0,0,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x82B13F88: eastl::fixed_hash_map<unsigned __int64,eastl::fixed_vector<Sk8::LivingWorld::LivingWorldRecipeManager::tLivingWorldRecipeCategoryEntryInfo,4,0,eastl::allocator>,64,65,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes and the
// atexit destructors of the console variables and other globals (Manager statics, census handles)
// its sources define.
