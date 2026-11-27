// (c) Electronic Arts. All Rights Reserved.

/// \file
/// simpres_lib: the sim/presentation thread sources (the data system manager, the two threads'
/// message managers, the real-time, manual, encoder and create-a-character time controllers and the
/// streamer controllers) compiled as one translation unit.

// The original is sk8\code\main\simpres\simpres_lib.cpp (PDB). The include order is the one the
// binary shows (.rdata order of the sources' __FILE__ strings, dynamic initializer order, function
// addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/main/simpres/datasysman.cpp"
#include "sk8/code/main/simpres/presthreadmsgs.cpp"
#include "sk8/code/main/simpres/simthreadmsgs.cpp"
#include "sk8/code/main/simpres/realtimecontroller.cpp"
#include "sk8/code/main/simpres/manualtimecontroller.cpp"
#include "sk8/code/main/simpres/encodertimecontroller.cpp"
#include "sk8/code/main/simpres/cactimecontroller.cpp"
#include "sk8/code/main/simpres/streamercontroller.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82CACE40: Sk8::IStreamerController::IStreamerController (compiler-generated)
// 0x82CACE70: Sk8::Sim_LocalPlayerStreamerController::~Sim_LocalPlayerStreamerController (compiler-generated)
// 0x82CACEA0: Sk8::CameraStreamerController::~CameraStreamerController (compiler-generated)
// 0x82CACED0: Sk8::FrozenStreamerController::~FrozenStreamerController (compiler-generated)
// 0x82CACFA0: Sk8::IDataSysClient::IDataSysClient (compiler-generated)
// 0x82CAD118: Sk8::PresThreadBroadcaster::~PresThreadBroadcaster (compiler-generated)
// 0x82CAD638: Sk8::SimThreadBroadcaster::~SimThreadBroadcaster (compiler-generated)
// 0x82CAF1A8: Sk8::Pres_LocalPlayerStreamerController::~Pres_LocalPlayerStreamerController (compiler-generated)
// 0x82CAF490: Sk8::BE::tBasicKeyframes::tBasicKeyframes (compiler-generated)
// 0x82CB0340: Sk8::OnlineStreamerController::~OnlineStreamerController (compiler-generated)
// 0x82CB9F60: eastl::hash_map<assman::cAssetID,unsigned int,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::fixed_hashtable_allocator<2049,24,4096,8,0,1,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x82CBB1B0: eastl::fixed_hash_map<assman::cAssetID,unsigned int,4096,2048,1,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
