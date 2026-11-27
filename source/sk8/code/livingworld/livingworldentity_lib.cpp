// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The living world entity library's bulk-build unit (livingworldentity_lib.obj): the default
/// animation clip and transition blocks, and the compiler-generated functions the PDB attributes to
/// the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module livingworldentity_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in livingworldentity_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/livingworld/entity/ILivingEntity.cpp"
#include "sk8/code/livingworld/entity/pedestrian/Pedestrian.cpp"
#include "sk8/code/livingworld/entity/pedestrian/pedstateout.cpp"
#include "sk8/code/livingworld/entity/pedestrian/SecurityGuard.cpp"
#include "sk8/code/livingworld/entity/pedestrian/bigblack.cpp"
#include "sk8/code/livingworld/entity/pedestrian/anim/PedestrianAnim.cpp"
#include "sk8/code/livingworld/entity/pedestrian/anim/PedestrianAnimData.cpp"
#include "sk8/code/livingworld/entity/pedgroup/PedGroup.cpp"
#include "sk8/code/livingworld/entity/prop/Prop.cpp"
#include "sk8/code/livingworld/entity/prop/AreaLock.cpp"
#include "sk8/code/livingworld/entity/vehicle/Vehicle.cpp"
#include "sk8/code/livingworld/entity/vehicle/vehiclestateout.cpp"

// The definitions the PDB gives this unit without a source line are in their sources:
// tAnimClipBlock::kDefaultClipBlock and tAnimTransitionInfo::kDefaultInfoBlock to
// sk8/code/livingworld/entity/pedestrian/anim/PedestrianAnimData.cpp.

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82B207C0: Sk8::INavEntity::INavEntity (compiler-generated)
// 0x82B239A0: Sk8::SecurityGuard::tGuardArea::tGuardArea (compiler-generated)
// 0x82B24700: Sk8::Vehicle::tVehicleNavRigValidator::tVehicleNavRigValidator (compiler-generated)
// 0x82B25310: Sk8::Vehicle::tWheelTransformInfo::tWheelTransformInfo (compiler-generated)
// 0x82B35930: eastl::list<Sk8::LivingWorld::IBehaviourSink *,eastl::allocator>::~list (compiler-generated)
// 0x82B3C6B0: xcore::xvector<rw::math::vpu::VecFloat,26,0>::xvector (compiler-generated)
// 0x82B3C6D0: xcore::xvector<rw::math::vpu::VecFloat,26,0>::~xvector (compiler-generated)
// 0x82B3D698: eastl::map<unsigned int,Sk8::util::tListProxy<Sk8::LivingWorld::cIntentGenPacket>,eastl::less<unsigned int>,eastl::fixed_node_pool<24,16,4,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x82B3D6A8: eastl::map<unsigned int,float,eastl::less<unsigned int>,eastl::fixed_node_pool<24,16,4,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x82B3DC60: eastl::hash_map<Sk8::ILivingEntity *,Sk8::PedGroup::tIndividualHandle *,eastl::hash<Sk8::ILivingEntity *>,eastl::equal_to<Sk8::ILivingEntity *>,eastl::allocator,0>::~hash_map (compiler-generated)
// 0x82B40260: eastl::fixed_map<unsigned int,Sk8::util::tListProxy<Sk8::LivingWorld::cIntentGenPacket>,16,1,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x82B40270: eastl::fixed_map<unsigned int,float,16,1,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x82B40280: Sk8::LivingWorld::tPedestrianStateStorage::~tPedestrianStateStorage (compiler-generated)
// 0x82B46EB8: eastl::fixed_vector<eastl::fixed_string<char,256,0,eastl::allocator>,8,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82B472D0: Sk8::LivingWorld::tPedestrianStateStorage::tPedestrianStateStorage (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes and the
// atexit destructors of the console variables its sources define.
