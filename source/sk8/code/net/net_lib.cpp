// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The net library's bulk-build unit (net_lib.obj): four data definitions the PDB gives no source
/// line, and the list of the compiler-generated functions it attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module net_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in net_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/net/net.cpp"
#include "sk8/code/net/NetListeners.cpp"
#include "sk8/code/net/NetMessageQueue.cpp"
#include "sk8/code/net/NetUtil.cpp"
#include "sk8/code/net/Impl/netofflinenetwork.cpp"
#include "sk8/code/net/Impl/NetOnlineNetwork.cpp"
#include "sk8/code/net/Impl/NetDevNetwork.cpp"
#include "sk8/code/net/Impl/netstats.cpp"
#include "sk8/code/net/Impl/NetSyncChecker.cpp"
#include "sk8/code/net/Impl/netspeedcontrol.cpp"
#include "sk8/code/net/Impl/NetCommandQueue.cpp"
#include "sk8/code/net/NetMassive.cpp"
#if defined(EA_PLATFORM_XENON)
#include "sk8/code/net/xbox2/NetPresence.cpp"
#else
#include "sk8/code/net/pc/NetPresence.cpp"   // PC twin
#endif
#if defined(EA_PLATFORM_XENON)
#include "sk8/code/net/xbox2/NetUtil.cpp"
#else
#include "sk8/code/net/pc/NetUtil.cpp"   // PC twin
#endif
#include "sk8/code/net/NetPresenceStack.cpp"
#include "sk8/code/net/NetTransactionManager.cpp"
#include "sk8/code/net/NetTransactions.cpp"
#include "sk8/code/net/NetBlobs.cpp"
#include "sk8/code/net/NetRanking.cpp"
#include "sk8/code/net/NetPlayNow.cpp"
#include "sk8/code/net/NetTest.cpp"
#include "sk8/code/net/NetAchievements.cpp"
#include "sk8/code/net/NetProgression.cpp"
#include "sk8/code/net/NetJuice.cpp"
#include "sk8/code/net/NetConfig.cpp"
#include "sk8/code/net/NetUploadable.cpp"
#include "sk8/code/net/NetHttpFile.cpp"

