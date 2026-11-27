// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The PlasmaSDK play group manager's bulk-build unit (BB_runtime): compiles the play group sources
/// as one translation unit. Below: the compiler-generated functions the PDB attributes to it.

// The original is
// packages\plasmasdk\3.5.0.0\build\plasmasdk\3.5.0.0\xenon-vc-dev-debug\build\source\bb_runtime.plasmasdk_playgroupmanager.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/PlasmaSDK/3.5.0.0/source/playgroupmanager/playgroup.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/playgroupmanager/playgroupmanager.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/playgroupmanager/playgroupmember.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x833AAB48: Fesl::PlayGroup::PlayGroup (compiler-generated)
// 0x833AAB88: Fesl::GameManagerDataExtender::GameManagerDataExtender (compiler-generated)
// 0x833AAC48: Fesl::GameManagerListenerInternal::GameManagerListenerInternal (compiler-generated)
// 0x833AAD08: Fesl::GameBrowserListenerInternal::GameBrowserListenerInternal (compiler-generated)
// 0x833AAE38: plasma_eastl::vector_map<int,Fesl::PlayGroupMemberImpl *,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,Fesl::PlayGroupMemberImpl *>,plasma_eastl::allocator> >::~vector_map (compiler-generated)
// 0x833AB6D8: Fesl::PlayGroupManager::PlayGroupManager (compiler-generated)
// 0x833AB720: plasma_eastl::fixed_vector<Fesl::PlayGroupInfoImpl,8,1>::~fixed_vector (compiler-generated)
// 0x833AB8C8: Fesl::PlayGroupInfo::PlayGroupInfo (compiler-generated)
// 0x833ABB48: Fesl::PlayGroupMember::PlayGroupMember (compiler-generated)
// 0x833AF2A8: Fesl::PlayGroupInfoImpl::PlayGroupInfoImpl(const Fesl::PlayGroupInfoImpl &) (compiler-generated)
// 0x833AF338: Fesl::PlayGroupInfoImpl::operator=(const Fesl::PlayGroupInfoImpl &) (compiler-generated)
// 0x833AF388: plasma_eastl::fixed_vector_allocator<8,8,4,0,1>::fixed_vector_allocator(const plasma_eastl::fixed_vector_allocator<8,8,4,0,1> &) (compiler-generated)
// 0x833AF3D8: Fesl::PlayGroupInfo::PlayGroupInfo(const Fesl::PlayGroupInfo &) (compiler-generated)
// 0x833AF418: Fesl::PlayGroupInfo::operator=(const Fesl::PlayGroupInfo &) (compiler-generated)
