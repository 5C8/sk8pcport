// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The collision library's bulk-build unit (collision_lib.obj): the compiler-generated functions
/// the PDB attributes to it.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module collision_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in collision_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/physics/collision/customcollision.cpp"
#include "sk8/code/physics/collision/grinddata.cpp"
#include "sk8/code/physics/collision/grindcollision.cpp"
#include "sk8/code/physics/collision/grindgeometry.cpp"
#include "sk8/code/physics/collision/grindprediction.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82D49928: Sk8::Physics::GrindPrimitive::operator=(const Sk8::Physics::GrindPrimitive &) (compiler-generated)
// 0x82D49950: Sk8::Physics::CustomCollisionInfo::operator=(const Sk8::Physics::CustomCollisionInfo &) (compiler-generated)
// 0x82D49960: Sk8::Physics::CustomCollisionInfo::CustomCollisionInfo(const Sk8::Physics::CustomCollisionInfo &) (compiler-generated)
// 0x82D499A8: Sk8::Physics::GrindGeometry::GrindGeometry(const Sk8::Physics::GrindGeometry &) (compiler-generated)
// 0x82D49F70: eastl::pair<Sk8::Physics::GrindPrimitive,AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> >::pair(const eastl::pair<Sk8::Physics::GrindPrimitive,AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> > &) (compiler-generated)
// 0x82D4AC40: Sk8::Physics::GrindCollTestResult::GrindCollTestResult (compiler-generated)
// 0x82D4AC60: Sk8::Physics::GrindCollTestResult::GrindCollTestResult(const Sk8::Physics::GrindCollTestResult &) (compiler-generated)
// 0x82D4AC98: Sk8::Physics::GrindCollTestResultPair::GrindCollTestResultPair (compiler-generated)
// 0x82D4ACD0: Sk8::Physics::GrindCollTestResultPair::GrindCollTestResultPair(const Sk8::Physics::GrindCollTestResultPair &) (compiler-generated)
// 0x82D4AD48: Sk8::Physics::GrindGeometryAnalyzer::CollResultsArray::CollResultsArray (compiler-generated)
// 0x82D4E6F8: xcore::xvector<eastl::pair<Sk8::Physics::GrindPrimitive,AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> >,34,0>::xvector (compiler-generated)
// 0x82D4F908: eastl::hash_map<unsigned __int64,Sk8::Physics::GrindData::Implementation::AssetRecord *,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,xcore::eastl_allocator<34,0>,0>::~hash_map (compiler-generated)
// 0x82D502D8: xcore::xhash_map<unsigned __int64,Sk8::Physics::GrindData::Implementation::AssetRecord *,34,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0>::xhash_map (compiler-generated)
