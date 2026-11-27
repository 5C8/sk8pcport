// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The entity library's bulk-build unit (entity_lib.obj): the list of the compiler-generated
/// functions the PDB attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module entity_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in entity_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/entity/actiongraph.cpp"
#include "sk8/code/entity/Actor.cpp"
#include "sk8/code/entity/aigraph.cpp"
#include "sk8/code/entity/entity.cpp"
#include "sk8/code/entity/entitymanager.cpp"   // no code in the final build
#include "sk8/code/entity/motiongraph.cpp"
#include "sk8/code/entity/skatermotiongraph.cpp"
#include "sk8/code/entity/resource.cpp"
#include "sk8/code/entity/SkaterManager.cpp"
#include "sk8/code/entity/actiongraphevent.cpp"
#include "sk8/code/entity/actiongraphinputlistener.cpp"
#include "sk8/code/entity/CACanim.cpp"
#include "sk8/code/entity/intents.cpp"
#include "packages/Lion/dev/source/particlesystem.cpp"
#include "sk8/code/entity/BreadcrumbManager.cpp"
#include "sk8/code/entity/rumblemanager.cpp"
#include "sk8/code/entity/rumbledatamapper.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82A3ACE8: Sk8::ValueSyncToken<float>::~ValueSyncToken (compiler-generated)
// 0x82A3AD48: Sk8::ValueSyncToken<rw::math::vpu::Matrix44Affine>::~ValueSyncToken (compiler-generated)
// 0x82A3B890: Sk8::Physics::ExternalPlayerImpulse::operator=(const Sk8::Physics::ExternalPlayerImpulse &) (compiler-generated)
// 0x82A3B8A0: Sk8::Physics::ExternalPlayerReset::operator=(const Sk8::Physics::ExternalPlayerReset &) (compiler-generated)
// 0x82A3C058: Sk8::ICommandReceiver::ICommandReceiver (compiler-generated)
// 0x82A3C0A0: Sk8::PlayerSpawnData::PlayerSpawnData (compiler-generated)
// 0x82A3C0A8: Sk8::GhostSpawnData::GhostSpawnData (compiler-generated)
// 0x82A3C0B0: Sk8::PlayerSetTransformData::PlayerSetTransformData (compiler-generated)
// 0x82A3C0B8: Sk8::AiSpawnData::AiSpawnData (compiler-generated)
// 0x82A3C978: Sk8::LivingWorld::cLivingWorldDebugOverlayRender::~cLivingWorldDebugOverlayRender (compiler-generated)
// 0x82A3CF78: rw::collision::VolRef::VolRef (compiler-generated)
// 0x82A3CF80: Sk8::Skater::BreadCrumbManager::tBreadCrumb::tBreadCrumb(const Sk8::Skater::BreadCrumbManager::tBreadCrumb &) (compiler-generated)
// 0x82A3CFC8: Sk8::Skater::BreadCrumbManager::tBreadCrumb::operator=(const Sk8::Skater::BreadCrumbManager::tBreadCrumb &) (compiler-generated)
// 0x82A3E118: eastl::fixed_vector_allocator<32,10,4,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<32,10,4,0,1,eastl::allocator> &) (compiler-generated)
// 0x82A3E138: eastl::fixed_vector_allocator<4,7,4,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<4,7,4,0,1,eastl::allocator> &) (compiler-generated)
// 0x82A3F670: Sk8::Physics::ExternalPlayerImpulse::ExternalPlayerImpulse (compiler-generated)
// 0x82A3F678: Sk8::Physics::ExternalPlayerReset::ExternalPlayerReset (compiler-generated)
// 0x82A3FEA0: Sk8::ValueSyncToken<rw::math::vpu::Vector3>::~ValueSyncToken (compiler-generated)
// 0x82A40690: Sk8::Physics::Init_AnimPhysicsData::Init_AnimPhysicsData (compiler-generated)
// 0x82A406A0: Sk8::Physics::Init_AnimPhysicsData::~Init_AnimPhysicsData (compiler-generated)
// 0x82A409E8: Sk8::Physics::AIPhysicsInput::operator=(const Sk8::Physics::AIPhysicsInput &) (compiler-generated)
// 0x82A41BD8: rw::collision::VolumeLineSegIntersectResult::VolumeLineSegIntersectResult (compiler-generated)
// 0x82A427A8: Sk8::ValueSyncTokenArray<rw::math::vpu::Matrix44Affine>::~ValueSyncTokenArray (compiler-generated)
// 0x82A438C0: Sk8::Physics::Init_IPhysical::Init_IPhysical (compiler-generated)
// 0x82A438D0: Sk8::Physics::Init_IPhysical::~Init_IPhysical (compiler-generated)
// 0x82A478C8: eastl::fixed_vector<Anim::AnimTree::Attribute,30,0,xcore::eastl_allocator<2,1> >::~fixed_vector (compiler-generated)
// 0x82A47948: eastl::fixed_vector<Sk8::Skater::MgAttribute,10,0,xcore::eastl_allocator<2,1> >::~fixed_vector (compiler-generated)
// 0x82A47950: eastl::fixed_vector<Sk8::Skater::SkaterAnimShared::WipeoutRecoverGraphPoint,10,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82A47B70: eastl::fixed_vector<Sk8::Actor *,7,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82A47BA0: eastl::fixed_vector<Sk8::ISkaterObserver *,10,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82A47BD0: eastl::fixed_vector<Sk8::ActionGraphEvent,20,0,xcore::eastl_allocator<2,1> >::~fixed_vector (compiler-generated)
// 0x82A47BD8: xcore::xvector<Sk8::Skater::BreadCrumbManager::tBreadCrumb,42,1>::~xvector (compiler-generated)
// 0x82A49F30: xcore::xvector<Sk8::Skater::BreadCrumbManager::tBreadCrumb,42,1>::xvector (compiler-generated)
// 0x82A4A4E0: eastl::hash_map<Util::FastString<36>,float,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> >,eastl::fixed_hashtable_allocator<66,32,64,4,0,0,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x82A4A4E8: xcore::xfixed_vector<Anim::AnimTree::Attribute,30,2,1,0>::xfixed_vector (compiler-generated)
// 0x82A4A508: xcore::xfixed_vector<Anim::AnimTree::Attribute,30,2,1,0>::~xfixed_vector (compiler-generated)
// 0x82A4A510: xcore::xfixed_vector<Sk8::Skater::MgAttribute,10,2,1,0>::~xfixed_vector (compiler-generated)
// 0x82A4A518: xcore::xfixed_vector<Sk8::Skater::MgAttribute,10,2,1,0>::xfixed_vector (compiler-generated)
// 0x82A4AAE0: Sk8::Observable<Sk8::ISkaterObserver,10>::Observable (compiler-generated)
// 0x82A4AC20: xcore::xfixed_vector<Sk8::ActionGraphEvent,20,2,1,0>::xfixed_vector (compiler-generated)
// 0x82A4AC40: xcore::xfixed_vector<Sk8::ActionGraphEvent,20,2,1,0>::~xfixed_vector (compiler-generated)
// 0x82A4ADF0: eastl::ring_buffer<Sk8::Skater::BreadCrumbManager::tBreadCrumb,xcore::xvector<Sk8::Skater::BreadCrumbManager::tBreadCrumb,42,1> >::~ring_buffer (compiler-generated)
// 0x82A4BB60: eastl::fixed_hash_map<Util::FastString<36>,float,64,65,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> >,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// 0x82A4BC90: Sk8::Skater::AnimOutPhysInAtts::AnimOutPhysInAtts (compiler-generated)
// 0x82A4BCB0: Sk8::Skater::AnimOutPhysInAtts::~AnimOutPhysInAtts (compiler-generated)
// 0x82A4BCB8: Sk8::Skater::MgAttributes::~MgAttributes (compiler-generated)
// 0x82A4BCC0: Sk8::Skater::MgAttributes::MgAttributes (compiler-generated)
// 0x82A4BE48: Sk8::ValueSyncToken<Util::FastString<36> >::~ValueSyncToken (compiler-generated)
// 0x82A4C3C0: Sk8::Physics::AnimOutTrickData::operator=(const Sk8::Physics::AnimOutTrickData &) (compiler-generated)
// 0x82A4CEA8: xcore::xring_buffer<Sk8::Skater::BreadCrumbManager::tBreadCrumb,42,1>::~xring_buffer (compiler-generated)
// 0x82A4D3E0: Sk8::Intents::~Intents (compiler-generated)
// 0x82A54F60: Sk8::Skater::BreadCrumbManager::Implementation::~Implementation (compiler-generated)
// 0x82A5A7A8: Sk8::Intents::Intents (compiler-generated)
// 0x82A5BEB0: Sk8::Skater::MgAttribute::MgAttribute(const Sk8::Skater::MgAttribute &) (compiler-generated)
// 0x82A5BF38: Sk8::Skater::MgAttribute::operator=(const Sk8::Skater::MgAttribute &) (compiler-generated)
// 0x82A5D120: Sk8::Intents::operator=(const Sk8::Intents &) (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes and the
// atexit destructors of the console variables its sources define.
