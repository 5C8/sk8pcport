// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BB_runtime.PlasmaSDK_gamemanager: the PlasmaSDK game manager sources (games, players, connections and
/// demanglers, LAN theater and broadcast, VoIP groups, Xbox 360 sessions) compiled as one translation unit.

// The original is packages\plasmasdk\3.5.0.0\build\plasmasdk\3.5.0.0\xenon-vc-dev-debug\build\source\bb_runtime.plasmasdk_gamemanager.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/echoservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/encodable.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/gamemanager.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/gamemanagerdemangler.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/gamemanagergame.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/gamemanagerplayer.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/gamemanagerqueuedplayerlist.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/lantheaterinterceptor.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/voipgroup.cpp"
// Xbox LIVE session client: compiled on PC too, where every XSession* call of the offline XOnline layer fails
// (port/xdk_shim/xonline.h), so a LIVE session never starts.
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/xb360demangler.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/xb360session.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/gamemanagerutil.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/lanbroadcastmanager.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamemanager/xb360sessionhandler.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x833322F8: Fesl::GameManager::GameManager (compiler-generated)
// 0x83332340: Fesl::EchoServiceListener::EchoServiceListener (compiler-generated)
// 0x83332400: Fesl::HeapLinkedList<Fesl::GameManagerGameImpl>::HeapLinkedList (compiler-generated)
// 0x833324C0: plasma_eastl::fixed_list<plasma_eastl::shared_ptr<Fesl::GameManagerHostedGameImpl,plasma_eastl::allocator,plasma_eastl::smart_ptr_deleter<Fesl::GameManagerHostedGameImpl> >,4,1>::~fixed_list (compiler-generated)
// 0x833324E8: plasma_eastl::list<plasma_eastl::shared_ptr<Fesl::GameManagerHostedGameImpl,plasma_eastl::allocator,plasma_eastl::smart_ptr_deleter<Fesl::GameManagerHostedGameImpl> >,plasma_eastl::fixed_node_pool<20,4,4,0,1> >::~list (compiler-generated)
// 0x833333C8: Fesl::GameManagerGame::GameManagerGame (compiler-generated)
// 0x83333408: Fesl::GameManagerQueuedGame::GameManagerQueuedGame (compiler-generated)
// 0x83333BE0: Fesl::SystemPacketEncoder::~SystemPacketEncoder (compiler-generated)
// 0x83333D60: Fesl::PlayerSystemPacketEncoder::~PlayerSystemPacketEncoder (compiler-generated)
// 0x83333F60: Fesl::TheaterHostTransferFinishNoticeResult::~TheaterHostTransferFinishNoticeResult (compiler-generated)
// 0x833349E0: Fesl::GameManagerHostedGame::GameManagerHostedGame (compiler-generated)
// 0x83334B30: plasma_eastl::vector_map<int,bool,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,bool>,plasma_eastl::allocator> >::~vector_map (compiler-generated)
// 0x83335A20: Fesl::GameManagerPlayer::GameManagerPlayer (compiler-generated)
// 0x83335DE8: Fesl::GameManagerHostedPlayer::GameManagerHostedPlayer (compiler-generated)
// 0x83336010: Fesl::GameManagerQueuedPlayer::GameManagerQueuedPlayer (compiler-generated)
// 0x83336160: Fesl::GameManagerQueuedPlayerList::GameManagerQueuedPlayerList (compiler-generated)
// 0x83336258: Fesl::GameManagerQueuedPlayerListImpl::SortedPriorityQueue::~SortedPriorityQueue (compiler-generated)
// 0x83336698: Fesl::GameManagerConnectionFactory::GameManagerConnectionFactory (compiler-generated)
// 0x833366E0: Fesl::PacketSender::PacketSender (compiler-generated)
// 0x83336E90: Fesl::GameManagerConnectionInfo::GameManagerConnectionInfo (compiler-generated)
// 0x833394B8: Fesl::GameManagerConnection::GameManagerConnection (compiler-generated)
// 0x833394F8: Fesl::GameManagerDemanglerListener::GameManagerDemanglerListener (compiler-generated)
// 0x83339538: Fesl::InternetAddress::InternetAddress(const Fesl::InternetAddress &) (compiler-generated)
// 0x833395A8: Fesl::Encodable::Encodable(const Fesl::Encodable &) (compiler-generated)
// 0x833397D8: Fesl::LANBroadcastManagerListener::LANBroadcastManagerListener (compiler-generated)
// 0x83339958: plasma_eastl::fixed_vector<Fesl::LANTheaterInterceptor::TransactionTimer,4,1>::~fixed_vector (compiler-generated)
// 0x83339B08: Fesl::LANTheaterInterceptor::QueuedTransaction::~QueuedTransaction (compiler-generated)
// 0x83339C48: plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0>::~hash_set (compiler-generated)
// 0x83339D18: Fesl::SymmVoIPGroup::SymmVoIPGroup (compiler-generated)
// 0x83339D60: Fesl::VoIPGroup::VoIPGroup (compiler-generated)
// 0x83339E78: Fesl::GameVoIPManager::GameVoIPManager (compiler-generated)
// 0x8333A108: plasma_eastl::queue<Fesl::TypedParameters *,plasma_eastl::deque<Fesl::TypedParameters *,plasma_eastl::allocator,64> >::~queue (compiler-generated)
// 0x8333A278: Fesl::Xb360CreateSessionParams::~Xb360CreateSessionParams (compiler-generated)
// 0x8333A2A0: Fesl::Xb360SessionParameters<Fesl::Xb360CreateSessionParams,0>::~Xb360SessionParameters (compiler-generated)
// 0x8333A3F8: Fesl::Xb360JoinSessionParams::~Xb360JoinSessionParams (compiler-generated)
// 0x8333A4E8: Fesl::Xb360StartSessionParams::~Xb360StartSessionParams (compiler-generated)
// 0x8333A5E8: Fesl::Xb360AddPlayerParams::~Xb360AddPlayerParams (compiler-generated)
// 0x8333A6E8: Fesl::Xb360RemovePlayerParams::~Xb360RemovePlayerParams (compiler-generated)
// 0x8333A7D8: Fesl::Xb360EndSessionParams::~Xb360EndSessionParams (compiler-generated)
// 0x8333A900: Fesl::Xb360ModifySessionParams::~Xb360ModifySessionParams (compiler-generated)
// 0x8333A9F0: Fesl::Xb360ArbitrationRegisterParams::~Xb360ArbitrationRegisterParams (compiler-generated)
// 0x83341830: Fesl::HeapLinkedListItemRef<Fesl::DemanglerSession>::HeapLinkedListItemRef (compiler-generated)
// 0x83341878: Fesl::HeapLinkedListItemStatic<Fesl::DemanglerSession>::HeapLinkedListItemStatic (compiler-generated)
// 0x83341BE0: Fesl::HeapLinkedListItem<Fesl::DemanglerSession>::HeapLinkedListItem (compiler-generated)
// 0x833430A0: Fesl::DemanglerSession::operator=(const Fesl::DemanglerSession &) (compiler-generated)
// 0x83343110: Fesl::GameManagerPlayerImpl::operator=(const Fesl::GameManagerPlayerImpl &) (compiler-generated)
// 0x83343280: Fesl::GameManagerHostedPlayerImpl::operator=(const Fesl::GameManagerHostedPlayerImpl &) (compiler-generated)
// 0x83343398: Fesl::GameManagerGameImpl::operator=(const Fesl::GameManagerGameImpl &) (compiler-generated)
// 0x83343A10: Fesl::LANTheaterInterceptor::QueuedTransaction::operator=(const Fesl::LANTheaterInterceptor::QueuedTransaction &) (compiler-generated)
// 0x83343AF0: Fesl::GameManagerPlayer::operator=(const Fesl::GameManagerPlayer &) (compiler-generated)
// 0x83343B20: Fesl::GameManagerHostedPlayer::operator=(const Fesl::GameManagerHostedPlayer &) (compiler-generated)
// 0x83343B50: Fesl::GameManagerGame::operator=(const Fesl::GameManagerGame &) (compiler-generated)
// 0x83343B80: Fesl::GameManagerQueuedGame::operator=(const Fesl::GameManagerQueuedGame &) (compiler-generated)
// 0x83343BB0: Fesl::CommListener::operator=(const Fesl::CommListener &) (compiler-generated)
// 0x83343C20: Fesl::Xb360Session::operator=(const Fesl::Xb360Session &) (compiler-generated)
// 0x83343FB8: Fesl::HeapLinkedListBase<Fesl::GameManagerPlayerImpl>::operator=(const Fesl::HeapLinkedListBase<Fesl::GameManagerPlayerImpl> &) (compiler-generated)
// 0x8334BEA8: plasma_eastl::pair<unsigned int,plasma_eastl::fixed_list<unsigned int,32,0> >::~pair (compiler-generated)
// 0x8334BF30: Fesl::LANTheaterInterceptor::LANHostedGameInfo::~LANHostedGameInfo (compiler-generated)
// 0x8334CEE8: plasma_eastl::ref_count_sp_t<Fesl::GameManagerHostedGameImpl *,plasma_eastl::smart_ptr_deleter<Fesl::GameManagerHostedGameImpl> >::~ref_count_sp_t (compiler-generated)
// 0x833550C0: plasma_eastl::fixed_vector_allocator<12,4,4,0,1>::fixed_vector_allocator(const plasma_eastl::fixed_vector_allocator<12,4,4,0,1> &) (compiler-generated)
// 0x833551B0: Fesl::LANTheaterInterceptor::LANHostedGameInfo::LANHostedGameInfo(const Fesl::LANTheaterInterceptor::LANHostedGameInfo &) (compiler-generated)
// 0x83355278: plasma_eastl::ListNode<plasma_eastl::shared_ptr<Fesl::GameManagerHostedGameImpl,plasma_eastl::allocator,plasma_eastl::smart_ptr_deleter<Fesl::GameManagerHostedGameImpl> > >::~ListNode (compiler-generated)
// 0x83361B78: Fesl::LANTheaterInterceptor::LANHostedGameInfo::operator=(const Fesl::LANTheaterInterceptor::LANHostedGameInfo &) (compiler-generated)
