// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The particle presentation library's bulk-build unit (particlepresentation_lib.obj): the list of
/// the compiler-generated functions the PDB attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module particlepresentation_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in particlepresentation_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/presentation/particle/particlepresentity.cpp"
#include "sk8/code/presentation/particle/ParticlePresentation.cpp"
#include "sk8/code/presentation/particle/ParticleDefManager.cpp"
#include "sk8/code/presentation/particle/WaypointManager.cpp"
#include "sk8/code/presentation/particle/ParticleManager.cpp"
#include "sk8/code/presentation/particle/skaterparticlemanager.cpp"
#include "sk8/code/presentation/particle/worldparticlemanager.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82E3C128: Sk8::Particle::SkaterPSData::SkaterPSData (compiler-generated)
// 0x82E40428: eastl::fixed_vector<Sk8::cParticlePresEntity *,64,0,xcore::eastl_allocator<33,0> >::~fixed_vector (compiler-generated)
// 0x82E41990: eastl::hash_map<unsigned __int64,int,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,xcore::eastl_allocator<33,0>,0>::~hash_map (compiler-generated)
// 0x82E42320: xcore::xfixed_vector<Sk8::cParticlePresEntity *,64,33,0,0>::xfixed_vector (compiler-generated)
// 0x82E42730: eastl::set<KDObjDist<Sk8::util::tListProxy<pegasus::tWayPoint> >,eastl::less<KDObjDist<Sk8::util::tListProxy<pegasus::tWayPoint> > >,eastl::fixed_node_pool<24,256,4,0,1,eastl::allocator> >::~set (compiler-generated)
// 0x82E42D08: xcore::xhash_map<unsigned __int64,int,33,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0>::xhash_map (compiler-generated)
// 0x82E42DD0: eastl::fixed_hash_map<enum Sk8::Particle::eParticleDef,Sk8::Particle::tParticleDef,38,39,0,Sk8::Particle::eParticleDef_hash,eastl::equal_to<enum Sk8::Particle::eParticleDef>,0,xcore::eastl_allocator<33,0> >::~fixed_hash_map (compiler-generated)
// 0x82E438C0: eastl::fixed_set<KDObjDist<Sk8::util::tListProxy<pegasus::tWayPoint> >,256,1,eastl::less<KDObjDist<Sk8::util::tListProxy<pegasus::tWayPoint> > > >::~fixed_set (compiler-generated)
// 0x82E43C80: xcore::xfixed_hash_map<enum Sk8::Particle::eParticleDef,Sk8::Particle::tParticleDef,33,0,38,39,0,Sk8::Particle::eParticleDef_hash,eastl::equal_to<enum Sk8::Particle::eParticleDef>,0>::xfixed_hash_map (compiler-generated)
