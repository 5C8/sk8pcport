// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The PlasmaSDK main bulk-build unit (BB_runtime): the plasma_eastl data the PDB gives no source line,
/// and the list of the compiler-generated functions it attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives module
// BB_runtime.PlasmaSDK_main.cpp (PlasmaSDK.lib) the sources below (DBI module source list). Order: the address of each
// member's first function in the module's line table (a bulk unit emits its members' code in
// include order); members with no code there sit at their alphabetical place. On the Xbox these
// sources were one translation unit: file statics are shared and the dynamic initializers run in
// this order.
#include "packages/PlasmaSDK/3.5.0.0/source/accountservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/achievementservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/address.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/alloc.cpp"
#include "packages/PlasmaSDK/3.5.0.0/packages/eastl/source/allocator.cpp"   // no code in the final build
#include "packages/PlasmaSDK/3.5.0.0/source/ariesconn.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/ariesudp.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/associationservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/attachmentmap.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/attributemap.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/blobservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/chunkservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/clubservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/connectservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/contentservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/date.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/debug.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/domainpartition.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/extensiblemessageservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/feedbackservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/feslgeneral.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/feslstats.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/findplayerservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/fsm.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamesummaryservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/heapstore.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/httpfileservice.cpp"
#if defined(SK8_ONLINE)
#include "hub/hubsingle_pc.cpp"   // PC twin: online play over the port's server (port/online)
#else
#include "packages/PlasmaSDK/3.5.0.0/source/hubsingle.cpp"
#endif
#include "packages/PlasmaSDK/3.5.0.0/source/messengerservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/naming.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/owner.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/playnowservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/presenceservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/profanityfilterservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/rankingservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/recordservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/service.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/servicehub.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/statemachine.cpp"
#include "packages/PlasmaSDK/3.5.0.0/packages/eastl/source/string.cpp"   // no code in the final build
#include "packages/PlasmaSDK/3.5.0.0/source/subscriptionservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/telemetrymanager.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/theaterservice.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/threads.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/PlasmaSDK/3.5.0.0/source/threadsxb360.cpp"
#else
#include "packages/PlasmaSDK/3.5.0.0/source/threadswin.cpp"   // PC twin
#endif
#include "packages/PlasmaSDK/3.5.0.0/source/titleparameters.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/transaction.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/transactionkind.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/transactor.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/transactorpacketizefeslconn.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/transactorpacketizemessengerconn.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/transactorpacketizetheaterconn.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/transactorpacketizeudp.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/util.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/xb360messengerinterceptor.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/xb360profanityfilterinterceptor.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/xb360util.cpp"
#include "packages/PlasmaSDK/3.5.0.0/packages/eastl/source/assert.cpp"
#include "packages/PlasmaSDK/3.5.0.0/packages/eastl/source/fixed_pool.cpp"
#include "packages/PlasmaSDK/3.5.0.0/packages/eastl/source/hashtable.cpp"
#include "packages/PlasmaSDK/3.5.0.0/packages/eastl/source/intrusive_list.cpp"
#include "packages/PlasmaSDK/3.5.0.0/packages/eastl/source/red_black_tree.cpp"

// The definitions the PDB gives this unit without a source line are in their sources:
// plasma_eastl::gEmptyString to packages/PlasmaSDK/3.5.0.0/packages/eastl/source/string.cpp.

