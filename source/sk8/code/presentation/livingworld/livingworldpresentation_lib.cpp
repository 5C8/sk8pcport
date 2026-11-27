// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The living world presentation library's bulk-build unit (livingworldpresentation_lib.obj):
/// the compiler-generated functions the PDB attributes to the unit. (The per-vehicle averages the
/// PDB puts here are header constants of animcommandsystem's user/acsshareduserinclude.h.)

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module livingworldpresentation_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in livingworldpresentation_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/presentation/livingworld/livingworldpresentitymanager.cpp"
#include "sk8/code/presentation/livingworld/livingworldposesdatabase.cpp"
#include "sk8/code/presentation/livingworld/livingworldprespedestrianhandfacemanager.cpp"
#include "sk8/code/presentation/livingworld/livingworldpresentation.cpp"
#include "sk8/code/presentation/livingworld/livingworldpresentity.cpp"
#include "sk8/code/presentation/livingworld/livingworldskinnedpresentity.cpp"
#include "sk8/code/presentation/livingworld/pedestrian/prespedestrian.cpp"
#include "sk8/code/presentation/livingworld/pedestrian/fullhandfaceprespedestrian.cpp"
#include "sk8/code/presentation/livingworld/vehicle/presvehicle.cpp"
#include "sk8/code/presentation/livingworld/prop/presprop.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82E8CDD8: Sk8::cLivingWorldPresMemoryManager::cLivingWorldPresMemoryManager (compiler-generated)
// 0x82E8D068: Sk8::cLivingWorldPresMemoryManager::~cLivingWorldPresMemoryManager (compiler-generated)
// 0x82E8D0C8: eastl::array<rw::math::vpu::Vector4,2>::array (compiler-generated)
// 0x82E8D2F0: AnimCmdSys::SQTExt::operator=(const AnimCmdSys::SQTExt &) (compiler-generated)
// 0x82E8D720: Sk8::LivingWorld::tLivingWorldReplayBlendPoseBufferGroup::tLivingWorldReplayBlendPoseBufferGroup (compiler-generated)
// 0x82E96228: eastl::fixed_vector<Sk8::cPresPedestrian *,60,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82E96230: eastl::fixed_vector<Sk8::cFullHandFacePresPedestrian *,3,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82E96238: eastl::fixed_vector<Sk8::cPresVehicle *,24,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82E96240: eastl::fixed_vector<Sk8::cPresProp *,256,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82E96248: eastl::map<assman::cAssetID,Schema::CharacterSchema *,eastl::less<assman::cAssetID>,eastl::fixed_node_pool<32,128,8,0,0,eastl::allocator> >::~map (compiler-generated)
// 0x82E96618: eastl::fixed_vector<Sk8::LivingWorld::tLivingWorldReplayData const *,340,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82E96BF8: Sk8::cLivingWorldPresPedestrianHandFaceManager::tHandSystemInformation::~tHandSystemInformation (compiler-generated)
// 0x82E96C40: Sk8::cLivingWorldPresPedestrianHandFaceManager::tFaceSystemInformation::~tFaceSystemInformation (compiler-generated)
// 0x82E96E00: eastl::fixed_vector<Sk8::ILivingEntity const *,340,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82E96E08: eastl::fixed_vector<Sk8::Pedestrian const *,10,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82E982F0: eastl::fixed_map<assman::cAssetID,Schema::CharacterSchema *,128,0,eastl::less<assman::cAssetID>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x82E98300: eastl::map<unsigned int,Sk8::cLivingWorldPresEntityManager::tEntityMapInfo,eastl::less<unsigned int>,eastl::fixed_node_pool<28,340,4,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x82E98310: eastl::map<unsigned __int64,Sk8::tLivingWorldPresEntityTypeAnimData *,eastl::less<unsigned __int64>,eastl::fixed_node_pool<32,32,8,0,0,eastl::allocator> >::~map (compiler-generated)
// 0x82E98428: eastl::map<unsigned int,unsigned int,eastl::less<unsigned int>,eastl::fixed_node_pool<24,340,4,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x82E9AB20: eastl::fixed_map<unsigned int,Sk8::cLivingWorldPresEntityManager::tEntityMapInfo,340,1,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x82E9AB30: eastl::fixed_map<unsigned __int64,Sk8::tLivingWorldPresEntityTypeAnimData *,32,0,eastl::less<unsigned __int64>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x82E9AB40: eastl::fixed_map<unsigned int,unsigned int,340,1,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
