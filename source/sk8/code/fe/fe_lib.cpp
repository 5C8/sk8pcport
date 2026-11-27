// (c) Electronic Arts. All Rights Reserved.

/// \file
/// fe_lib: the front end (Apt integration, command translators, HUD, online screens, create-a-character,
/// movie player, system HUD) compiled as one translation unit, without the precompiled header.

// The original is sk8\code\fe\fe_lib.cpp (PDB). The include order is the one the binary shows
// (Rewrite\bulkunits.tsv; the last two, marked '?' there, have no code that places them).
#include "sk8/code/fe/apt/aptanimation.cpp"
#include "sk8/code/fe/apt/aptintegration.cpp"
#include "sk8/code/fe/apt/aptinputintegration.cpp"
#include "sk8/code/fe/apt/aptloadingintegration.cpp"
#include "sk8/code/fe/apt/aptrenderingintegration.cpp"
#include "sk8/code/fe/apt/aptrenderingunit.cpp"
#include "sk8/code/fe/apt/aptmovieintegration.cpp"
#include "sk8/code/fe/apt/aptstringintegration.cpp"
#include "sk8/code/fe/apt/aptvariableintegration.cpp"
#include "sk8/code/fe/apt/aptbasecmdtranslator.cpp"
#include "sk8/code/fe/apt/aptfontintegration.cpp"
#include "sk8/code/fe/sk8aptstring.cpp"
#include "sk8/code/fe/sk8aptvariableintegration.cpp"
#include "sk8/code/fe/pc_prompts.cpp"   // PC port: button prompts of the controller used last
#include "sk8/code/fe/sk8cmdtranslatorman.cpp"
#include "sk8/code/fe/globalcmdtrans/flowcmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/inputcmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/gamecmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/loadcmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/playercmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/onlineprofilecmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/mediascrollercmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/utilcmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/popupcmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/virtualkeyboardcmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/memorycardcmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/missioncmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/statisticcmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/messengercmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/rendercmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/profilecmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/toscmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/onlineleaderboardcmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/playhistorycmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/sidekickvideocmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/progressioncmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/trickdisplaycmdtranslator.cpp"
#include "sk8/code/fe/fecmdtrans/languagecmdtranslator.cpp"
#include "sk8/code/fe/fecmdtrans/audiocmdtranslator.cpp"
#include "sk8/code/fe/fecmdtrans/musicplayercmdtranslator.cpp"
#include "sk8/code/fe/fecmdtrans/partyplaycmdtranslator.cpp"
#include "sk8/code/fe/fecmdtrans/extrascmdtranslator.cpp"
#include "sk8/code/fe/fecmdtrans/freeskateoptioncmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/pausemenucmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/backpackcmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/replaymenucmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/sidekickcmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/mapcmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/spotbiblecmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/logbookcmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/skateshopcmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/sessionmarkercmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/tricktutorialcmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/caccmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/creditscmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/leaderboardcmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/adidaspromotioncmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/transitmapcmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/unlockcmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/niscmdtranslator.cpp"
#include "sk8/code/fe/overlaycmdtrans/mainmenuoptionscmdtranslator.cpp"
#include "sk8/code/fe/missioncmdtrans/filmmissioncmdtranslator.cpp"
#include "sk8/code/fe/missioncmdtrans/photomissioncmdtranslator.cpp"
#include "sk8/code/fe/missioncmdtrans/ownthespotmissioncmdtranslator.cpp"
#include "sk8/code/fe/missioncmdtrans/deathracemissioncmdtranslator.cpp"
#include "sk8/code/fe/missioncmdtrans/besttrickmissioncmdtranslator.cpp"
#include "sk8/code/fe/missioncmdtrans/jammissioncmdtranslator.cpp"
#include "sk8/code/fe/missioncmdtrans/followmemissioncmdtranslator.cpp"
#include "sk8/code/fe/missioncmdtrans/tutorialmissioncmdtranslator.cpp"
#include "sk8/code/fe/missioncmdtrans/signuppostercmdtranslator.cpp"
#include "sk8/code/fe/missioncmdtrans/demomissioncmdtranslator.cpp"
#include "sk8/code/fe/missioncmdtrans/skatemissioncmdtranslator.cpp"
#include "sk8/code/fe/missioncmdtrans/xgamescmdtranslator.cpp"
#include "sk8/code/fe/globalcmdtrans/debugcmdtranslator.cpp"
#include "sk8/code/fe/fe.cpp"
#include "sk8/code/fe/fe_audio.cpp"
#include "sk8/code/fe/fe_controller.cpp"
#include "sk8/code/fe/fe_movieplayer.cpp"
#include "sk8/code/fe/fe_subtitle.cpp"
#include "sk8/code/fe/fe_minimap.cpp"   // 10/11 and final build (f fe_lib.obj 0x82442120..0x824444D8)
#include "sk8/code/fe/fe_minimap_icon_manager.cpp"
#include "sk8/code/fe/fe_thumbnail.cpp"
#include "sk8/code/fe/fe_chyron.cpp"
#include "sk8/code/fe/fe_musicplayerman.cpp"
#include "sk8/code/main/debugmenus/fedebugmenu.cpp"
#include "sk8/code/main/debugmenus/graphdebugmenu.cpp"
#include "sk8/code/fe/hud/hudmanager.cpp"
#include "sk8/code/fe/hud/hudcmdtranslator.cpp"
#include "sk8/code/fe/hud/trickdisplaymanager.cpp"
#include "sk8/code/fe/hud/eventlogcmdtranslator.cpp"
#include "sk8/code/fe/hud/onlineeventlog.cpp"
#include "sk8/code/fe/hud/onlinetimer.cpp"
#include "sk8/code/fe/fe_creditsman.cpp"
#include "sk8/code/fe/textparser.cpp"
#include "sk8/code/fe/fe_screens.cpp"
#include "sk8/code/fe/fe_popup.cpp"
#include "sk8/code/fe/fe_incoming_call_manager.cpp"
#include "sk8/code/fe/fe_indicator.cpp"
#include "sk8/code/fe/cac/cacmanager.cpp"
#include "sk8/code/fe/cac/caccharactermanager.cpp"
#include "sk8/code/fe/cac/cacselectionringmanager.cpp"
#include "sk8/code/fe/cac/fecamera.cpp"
#include "sk8/code/fe/cac/caccamera.cpp"
#include "sk8/code/fe/cac/cacselectionring.cpp"
#include "sk8/code/fe/cac/caccharacter.cpp"
#include "sk8/code/fe/cac/cacposition.cpp"
#include "sk8/code/fe/cac/cacskateboard.cpp"
#include "sk8/code/fe/localize/languagemanager.cpp"
#include "sk8/code/fe/online/common/messengergroup.cpp"
#include "sk8/code/fe/online/common/messengermanager.cpp"
#include "sk8/code/fe/online/common/tosmanager.cpp"
#include "sk8/code/fe/online/common/leaderboardmanager.cpp"
#include "sk8/code/fe/online/common/playhistorymanager.cpp"
#include "sk8/code/fe/online/common/homepagemanager.cpp"
#include "sk8/code/fe/online/common/skatereelmanager.cpp"
#include "sk8/code/fe/online/common/progressionmanager.cpp"
#include "sk8/code/fe/movieplayer/audio/audiorenderer_rwaudio.cpp"
#include "sk8/code/fe/movieplayer/audio/audiorenderer_rwac.cpp"
#if defined(EA_PLATFORM_XENON)
#include "sk8/code/fe/online/xbox2/messengermanager.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "sk8/code/fe/online/pc/messengermanager.cpp"
#endif
#include "sk8/code/fe/online/ps3/invite_chyron.cpp"
#include "sk8/code/fe/movieplayer/MoviePlayer.cpp"
#include "sk8/code/fe/movieplayer/VideoRenderer_RwTexture.cpp"
#include "sk8/code/fe/movieencoder/MovieEncoder.cpp"
#include "sk8/code/fe/subtitler/subtitlemanager.cpp"
#include "sk8/code/fe/subtitler/subtitler.cpp"
#include "sk8/code/fe/SystemHud.cpp"
#include "sk8/code/fe/keyboard_usb.cpp"
#include "sk8/code/fe/fe_util.cpp"
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 and sk8_na_f (no HUD2; see fe_minimap.cpp) */
#include "sk8/code/fe/hud2/hudfactory.cpp"
#include "sk8/code/fe/hud2/HUDManager.cpp"
#include "sk8/code/fe/hud2/AptHUDComponent.cpp"
#include "sk8/code/fe/hud2/components/testcomponent.cpp"
#include "sk8/code/fe/hud2/components/hudcomponentscmdtrans.cpp"
#include "sk8/code/fe/hud2/components/MiniMap.cpp"
#include "sk8/code/fe/hud2/components/MiniMapIconManager.cpp"
#include "sk8/code/fe/hud2/components/timerhud.cpp"
#include "sk8/code/fe/hud2/components/objectivehud.cpp"
#endif
#include "sk8/code/fe/apt/aptsoundintegration.cpp"
#include "sk8/code/fe/fe_transitionlut.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x83830508: eastl::fixed_vector<Sk8::FE::AptAnimation *,64,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x838305A0: Sk8::FE::tAsyncLoads::~tAsyncLoads (compiler-generated)
// 0x83830C90: Sk8::Render::SimpleDraw::Draw_TriList::~Draw_TriList (compiler-generated)
// 0x83830CB8: eastl::fixed_list<enum Sk8::FE::AptMovieIntegration::Request,16,1,eastl::allocator>::~fixed_list (compiler-generated)
// 0x83830CE0: eastl::list<enum Sk8::FE::AptMovieIntegration::Request,eastl::fixed_node_pool<12,16,4,0,1,eastl::allocator> >::~list (compiler-generated)
// 0x83835318: Sk8::Flow::StateMessage_OpenCAC::~StateMessage_OpenCAC (compiler-generated)
// 0x83835448: cMsgReplaySetStartEndFrame::~cMsgReplaySetStartEndFrame (compiler-generated)
// 0x83835540: cMsgReplaySetCurrentFrame::~cMsgReplaySetCurrentFrame (compiler-generated)
// 0x83835680: cMsgReplaySetState::~cMsgReplaySetState (compiler-generated)
// 0x83835C58: Sk8::Flow::StateMessage_OpenMyMediaUploadedFootage::~StateMessage_OpenMyMediaUploadedFootage (compiler-generated)
// 0x83835D08: Sk8::Flow::StateMessage_OpenMyMediaUploadedPhotos::~StateMessage_OpenMyMediaUploadedPhotos (compiler-generated)
// 0x83835F18: Sk8::BE::MapBackend::sChallengePopupDetail::~sChallengePopupDetail (compiler-generated)
// 0x83835F78: Sk8::BE::MapBackend::sSpotPopupDetail::~sSpotPopupDetail (compiler-generated)
// 0x83836070: Sk8::Flow::StateMessage_TeleportToLocation::~StateMessage_TeleportToLocation (compiler-generated)
// 0x83836680: Sk8::FE::cFrontEndEventBroadcaster::~cFrontEndEventBroadcaster (compiler-generated)
// 0x838366D0: eastl::map<int,Sk8::FE::sScreenCallBack *,eastl::less<int>,eastl::allocator>::~map (compiler-generated)
// 0x838368C8: Sk8::Flow::StateMessage_NIS::~StateMessage_NIS (compiler-generated)
// 0x838369C0: Sk8::Flow::StateMessage_StreamingStalled::~StateMessage_StreamingStalled (compiler-generated)
// 0x83836B30: xcore::xfixed_string<char,64,9,1,0>::operator=(const xcore::xfixed_string<char,64,9,1,0> &) (compiler-generated)
// 0x83837500: Sk8::Flow::StateMessage_ViewTOS::~StateMessage_ViewTOS (compiler-generated)
// 0x838375C0: Sk8::Flow::StateMessage_FE_OpenOTSLeaderboard::~StateMessage_FE_OpenOTSLeaderboard (compiler-generated)
// 0x83837640: xcore::xvector<xcore::xstring<18,0>,18,0>::xvector (compiler-generated)
// 0x83837770: Sk8::Debug::GraphMenu::ChannelMenuItem::~ChannelMenuItem (compiler-generated)
// 0x83837B38: Sk8::FE::tCreditEntry::tCreditEntry (compiler-generated)
// 0x83837BE0: Sk8::FE::tCreditEntry::~tCreditEntry (compiler-generated)
// 0x83838510: Sk8::CacSelectionRingTunables::CacSelectionRingTunables (compiler-generated)
// 0x83838570: Sk8::CacSelectionRingTunables::~CacSelectionRingTunables (compiler-generated)
// 0x838385A0: eastl::queue<enum Sk8::FE::CaCSelectionRingManager::eCACSelRingCmd,eastl::deque<enum Sk8::FE::CaCSelectionRingManager::eCACSelRingCmd,eastl::allocator,64> >::~queue (compiler-generated)
// 0x83838F88: xcore::xfixed_vector<Sk8::CACSelRingItem,300,9,0,1>::xfixed_vector (compiler-generated)
// 0x83839088: eastl::fixed_string<char,64,0,xcore::eastl_allocator<9,0> >::~fixed_string (compiler-generated)
// 0x83839A98: Sk8::FE::sMenuItem::~sMenuItem (compiler-generated)
// 0x83839C60: Sk8::FE::sBuddyInfo::~sBuddyInfo (compiler-generated)
// 0x83839D48: Sk8::Flow::StateMessage_FE_ViewProfile::~StateMessage_FE_ViewProfile (compiler-generated)
// 0x83839DF8: Sk8::Flow::StateMessage_KickPlayer::~StateMessage_KickPlayer (compiler-generated)
// 0x83839ED8: Sk8::Flow::StateMessage_MessengerJoinGame::~StateMessage_MessengerJoinGame (compiler-generated)
// 0x83839F00: Sk8::FE::sBuddyInfo::sBuddyInfo(const Sk8::FE::sBuddyInfo &) (compiler-generated)
// 0x8383A018: Sk8::FE::sBuddyInfo::operator=(const Sk8::FE::sBuddyInfo &) (compiler-generated)
// 0x8383A1A8: Sk8::FE::sSkaterInfo::operator=(const Sk8::FE::sSkaterInfo &) (compiler-generated)
// 0x8383A240: rw::movie::IAudioRenderer::IAudioRenderer (compiler-generated)
// 0x8383A4A0: Sk8::Net::InputEvent_ShowFriendsRequest::~InputEvent_ShowFriendsRequest (compiler-generated)
// 0x8383AF40: rw::movie::IVideoRenderableOperations::IVideoRenderableOperations (compiler-generated)
// 0x8383B138: rw::movie::IVideoRenderer::IVideoRenderer (compiler-generated)
// 0x8383B1B8: VideoRenderer_RwTexture::Texture::Texture (compiler-generated)
// 0x8383B3A8: Sk8::Render::SimpleDraw::Draw_QuadListMultiTextured::~Draw_QuadListMultiTextured (compiler-generated)
// 0x8383B440: Sk8::MovieEncoder::MovieEncodingUserData::MovieEncodingUserData (compiler-generated)
// 0x8383B470: Sk8::MovieEncoder::MovieEncodingUserData::~MovieEncodingUserData (compiler-generated)
// 0x8383B9E8: eastl::hash_map<unsigned int,Sk8::FE::SubtitleLookupInfo_t *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0>::~hash_map (compiler-generated)
// 0x8383BB50: Sk8::Flow::StateMessage_FE_ErrorFromGuide::~StateMessage_FE_ErrorFromGuide (compiler-generated)
// 0x8383BC38: Sk8::Flow::StateMessage_FE_ViewProfileFromGuide::~StateMessage_FE_ViewProfileFromGuide (compiler-generated)
// 0x8383BD48: Sk8::HUD::IHUDComponent::IHUDComponent (compiler-generated)
// 0x8383F6C0: Sk8::CACSelRingItem::~CACSelRingItem (compiler-generated)
// 0x83845208: eastl::fixed_vector_allocator<1,32,1,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<1,32,1,0,1,eastl::allocator> &) (compiler-generated)
// 0x83845250: Sk8::FE::sMenuItem::sMenuItem(const Sk8::FE::sMenuItem &) (compiler-generated)
// 0x838456A0: eastl::ref_count_sp_t<Sk8::Debug::GraphMenu::ChannelMenuItem *,eastl::smart_ptr_deleter<Sk8::Debug::GraphMenu::ChannelMenuItem> >::~ref_count_sp_t (compiler-generated)
// 0x8384E640: Sk8::FE::sPlayHistoryEntry::operator=(const Sk8::FE::sPlayHistoryEntry &) (compiler-generated)
// 0x8384E7E8: Sk8::FE::sMenuItem::operator=(const Sk8::FE::sMenuItem &) (compiler-generated)
// 0x8384E8C8: Sk8::BE::MapBackend::sChallengeIconDetail::~sChallengeIconDetail (compiler-generated)
// 0x8384E910: Sk8::FE::sHeaderInfo::~sHeaderInfo (compiler-generated)