// The unit's Fesl constants were moved to their sources by .data/.rdata order: CONTENT_ATTR_* to
// contentservice.cpp (plasma49); ASSOCIATION_TYPE_* to associationservice.cpp, EXTENSIBLE_MESSAGE_KIND and
// the EXTENSIBLE_MESSAGE_* strings to extensiblemessageservice.cpp, PROFANITY_FILTER_KIND to
// profanityfilterservice.cpp (plasma50).

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x832539E0: Fesl::Service::Service (compiler-generated)
// 0x83255920: Fesl::AccountServiceInternal::AccountServiceInternal (compiler-generated)
// 0x83255968: Fesl::AccountServiceImpl::~AccountServiceImpl (compiler-generated)
// 0x832559C8: Fesl::AccountServiceInternal::~AccountServiceInternal (compiler-generated)
// 0x83255A40: Fesl::AccountService::AccountService (compiler-generated)
// 0x83256C78: Fesl::AchievementService::AchievementService (compiler-generated)
// 0x83256CC0: Fesl::AchievementServiceImpl::~AchievementServiceImpl (compiler-generated)
// 0x83256EE0: Fesl::Encodable::Encodable (compiler-generated)
// 0x83257548: plasma_eastl::fixed_string<char,65,0>::~fixed_string (compiler-generated)
// 0x83257570: Fesl::AllocatorImplDebug::~AllocatorImplDebug (compiler-generated)
// 0x832575A8: Fesl::AllocatorImpl::~AllocatorImpl (compiler-generated)
// 0x83257650: plasma_eastl::fixed_vector<plasma_eastl::fixed_string<char,65,0>,32,0>::~fixed_vector (compiler-generated)
// 0x832576F8: Fesl::Allocator::Allocator (compiler-generated)
// 0x83258020: Fesl::AriesConn::AriesConn (compiler-generated)
// 0x83258068: Fesl::AriesPacket::~AriesPacket (compiler-generated)
// 0x832580E8: Fesl::AriesTransport::AriesTransport (compiler-generated)
// 0x83258BE8: Fesl::AriesUdp::AriesUdp (compiler-generated)
// 0x83258C30: Fesl::PacketReceiver::PacketReceiver (compiler-generated)
// 0x83258E50: Fesl::AssociationOwnerInfo::AssociationOwnerInfo(const Fesl::AssociationOwnerInfo &) (compiler-generated)
// 0x83259A60: Fesl::AssociationService::AssociationService (compiler-generated)
// 0x83259B30: Fesl::AssociationServiceImpl::~AssociationServiceImpl (compiler-generated)
// 0x83259C38: Fesl::AttachmentMap::AttachmentMap (compiler-generated)
// 0x83259C78: plasma_eastl::vector_map<plasma_eastl::fixed_string<char,64,1>,Fesl::Attachment,plasma_eastl::less<plasma_eastl::fixed_string<char,64,1> >,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<plasma_eastl::fixed_string<char,64,1>,Fesl::Attachment>,plasma_eastl::allocator> >::~vector_map (compiler-generated)
// 0x83259CC8: plasma_eastl::pair<plasma_eastl::fixed_string<char,64,1>,Fesl::Attachment>::~pair (compiler-generated)
// 0x83259EC0: Fesl::StringMapAttributeMapBase::~StringMapAttributeMapBase (compiler-generated)
// 0x83259EE8: Fesl::AttributeMap::AttributeMap (compiler-generated)
// 0x8325A540: Fesl::TransactionAttributeMap::~TransactionAttributeMap (compiler-generated)
// 0x8325BBB0: Fesl::BlobService::BlobService (compiler-generated)
// 0x8325BBF8: Fesl::BlobServiceImpl::~BlobServiceImpl (compiler-generated)
// 0x8325C038: Fesl::ChunkService::ChunkService (compiler-generated)
// 0x8325C080: Fesl::ChunkServiceImpl::~ChunkServiceImpl (compiler-generated)
// 0x8325D4B8: Fesl::ClubService::ClubService (compiler-generated)
// 0x8325D500: Fesl::ClubServiceImpl::~ClubServiceImpl (compiler-generated)
// 0x8325E2A0: Fesl::ConnectService::ConnectService (compiler-generated)
// 0x8325E2E8: Fesl::StateMachineListener::StateMachineListener (compiler-generated)
// 0x8325EBC0: Fesl::ConnectHelloResult::~ConnectHelloResult (compiler-generated)
// 0x8325F878: Fesl::ContentService::ContentService (compiler-generated)
// 0x8325F8C0: Fesl::ContentServiceImpl::~ContentServiceImpl (compiler-generated)
// 0x8325FD60: Fesl::ContentId::ContentId (compiler-generated)
// 0x8325FFD0: Fesl::Debug::Debug (compiler-generated)
// 0x83260E28: Fesl::ExtensibleMessageService::ExtensibleMessageService (compiler-generated)
// 0x83260E70: Fesl::ExtensibleMessageServiceImpl::~ExtensibleMessageServiceImpl (compiler-generated)
// 0x83260FC0: Fesl::ExtensibleMessageReceiveMessageResult::~ExtensibleMessageReceiveMessageResult (compiler-generated)
// 0x83261730: Fesl::FeedbackService::FeedbackService (compiler-generated)
// 0x83261778: Fesl::FeedbackServiceImpl::~FeedbackServiceImpl (compiler-generated)
// 0x83261CE0: Fesl::FindPlayerService::FindPlayerService (compiler-generated)
// 0x83261D28: Fesl::FindPlayerServiceImpl::~FindPlayerServiceImpl (compiler-generated)
// 0x83261E30: plasma_eastl::hash_map<int,Fesl::FSM::State *,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0>::~hash_map (compiler-generated)
// 0x83263B90: Fesl::GameSummaryService::GameSummaryService (compiler-generated)
// 0x83263BD8: Fesl::GameSummaryServiceImpl::~GameSummaryServiceImpl (compiler-generated)
// 0x83264088: Fesl::FeslDateTime::FeslDateTime(const Fesl::FeslDateTime &) (compiler-generated)
// 0x83264108: Fesl::FeslDate::FeslDate(const Fesl::FeslDate &) (compiler-generated)
// 0x83266C38: Fesl::Transactor::Transactor (compiler-generated)
// 0x83266C78: Fesl::Idler::Idler (compiler-generated)
// 0x83267168: Fesl::HTTPFileService::HTTPFileService (compiler-generated)
// 0x832671B0: Fesl::HTTPFileServiceImpl::~HTTPFileServiceImpl (compiler-generated)
// 0x832694A8: Fesl::MessengerService::MessengerService (compiler-generated)
// 0x832694F0: Fesl::MessengerServiceImpl::~MessengerServiceImpl (compiler-generated)
// 0x8326A028: Fesl::Naming::Naming (compiler-generated)
// 0x8326A110: Fesl::PlayNowService::PlayNowService (compiler-generated)
// 0x8326A158: Fesl::PlayNowServiceImpl::PartitionFunctorMapItem::PartitionFunctorMapItem (compiler-generated)
// 0x8326A340: Fesl::PlayNowStatusResult::~PlayNowStatusResult (compiler-generated)
// 0x8326A530: Fesl::PresenceUserInfo::PresenceUserInfo(const Fesl::PresenceUserInfo &) (compiler-generated)
// 0x8326B408: Fesl::PresenceService::PresenceService (compiler-generated)
// 0x8326B4D8: Fesl::StringMapAttributeMap<32,256>::~StringMapAttributeMap (compiler-generated)
// 0x8326B510: Fesl::PresenceServiceImpl::~PresenceServiceImpl (compiler-generated)
// 0x8326BB50: Fesl::ProfanityFilterService::ProfanityFilterService (compiler-generated)
// 0x8326BB98: Fesl::ProfanityFilterServiceImpl::~ProfanityFilterServiceImpl (compiler-generated)
// 0x8326BC98: Fesl::GenericProfanityFilterTrasactionInterface::GenericProfanityFilterTrasactionInterface (compiler-generated)
// 0x8326BD58: Fesl::ProfanityFilterFilterProfanityResult::~ProfanityFilterFilterProfanityResult (compiler-generated)
// 0x8326CF38: Fesl::RankingService::RankingService (compiler-generated)
// 0x8326D008: Fesl::RankingServiceImpl::~RankingServiceImpl (compiler-generated)
// 0x8326DDE0: Fesl::RecordService::RecordService (compiler-generated)
// 0x8326DE28: Fesl::RecordServiceImpl::~RecordServiceImpl (compiler-generated)
// 0x8326F378: Fesl::ServiceHub::ServiceHub (compiler-generated)
// 0x8326FAD0: Fesl::StateMachine::StateMachine (compiler-generated)
// 0x83270248: Fesl::SubscriptionService::SubscriptionService (compiler-generated)
// 0x83270290: Fesl::SubscriptionServiceImpl::~SubscriptionServiceImpl (compiler-generated)
// 0x83270480: Fesl::TelemetryManager::TelemetryManager (compiler-generated)
// 0x832704C8: Fesl::ConnSubSystemListener::ConnSubSystemListener (compiler-generated)
// 0x832705D8: Fesl::TelemetryManager::~TelemetryManager (compiler-generated)
// 0x83270600: Fesl::Manager::Manager (compiler-generated)
// 0x83273518: Fesl::TheaterService::TheaterService (compiler-generated)
// 0x83273560: Fesl::TheaterServiceImpl::~TheaterServiceImpl (compiler-generated)
// 0x83273660: Fesl::TheaterEnterGameNoticeResult::~TheaterEnterGameNoticeResult (compiler-generated)
// 0x832739B0: Fesl::TitleParametersImpl::TitleParametersImpl (compiler-generated)
// 0x83273D10: Fesl::TitleParameters::TitleParameters (compiler-generated)
// 0x83273DD0: Fesl::TitleInfoImpl::TitleInfoImpl (compiler-generated)
// 0x832740E0: Fesl::ServerInfoImpl::ServerInfoImpl (compiler-generated)
// 0x832743A8: Fesl::FrameworkParametersImpl::FrameworkParametersImpl (compiler-generated)
// 0x832746D8: Fesl::AchievementManagerParametersImpl::AchievementManagerParametersImpl (compiler-generated)
// 0x83274780: Fesl::ClubManagerParametersImpl::ClubManagerParametersImpl (compiler-generated)
// 0x832748E8: Fesl::GameManagerParametersImpl::GameManagerParametersImpl (compiler-generated)
// 0x83274D98: Fesl::TitleParametersImpl::~TitleParametersImpl (compiler-generated)
// 0x83274E18: Fesl::TitleInfoImpl::~TitleInfoImpl (compiler-generated)
// 0x83274EC0: Fesl::ServerInfoImpl::~ServerInfoImpl (compiler-generated)
// 0x83274F68: Fesl::FrameworkParametersImpl::~FrameworkParametersImpl (compiler-generated)
// 0x83275020: Fesl::AchievementManagerParametersImpl::~AchievementManagerParametersImpl (compiler-generated)
// 0x832750C8: Fesl::GameManagerParametersImpl::~GameManagerParametersImpl (compiler-generated)
// 0x832751C0: Fesl::TitleInfo::TitleInfo (compiler-generated)
// 0x83275250: Fesl::ServerInfo::ServerInfo (compiler-generated)
// 0x832752E0: Fesl::FrameworkParameters::FrameworkParameters (compiler-generated)
// 0x83275370: Fesl::AchievementManagerParameters::AchievementManagerParameters (compiler-generated)
// 0x83275400: Fesl::ClubManagerParameters::ClubManagerParameters (compiler-generated)
// 0x83275510: Fesl::GameManagerParameters::GameManagerParameters (compiler-generated)
// 0x83275630: Fesl::ServiceRegistrar::ServiceRegistrar (compiler-generated)
// 0x832757E8: Fesl::RequiredServiceRegistrationHandler::RequiredServiceRegistrationHandler (compiler-generated)
// 0x83275A90: Fesl::RequiredServiceRegistrationHandler::~RequiredServiceRegistrationHandler (compiler-generated)
// 0x83275AF0: Fesl::BlobServiceRegistrationHandler::BlobServiceRegistrationHandler (compiler-generated)
// 0x83275C38: Fesl::BlobServiceRegistrationHandler::~BlobServiceRegistrationHandler (compiler-generated)
// 0x83275C60: Fesl::ContentServiceRegistrationHandler::ContentServiceRegistrationHandler (compiler-generated)
// 0x83275DA8: Fesl::ContentServiceRegistrationHandler::~ContentServiceRegistrationHandler (compiler-generated)
// 0x83275DD0: Fesl::ExtensibleMessageServiceRegistrationHandler::ExtensibleMessageServiceRegistrationHandler (compiler-generated)
// 0x83275F18: Fesl::ExtensibleMessageServiceRegistrationHandler::~ExtensibleMessageServiceRegistrationHandler (compiler-generated)
// 0x83275F40: Fesl::FeedbackServiceRegistrationHandler::FeedbackServiceRegistrationHandler (compiler-generated)
// 0x83276088: Fesl::FeedbackServiceRegistrationHandler::~FeedbackServiceRegistrationHandler (compiler-generated)
// 0x832760B0: Fesl::FindPlayerServiceRegistrationHandler::FindPlayerServiceRegistrationHandler (compiler-generated)
// 0x832761F8: Fesl::FindPlayerServiceRegistrationHandler::~FindPlayerServiceRegistrationHandler (compiler-generated)
// 0x83276220: Fesl::GameSummaryServiceRegistrationHandler::GameSummaryServiceRegistrationHandler (compiler-generated)
// 0x83276368: Fesl::GameSummaryServiceRegistrationHandler::~GameSummaryServiceRegistrationHandler (compiler-generated)
// 0x83276390: Fesl::HttpFileServiceRegistrationHandler::HttpFileServiceRegistrationHandler (compiler-generated)
// 0x832764D8: Fesl::HttpFileServiceRegistrationHandler::~HttpFileServiceRegistrationHandler (compiler-generated)
// 0x83276500: Fesl::PresenceServiceRegistrationHandler::PresenceServiceRegistrationHandler (compiler-generated)
// 0x83276648: Fesl::PresenceServiceRegistrationHandler::~PresenceServiceRegistrationHandler (compiler-generated)
// 0x83276670: Fesl::ProfanityFilterServiceRegistrationHandler::ProfanityFilterServiceRegistrationHandler (compiler-generated)
// 0x83276790: Fesl::ProfanityFilterServiceRegistrationHandler::~ProfanityFilterServiceRegistrationHandler (compiler-generated)
// 0x832767B8: Fesl::RankingServiceRegistrationHandler::RankingServiceRegistrationHandler (compiler-generated)
// 0x83276900: Fesl::RankingServiceRegistrationHandler::~RankingServiceRegistrationHandler (compiler-generated)
// 0x83276928: Fesl::RecordServiceRegistrationHandler::RecordServiceRegistrationHandler (compiler-generated)
// 0x83276A70: Fesl::RecordServiceRegistrationHandler::~RecordServiceRegistrationHandler (compiler-generated)
// 0x83276A98: Fesl::SubscriptionServiceRegistrationHandler::SubscriptionServiceRegistrationHandler (compiler-generated)
// 0x83276BE0: Fesl::SubscriptionServiceRegistrationHandler::~SubscriptionServiceRegistrationHandler (compiler-generated)
// 0x83276C08: Fesl::AchievementManagerRegistrationHandler::AchievementManagerRegistrationHandler (compiler-generated)
// 0x83276D70: Fesl::AchievementManagerRegistrationHandler::~AchievementManagerRegistrationHandler (compiler-generated)
// 0x83276D98: Fesl::AssociationManagerRegistrationHandler::AssociationManagerRegistrationHandler (compiler-generated)
// 0x83276F00: Fesl::AssociationManagerRegistrationHandler::~AssociationManagerRegistrationHandler (compiler-generated)
// 0x83276F28: Fesl::TelemetryManagerRegistrationHandler::TelemetryManagerRegistrationHandler (compiler-generated)
// 0x83277070: Fesl::TelemetryManagerRegistrationHandler::~TelemetryManagerRegistrationHandler (compiler-generated)
// 0x83277098: Fesl::CommunicatorRegistrationHandler::CommunicatorRegistrationHandler (compiler-generated)
// 0x832771F0: Fesl::CommunicatorRegistrationHandler::~CommunicatorRegistrationHandler (compiler-generated)
// 0x83277218: Fesl::ClubManagerRegistrationHandler::ClubManagerRegistrationHandler (compiler-generated)
// 0x83277380: Fesl::ClubManagerRegistrationHandler::~ClubManagerRegistrationHandler (compiler-generated)
// 0x832773A8: Fesl::GameManagerRegistrationHandler::GameManagerRegistrationHandler (compiler-generated)
// 0x83277550: Fesl::GameManagerRegistrationHandler::~GameManagerRegistrationHandler (compiler-generated)
// 0x83277578: Fesl::PlayGroupManagerRegistrationHandler::PlayGroupManagerRegistrationHandler (compiler-generated)
// 0x832776C0: Fesl::PlayGroupManagerRegistrationHandler::~PlayGroupManagerRegistrationHandler (compiler-generated)
// 0x832777B8: Fesl::AriesTransportListener::AriesTransportListener (compiler-generated)
// 0x83277EA0: Fesl::HeapLinkedList<Fesl::XB360MessengerInterceptor::QueuedTransaction>::HeapLinkedList (compiler-generated)
// 0x83278010: Fesl::CheckProfanityRequest::~CheckProfanityRequest (compiler-generated)
// 0x83278088: Fesl::InternalFilterProfanityResult::~InternalFilterProfanityResult (compiler-generated)
// 0x83278208: plasma_eastl::list<Fesl::CheckProfanityTranslatorData *,plasma_eastl::allocator>::~list (compiler-generated)
// 0x8327B6C8: Fesl::HeapLinkedListItemRef<Fesl::XB360MessengerInterceptor::QueuedTransaction>::HeapLinkedListItemRef (compiler-generated)
// 0x8327B710: Fesl::HeapLinkedListItemStatic<Fesl::XB360MessengerInterceptor::QueuedTransaction>::HeapLinkedListItemStatic (compiler-generated)
// 0x8327B7A8: Fesl::HeapLinkedListItem<Fesl::XB360MessengerInterceptor::QueuedTransaction>::HeapLinkedListItem (compiler-generated)
// 0x8327BBC0: Fesl::XB360MessengerInterceptor::QueuedTransaction::operator=(const Fesl::XB360MessengerInterceptor::QueuedTransaction &) (compiler-generated)
// 0x8327BCA0: Fesl::XB360MessengerInterceptor::QueuedTransaction::~QueuedTransaction (compiler-generated)
// 0x8327FC38: plasma_eastl::fixed_vector_allocator<1,64,1,0,1>::fixed_vector_allocator(const plasma_eastl::fixed_vector_allocator<1,64,1,0,1> &) (compiler-generated)
// 0x8328EA50: Fesl::TransactorPacketize::TransactorPacketize (compiler-generated)