// The definitions the PDB gives this unit without a source line are in their sources: kMaxLagTime,
// kStatsUpdateTime, kClientType and gNetAllocator to sk8/code/net/NetUtil.cpp.

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82CBC468: Fesl::ConnectionListener::ConnectionListener (compiler-generated)
// 0x82CBC480: Fesl::GameBrowserListener::GameBrowserListener (compiler-generated)
// 0x82CBC498: Fesl::GameManagerListener::GameManagerListener (compiler-generated)
// 0x82CBC4B0: Fesl::CommListener::CommListener (compiler-generated)
// 0x82CBC4C8: Fesl::AssociationManagerListener::AssociationManagerListener (compiler-generated)
// 0x82CBC4E0: Fesl::AchievementManagerListener::AchievementManagerListener (compiler-generated)
// 0x82CBF9B8: Sk8::Net::IEventBroadcaster::IEventBroadcaster (compiler-generated)
// 0x82CBF9D0: Fesl::Xb360CreateAccountParameters::~Xb360CreateAccountParameters (compiler-generated)
// 0x82CC0CE0: Sk8::Net::CastPtr<Sk8::Net::Message_Broadcasted>::~CastPtr (compiler-generated)
// 0x82CC0D50: Sk8::Net::InboundMessageQueue::MessageData::MessageData (compiler-generated)
// 0x82CC0D60: Sk8::Net::InboundMessageQueue::MessageData::~MessageData (compiler-generated)
// 0x82CC0DD0: Sk8::Net::AutoPtr<Sk8::Net::Message_Broadcast>::~AutoPtr (compiler-generated)
// 0x82CC1768: Sk8::INetwork::INetwork (compiler-generated)
// 0x82CC1858: Sk8::Net::Stats::~Stats (compiler-generated)
// 0x82CC19A8: Sk8::Net::OnlineNetwork::MissedSync::~MissedSync (compiler-generated)
// 0x82CC4830: Fesl::BlobGetBlobInfoResult::~BlobGetBlobInfoResult (compiler-generated)
// 0x82CC8220: Sk8::Net::HttpFileDevice::~HttpFileDevice (compiler-generated)
// 0x82CCA020: eastl::pair<Sk8::Net::Ptr<Sk8::Net::ITransaction>,Sk8::Net::IEventListener *>::pair(const eastl::pair<Sk8::Net::Ptr<Sk8::Net::ITransaction>,Sk8::Net::IEventListener *> &) (compiler-generated)
// 0x82CCA070: Sk8::Net::OnlineNetwork::MissedSync::MissedSync(const Sk8::Net::OnlineNetwork::MissedSync &) (compiler-generated)
// 0x82CCA0C0: eastl::fixed_vector_allocator<268,10,4,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<268,10,4,0,1,eastl::allocator> &) (compiler-generated)
// 0x82CCA0E0: Sk8::Net::InboundMessageQueue::MessageData::MessageData(const Sk8::Net::InboundMessageQueue::MessageData &) (compiler-generated)
// 0x82CCD310: Sk8::Net::DefConnectionListener::~DefConnectionListener (compiler-generated)
// 0x82CCD3B0: Sk8::Net::DefGameBrowserListener::~DefGameBrowserListener (compiler-generated)
// 0x82CCD468: Sk8::Net::DefGameManagerListener::~DefGameManagerListener (compiler-generated)
// 0x82CCD558: Sk8::Net::DefMessengerListener::~DefMessengerListener (compiler-generated)
// 0x82CCD590: Sk8::Net::DefAssociationManagerListener::~DefAssociationManagerListener (compiler-generated)
// 0x82CCFAB8: Sk8::Net::IPresenceHandle::IPresenceHandle (compiler-generated)
// 0x82CCFC40: Sk8::Net::OutputEvent_OnTransactionComplete::~OutputEvent_OnTransactionComplete (compiler-generated)
// 0x82CD05D0: Sk8::Net::IOnlineTest::IOnlineTest (compiler-generated)
// 0x82CD0628: Sk8::Net::IOnlineTest::~IOnlineTest (compiler-generated)
// 0x82CD0760: Sk8::Net::Test_AdidasClear::~Test_AdidasClear (compiler-generated)
// 0x82CD0810: Sk8::Net::Test_GetStats::~Test_GetStats (compiler-generated)
// 0x82CD0890: Sk8::Net::Test_WatchFriendsGame::~Test_WatchFriendsGame (compiler-generated)
// 0x82CD0910: Sk8::Net::Test_WatchGameTopRanked::~Test_WatchGameTopRanked (compiler-generated)
// 0x82CD0990: Sk8::Net::Test_WatchGameMostPopular::~Test_WatchGameMostPopular (compiler-generated)
// 0x82CD0A10: Sk8::Net::Test_WatchGameRanked::~Test_WatchGameRanked (compiler-generated)
// 0x82CD0A90: Sk8::Net::Test_WatchGameUnranked::~Test_WatchGameUnranked (compiler-generated)
// 0x82CD0B10: Sk8::Net::Test_WatchGameFreeSkate::~Test_WatchGameFreeSkate (compiler-generated)
// 0x82CD0D58: Sk8::Net::Test_GetFriendsList::~Test_GetFriendsList (compiler-generated)
// 0x82CD0DD0: Sk8::Net::Test_PlayHistory::~Test_PlayHistory (compiler-generated)
// 0x82CD0FE0: Sk8::Net::Test_UpdateAccountInfo::~Test_UpdateAccountInfo (compiler-generated)
// 0x82CD1268: Sk8::Net::Test_GetAccountInfo::~Test_GetAccountInfo (compiler-generated)
// 0x82CD1368: Sk8::Net::Test_Telemetry::~Test_Telemetry (compiler-generated)
// 0x82CD14A8: Sk8::Net::Test_SetProgression::~Test_SetProgression (compiler-generated)
// 0x82CD1690: Sk8::Net::Test_LookupProgression::~Test_LookupProgression (compiler-generated)
// 0x82CD1770: Sk8::Net::Test_Announcements::~Test_Announcements (compiler-generated)
// 0x82CD17F0: Sk8::Net::Test_StreamPainterChallenges::~Test_StreamPainterChallenges (compiler-generated)
// 0x82CD1870: Sk8::Net::Test_360_ExportOTSKeys::~Test_360_ExportOTSKeys (compiler-generated)
// 0x82CD1908: Sk8::Net::Test_360_ShowAchievements::~Test_360_ShowAchievements (compiler-generated)
// 0x82CD1910: Sk8::Net::Test_FileUpload::Test_FileUpload (compiler-generated)
// 0x82CD19B8: Sk8::Net::Test_FileDownload::Test_FileDownload (compiler-generated)
// 0x82CD1A68: Sk8::Net::Test_FileUpload::~Test_FileUpload (compiler-generated)
// 0x82CD1A70: Sk8::Net::Test_FileDownload::~Test_FileDownload (compiler-generated)
// 0x82CD4130: eastl::rbtree_node<eastl::pair<__int64 const ,Sk8::Net::Ptr<Sk8::Net::CommandQueue> > >::~rbtree_node (compiler-generated)
// 0x82CD6030: Sk8::Net::IDownloadable::IDownloadable (compiler-generated)
// 0x82CD6088: Sk8::Net::IDownloadable::~IDownloadable (compiler-generated)
// 0x82CD6158: Sk8::Flow::StateMessage_FindAndWatchGame::~StateMessage_FindAndWatchGame (compiler-generated)
// 0x82CD61C0: Sk8::Flow::StateMessage_UploadFile::~StateMessage_UploadFile (compiler-generated)
// 0x82CD62D0: Sk8::Flow::StateMessage_DownloadContent::~StateMessage_DownloadContent (compiler-generated)
// 0x82CD6EE0: Sk8::Net::OutputEvent_FriendList::~OutputEvent_FriendList (compiler-generated)
// 0x82CD6F00: Sk8::Net::OutputEvent_PlayersSkatingWith::~OutputEvent_PlayersSkatingWith (compiler-generated)
// 0x82CD9018: eastl::vector_multimap<assman::cAssetID,pegasus::tMassiveData::tEntity const *,eastl::less<assman::cAssetID>,eastl::allocator,eastl::vector<eastl::pair<assman::cAssetID,pegasus::tMassiveData::tEntity const *>,eastl::allocator> >::~vector_multimap (compiler-generated)
// 0x82CDA0A0: Sk8::TestUploadable::~TestUploadable (compiler-generated)
// 0x82CDA548: Sk8::Net::Test_AdidasOffer::~Test_AdidasOffer (compiler-generated)
// 0x82CDDEA0: Sk8::Net::InboundMessageQueue::MessageData::operator=(const Sk8::Net::InboundMessageQueue::MessageData &) (compiler-generated)
// 0x82CE0A08: eastl::fixed_vector<__int64,100,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82CE0A38: Sk8::Net::DefAchievementManagerListener::~DefAchievementManagerListener (compiler-generated)
// 0x82CE0B20: Sk8::Net::Transaction_UpdateAccountInfo::~Transaction_UpdateAccountInfo (compiler-generated)
// 0x82CE0C10: Sk8::Net::Transaction_GetAccountInfo::~Transaction_GetAccountInfo (compiler-generated)
// 0x82CE0EB0: Sk8::Net::OutputEvent_GameList::~OutputEvent_GameList (compiler-generated)
// 0x82CE0EE0: Sk8::Net::OutputEvent_LobbyList::~OutputEvent_LobbyList (compiler-generated)
// 0x82CE1280: Sk8::Net::OfflineNetwork::~OfflineNetwork (compiler-generated)
// 0x82CE1630: Sk8::Net::CommandQueue::CommandInfo::~CommandInfo (compiler-generated)
// 0x82CE1F18: Sk8::Net::Transaction_UpdateRecentSkaterUserIds::~Transaction_UpdateRecentSkaterUserIds (compiler-generated)
// 0x82CE2350: Sk8::Net::Transaction_GetUserProfile::~Transaction_GetUserProfile (compiler-generated)
// 0x82CE2590: Sk8::Net::Transaction_GetSkillForOwners::~Transaction_GetSkillForOwners (compiler-generated)
// 0x82CE26C0: Sk8::Net::Transaction_GetUserRankingSummary::~Transaction_GetUserRankingSummary (compiler-generated)
// 0x82CE27F0: Sk8::Net::Transaction_GetSkillOverallStatsForTopNUsers::~Transaction_GetSkillOverallStatsForTopNUsers (compiler-generated)
// 0x82CE4210: Sk8::Net::OnlineNetwork::MissedSync::operator=(const Sk8::Net::OnlineNetwork::MissedSync &) (compiler-generated)
// 0x82CE56D0: eastl::list<Sk8::Net::PresenceManager::Update,eastl::fixed_node_pool<24,16,4,0,1,eastl::allocator> >::~list (compiler-generated)
// 0x82CE6610: Sk8::Net::Transaction_GetAnnouncements::Announcement::Announcement (compiler-generated)
// 0x82CE6708: Sk8::Net::Transaction_GetOverallStatsForUsers::~Transaction_GetOverallStatsForUsers (compiler-generated)
// 0x82CE6888: Sk8::Net::Transaction_GetSkillOverallStatsForUsers::~Transaction_GetSkillOverallStatsForUsers (compiler-generated)
// 0x82CE6C98: Sk8::Net::Test_GrantOfflineAchievement::~Test_GrantOfflineAchievement (compiler-generated)
// 0x82CE6F38: Sk8::Net::Test_GetMyProgression::~Test_GetMyProgression (compiler-generated)
// 0x82CE7088: Sk8::Net::ServerMapping::~ServerMapping (compiler-generated)
// 0x82CE8538: Sk8::Net::ServerMapping::operator=(const Sk8::Net::ServerMapping &) (compiler-generated)
// 0x82CE9AB8: eastl::fixed_list<Sk8::Net::PresenceManager::Update,16,1,eastl::allocator>::~fixed_list (compiler-generated)
// 0x82CE9BB0: Sk8::Net::CommandQueue::~CommandQueue (compiler-generated)
// 0x82CE9BF8: eastl::map<unsigned int,Sk8::Net::Ptr<Sk8::SyncLog>,eastl::less<unsigned int>,eastl::allocator>::~map (compiler-generated)
// 0x82CE9DD8: Sk8::Net::DevNetwork::~DevNetwork (compiler-generated)
// 0x82CEACA0: Sk8::Net::ServerMapping::ServerMapping (compiler-generated)
// 0x82CEB048: Sk8::Net::ServerMapping::ServerMapping(const Sk8::Net::ServerMapping &) (compiler-generated)
// 0x82CEC830: Sk8::Net::PresenceManager::~PresenceManager (compiler-generated)
// 0x82CEC900: eastl::fixed_map<__int64,Sk8::Net::Ptr<Sk8::Net::CommandQueue>,6,1,eastl::less<__int64>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x82CECCF0: Sk8::Net::PresenceHandleImpl::~PresenceHandleImpl (compiler-generated)
// 0x82CF6A88: Sk8::Net::Config::~Config (compiler-generated)
// 0x82CF6EF8: Sk8::Net::SyncChecker::~SyncChecker (compiler-generated)
// 0x82CFA908: Sk8::Net::CommandQueue::CommandInfo::CommandInfo(const Sk8::Net::CommandQueue::CommandInfo &) (compiler-generated)
