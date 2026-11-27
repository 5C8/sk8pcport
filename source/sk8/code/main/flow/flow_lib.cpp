// (c) Electronic Arts. All Rights Reserved.

/// \file
/// flow_lib: the game flow states (boot, main menu, game, memory card flows, online states, smartphone) compiled as one translation unit.

// The original is sk8\code\main\flow\flow_lib.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/main/flow/FlowMan.cpp"
#include "sk8/code/main/flow/FlowState.cpp"
#include "sk8/code/main/flow/States/StateOnlineBase.cpp"
#include "sk8/code/main/flow/flowmessages.cpp"
#include "sk8/code/main/flow/States/StateOnlineGame.cpp"
#include "sk8/code/main/flow/States/StateOnlineSignIn.cpp"
#include "sk8/code/main/flow/States/StateOnlineUpload.cpp"
#include "sk8/code/main/flow/States/StateOnlineDownload.cpp"
#include "sk8/code/main/flow/States/StateOnlinePlayNow.cpp"
#include "sk8/code/main/flow/States/StateOnlineAdidas.cpp"
#include "sk8/code/main/flow/States/StateOnlineRecentSkaters.cpp"
#include "sk8/code/main/flow/States/StateOnlineRecipe.cpp"
#include "sk8/code/main/flow/States/StateOnlineSkateTV.cpp"
#include "sk8/code/main/flow/States/stateonlineachievements.cpp"
#include "sk8/code/main/flow/States/StateOnlineMovie.cpp"
#include "sk8/code/main/flow/States/StateBootFlow.cpp"
#include "sk8/code/main/flow/States/StateDebugMenu.cpp"
#include "sk8/code/main/flow/States/StateMainMenu.cpp"
#include "sk8/code/main/flow/States/stategameunload.cpp"
#include "sk8/code/main/flow/States/StateGodIntro.cpp"
#include "sk8/code/main/flow/States/StateCAC.cpp"
#include "sk8/code/main/flow/States/StateLoading.cpp"
#include "sk8/code/main/flow/States/StateGameRootFlow.cpp"
#include "sk8/code/main/flow/States/StateMainGame.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcard.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardBootFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardSaveFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardReplaySaveFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardPhotoSaveFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardOnlinePhotoSaveFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardOnlineFootageSaveFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardAutoSaveFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardLoadFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardReplayLoadFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardPhotoLoadFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardOnlinePhotoLoadFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardOnlineFootageLoadFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardAutoLoadFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardFindEntryFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardLoadAllHeadersFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardLoadAllMediaThumbConversionFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardLoadAllOnlinePhotoFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardLoadAllReplayHeadersFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardDeleteFlow.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardDeleteProfileAndDataFlow.cpp"
#include "sk8/code/main/flow/States/StateSmartPhone.cpp"
#include "sk8/code/main/flow/States/StateMessenger.cpp"
#include "sk8/code/main/flow/States/StateViewTOS.cpp"
#include "sk8/code/main/flow/States/StateOnlineLeaderboard.cpp"
#include "sk8/code/main/flow/States/StateOnlineProfile.cpp"
#include "sk8/code/main/flow/States/StatePlayHistory.cpp"
#include "sk8/code/main/flow/States/StateReplay.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardXenon.cpp"
#include "sk8/code/main/flow/States/memcard/StateMemcardChangeDeviceFlow.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82C1F548: Sk8::Net::AutoPtr<Sk8::Net::Message_GameRequestChange>::~AutoPtr (compiler-generated)
// 0x82C1F698: Sk8::Net::CastPtr<Sk8::Net::Message_GameChange>::~CastPtr (compiler-generated)
// 0x82C20B10: Sk8::Flow::StateGameUnload::~StateGameUnload (compiler-generated)
// 0x82C20BA0: Sk8::Flow::StateGodIntro::~StateGodIntro (compiler-generated)
// 0x82C20DF0: Sk8::Flow::StateGameRootFlow::~StateGameRootFlow (compiler-generated)
// 0x82C21158: Sk8::Flow::StateMemcardBootFlow::~StateMemcardBootFlow (compiler-generated)
// 0x82C21378: Sk8::Flow::StateMemcardSaveFlow::~StateMemcardSaveFlow (compiler-generated)
// 0x82C216F8: Sk8::Flow::StateMemcardReplaySaveFlow::~StateMemcardReplaySaveFlow (compiler-generated)
// 0x82C219F0: Sk8::Flow::StateMemcardPhotoSaveFlow::~StateMemcardPhotoSaveFlow (compiler-generated)
// 0x82C21CE8: Sk8::Flow::StateMemcardOnlinePhotoSaveFlow::~StateMemcardOnlinePhotoSaveFlow (compiler-generated)
// 0x82C21FE0: Sk8::Flow::StateMemcardOnlineFootageSaveFlow::~StateMemcardOnlineFootageSaveFlow (compiler-generated)
// 0x82C222F8: Sk8::Flow::StateMemcardAutoSaveFlow::~StateMemcardAutoSaveFlow (compiler-generated)
// 0x82C22518: Sk8::Flow::StateMemcardLoadFlow::~StateMemcardLoadFlow (compiler-generated)
// 0x82C22740: Sk8::Flow::StateMemcardReplayLoadFlow::~StateMemcardReplayLoadFlow (compiler-generated)
// 0x82C22A68: Sk8::Flow::StateMemcardPhotoLoadFlow::~StateMemcardPhotoLoadFlow (compiler-generated)
// 0x82C22D90: Sk8::Flow::StateMemcardOnlinePhotoLoadFlow::~StateMemcardOnlinePhotoLoadFlow (compiler-generated)
// 0x82C230B8: Sk8::Flow::StateMemcardOnlineFootageLoadFlow::~StateMemcardOnlineFootageLoadFlow (compiler-generated)
// 0x82C232E0: Sk8::Flow::StateMemcardAutoLoadFlow::~StateMemcardAutoLoadFlow (compiler-generated)
// 0x82C234A0: Sk8::Flow::StateMemcardFindEntryFlow::~StateMemcardFindEntryFlow (compiler-generated)
// 0x82C23740: Sk8::Flow::StateMemcardLoadAllHeadersFlow::~StateMemcardLoadAllHeadersFlow (compiler-generated)
// 0x82C23958: Sk8::Flow::StateMemcardLoadAllMediaThumbConversionFlow::~StateMemcardLoadAllMediaThumbConversionFlow (compiler-generated)
// 0x82C23B10: Sk8::Flow::StateMemcardLoadAllOnlinePhotoFlow::~StateMemcardLoadAllOnlinePhotoFlow (compiler-generated)
// 0x82C23CA8: Sk8::Flow::StateMemcardLoadAllReplayHeadersFlow::~StateMemcardLoadAllReplayHeadersFlow (compiler-generated)
// 0x82C23E40: Sk8::Flow::StateMemcardDeleteFlow::~StateMemcardDeleteFlow (compiler-generated)
// 0x82C240F8: Sk8::Flow::StateMemcardDeleteProfileAndDataFlow::~StateMemcardDeleteProfileAndDataFlow (compiler-generated)
// 0x82C24CB0: Sk8::Flow::StateMemcardChangeDeviceFlow::~StateMemcardChangeDeviceFlow (compiler-generated)
// 0x82C2FC10: eastl::fixed_vector_allocator<1,256,1,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<1,256,1,0,1,eastl::allocator> &) (compiler-generated)
// 0x82C347F0: Sk8::Net::IPlayNowFilter::IPlayNowFilter (compiler-generated)
// 0x82C34848: Sk8::Net::IPlayNowFilter::~IPlayNowFilter (compiler-generated)
// 0x82C348B8: Sk8::Net::IPlayNowStringPreference::IPlayNowStringPreference (compiler-generated)
// 0x82C34910: Sk8::Net::IPlayNowStringPreference::~IPlayNowStringPreference (compiler-generated)
// 0x82C34980: Sk8::Net::IPlayNowIntegerPreference::IPlayNowIntegerPreference (compiler-generated)
// 0x82C349D8: Sk8::Net::IPlayNowIntegerPreference::~IPlayNowIntegerPreference (compiler-generated)
// 0x82C34B60: Sk8::Flow::UploadClientFilter::~UploadClientFilter (compiler-generated)
// 0x82C34F10: Sk8::Flow::SkateOnlineSkateTV::~SkateOnlineSkateTV (compiler-generated)
// 0x82C35080: Sk8::Flow::StateBootFlow::~StateBootFlow (compiler-generated)
// 0x82C35250: Sk8::Flow::StateDebugMenu::~StateDebugMenu (compiler-generated)
// 0x82C35438: Sk8::Flow::StateMainMenu::~StateMainMenu (compiler-generated)
// 0x82C35770: Sk8::Flow::StateCAC::~StateCAC (compiler-generated)
// 0x82C35B98: Sk8::Flow::StateMainGameFlow::~StateMainGameFlow (compiler-generated)
// 0x82C37F68: Sk8::Net::IUploadable::IUploadable (compiler-generated)
// 0x82C37FC0: Sk8::Net::IUploadable::~IUploadable (compiler-generated)
// 0x82C37FC8: Sk8::Net::UploadBase::~UploadBase (compiler-generated)
// 0x82C3D408: Sk8::Flow::StateMessage_JoinGameByUserId::~StateMessage_JoinGameByUserId (compiler-generated)
// 0x82C3D4D0: Sk8::Flow::StateMessage_JoinGameInvite::~StateMessage_JoinGameInvite (compiler-generated)
// 0x82C3D598: Sk8::Flow::StateMessage_FE_ConfirmGameInvite::~StateMessage_FE_ConfirmGameInvite (compiler-generated)
// 0x82C3D670: Sk8::Flow::StateMessage_JoinGame::~StateMessage_JoinGame (compiler-generated)
// 0x82C3D6D8: Sk8::Flow::StateMessage_ChangeChallenge::~StateMessage_ChangeChallenge (compiler-generated)
// 0x82C3D740: Sk8::Flow::StateMessage_FindAndWatchNextGame::~StateMessage_FindAndWatchNextGame (compiler-generated)
// 0x82C3D7A8: Sk8::Flow::StateMessage_Memcard_Start_Flow::~StateMessage_Memcard_Start_Flow (compiler-generated)
// 0x82C3D818: Sk8::Flow::StateMessage_Memcard_Operation_Complete::~StateMessage_Memcard_Operation_Complete (compiler-generated)
// 0x82C3D878: Sk8::Flow::StateMessage_Memcard_Profile_List::~StateMessage_Memcard_Profile_List (compiler-generated)
// 0x82C3D8E8: Sk8::Flow::StateMessage_OpenSmartPhone::~StateMessage_OpenSmartPhone (compiler-generated)
// 0x82C3D950: Sk8::Flow::StateMessage_OpenPopup::~StateMessage_OpenPopup (compiler-generated)
// 0x82C3D9B0: Sk8::Flow::StateMessage_ClosePopup::~StateMessage_ClosePopup (compiler-generated)
// 0x82C3DA10: Sk8::Flow::StateMessage_CloseSmartPhone::~StateMessage_CloseSmartPhone (compiler-generated)
// 0x82C3DA70: Sk8::Flow::StateMessage_FE_TOS_Response::~StateMessage_FE_TOS_Response (compiler-generated)
// 0x82C3DAD0: Sk8::Flow::StateMessage_EnterMainFE_OpenSmartPhone::~StateMessage_EnterMainFE_OpenSmartPhone (compiler-generated)
// 0x82C3DB30: Sk8::Flow::StateMessage_CancelSignIn::~StateMessage_CancelSignIn (compiler-generated)
// 0x82C3DB90: Sk8::Flow::StateMessage_SignInFailedCallback::~StateMessage_SignInFailedCallback (compiler-generated)
// 0x82C3DDA8: Sk8::Net::ITransaction::ITransaction (compiler-generated)
// 0x82C3DE00: Sk8::Net::ITransaction::~ITransaction (compiler-generated)
// 0x82C3DE08: Sk8::Net::TransactionBase::~TransactionBase (compiler-generated)
// 0x82C3DF68: Sk8::Net::Transaction_BlobBase::~Transaction_BlobBase (compiler-generated)
// 0x82C3DF70: Sk8::Net::Transaction_RankingBase::~Transaction_RankingBase (compiler-generated)
// 0x82C3E058: Sk8::Net::Transaction_GetChallengeStatsForTopNUsers::~Transaction_GetChallengeStatsForTopNUsers (compiler-generated)
// 0x82C41250: Sk8::Flow::SkillPreference::~SkillPreference (compiler-generated)
// 0x82C45690: Sk8::Flow::StateViewTOS::~StateViewTOS (compiler-generated)
// 0x82C45D38: Sk8::FE::sPlayHistoryEntry::~sPlayHistoryEntry (compiler-generated)
// 0x82C4AE70: Sk8::FE::sLeaderboardEntry::sLeaderboardEntry(const Sk8::FE::sLeaderboardEntry &) (compiler-generated)
// 0x82C4B0D8: Sk8::FE::sLeaderboardEntry::~sLeaderboardEntry (compiler-generated)
// 0x82C4B1D8: Sk8::FE::sLeaderboardEntry::operator=(const Sk8::FE::sLeaderboardEntry &) (compiler-generated)
// 0x82C4B6E8: Sk8::FE::sSkaterInfo::sSkaterInfo(const Sk8::FE::sSkaterInfo &) (compiler-generated)
// 0x82C4B788: Sk8::FE::sSkaterInfo::~sSkaterInfo (compiler-generated)
// 0x82C4C090: Sk8::Net::Transaction_GetPlayHistory::~Transaction_GetPlayHistory (compiler-generated)
// 0x82C4C1C0: Sk8::Net::Transaction_GetTermsOfService::~Transaction_GetTermsOfService (compiler-generated)
// 0x82C4C300: Sk8::Net::Transaction_GetRecentSkaterUserIds::~Transaction_GetRecentSkaterUserIds (compiler-generated)
// 0x82C4C390: Sk8::Net::Transaction_BlobBase::Transaction_BlobBase (compiler-generated)
// 0x82C4C4F0: Sk8::Net::Transaction_PostThumbnailBlob::~Transaction_PostThumbnailBlob (compiler-generated)
// 0x82C4C648: eastl::fixed_vector<__int64,2,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82C4C6A8: Sk8::Net::Transaction_ListBlobBase::~Transaction_ListBlobBase (compiler-generated)
// 0x82C4C810: Sk8::Net::Transaction_RateBlob::~Transaction_RateBlob (compiler-generated)
// 0x82C4C960: Sk8::Net::Transaction_RankingBase::Transaction_RankingBase (compiler-generated)
// 0x82C4CB70: Sk8::Net::Transaction_GetOverallStatsForTopNUsers::~Transaction_GetOverallStatsForTopNUsers (compiler-generated)
// 0x82C4CCC0: Sk8::Net::Transaction_GetSKATEStatsForTopNUsers::~Transaction_GetSKATEStatsForTopNUsers (compiler-generated)
// 0x82C4CD90: Sk8::Net::Transaction_GetChallengeStatsForUsers::~Transaction_GetChallengeStatsForUsers (compiler-generated)
// 0x82C4CE48: Sk8::Net::Transaction_GetOTSStatsForTopNUsers::~Transaction_GetOTSStatsForTopNUsers (compiler-generated)
// 0x82C4CFD8: Sk8::Net::Transaction_GetAchievementStats::~Transaction_GetAchievementStats (compiler-generated)
// 0x82C4EDD8: Sk8::Flow::UploadBatch::~UploadBatch (compiler-generated)
// 0x82C50170: Sk8::Net::InputEvent_PlayNow::~InputEvent_PlayNow (compiler-generated)
// 0x82C5ABF0: Sk8::Flow::StateOnlineLeaderboard::~StateOnlineLeaderboard (compiler-generated)
// 0x82C5BB38: Sk8::Flow::StatePlayHistory::~StatePlayHistory (compiler-generated)
// 0x82C5BD60: Sk8::FE::sPlayHistoryEntry::sPlayHistoryEntry(const Sk8::FE::sPlayHistoryEntry &) (compiler-generated)
// 0x82C5E098: eastl::map<__int64,Schema::CharacterRecipeLoader *,eastl::less<__int64>,eastl::fixed_node_pool<32,14,8,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x82C5E0A8: xcore::xdeque<Sk8::Net::Ptr<Sk8::Flow::StateMessage>,46,0>::~xdeque (compiler-generated)
// 0x82C5E2A0: Sk8::Net::Transaction_GetHTTPFileHeader::~Transaction_GetHTTPFileHeader (compiler-generated)
// 0x82C5E470: Sk8::Net::Transaction_GetHTTPFile::~Transaction_GetHTTPFile (compiler-generated)
// 0x82C5E958: Sk8::Net::Transaction_DeleteContentBlob::~Transaction_DeleteContentBlob (compiler-generated)
// 0x82C5EC48: Sk8::Net::Transaction_ListContentBlobs::~Transaction_ListContentBlobs (compiler-generated)
// 0x82C5EE00: Sk8::Net::Transaction_ListNewestContentBlobs::~Transaction_ListNewestContentBlobs (compiler-generated)
// 0x82C5EFB8: Sk8::Net::Transaction_GetTopNRatedBlobs::~Transaction_GetTopNRatedBlobs (compiler-generated)
// 0x82C5F170: Sk8::Net::Transaction_GetTopNDownloadedBlobs::~Transaction_GetTopNDownloadedBlobs (compiler-generated)
// 0x82C5F318: Sk8::Net::Transaction_FindUsedAdidasKey::~Transaction_FindUsedAdidasKey (compiler-generated)
// 0x82C5F590: Sk8::Net::Transaction_GetSKATEStatsForUsers::~Transaction_GetSKATEStatsForUsers (compiler-generated)
// 0x82C5F708: Sk8::Net::Transaction_GetOTSStatsForUsers::~Transaction_GetOTSStatsForUsers (compiler-generated)
// 0x82C60AE0: Sk8::Flow::StateOnlineSignIn::~StateOnlineSignIn (compiler-generated)
// 0x82C60E10: Sk8::Flow::StateOnlineUpload::~StateOnlineUpload (compiler-generated)
// 0x82C61220: Sk8::Flow::StateOnlineDownload::~StateOnlineDownload (compiler-generated)
// 0x82C61B40: Sk8::Flow::StateOnlinePlayNow::~StateOnlinePlayNow (compiler-generated)
// 0x82C62330: eastl::list<__int64,eastl::fixed_node_pool<16,6,8,0,1,eastl::allocator> >::~list (compiler-generated)
// 0x82C629A0: Sk8::Flow::StateOnlineAchievements::~StateOnlineAchievements (compiler-generated)
// 0x82C62FF0: Sk8::Flow::StateOnlineMovie::~StateOnlineMovie (compiler-generated)
// 0x82C677D0: Sk8::Net::Transaction_GetAnnouncements::Announcement::~Announcement (compiler-generated)
// 0x82C67988: Sk8::Flow::StateMessenger::~StateMessenger (compiler-generated)
// 0x82C67DC8: eastl::fixed_string<char,256,1,eastl::allocator>::~fixed_string (compiler-generated)
// 0x82C67E10: Sk8::Net::FileUploadable::~FileUploadable (compiler-generated)
// 0x82C6A660: eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x82C6AE30: Sk8::Flow::StateOnlineGame::~StateOnlineGame (compiler-generated)
// 0x82C6BAE0: eastl::fixed_list<__int64,6,1,eastl::allocator>::~fixed_list (compiler-generated)
// 0x82C6D540: Sk8::Net::Transaction_GetAnnouncements::Announcement::Announcement(const Sk8::Net::Transaction_GetAnnouncements::Announcement &) (compiler-generated)
// 0x82C6EEE8: Sk8::Net::Transaction_SetStat::~Transaction_SetStat (compiler-generated)
// 0x82C715F8: Sk8::Flow::StateOnlineRecipe::~StateOnlineRecipe (compiler-generated)
// 0x82C73100: Sk8::Flow::StateLoading::~StateLoading (compiler-generated)
// 0x82C74220: Sk8::Flow::StateSmartPhone::~StateSmartPhone (compiler-generated)
// 0x82C74790: Sk8::Net::SidekickFileUploadable::~SidekickFileUploadable (compiler-generated)
// 0x82C753D0: Sk8::Flow::StateReplay::~StateReplay (compiler-generated)
// 0x82C78910: Sk8::Flow::StateOnlineAdidas::~StateOnlineAdidas (compiler-generated)
// 0x82C7A788: Sk8::Flow::StateOnlineProfile::~StateOnlineProfile (compiler-generated)
// 0x82C7C5D0: Sk8::Flow::ChallengeTypeFilter::~ChallengeTypeFilter (compiler-generated)
// 0x82C7C8C8: Sk8::Flow::IsPrivateFilter::~IsPrivateFilter (compiler-generated)
// 0x82C7CBC0: Sk8::Flow::IsRankedFilter::~IsRankedFilter (compiler-generated)
// 0x82C7CFF8: Sk8::Flow::VersionFilter::~VersionFilter (compiler-generated)
// 0x82C8B460: Sk8::Flow::ChallengeKeyPreference::~ChallengeKeyPreference (compiler-generated)
// 0x82C8BD38: Sk8::Flow::LocationPreference::~LocationPreference (compiler-generated)
