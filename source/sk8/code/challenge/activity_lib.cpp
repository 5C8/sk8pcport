// (c) Electronic Arts. All Rights Reserved.

/// \file
/// activity_lib: the game's challenge activity sources (the activity, sign-up, character, location, asset,
/// timer and visual indicator managers, the challenge status and system, the film manager) compiled as
/// one translation unit.

// The original is sk8\code\challenge\activity_lib.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/challenge/filmmanager.cpp"
#include "sk8/code/challenge/activityutils.cpp"
#include "sk8/code/challenge/activitymanager.cpp"
#include "sk8/code/challenge/challengesignupmanager.cpp"
#include "sk8/code/challenge/sk8challengesystem.cpp"
#include "sk8/code/challenge/challengecharactermanager.cpp"
#include "sk8/code/challenge/locationmanager.cpp"
#include "sk8/code/challenge/challengestatus.cpp"
#include "sk8/code/challenge/challengeassetmanager.cpp"
#include "sk8/code/challenge/visualindicatormanager.cpp"
#include "sk8/code/challenge/activityocttree.cpp"
#include "sk8/code/challenge/challengetimermanager.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x829B1940: Sk8::Challenge::cChallengeEventBroadcaster::~cChallengeEventBroadcaster (compiler-generated)
// 0x829B3678: Sk8::ILocationSpawner::ILocationSpawner (compiler-generated)
// 0x829B39A0: Sk8::tLocationParseInfo::operator=(const Sk8::tLocationParseInfo &) (compiler-generated)
// 0x829B4680: Sk8::Challenge::cVisualIndicatorManager::cLocationItem::operator=(const Sk8::Challenge::cVisualIndicatorManager::cLocationItem &) (compiler-generated)
// 0x829B46D0: Sk8::Challenge::cVisualIndicatorManager::cLocationItem::cLocationItem(const Sk8::Challenge::cVisualIndicatorManager::cLocationItem &) (compiler-generated)
// 0x829B5B70: Sk8::tLocationParseInfo::tLocationParseInfo (compiler-generated)
// 0x829B67C8: Sk8::tLocationParseInfo::tLocationParseInfo(const Sk8::tLocationParseInfo &) (compiler-generated)
// 0x829B6860: eastl::fixed_vector_allocator<4,64,4,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<4,64,4,0,1,eastl::allocator> &) (compiler-generated)
// 0x829B6880: eastl::fixed_vector_allocator<192,256,16,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<192,256,16,0,1,eastl::allocator> &) (compiler-generated)
// 0x829B68A0: eastl::fixed_vector_allocator<4,128,4,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<4,128,4,0,1,eastl::allocator> &) (compiler-generated)
// 0x829B68C0: eastl::fixed_vector_allocator<28,256,4,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<28,256,4,0,1,eastl::allocator> &) (compiler-generated)
// 0x829B82F0: eastl::pair<unsigned int const ,Sk8::Challenge::cVisualIndicatorManager::cLocationItem>::pair(const eastl::pair<unsigned int const ,Sk8::Challenge::cVisualIndicatorManager::cLocationItem> &) (compiler-generated)
// 0x829B8358: eastl::pair<unsigned int const ,Sk8::tLocationParseInfo>::pair(const eastl::pair<unsigned int const ,Sk8::tLocationParseInfo> &) (compiler-generated)
// 0x829B9CF0: pegasus::tLocationDesc::tLocationDesc (compiler-generated)
// 0x829C5E20: eastl::fixed_vector<Sk8::Challenge::tBoundaryArea,2,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x829C5E50: eastl::fixed_vector<Sk8::Challenge::tBoundaryPlayerInfo,2,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x829C5E80: eastl::map<unsigned int,Sk8::Challenge::cVisualIndicatorManager::cLocationItem,eastl::less<unsigned int>,eastl::fixed_node_pool<112,100,16,0,0,eastl::allocator> >::~map (compiler-generated)
// 0x829C5E90: eastl::map<float,Sk8::Challenge::cVisualIndicatorManager::cTriggerItem,eastl::less<float>,eastl::fixed_node_pool<36,100,4,0,0,eastl::allocator> >::~map (compiler-generated)
// 0x829C5EA0: eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x829C6408: eastl::fixed_vector<ChallengeRuntime::cActivity *,256,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x829C6720: eastl::fixed_vector<Sk8::Challenge::tLivingWorldSpawnData,256,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x829C6750: eastl::fixed_vector<unsigned int,64,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x829C6780: Sk8::cManagedOctTree<Sk8::Challenge::tLivingWorldSpawnData,256>::tManagedOctTreeCollisionInfo::~tManagedOctTreeCollisionInfo (compiler-generated)
// 0x829C6B80: eastl::fixed_vector<Sk8::tLocationParseInfo,256,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x829C7268: eastl::map<unsigned int,Sk8::Challenge::cChallengeAssetManager::tChallengeLoadInfo,eastl::less<unsigned int>,eastl::fixed_node_pool<80,16,8,0,0,eastl::allocator> >::~map (compiler-generated)
// 0x829C9650: Sk8::Challenge::tBoundary::~tBoundary (compiler-generated)
// 0x829CA9A0: eastl::fixed_map<unsigned int,Sk8::Challenge::cVisualIndicatorManager::cLocationItem,100,0,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x829CA9B0: eastl::fixed_map<float,Sk8::Challenge::cVisualIndicatorManager::cTriggerItem,100,0,eastl::less<float>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x829CAC38: eastl::map<unsigned __int64,ChallengeRuntime::cActivity *,eastl::less<unsigned __int64>,eastl::fixed_node_pool<32,512,8,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x829CAEC8: Sk8::cManagedOctTree<ChallengeRuntime::cActivity *,256>::tManagedOctTreeCollisionInfo::tManagedOctTreeCollisionInfo (compiler-generated)
// 0x829CAF28: Sk8::cManagedOctTree<ChallengeRuntime::cActivity *,256>::tManagedOctTreeCollisionInfo::~tManagedOctTreeCollisionInfo (compiler-generated)
// 0x829CB1C8: eastl::map<Sk8::ILivingEntity *,unsigned int,eastl::less<Sk8::ILivingEntity *>,eastl::fixed_node_pool<24,64,4,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x829CB1D8: eastl::map<unsigned __int64,unsigned int,eastl::less<unsigned __int64>,eastl::fixed_node_pool<32,64,8,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x829CB1E8: eastl::multimap<assman::cAssetID,unsigned int,eastl::less<assman::cAssetID>,eastl::fixed_node_pool<32,64,8,0,1,eastl::allocator> >::~multimap (compiler-generated)
// 0x829CB1F8: Sk8::cManagedOctTree<Sk8::Challenge::tLivingWorldSpawnData,256>::tManagedOctTreeCollisionInfo::tManagedOctTreeCollisionInfo (compiler-generated)
// 0x829CB548: eastl::map<unsigned int,Sk8::tLocationParseInfo,eastl::less<unsigned int>,eastl::fixed_node_pool<224,256,16,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x829CB558: eastl::map<unsigned int,pegasus::tLocationDesc const *,eastl::less<unsigned int>,eastl::fixed_node_pool<24,128,4,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x829CBFB0: eastl::fixed_map<unsigned int,Sk8::Challenge::cChallengeAssetManager::tChallengeLoadInfo,16,0,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x829CBFC0: eastl::fixed_string<char,256,0,eastl::allocator>::~fixed_string (compiler-generated)
// 0x829CEF20: eastl::fixed_map<unsigned __int64,ChallengeRuntime::cActivity *,512,1,eastl::less<unsigned __int64>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x829CF608: eastl::fixed_map<Sk8::ILivingEntity *,unsigned int,64,1,eastl::less<Sk8::ILivingEntity *>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x829CF618: eastl::fixed_map<unsigned __int64,unsigned int,64,1,eastl::less<unsigned __int64>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x829CF628: eastl::fixed_multimap<assman::cAssetID,unsigned int,64,1,eastl::less<assman::cAssetID> >::~fixed_multimap (compiler-generated)
// 0x829CFA08: eastl::fixed_map<unsigned int,Sk8::tLocationParseInfo,256,1,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x829CFA18: eastl::fixed_map<unsigned int,pegasus::tLocationDesc const *,128,1,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x829D4CE8: eastl::fixed_vector<Sk8::Challenge::tBoundary,1,1,eastl::allocator>::~fixed_vector (compiler-generated)
