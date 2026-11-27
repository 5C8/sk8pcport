// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BB_runtime.PlasmaSDK_communicator: the PlasmaSDK communicator sources (user lists, text
/// messages, the communicator, its users, the Plasma users and their manager) compiled as one
/// translation unit.

// The original is
// packages\plasmasdk\3.5.0.0\build\plasmasdk\3.5.0.0\xenon-vc-dev-debug\build\source\bb_runtime.plasmasdk_communicator.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/PlasmaSDK/3.5.0.0/source/communicator/commlist.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/communicator/commmessage.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/communicator/communicator.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/communicator/commuser.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/communicator/plasmauser.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/communicator/plasmausermanager.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x83375318: Fesl::CommTextMessage::CommTextMessage (compiler-generated)
// 0x83375AA0: Fesl::CommunicatorImpl360::~CommunicatorImpl360 (compiler-generated)
// 0x83375CB8: Fesl::Communicator::Communicator (compiler-generated)
// 0x83375D00: Fesl::CommFriendListImpl::CommFriendListImpl (compiler-generated)
// 0x83375DE0: Fesl::HeapLinkedList<Fesl::CommGameInviteUserImpl>::HeapLinkedList (compiler-generated)
// 0x83375E28: Fesl::CommBlockListImpl::CommBlockListImpl (compiler-generated)
// 0x83375EB0: Fesl::CommRecentPlayersListImpl::CommRecentPlayersListImpl (compiler-generated)
// 0x83375F40: Fesl::CommMessageMasterListImpl::CommMessageMasterListImpl (compiler-generated)
// 0x83376000: Fesl::CommMessageSubListImpl::CommMessageSubListImpl (compiler-generated)
// 0x83376048: Fesl::CommFoundUserListImpl::CommFoundUserListImpl (compiler-generated)
// 0x833760E0: Fesl::CommFriendListImpl::~CommFriendListImpl (compiler-generated)
// 0x83376108: Fesl::CommUserListBase<Fesl::CommFriendImpl360,Fesl::CommFriend,Fesl::CommFriendList>::CommUserListBase (compiler-generated)
// 0x83376220: Fesl::CommBlockListImpl::~CommBlockListImpl (compiler-generated)
// 0x833762E8: Fesl::CommRecentPlayersListImpl::~CommRecentPlayersListImpl (compiler-generated)
// 0x83376428: Fesl::CommMessageMasterListImpl::~CommMessageMasterListImpl (compiler-generated)
// 0x83376450: Fesl::CommMessageListImpl::CommMessageListImpl (compiler-generated)
// 0x833764A0: Fesl::CommMessageListImpl::~CommMessageListImpl (compiler-generated)
// 0x833765A8: Fesl::CommMessageSubListImpl::~CommMessageSubListImpl (compiler-generated)
// 0x83376620: Fesl::CommFoundUserListImpl::~CommFoundUserListImpl (compiler-generated)
// 0x833766E8: Fesl::CommFriendList::CommFriendList (compiler-generated)
// 0x83376840: Fesl::CommBlockList::CommBlockList (compiler-generated)
// 0x83376998: Fesl::CommRecentPlayersList::CommRecentPlayersList (compiler-generated)
// 0x83376AF0: Fesl::CommMessageList::CommMessageList (compiler-generated)
// 0x83376BF0: Fesl::CommUserList::CommUserList (compiler-generated)
// 0x83376F28: Fesl::CommunicatorImpl::CommunicatorPresenceMediator::~CommunicatorPresenceMediator (compiler-generated)
// 0x83377948: Fesl::PlasmaUserMediator::PlasmaUserMediator (compiler-generated)
// 0x83378BE0: Fesl::CommFriend::CommFriend (compiler-generated)
// 0x83378EF0: Fesl::CommGameInviteUser::CommGameInviteUser (compiler-generated)
// 0x83378F30: Fesl::CommMessageUser::CommMessageUser (compiler-generated)
// 0x83378F70: Fesl::CommPresenceUser::CommPresenceUser (compiler-generated)
// 0x83379548: Fesl::CommBlockedUser::CommBlockedUser (compiler-generated)
// 0x833798B8: Fesl::CommRecentPlayer::CommRecentPlayer (compiler-generated)
// 0x83379E90: Fesl::CommLocalUser::CommLocalUser (compiler-generated)
// 0x8337A0D8: Fesl::PlasmaUser::PlasmaUser (compiler-generated)
// 0x8337AC78: Fesl::PlasmaUserManager::PlasmaUserManager (compiler-generated)
// 0x8337EA98: plasma_eastl::fixed_vector<Fesl::PlasmaUserManagerListener *,8,1>::~fixed_vector (compiler-generated)
// 0x83382588: Fesl::HeapLinkedListItemRef<Fesl::CommTextMessageImpl>::HeapLinkedListItemRef (compiler-generated)
// 0x833825D0: Fesl::HeapLinkedListItemStatic<Fesl::CommTextMessageImpl>::HeapLinkedListItemStatic (compiler-generated)
// 0x833828A8: Fesl::HeapLinkedListItem<Fesl::CommTextMessageImpl>::HeapLinkedListItem (compiler-generated)
// 0x83384808: Fesl::CommTextMessageImpl::operator=(const Fesl::CommTextMessageImpl &) (compiler-generated)
// 0x833848E0: Fesl::PlasmaUserImpl::operator=(const Fesl::PlasmaUserImpl &) (compiler-generated)
// 0x83384A70: Fesl::PlasmaUserManagerImpl::SyncTask::SyncTask (compiler-generated)
// 0x83384AA8: Fesl::CommGameInviteUserImpl::operator=(const Fesl::CommGameInviteUserImpl &) (compiler-generated)
// 0x83384B58: Fesl::CommMessageUserImpl::operator=(const Fesl::CommMessageUserImpl &) (compiler-generated)
// 0x83384FE0: Fesl::CommTextMessage::operator=(const Fesl::CommTextMessage &) (compiler-generated)
// 0x83385010: Fesl::PlasmaUser::operator=(const Fesl::PlasmaUser &) (compiler-generated)
// 0x83385050: Fesl::CommMessageSubListImpl::operator=(const Fesl::CommMessageSubListImpl &) (compiler-generated)
// 0x83385190: Fesl::CommPresenceUser::operator=(const Fesl::CommPresenceUser &) (compiler-generated)
// 0x833851C0: Fesl::CommMessageListImpl::operator=(const Fesl::CommMessageListImpl &) (compiler-generated)
// 0x83385210: Fesl::CommMessageList::operator=(const Fesl::CommMessageList &) (compiler-generated)
// 0x83385280: Fesl::HeapLinkedListBase<Fesl::CommTextMessageImpl>::operator=(const Fesl::HeapLinkedListBase<Fesl::CommTextMessageImpl> &) (compiler-generated)
// 0x83385868: Fesl::CommFriendImpl360::CommFriendImpl360 (compiler-generated)
// 0x83385A38: Fesl::CommFriendImpl360::operator=(const Fesl::CommFriendImpl360 &) (compiler-generated)
// 0x83385A78: Fesl::CommBlockedUserImpl::operator=(const Fesl::CommBlockedUserImpl &) (compiler-generated)
// 0x83385AD8: Fesl::CommRecentPlayerImpl::operator=(const Fesl::CommRecentPlayerImpl &) (compiler-generated)
// 0x83385B38: Fesl::CommFriendImpl::operator=(const Fesl::CommFriendImpl &) (compiler-generated)
// 0x83385BB8: Fesl::CommBlockedUser::operator=(const Fesl::CommBlockedUser &) (compiler-generated)
// 0x83385BE8: Fesl::CommRecentPlayer::operator=(const Fesl::CommRecentPlayer &) (compiler-generated)
// 0x83385C28: Fesl::CommFriend::operator=(const Fesl::CommFriend &) (compiler-generated)
// 0x83385CE0: Fesl::CommGameInviteUser::operator=(const Fesl::CommGameInviteUser &) (compiler-generated)
// 0x83385D10: Fesl::CommMessageUser::operator=(const Fesl::CommMessageUser &) (compiler-generated)
