// (c) Electronic Arts. All Rights Reserved.

/// \file
/// be_lib: the back end (back-end modules, back-end states, memory card, CAC, map, missions) compiled as one
/// translation unit, without the precompiled header (the sources include pch.h as a plain header).

// The original is sk8\code\be\be_lib.cpp (PDB). The include order is the one the binary shows
// (Rewrite\bulkunits.tsv `order`; the sources marked there with '?' have no code that places them). Its two data
// definitions moved to their homes (game337): Sk8::gBEStateNames to bestates/bestate_manager.cpp,
// Sk8::BE::Map_Extents to map/be_map.cpp.
#include "sk8/code/be/be.cpp"
#include "sk8/code/be/be_cheats.cpp"
#include "sk8/code/be/be_common.cpp"
#include "sk8/code/be/be_eastereggs.cpp"
#include "sk8/code/be/be_fe.cpp"
#include "sk8/code/be/be_players.cpp"
#include "sk8/code/be/be_profile.cpp"
#include "sk8/code/be/be_tricks.cpp"
#include "sk8/code/be/map/be_map.cpp"
#include "sk8/code/be/map/be_spotbible.cpp"
#include "sk8/code/be/map/be_logbook.cpp"
#include "sk8/code/be/map/be_mapmanager.cpp"
#include "sk8/code/be/be_nis.cpp"
#include "sk8/code/be/be_unlockables.cpp"
#include "sk8/code/be/be_online.cpp"
#include "sk8/code/be/be_replay.cpp"
#include "sk8/code/be/be_stats.cpp"
#include "sk8/code/be/cac/be_cac.cpp"
#include "sk8/code/be/cac/be_cac_cart.cpp"
#include "sk8/code/be/cac/cacpart.cpp"
#include "sk8/code/be/cac/cacpartdb.cpp"
#include "sk8/code/be/cac/cacmorphparams.cpp"
#include "sk8/code/be/cac/cacpricetag.cpp"
#include "sk8/code/be/missions/be_missionobjectives.cpp"
#include "sk8/code/be/missions/be_missionmanager.cpp"
#include "sk8/code/be/missions/be_missionobjectivehelper.cpp"
#include "sk8/code/be/missions/be_basemission.cpp"
#include "sk8/code/be/missions/be_filmmission.cpp"
#include "sk8/code/be/missions/be_photomission.cpp"
#include "sk8/code/be/missions/be_ownthespotmission.cpp"
#include "sk8/code/be/missions/be_deathracemission.cpp"
#include "sk8/code/be/missions/be_skatemission.cpp"
#include "sk8/code/be/missions/be_besttrickmission.cpp"
#include "sk8/code/be/missions/be_jammission.cpp"
#include "sk8/code/be/missions/be_demomission.cpp"
#include "sk8/code/be/missions/be_followmemission.cpp"
#include "sk8/code/be/missions/be_megarampmission.cpp"
#include "sk8/code/be/missions/be_streetskatingmission.cpp"
#include "sk8/code/be/missions/be_tutorialmission.cpp"
#include "sk8/code/be/missions/be_spotracemission.cpp"
#include "sk8/code/be/missions/be_onlinefreeskatemission.cpp"
#include "sk8/code/be/missions/be_promission.cpp"
#include "sk8/code/be/bestates/bestate_manager.cpp"
#include "sk8/code/be/bestates/bestate.cpp"
#include "sk8/code/be/bestates/common/bestate_freeskate.cpp"
#include "sk8/code/be/bestates/common/bestate_challenge101.cpp"
#include "sk8/code/be/bestates/common/bestate_challengeinfo.cpp"
#include "sk8/code/be/bestates/common/bestate_leaderboard.cpp"
#include "sk8/code/be/bestates/common/bestate_signupposter.cpp"
#include "sk8/code/be/bestates/common/bestate_popup.cpp"
#include "sk8/code/be/bestates/common/bestate_nis.cpp"
#include "sk8/code/be/bestates/common/bestate_endchallengeoptions.cpp"
#include "sk8/code/be/bestates/common/bestate_medicalbill.cpp"
#include "sk8/code/be/bestates/common/bestate_unlock.cpp"
#include "sk8/code/be/bestates/common/bestate_pressa.cpp"
#include "sk8/code/be/bestates/common/bestate_teleporter.cpp"
#include "sk8/code/be/bestates/common/bestate_jackedoverlay.cpp"
#include "sk8/code/be/bestates/common/bestate_unlockcoverage.cpp"
#include "sk8/code/be/bestates/virtualkeyboard/bestate_virtualkeyboard.cpp"
#include "sk8/code/be/bestates/cac/bestate_cac.cpp"
#include "sk8/code/be/bestates/cac/bestate_cacdetails.cpp"
#include "sk8/code/be/bestates/cac/cachairselectorinfo.cpp"
#include "sk8/code/be/bestates/cac/cacbeardselectorinfo.cpp"
#include "sk8/code/be/bestates/cac/cacbrandselectorinfo.cpp"
#include "sk8/code/be/bestates/main/bestate_intro.cpp"
#include "sk8/code/be/bestates/main/bestate_mainmenu.cpp"
#include "sk8/code/be/bestates/main/bestate_newskater.cpp"
#include "sk8/code/be/bestates/main/bestate_loadskater.cpp"
#include "sk8/code/be/bestates/main/bestate_gamemodeselect.cpp"
#include "sk8/code/be/bestates/main/bestate_bootflow.cpp"
#include "sk8/code/be/bestates/main/bestate_loading.cpp"
#include "sk8/code/be/bestates/main/bestate_partyplay.cpp"
#include "sk8/code/be/bestates/main/bestate_freeskateoption.cpp"
#include "sk8/code/be/bestates/main/bestate_mainmenuoptions.cpp"
#include "sk8/code/be/bestates/main/bestate_esrb.cpp"
#include "sk8/code/be/bestates/movieplayer/bestate_movieplayer.cpp"
#include "sk8/code/be/bestates/movieplayer/bestate_movieplayerrop.cpp"
#include "sk8/code/be/bestates/movieplayer/bestate_movieplayernotransition.cpp"
#include "sk8/code/be/bestates/options/bestate_optionsbase.cpp"
#include "sk8/code/be/bestates/options/bestate_options.cpp"
#include "sk8/code/be/bestates/options/bestate_cheats.cpp"
#include "sk8/code/be/bestates/options/pc_settings.cpp"   // PC port: the PC rows of the options screens
#include "sk8/code/be/bestates/replay/bestate_replay.cpp"
#include "sk8/code/be/bestates/replay/bestate_ratingmenu.cpp"
#include "sk8/code/be/bestates/filmchallenge/bestate_filmchallenge.cpp"
#include "sk8/code/be/bestates/tutorialchallenge/bestate_tutorialchallenge.cpp"
#include "sk8/code/be/bestates/tutorialchallenge/bestate_tutorialcomplete.cpp"
#include "sk8/code/be/bestates/spotchallenge/bestate_spotchallenge.cpp"
#include "sk8/code/be/bestates/photochallenge/bestate_photochallenge.cpp"
#include "sk8/code/be/bestates/deathracechallenge/bestate_deathracechallenge.cpp"
#include "sk8/code/be/bestates/spotracechallenge/bestate_spotracechallenge.cpp"
#include "sk8/code/be/bestates/followmechallenge/bestate_followmechallenge.cpp"
#include "sk8/code/be/bestates/besttrickchallenge/bestate_besttrickchallenge.cpp"
#include "sk8/code/be/bestates/jamchallenge/bestate_jamchallenge.cpp"
#include "sk8/code/be/bestates/demochallenge/bestate_demochallenge.cpp"
#include "sk8/code/be/bestates/skatechallenge/bestate_skatechallenge.cpp"
#include "sk8/code/be/bestates/prochallenge/bestate_prochallenge.cpp"
#include "sk8/code/be/bestates/xgameschallenge/bestate_xgames_megaramp.cpp"
#include "sk8/code/be/bestates/xgameschallenge/bestate_xgames_leaderboard.cpp"
#include "sk8/code/be/bestates/xgameschallenge/bestate_xgames_streetskating.cpp"
#include "sk8/code/be/bestates/skateshop/bestate_shopclerk.cpp"
#include "sk8/code/be/bestates/skateshop/bestate_shoplounge.cpp"
#include "sk8/code/be/bestates/skateshop/bestate_shopstore.cpp"
#include "sk8/code/be/bestates/skateshop/bestate_shopcoffeetable.cpp"
#include "sk8/code/be/bestates/skateshop/bestate_shopsponsers.cpp"
#include "sk8/code/be/bestates/skateshop/bestate_shopmagazines.cpp"
#include "sk8/code/be/bestates/sidekick/bestate_sidekick.cpp"
#include "sk8/code/be/bestates/sidekick/bestate_profile.cpp"
#include "sk8/code/be/bestates/sidekick/bestate_sidekickvideo.cpp"
#include "sk8/code/be/bestates/sidekick/mediasave/imediasavebackend.cpp"
#include "sk8/code/be/bestates/sidekick/mediasave/bestate_photosave.cpp"
#include "sk8/code/be/bestates/sidekick/mediasave/bestate_onlinephotosave.cpp"
#include "sk8/code/be/bestates/sidekick/mediasave/bestate_replaysave.cpp"
#include "sk8/code/be/bestates/sidekick/mediasave/bestate_onlinefootagesave.cpp"
#include "sk8/code/be/bestates/scrapbook/bestate_spotbible.cpp"
#include "sk8/code/be/bestates/scrapbook/bestate_logbook.cpp"
#include "sk8/code/be/bestates/scrapbook/bestate_mapscreen.cpp"
#include "sk8/code/be/bestates/backpack/bestate_backpack.cpp"
#include "sk8/code/be/bestates/tricktutorial/bestate_tricktutorial.cpp"
#include "sk8/code/be/bestates/howtoplay/bestate_howtoplay.cpp"
#include "sk8/code/be/bestates/howtoplay/bestate_howtoplay_subscreen.cpp"
#include "sk8/code/be/bestates/extras/bestate_extras.cpp"
#include "sk8/code/be/bestates/extras/bestate_bonusvideo.cpp"
#include "sk8/code/be/bestates/extras/bestate_credits.cpp"
#include "sk8/code/be/bestates/online/bestate_tos.cpp"
#include "sk8/code/be/bestates/online/bestate_message.cpp"
#include "sk8/code/be/bestates/online/bestate_adidaspromotion.cpp"
#include "sk8/code/be/bestates/trainstation/bestate_transitmap.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/digitalsig.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/IMemcardSavable.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/MD5.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/MemcardManager.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/MemcardProfile.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/MemcardReplay.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/MemcardPhoto.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/MemcardOnlinePhoto.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/MemcardOnlineFootage.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/rsa.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/fememcardinterface.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/sk8memcardinterface.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/IMemcardFile.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/memorycardhelper.cpp"
// The Xbox 360 memory card manager is platform-neutral code over realmemcard_xenon, which runs on
// PC on the XContent layer of port/platform (xcontent.cpp): compiled as it is.
#include "sk8/code/be/beMemoryCard/dev/source/XenonMemcardManager.cpp"
#include "sk8/code/be/missions/be_mission_constants.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/datakey/signkeyx360.cpp"
#include "sk8/code/be/cac/linkedpool.cpp"
#include "sk8/code/be/bestates/common/bestate_idle.cpp"
#include "packages/sk8generated/dev/generated/attribsys/classes/scoring_trick.cpp"
#include "sk8/code/be/be_game.cpp"
#include "sk8/code/be/beMemoryCard/dev/source/memcardchunk.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x838E5238: Sk8::BE::ProfileBackEnd::tProfileData::~tProfileData (compiler-generated)
// 0x838E54F0: Sk8::BE::SpotBibleBackend::sSpotBibleEntry::sSpotBibleEntry (compiler-generated)
// 0x838E5560: Sk8::BE::SpotBibleBackend::sSpotBibleEntry::~sSpotBibleEntry (compiler-generated)
// 0x838E57F0: Sk8::BE::LogBookBackend::sStatsData::sStatsData (compiler-generated)
// 0x838E5858: Sk8::BE::LogBookBackend::sStatsData::~sStatsData (compiler-generated)
// 0x838E5890: Sk8::BE::LogBookBackend::sChallengeLogEntry::sChallengeLogEntry (compiler-generated)
// 0x838E58D8: Sk8::BE::LogBookBackend::sChallengeLogEntry::~sChallengeLogEntry (compiler-generated)
// 0x838E5D58: eastl::map<unsigned int,Sk8::BE::TricksBackEnd::tTrickStatInfo *,eastl::less<unsigned int>,eastl::allocator>::~map (compiler-generated)
// 0x838E5F28: eastl::queue<enum Sk8::BE::EasterEggsBackEnd::eEasterEggButtons,eastl::deque<enum Sk8::BE::EasterEggsBackEnd::eEasterEggButtons,eastl::allocator,64> >::~queue (compiler-generated)
// 0x838E6018: Sk8::Flow::StateMessage_CancelUpload::~StateMessage_CancelUpload (compiler-generated)
// 0x838E65E0: Sk8::BE::MapBackend::sChallengeIconDetail::sChallengeIconDetail (compiler-generated)
// 0x838E6680: Sk8::BE::MapBackend::sChallengeIconDetail::sChallengeIconDetail(const Sk8::BE::MapBackend::sChallengeIconDetail &) (compiler-generated)
// 0x838E67E8: Sk8::BE::MapBackend::sChallengePopupDetail::sChallengePopupDetail (compiler-generated)
// 0x838E6888: Sk8::BE::MapBackend::sChallengePopupDetail::sChallengePopupDetail(const Sk8::BE::MapBackend::sChallengePopupDetail &) (compiler-generated)
// 0x838E6958: Sk8::BE::MapBackend::sSpotPopupDetail::sSpotPopupDetail (compiler-generated)
// 0x838E69B8: Sk8::BE::MapBackend::sSpotPopupDetail::sSpotPopupDetail(const Sk8::BE::MapBackend::sSpotPopupDetail &) (compiler-generated)
// 0x838E6B30: Sk8::BE::LogBookBackend::sCoverageData::~sCoverageData (compiler-generated)
// 0x838E6F98: Sk8::BE::PhotoSaveDownloadable::~PhotoSaveDownloadable (compiler-generated)
// 0x838E7048: Sk8::BE::PhotoViewDownloadable::~PhotoViewDownloadable (compiler-generated)
// 0x838E70F8: Sk8::BE::SinglePhotoViewDownloadable::~SinglePhotoViewDownloadable (compiler-generated)
// 0x838E71A8: Sk8::BE::VideoSaveDownloadable::~VideoSaveDownloadable (compiler-generated)
// 0x838E7258: Sk8::Flow::StateMessage_FE_ClearGameInvite::~StateMessage_FE_ClearGameInvite (compiler-generated)
// 0x838E7318: Sk8::Flow::StateMessage_FE_ConfirmTOSResponse::~StateMessage_FE_ConfirmTOSResponse (compiler-generated)
// 0x838E7568: eastl::list<Sk8::BE::tReplayKeyframe *,eastl::allocator>::~list (compiler-generated)
// 0x838E7638: cMsgSetDSSTWaterMarking::~cMsgSetDSSTWaterMarking (compiler-generated)
// 0x838E7758: cMsgReplayInMainGUIMode::~cMsgReplayInMainGUIMode (compiler-generated)
// 0x838E7850: cMsgFETimeline::~cMsgFETimeline (compiler-generated)
// 0x838E78D8: cMsgReceiveEncoderTimeline::~cMsgReceiveEncoderTimeline (compiler-generated)
// 0x838E7A10: eastl::array<Sk8::BE::_CACPartID,14>::array (compiler-generated)
// 0x838E80F8: Sk8::BE::CACPartDBSchemaLoadedCallback::~CACPartDBSchemaLoadedCallback (compiler-generated)
// 0x838E8120: eastl::fixed_map<unsigned int,enum Sk8::BE::eCACPartAttribute,24,0,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x838E8570: xcore::xfixed_string<char,32,9,0,0>::operator=(const xcore::xfixed_string<char,32,9,0,0> &) (compiler-generated)
// 0x838E9158: Sk8::BE::CACMorphParams::MorphScreenData::MorphScreenData(const Sk8::BE::CACMorphParams::MorphScreenData &) (compiler-generated)
// 0x838E9268: eastl::pair<enum Sk8::FE::eCaCState,Sk8::BE::CACMorphParams::MorphScreenData>::~pair (compiler-generated)
// 0x838EACB8: Sk8::BackEndState_MainMenu::~BackEndState_MainMenu (compiler-generated)
// 0x838EAD98: Sk8::BackEndState_BootFlow::~BackEndState_BootFlow (compiler-generated)
// 0x838EAE50: Sk8::BackEndState_LoadingTips::~BackEndState_LoadingTips (compiler-generated)
// 0x838EAF08: Sk8::BackEndState_LoadingWelcome::~BackEndState_LoadingWelcome (compiler-generated)
// 0x838EB080: Sk8::BackEndState_OptionsBase::~BackEndState_OptionsBase (compiler-generated)
// 0x838EB120: Sk8::BackEndState_MainMenuOptions::~BackEndState_MainMenuOptions (compiler-generated)
// 0x838EB388: Sk8::BackEndState_Options::~BackEndState_Options (compiler-generated)
// 0x838EB468: Sk8::BackEndState_Cheats::~BackEndState_Cheats (compiler-generated)
// 0x838EB790: eastl::fixed_string<char,32,0,xcore::eastl_allocator<20,1> >::~fixed_string (compiler-generated)
// 0x838EBBE0: Sk8::BackEndState_AdidasPromotion::~BackEndState_AdidasPromotion (compiler-generated)
// 0x838EBD58: Sk8::BackEndState_Credits::~BackEndState_Credits (compiler-generated)
// 0x838EBE68: Sk8::BackEndState_Idle::BackEndState_Idle (compiler-generated)
// 0x838EBEA8: Sk8::BackEndState_MapScreen::BackEndState_MapScreen (compiler-generated)
// 0x838EBEE8: Sk8::BackEndState_LogBook::BackEndState_LogBook (compiler-generated)
// 0x838EBF28: Sk8::BackEndState_SpotBible::BackEndState_SpotBible (compiler-generated)
// 0x838EBF68: Sk8::BackEndState_ShopLounge::BackEndState_ShopLounge (compiler-generated)
// 0x838EBFB8: Sk8::BackEndState_ShopStore::BackEndState_ShopStore (compiler-generated)
// 0x838EC008: Sk8::BackEndState_ShopCoffeeTable::BackEndState_ShopCoffeeTable (compiler-generated)
// 0x838EC048: Sk8::BackEndState_EndChallengeOptions::BackEndState_EndChallengeOptions (compiler-generated)
// 0x838EC088: Sk8::BackEndState_RatingMenu::BackEndState_RatingMenu (compiler-generated)
// 0x838EC0C8: Sk8::BackEndState_JamChallenge::BackEndState_JamChallenge (compiler-generated)
// 0x838EC108: Sk8::BackEndState_Extras::BackEndState_Extras (compiler-generated)
// 0x838EC148: Sk8::BackEndState_BonusVideo::BackEndState_BonusVideo (compiler-generated)
// 0x838EC188: Sk8::BackEndState_LoadingController::BackEndState_LoadingController (compiler-generated)
// 0x838EC1C8: Sk8::BackEndState_Intro::BackEndState_Intro (compiler-generated)
// 0x838EC208: Sk8::BackEndState_HowToPlaySubscreen::BackEndState_HowToPlaySubscreen (compiler-generated)
// 0x838EC248: Sk8::BackEndState_HowToPlay::BackEndState_HowToPlay (compiler-generated)
// 0x838EC288: Sk8::BackEndState_SignUpPoster::BackEndState_SignUpPoster (compiler-generated)
// 0x838EC2C8: Sk8::BackEndState_ComingSoon::BackEndState_ComingSoon (compiler-generated)
// 0x838EC308: Sk8::BackEndState_Challenge101::BackEndState_Challenge101 (compiler-generated)
// 0x838EC348: Sk8::BackEndState_ChallengeInfo::BackEndState_ChallengeInfo (compiler-generated)
// 0x838EC388: Sk8::BackEndState_TutorialComplete::BackEndState_TutorialComplete (compiler-generated)
// 0x838EC3C8: Sk8::BackEndState_ESRB::BackEndState_ESRB (compiler-generated)
// 0x838ECA38: Sk8::BackEndState_Idle::~BackEndState_Idle (compiler-generated)
// 0x838ECA60: Sk8::BackEndState_MapScreen::~BackEndState_MapScreen (compiler-generated)
// 0x838ECA88: Sk8::BackEndState_LogBook::~BackEndState_LogBook (compiler-generated)
// 0x838ECAB0: Sk8::BackEndState_SpotBible::~BackEndState_SpotBible (compiler-generated)
// 0x838ECAD8: Sk8::BackEndState_ShopLounge::~BackEndState_ShopLounge (compiler-generated)
// 0x838ECB10: Sk8::BackEndState_ShopStore::~BackEndState_ShopStore (compiler-generated)
// 0x838ECB48: Sk8::BackEndState_ShopCoffeeTable::~BackEndState_ShopCoffeeTable (compiler-generated)
// 0x838ECB70: Sk8::BackEndState_EndChallengeOptions::~BackEndState_EndChallengeOptions (compiler-generated)
// 0x838ECB98: Sk8::BackEndState_RatingMenu::~BackEndState_RatingMenu (compiler-generated)
// 0x838ECBC0: Sk8::BackEndState_JamChallenge::~BackEndState_JamChallenge (compiler-generated)
// 0x838ECBE8: Sk8::BackEndState_Extras::~BackEndState_Extras (compiler-generated)
// 0x838ECC10: Sk8::BackEndState_BonusVideo::~BackEndState_BonusVideo (compiler-generated)
// 0x838ECC38: Sk8::BackEndState_LoadingController::~BackEndState_LoadingController (compiler-generated)
// 0x838ECC60: Sk8::BackEndState_Intro::~BackEndState_Intro (compiler-generated)
// 0x838ECC88: Sk8::BackEndState_HowToPlaySubscreen::~BackEndState_HowToPlaySubscreen (compiler-generated)
// 0x838ECCB0: Sk8::BackEndState_HowToPlay::~BackEndState_HowToPlay (compiler-generated)
// 0x838ECCD8: Sk8::BackEndState_SignUpPoster::~BackEndState_SignUpPoster (compiler-generated)
// 0x838ECD00: Sk8::BackEndState_ComingSoon::~BackEndState_ComingSoon (compiler-generated)
// 0x838ECD28: Sk8::BackEndState_Challenge101::~BackEndState_Challenge101 (compiler-generated)
// 0x838ECD50: Sk8::BackEndState_ChallengeInfo::~BackEndState_ChallengeInfo (compiler-generated)
// 0x838ECD78: Sk8::BackEndState_TutorialComplete::~BackEndState_TutorialComplete (compiler-generated)
// 0x838ECDA0: Sk8::BackEndState_ESRB::~BackEndState_ESRB (compiler-generated)
// 0x838ECEE0: Sk8::BackEndState_FreeSkate::~BackEndState_FreeSkate (compiler-generated)
// 0x838ECF90: Sk8::BackEndState_LeaderBoard::~BackEndState_LeaderBoard (compiler-generated)
// 0x838ED0A8: xcore::xhash_map<enum Sk8::FE::eSk8FEScreenState,int,7,0,Sk8::BackEndState_NIS::FEScreenState_hash,eastl::equal_to<enum Sk8::FE::eSk8FEScreenState>,0>::xhash_map (compiler-generated)
// 0x838ED0E8: Sk8::BackEndState_NIS::~BackEndState_NIS (compiler-generated)
// 0x838ED160: eastl::hash_map<enum Sk8::FE::eSk8FEScreenState,int,Sk8::BackEndState_NIS::FEScreenState_hash,eastl::equal_to<enum Sk8::FE::eSk8FEScreenState>,xcore::eastl_allocator<7,0>,0>::~hash_map (compiler-generated)
// 0x838ED1D0: Sk8::BackEndState_MedicalBill::~BackEndState_MedicalBill (compiler-generated)
// 0x838ED328: Sk8::BackEndState_Unlock::~BackEndState_Unlock (compiler-generated)
// 0x838ED3A8: Sk8::BackEndState_PressA::~BackEndState_PressA (compiler-generated)
// 0x838ED508: Sk8::BackEndState_JackedOverlay::~BackEndState_JackedOverlay (compiler-generated)
// 0x838ED578: Sk8::BackEndState_UnlockCoverage::~BackEndState_UnlockCoverage (compiler-generated)
// 0x838EDEA8: xcore::xvector<Sk8::CACBrandSelectorInfo::BrandInfo,9,0>::xvector (compiler-generated)
// 0x838EE078: Sk8::Flow::StateMessage_ChangeSkaterProfile::~StateMessage_ChangeSkaterProfile (compiler-generated)
// 0x838EE178: Sk8::BackEndState_LoadingQuick::~BackEndState_LoadingQuick (compiler-generated)
// 0x838EE2A8: Sk8::Flow::StateMessage_StartNewPartyPlayChallenge::~StateMessage_StartNewPartyPlayChallenge (compiler-generated)
// 0x838EE4F0: Sk8::Flow::StateMessage_RestartChallenge::~StateMessage_RestartChallenge (compiler-generated)
// 0x838EE5A8: Sk8::BackEndState_Replay::~BackEndState_Replay (compiler-generated)
// 0x838EE660: cMsgReplayUseReplayCameras::~cMsgReplayUseReplayCameras (compiler-generated)
// 0x838EE710: Sk8::Flow::StateMessage_ExitReplay::~StateMessage_ExitReplay (compiler-generated)
// 0x838EE7C0: Sk8::Flow::StateMessage_FE_CloseReplay::~StateMessage_FE_CloseReplay (compiler-generated)
// 0x838EE870: Sk8::Flow::StateMessage_OnlineExitReplay::~StateMessage_OnlineExitReplay (compiler-generated)
// 0x838EE8E8: cMsgDataSysResetSystem::~cMsgDataSysResetSystem (compiler-generated)
// 0x838EEA28: Sk8::Flow::StateMessage_SetupRenderToWeb::~StateMessage_SetupRenderToWeb (compiler-generated)
// 0x838EEAD8: Sk8::Flow::StateMessage_SetupPhotoToWeb::~StateMessage_SetupPhotoToWeb (compiler-generated)
// 0x838EEBE8: Sk8::Flow::StateMessage_TriggerPhotoDownload::~StateMessage_TriggerPhotoDownload (compiler-generated)
// 0x838EEC58: Sk8::BackEndState_FilmChallenge::~BackEndState_FilmChallenge (compiler-generated)
// 0x838EECC8: Sk8::BackEndState_TutorialChallenge::~BackEndState_TutorialChallenge (compiler-generated)
// 0x838EED38: Sk8::BackEndState_SpotChallenge::~BackEndState_SpotChallenge (compiler-generated)
// 0x838EEDC0: Sk8::BackEndState_PhotoChallenge::~BackEndState_PhotoChallenge (compiler-generated)
// 0x838EEE48: Sk8::BackEndState_DeathRaceChallenge::~BackEndState_DeathRaceChallenge (compiler-generated)
// 0x838EEEB8: Sk8::BackEndState_SpotRaceChallenge::~BackEndState_SpotRaceChallenge (compiler-generated)
// 0x838EEF28: Sk8::BackEndState_FollowMeChallenge::~BackEndState_FollowMeChallenge (compiler-generated)
// 0x838EEFF8: Sk8::BackEndState_BestTrickChallenge::~BackEndState_BestTrickChallenge (compiler-generated)
// 0x838EF068: Sk8::BackEndState_DemoChallenge::~BackEndState_DemoChallenge (compiler-generated)
// 0x838EF0D8: Sk8::BackEndState_SkateChallenge::~BackEndState_SkateChallenge (compiler-generated)
// 0x838EF148: Sk8::BackEndState_ProChallenge::~BackEndState_ProChallenge (compiler-generated)
// 0x838EF200: Sk8::BackEndState_XGamesLeaderBoard::~BackEndState_XGamesLeaderBoard (compiler-generated)
// 0x838EF2B8: Sk8::BackEndState_ShopSponsers::~BackEndState_ShopSponsers (compiler-generated)
// 0x838EF328: Sk8::BackEndState_ShopMagazines::~BackEndState_ShopMagazines (compiler-generated)
// 0x838EF4A8: Sk8::Flow::StateMessage_ToggleMessenger::~StateMessage_ToggleMessenger (compiler-generated)
// 0x838EF558: Sk8::Flow::StateMessage_FE_GoBack::~StateMessage_FE_GoBack (compiler-generated)
// 0x838EF608: Sk8::Flow::StateMessage_ViewGamercard::~StateMessage_ViewGamercard (compiler-generated)
// 0x838EF6B8: Sk8::Flow::StateMessage_FE_GetPreviousLeaderboard::~StateMessage_FE_GetPreviousLeaderboard (compiler-generated)
// 0x838EF768: Sk8::Flow::StateMessage_FE_GetNextLeaderboard::~StateMessage_FE_GetNextLeaderboard (compiler-generated)
// 0x838EF828: Sk8::Flow::StateMessage_SetSmartPhoneState::~StateMessage_SetSmartPhoneState (compiler-generated)
// 0x838EF8D8: Sk8::Flow::StateMessage_OpenBrowseSelection::~StateMessage_OpenBrowseSelection (compiler-generated)
// 0x838EF988: Sk8::Flow::StateMessage_SmartPhoneSelection::~StateMessage_SmartPhoneSelection (compiler-generated)
// 0x838EFA38: Sk8::Flow::StateMessage_NotifyOptionPressed::~StateMessage_NotifyOptionPressed (compiler-generated)
// 0x838EFB00: Sk8::Flow::StateMessage_ViewMedia::~StateMessage_ViewMedia (compiler-generated)
// 0x838EFBB0: Sk8::Flow::StateMessage_OpenMediaBrowsing::~StateMessage_OpenMediaBrowsing (compiler-generated)
// 0x838EFC60: Sk8::Flow::StateMessage_RateCommunityMedia::~StateMessage_RateCommunityMedia (compiler-generated)
// 0x838EFD10: Sk8::Flow::StateMessage_FE_ReplaceReplayPhoto::~StateMessage_FE_ReplaceReplayPhoto (compiler-generated)
// 0x838EFDC0: Sk8::Flow::StateMessage_FE_RemoveReplayPhoto::~StateMessage_FE_RemoveReplayPhoto (compiler-generated)
// 0x838EFE88: Sk8::Flow::StateMessage_FE_RemoveReplayVideo::~StateMessage_FE_RemoveReplayVideo (compiler-generated)
// 0x838EFF38: Sk8::Flow::StateMessage_TriggerVideoDownload::~StateMessage_TriggerVideoDownload (compiler-generated)
// 0x838F0078: Sk8::Flow::StateMessage_OpenUploadedPhotos::~StateMessage_OpenUploadedPhotos (compiler-generated)
// 0x838F0128: Sk8::Flow::StateMessage_ConvertPrivateSession::~StateMessage_ConvertPrivateSession (compiler-generated)
// 0x838F01D8: Sk8::Flow::StateMessage_DestructiveActionConfirmed::~StateMessage_DestructiveActionConfirmed (compiler-generated)
// 0x838F0298: Sk8::Flow::StateMessage_FreeSkateTypeChosen::~StateMessage_FreeSkateTypeChosen (compiler-generated)
// 0x838F0368: Sk8::BackEndState_SidekickVideo::~BackEndState_SidekickVideo (compiler-generated)
// 0x838F0418: Sk8::Flow::StateMessage_MovieExit::~StateMessage_MovieExit (compiler-generated)
// 0x838F04C8: Sk8::Flow::StateMessage_MovieStop::~StateMessage_MovieStop (compiler-generated)
// 0x838F0588: Sk8::Flow::StateMessage_MoviePlay::~StateMessage_MoviePlay (compiler-generated)
// 0x838F0638: Sk8::Flow::StateMessage_OnlineEnterReplay::~StateMessage_OnlineEnterReplay (compiler-generated)
// 0x838F06C8: Sk8::BackEndState_Backpack::~BackEndState_Backpack (compiler-generated)
// 0x838F08A8: Sk8::BackEndState_TOS::~BackEndState_TOS (compiler-generated)
// 0x838F09E8: Sk8::Flow::StateMessage_FE_GetGameInviteDetails::~StateMessage_FE_GetGameInviteDetails (compiler-generated)
// 0x838F0A10: Sk8::FE::sMessageInfo::~sMessageInfo (compiler-generated)
// 0x838F0AE8: Sk8::Flow::StateMessage_FE_GameInviteResponse::~StateMessage_FE_GameInviteResponse (compiler-generated)
// 0x838F1240: RealmcIface::IGameInterface::IGameInterface (compiler-generated)
// 0x838F1418: EA::Memcard::MemcardEntry::~MemcardEntry (compiler-generated)
// 0x838F16B0: Sk8::Flow::StateMessage_ReplayDataLoaded::~StateMessage_ReplayDataLoaded (compiler-generated)
// 0x838F1770: Sk8::Flow::StateMessage_EnterReplay::~StateMessage_EnterReplay (compiler-generated)
// 0x838F2158: Sk8::Flow::StateMessage_Memcard_BootFlow_Complete::~StateMessage_Memcard_BootFlow_Complete (compiler-generated)
// 0x838F2208: Sk8::Flow::StateMessage_Memcard_BootFlow_SignedIn::~StateMessage_Memcard_BootFlow_SignedIn (compiler-generated)
// 0x838F8F00: Sk8::BE::LogBookBackend::sCoverageData::sCoverageData(const Sk8::BE::LogBookBackend::sCoverageData &) (compiler-generated)
// 0x839031E0: Sk8::BE::MapBackend::sChallengeIconDetail::operator=(const Sk8::BE::MapBackend::sChallengeIconDetail &) (compiler-generated)
// 0x83903318: Sk8::BE::LogBookBackend::sCoverageData::operator=(const Sk8::BE::LogBookBackend::sCoverageData &) (compiler-generated)
// 0x839087B8: eastl::hash_node<eastl::pair<enum Sk8::BE::PARTSLOT const ,eastl::vector<Sk8::BE::_CACPartID,eastl::allocator> >,0>::~hash_node (compiler-generated)
// 0x8390F9B0: Sk8::BE::CACRecord::~CACRecord (compiler-generated)
// 0x8390FA48: eastl::stack<Sk8::BE::CACPart,eastl::vector<Sk8::BE::CACPart,eastl::allocator> >::~stack (compiler-generated)
