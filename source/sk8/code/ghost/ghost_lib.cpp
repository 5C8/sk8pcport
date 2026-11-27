// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ghost_lib: the ghost skater sources (ghost, its command proxy, its phantom bodies) compiled as one
/// translation unit.

// The original is sk8\code\ghost\ghost_lib.cpp (PDB), built with the game's precompiled header. The
// include order is the one the binary shows (Rewrite\bulkunits.tsv).
#include "sk8/code/ghost/Ghost.cpp"
#include "sk8/code/ghost/GhostProxy.cpp"
#include "sk8/code/ghost/Phantom.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82A5F1E0: Sk8::SkeletonContactsData::SkeletonContactsData (compiler-generated)
// 0x82A5F1E8: Sk8::SkateboardContactsData::SkateboardContactsData (compiler-generated)
// 0x82A5F3F0: Sk8::ICommandProxy::ICommandProxy (compiler-generated)
// 0x82A5F408: Sk8::ContactData::ContactData (compiler-generated)
// 0x82A605A0: Sk8::GhostProxy::~GhostProxy (compiler-generated)
// 0x82A60618: rw::collision::Volume::operator=(const rw::collision::Volume &) (compiler-generated)
// 0x82A618E0: eastl::pair<unsigned int const ,Sk8::Net::Ptr<Sk8::SyncLog> >::pair(const eastl::pair<unsigned int const ,Sk8::Net::Ptr<Sk8::SyncLog> > &) (compiler-generated)
// 0x82A62CA8: eastl::rbtree_node<eastl::pair<unsigned int const ,Sk8::Net::Ptr<Sk8::SyncLog> > >::~rbtree_node (compiler-generated)
// 0x82A64698: eastl::fixed_vector<Sk8::Phantom *,7,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82A65A18: eastl::map<unsigned int,Sk8::Net::Ptr<Sk8::SyncLog>,eastl::less<unsigned int>,eastl::fixed_node_pool<24,60,4,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x82A66348: Sk8::PhantomSkeleton::~PhantomSkeleton (compiler-generated)
// 0x82A66430: Sk8::PhantomSkateboard::~PhantomSkateboard (compiler-generated)
// 0x82A664A0: eastl::fixed_map<unsigned int,Sk8::Net::Ptr<Sk8::SyncLog>,60,1,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
