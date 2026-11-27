// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The PlasmaSDK club manager's bulk-build unit (BB_runtime): compiles the club manager sources as
/// one translation unit. Below: the compiler-generated functions the PDB attributes to it.

// The original is
// packages\plasmasdk\3.5.0.0\build\plasmasdk\3.5.0.0\xenon-vc-dev-debug\build\source\bb_runtime.plasmasdk_clubmanager.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/PlasmaSDK/3.5.0.0/source/clubmanager/club.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/clubmanager/clubmanager.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/clubmanager/clubmember.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x83395178: Fesl::Club::Club (compiler-generated)
// 0x83395A98: Fesl::MyClub::MyClub (compiler-generated)
// 0x83395AD8: Fesl::HeapLinkedList<Fesl::MyClubMemberImpl>::HeapLinkedList (compiler-generated)
// 0x83396510: Fesl::ClubManager::ClubManager (compiler-generated)
// 0x83396558: Fesl::CommListenerInternal::CommListenerInternal (compiler-generated)
// 0x83396918: Fesl::ClubManagerImpl::ClubMediator::~ClubMediator (compiler-generated)
// 0x83397050: Fesl::ClubInvite::ClubInvite (compiler-generated)
// 0x83397210: Fesl::ClubRequest::ClubRequest (compiler-generated)
// 0x833973B8: Fesl::ClubMember::ClubMember (compiler-generated)
// 0x83397B58: Fesl::MyClubMember::MyClubMember (compiler-generated)
// 0x83397D08: Fesl::PendingClubMember::PendingClubMember (compiler-generated)
// 0x8339AF38: plasma_eastl::fixed_vector<Fesl::ClubListener *,8,1>::~fixed_vector (compiler-generated)
// 0x8339D888: Fesl::HeapLinkedListItemRef<Fesl::MyClubMemberImpl>::HeapLinkedListItemRef (compiler-generated)
// 0x8339D8D0: Fesl::HeapLinkedListItemStatic<Fesl::MyClubMemberImpl>::HeapLinkedListItemStatic (compiler-generated)
// 0x8339DC88: Fesl::HeapLinkedListItem<Fesl::MyClubMemberImpl>::HeapLinkedListItem (compiler-generated)
// 0x8339F0B0: Fesl::MyClubMemberImpl::operator=(const Fesl::MyClubMemberImpl &) (compiler-generated)
// 0x8339F150: Fesl::PendingClubMemberImpl::operator=(const Fesl::PendingClubMemberImpl &) (compiler-generated)
// 0x8339F1C0: Fesl::ClubImpl::operator=(const Fesl::ClubImpl &) (compiler-generated)
// 0x8339F408: Fesl::MyClubImpl::operator=(const Fesl::MyClubImpl &) (compiler-generated)
// 0x8339F680: Fesl::ClubInviteImpl::operator=(const Fesl::ClubInviteImpl &) (compiler-generated)
// 0x8339F758: Fesl::ClubRequestImpl::operator=(const Fesl::ClubRequestImpl &) (compiler-generated)
// 0x8339F810: Fesl::MyClubMember::operator=(const Fesl::MyClubMember &) (compiler-generated)
// 0x8339F8C8: Fesl::PendingClubMember::operator=(const Fesl::PendingClubMember &) (compiler-generated)
// 0x8339F8F8: Fesl::Club::operator=(const Fesl::Club &) (compiler-generated)
// 0x8339F928: Fesl::MyClub::operator=(const Fesl::MyClub &) (compiler-generated)
// 0x8339F9D8: Fesl::ClubInvite::operator=(const Fesl::ClubInvite &) (compiler-generated)
// 0x8339FA08: Fesl::ClubRequest::operator=(const Fesl::ClubRequest &) (compiler-generated)
// 0x8339FA38: Fesl::HeapLinkedListBase<Fesl::MyClubMemberImpl>::operator=(const Fesl::HeapLinkedListBase<Fesl::MyClubMemberImpl> &) (compiler-generated)
