// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The physics library's bulk-build unit (physics_lib.obj): the physics sources compiled as one translation unit,
/// and the compiler-generated functions the PDB attributes to it.

// The original is sk8\code\physics\physics_lib.cpp (PDB). The include order is the one the binary shows
// (.rdata order of the sources' __FILE__ strings, function addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/physics/physicsbody.cpp"
#include "sk8/code/physics/physicsutility.cpp"
#include "sk8/code/physics/physicsworld.cpp"
#include "sk8/code/physics/physicsprediction.cpp"
#include "sk8/code/physics/physdata.cpp"
#include "sk8/code/physics/physicsisland.cpp"
#include "sk8/code/physics/physicsinventory.cpp"
#include "sk8/code/physics/physicspidfilter.cpp"
#include "sk8/code/physics/physicalplayer.cpp"
#include "sk8/code/physics/optimizedcollision_shared.cpp"
#include "sk8/code/physics/privatephysdata.cpp"
#include "sk8/code/physics/gpqueriesjobstage.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82D06170: rw::collision::Feature::Feature (compiler-generated)
// 0x82D09110: Sk8::Physics::PhysOutConditionerExternalInput::PhysOutConditionerExternalInput (compiler-generated)
// 0x82D09160: Sk8::Physics::PhysOutConditionerExternalInput::~PhysOutConditionerExternalInput (compiler-generated)
// 0x82D094F8: Sk8::Physics::Predictor::Implementation::tTimeOfCollision::tTimeOfCollision (compiler-generated)
// 0x82D09500: EA::Jobs::SerialForEach::~SerialForEach (compiler-generated)
// 0x82D0B068: rw::collision::VolRef::operator=(const rw::collision::VolRef &) (compiler-generated)
// 0x82D0B450: rw::collision::GPTriangle::GPTriangle (compiler-generated)
// 0x82D0B4C8: Sk8::Physics::Island::RigidBodyStateInfo::RigidBodyStateInfo (compiler-generated)
// 0x82D0B780: Sk8::Physics::VolumeTypeInfo::~VolumeTypeInfo (compiler-generated)
// 0x82D0B798: Sk8::IResourceTypeInfo::IResourceTypeInfo (compiler-generated)
// 0x82D0B7C0: Sk8::Physics::AggregateTypeInfo::AggregateTypeInfo (compiler-generated)
// 0x82D0B890: Sk8::Physics::AggregateTypeInfo::~AggregateTypeInfo (compiler-generated)
// 0x82D0B918: Sk8::Physics::AssemblyDefinitionTypeInfo::AssemblyDefinitionTypeInfo (compiler-generated)
// 0x82D0B9E8: Sk8::Physics::AssemblyDefinitionTypeInfo::~AssemblyDefinitionTypeInfo (compiler-generated)
// 0x82D0BA70: Sk8::Physics::BitTableTypeInfo::BitTableTypeInfo (compiler-generated)
// 0x82D0BB48: Sk8::Physics::BitTableTypeInfo::~BitTableTypeInfo (compiler-generated)
// 0x82D0BE28: Sk8::Physics::PhysState_Grind_Boardslide::~PhysState_Grind_Boardslide (compiler-generated)
// 0x82D0BEA0: Sk8::Physics::PhysState_Grind_5050::~PhysState_Grind_5050 (compiler-generated)
// 0x82D0BF18: Sk8::Physics::PhysState_Grind_Tipslide::~PhysState_Grind_Tipslide (compiler-generated)
// 0x82D0BF90: Sk8::Physics::PhysState_Grind_5_O::~PhysState_Grind_5_O (compiler-generated)
// 0x82D0C008: Sk8::Physics::PhysState_Grind_Backslash::~PhysState_Grind_Backslash (compiler-generated)
// 0x82D0C0A8: Sk8::Physics::PhysState_SlideGround::~PhysState_SlideGround (compiler-generated)
// 0x82D0C138: Sk8::Physics::PhysState_Sleeping::~PhysState_Sleeping (compiler-generated)
// 0x82D0C200: Sk8::Physics::PhysState_Nonspecific::~PhysState_Nonspecific (compiler-generated)
// 0x82D0C290: Sk8::Physics::PhysState_FollowPath::~PhysState_FollowPath (compiler-generated)
// 0x82D0CAF0: Sk8::Physics::Reckoning::~Reckoning (compiler-generated)
// 0x82D0D7F0: rw::collision::GPInstance::operator=(const rw::collision::GPInstance &) (compiler-generated)
// 0x82D0DA80: rw::collision::rwc_FeatureIntersectionPrism::rwc_FeatureIntersectionPrism (compiler-generated)
// 0x82D0DA88: rw::collision::GPInstance::ContactPoints::PointPair::PointPair (compiler-generated)
// 0x82D0EE88: Sk8::Physics::World::ExtraVolumeData::operator=(const Sk8::Physics::World::ExtraVolumeData &) (compiler-generated)
// 0x82D0EED8: Sk8::Physics::World::ExtraVolumeData::ExtraVolumeData(const Sk8::Physics::World::ExtraVolumeData &) (compiler-generated)
// 0x82D0EF28: Sk8::Physics::Island::NetworkContact::NetworkContact (compiler-generated)
// 0x82D0EF30: Sk8::Physics::Island::RigidBodyStateInfo::RigidBodyStateInfo(const Sk8::Physics::Island::RigidBodyStateInfo &) (compiler-generated)
// 0x82D0F168: Sk8::Physics::LineTestBatch::LineTestEntry::LineTestEntry(const Sk8::Physics::LineTestBatch::LineTestEntry &) (compiler-generated)
// 0x82D0F190: rw::collision::VolRef::VolRef(const rw::collision::VolRef &) (compiler-generated)
// 0x82D0F780: eastl::fixed_vector_allocator<64,128,16,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<64,128,16,0,1,eastl::allocator> &) (compiler-generated)
// 0x82D0F7C0: Sk8::Physics::ContactInfo::operator=(const Sk8::Physics::ContactInfo &) (compiler-generated)
// 0x82D0F838: Sk8::Physics::Island::RigidBodyStateInfo::operator=(const Sk8::Physics::Island::RigidBodyStateInfo &) (compiler-generated)
// 0x82D0FA70: Sk8::Physics::LineTestBatch::LineTestEntry::operator=(const Sk8::Physics::LineTestBatch::LineTestEntry &) (compiler-generated)
// 0x82D0FF20: Sk8::Physics::Island::NetworkContact::NetworkContact(const Sk8::Physics::Island::NetworkContact &) (compiler-generated)
// 0x82D10910: Sk8::Physics::Island::NetworkContact::operator=(const Sk8::Physics::Island::NetworkContact &) (compiler-generated)
// 0x82D13C80: rw::collision::VolumeLineSegIntersectResult::operator=(const rw::collision::VolumeLineSegIntersectResult &) (compiler-generated)
// 0x82D14B68: Sk8::Physics::VolumeTypeInfo::VolumeTypeInfo (compiler-generated)
// 0x82D162B0: rw::physics::Contact::operator=(const rw::physics::Contact &) (compiler-generated)
// 0x82D16578: rw::collision::GPTriangle::operator=(const rw::collision::GPTriangle &) (compiler-generated)
// 0x82D165C0: rw::collision::GPInstance::ContactPoints::ContactPoints (compiler-generated)
// 0x82D16B70: rw::collision::VolumeLineSegIntersectResult::VolumeLineSegIntersectResult(const rw::collision::VolumeLineSegIntersectResult &) (compiler-generated)
// 0x82D17278: Sk8::Physics::Predictor::Implementation::tInternalQuery::operator=(const Sk8::Physics::Predictor::Implementation::tInternalQuery &) (compiler-generated)
// 0x82D174B8: eastl::pair<Sk8::Physics::Body const * const,Sk8::Net::Ptr<Sk8::SyncLog> >::~pair (compiler-generated)
// 0x82D27AC8: Sk8::Physics::Predictor::Implementation::tInternalQuery::tInternalQuery(const Sk8::Physics::Predictor::Implementation::tInternalQuery &) (compiler-generated)
// 0x82D27B38: Sk8::Physics::World::BoundaryData::BoundaryData(const Sk8::Physics::World::BoundaryData &) (compiler-generated)
// 0x82D28560: eastl::rbtree_node<eastl::pair<Sk8::Physics::Body const * const,Sk8::Net::Ptr<Sk8::SyncLog> > >::~rbtree_node (compiler-generated)
// 0x82D29278: eastl::set<rw::collision::Volume *,eastl::less<rw::collision::Volume *>,eastl::allocator>::~set (compiler-generated)
// 0x82D2A640: eastl::fixed_vector<rw::collision::Volume const *,128,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82D2A6B0: Sk8::Physics::World::BoundaryData::~BoundaryData (compiler-generated)
// 0x82D2AE58: xcore::xvector<Sk8::Physics::Body *,34,0>::xvector (compiler-generated)
// 0x82D2AEB0: eastl::list<Sk8::Physics::Body *,xcore::eastl_allocator<34,0> >::~list (compiler-generated)
// 0x82D2AEB8: eastl::map<rw::physics::RigidBody *,Sk8::Physics::Island::RigidBodyInfo,eastl::less<rw::physics::RigidBody *>,xcore::eastl_allocator<34,0> >::~map (compiler-generated)
// 0x82D2D150: Sk8::Physics::World::BoundaryData::operator=(const Sk8::Physics::World::BoundaryData &) (compiler-generated)
// 0x82D2E5B0: Collector<Sk8::Physics::IPhysical,7>::Collector (compiler-generated)
// 0x82D2FBC8: xcore::xlist<Sk8::Physics::Body *,34,0>::xlist (compiler-generated)
// 0x82D2FBF8: xcore::xmap<rw::physics::RigidBody *,Sk8::Physics::Island::RigidBodyInfo,34,0,eastl::less<rw::physics::RigidBody *> >::xmap (compiler-generated)
// 0x82D2FC48: xcore::xfixed_vector<Sk8::Physics::Island::NetworkContact,336,34,0,0>::xfixed_vector (compiler-generated)
// 0x82D34DD8: Sk8::PhysicalCollection::~PhysicalCollection (compiler-generated)
// 0x82D36EC0: Sk8::PhysicalCollection::PhysicalCollection (compiler-generated)
