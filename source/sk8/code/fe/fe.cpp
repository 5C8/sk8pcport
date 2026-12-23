// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::FrontEndManager: the front end's screens, popups, transitions and per-frame update, with the screen,
/// transition and popup tables (gScreenTemplate, gTransitionLUT, gPopupTemplate).

#include "fe.h"

#include "fe_popup.h"
#if !defined(EA_PLATFORM_XENON)
#include "render/graphicsman.h"   // ViewCamera::ScreenAspect (PC)
#include "sk8pc/log.h"             // edge offset changes (PC)
#include "sk8pc/options.h"         // hud_spread (PC)
#include "fe/pc_prompts.h"          // button prompts of the controller used last (PC)
#endif
#include "keyboard_usb.h"
#include "systemhud.hpp"
#include "audio/audioassetmanager.h"
#include "audio/audiosystem.h"
#include "be/be_fe.h"
#include "be/be_game.h"
#include "be/be_replay.h"
#include "be/be_stats.h"
#include "be/be_tricks.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_popup.h"
#include "be/bestates/photochallenge/bestate_photochallenge.h"
#include "be/bestates/skateshop/bestate_shopclerk.h"
#include "be/bestates/skateshop/bestate_shoplounge.h"
#include "be/bestates/skateshop/bestate_shopstore.h"
#include "be/map/be_map.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/progressionmanager.h"
#include "fe/apt/aptinputintegration.h"
#include "fe/apt/aptloadingintegration.h"
#include "fe/apt/aptmovieintegration.h"
#include "fe/apt/aptrenderingintegration.h"
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 (no HUD2) */
#include "fe/hud2/components/minimap.h"
#endif
#include "generated/eventsys/messages/cmsgadddebugfescreenstack.h"
#include "generated/eventsys/messages/cmsgfilmreplayautoplayfinished.h"
#include "generated/eventsys/messages/cmsgjuicetofe.h"
#include "generated/eventsys/messages/cmsgmanualtimecontrollerstate.h"
#include "generated/eventsys/messages/cmsgmanualtimecurrentframe.h"
#include "generated/eventsys/messages/cmsgmanualtimestartendframes.h"
#include "generated/eventsys/messages/cmsgnisfeevent.h"
#include "generated/eventsys/messages/cmsgnisfepushstate.h"
#include "generated/eventsys/messages/cmsgnisferequestpreload.h"
#include "generated/eventsys/messages/cmsgnisloadfinish.h"
#include "generated/eventsys/messages/cmsgopendemouploadphotopopup.h"
#include "generated/eventsys/messages/cmsgopenmaxmediapopup.h"
#include "generated/eventsys/messages/cmsgopenunlockcoverageoverlay.h"
#include "generated/eventsys/messages/cmsgopenunlockoverlay.h"
#include "generated/eventsys/messages/cmsgpausesim.h"
#include "generated/eventsys/messages/cmsgremovedebugfescreenstack.h"
#include "generated/eventsys/messages/cmsgrenderingphotostoragecomplete.h"
#include "generated/eventsys/messages/cmsgrumblestate.h"
#include "generated/eventsys/messages/cmsgsecurityspotted.h"
#include "generated/eventsys/messages/cmsgsetsubtitle.h"
#include "generated/eventsys/messages/cmsgshopspeechended.h"
#include "generated/eventsys/messages/cmsgstreamerstalledprestofe.h"
#include "generated/eventsys/messages/cmsgtrickcallout.h"
#include "generated/eventsys/messages/cmsgtrickcalloutdone.h"
#include "generated/eventsys/messages/cmsgworldpainter_keychange.h"
#include "juice/juiceskatefemanager.h"
#include "juicecore/juicecore.h"
#include "main/debugmenus/fedebugmenu.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "main/simpres/simthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "presentation/presentation.h"
#include "sim/nismanager.h"
#include "sim/transitionmanager.h"
#include "util/WorldPainter/layerman.h"
#include "be/bestates/common/bestate_nis.h"
#include "fe/apt/aptconstants.h"
#include "physics/phystypes.h"
#include "scaffold/profiling/Profile.h"
#include "scaffold/util/singletonholder.h"

#include <stdlib.h>
#include <time.h>
#include <string.h>

namespace Sk8 {
namespace FE {

/// Every front-end screen (eSk8FEScreenState order): template name, movie under source/screens/, transition.
sScreenTemplates gScreenTemplate[136] = {   // zd 10/11 0x844BDB50: 136 rows, ends with ESRB
    { "Ignore", NULL, eTransitionType_None },
    { "Main", "main.swf", eTransitionType_None },
    { "Loading_Blank", "loading/bootflow_blank.swf", eTransitionType_TransitionAtEnd },
    { "Loading_Legal", "loading/legal.swf", eTransitionType_TransitionAtEnd },
    { "Loading_Tips", "loading/tipsloader.swf", eTransitionType_TransitionNow },
    { "Loading_Welcome", "loading/welcomeloader.swf", eTransitionType_TransitionNow },
    { "Loading_Controller", "loading/controllerloader.swf", eTransitionType_TransitionNow },
    { "Loading_Quick", "loading/quickloader.swf", eTransitionType_TransitionNow },
    { "Loading_PressStart", "loading/pressstart.swf", eTransitionType_TransitionNow },
    { "Sk8Popup", "popup/sk8popup.swf", eTransitionType_None },
    { "SidekickPopup", "popup/sidekickpopup.swf", eTransitionType_None },
    { "Background", "main/FE_root.swf", eTransitionType_None },
    { "LetterBox", "main/letterbox.swf", eTransitionType_None },
    { "MainMenuIntro", "main/mainmenu_intro.swf", eTransitionType_TransitionNow },
    { "MainMenu", "main/mainmenu.swf", eTransitionType_TransitionNow },
    { "SkateShop_Clerk_Adidas", "shop/shop_clerk_adidas.swf", eTransitionType_TransitionNow },
    { "SkateShop_Clerk_Punk", "shop/shop_clerk_punk.swf", eTransitionType_TransitionNow },
    { "SkateShop_Clerk_Street", "shop/shop_clerk_street.swf", eTransitionType_TransitionNow },
    { "SkateShop_Lounge_Punk", "shop/shop_lounge_punk.swf", eTransitionType_TransitionNow },
    { "SkateShop_Lounge_Street", "shop/shop_lounge_street.swf", eTransitionType_TransitionNow },
    { "SkateShop_Shopping_Punk", "shop/shop_shopping_punk.swf", eTransitionType_TransitionNow },
    { "SkateShop_Shopping_Street", "shop/shop_shopping_street.swf", eTransitionType_TransitionNow },
    { "SkateShop_CoffeeTable_Punk", "shop/shop_coffeetable_punk.swf", eTransitionType_TransitionNow },
    { "SkateShop_CoffeeTable_Street", "shop/shop_coffeetable_street.swf", eTransitionType_TransitionNow },
    { "SkateShop_Magazine", "shop/magazine.swf", eTransitionType_TransitionNow },
    { "SkateShop_PromoVideo", "shop/promovideo.swf", eTransitionType_None },
    { "SkateShop_SponsorshipBrowser", "shop/sponsorshipbrowser.swf", eTransitionType_TransitionNow },
    { "ActionOverlay", "hud/hud_action_overlay.swf", eTransitionType_None },
    { "PauseOverlay", "options/pause_options.swf", eTransitionType_None },
    { "BackpackOverlay", "backpack/backpack.swf", eTransitionType_TransitionNow },
    { "ReplayOverlay", "replay/replay.swf", eTransitionType_None },
    { "ReplayRatingBarOverlay", "replay/ratingbar.swf", eTransitionType_None },
    { "SidekickOverlay", "sidekick/sidekick.swf", eTransitionType_TransitionNow },
    { "SidekickVideoPlayer", "sidekick/mediabrowser/bc/bcvidplay.swf", eTransitionType_None },
    { "ChallengeInfo", "challenge/challenge_objectives.swf", eTransitionType_None },
    { "HUD_FilmChallengeOverlay", "hud/hud_film_challenge_overlay.swf", eTransitionType_None },
    { "HUD_Spot_Challenge_Overlay", "hud/hud_spot_challenge_overlay.swf", eTransitionType_None },
    { "Spot_Challenge_Magazine", "hud/hud_spot_challenge_magazine.swf", eTransitionType_None },
    { "OwnTheSpot_OutroOverlay", "challenge/ownthespot.swf", eTransitionType_None },
    { "HUD_Base", "hud/hudbase.swf", eTransitionType_None },
    { "Map_Main", "mapping/mapscreen.swf", eTransitionType_TransitionNow },
    { "Logbook_Front", "mapping/logbook.swf", eTransitionType_TransitionNow },
    { "Spotbible_Front", "mapping/spotbible.swf", eTransitionType_TransitionNow },
    { "SignUp_Poster", "challenge/challenge_signup.swf", eTransitionType_None },
    { "MedicalBill", "hudComponents/medicalbill.swf", eTransitionType_None },
    { "UnlockOverlay", "hudComponents/unlock.swf", eTransitionType_None },
    { "HUD_Online_Freeskate_Overlay", "hud/hud_online_freeskate_overlay.swf", eTransitionType_None },
    { "HUD_Photo_Challenge_Overlay", "hud/hud_photo_challenge_overlay.swf", eTransitionType_None },
    { "HUD_Pro_Challenge_Overlay", "hud/hud_pro/hud_pro_challenge_overlay.swf", eTransitionType_None },
    { "HUD_Skate_Challenge_Overlay", "hud/hud_skate/hud_skate_challenge_overlay.swf", eTransitionType_None },
    { "HUD_DeathRace_Challenge_Overlay", "hud/hud_deathrace/hud_deathrace_challenge_overlay.swf", eTransitionType_None },
    { "HUD_SpotRace_Challenge_Overlay", "hud/hud_spotrace_challenge_overlay.swf", eTransitionType_None },
    { "HUD_Tutorial_Challenge_Overlay", "hud/hud_tutorial/hud_tutorial_challenge_overlay.swf", eTransitionType_None },
    { "DeathRace_Challenge_LeaderBoard", "hudComponents/leaderboard.swf", eTransitionType_None },
    { "XGames_LeaderBoard", "xgames/xgames_leaderboard.swf", eTransitionType_None },
    { "HUD_BestTrick_Challenge_Overlay", "hud/hud_besttrick_challenge_overlay.swf", eTransitionType_None },
    { "HUD_Jam_Challenge_Overlay", "hud/hud_jam_challenge_overlay.swf", eTransitionType_None },
    { "HUD_Demo_Challenge_Overlay", "hud/hud_demo_challenge_overlay.swf", eTransitionType_None },
    { "HUD_XGamesMegaramp_Challenge_Overlay", "hud/hud_xgames/hud_megaramp_challenge_overlay.swf", eTransitionType_None },
    { "HUD_XGamesStreetSkating_Challenge_Overlay", "hud/hud_xgames/hud_streetskating_challenge_overlay.swf", eTransitionType_None },
    { "MessengerScreen", "online/messenger_new.swf", eTransitionType_None },
    { "ReadMessage", "online/read_message.swf", eTransitionType_None },
    { "OnlinePlayersList", "hud/hud_online_players.swf", eTransitionType_None },
    { "VirtualKeyboard", "virtualkeyboard/skatevirtualkeyboard.swf", eTransitionType_None },
    { "LoadSkater", "profile/profileselect.swf", eTransitionType_TransitionNow },
    { "GameModeSelect", "profile/gamemodeselect.swf", eTransitionType_TransitionNow },
    { "OnlineEventLog", "hud/hud_online_eventlog.swf", eTransitionType_None },
    { "OnlineTimer", "hud/hud_online_timer.swf", eTransitionType_None },
    { "OnlineSpectatorOverlay", "hudComponents/spectator_mode.swf", eTransitionType_None },
    { "ToSScreen", "online/tos_screen.swf", eTransitionType_None },
    { "CheatsScreenOverlay", "options/cheats.swf", eTransitionType_TransitionNow },
    { "TrickTutorial", "tricks/tricktutorial.swf", eTransitionType_TransitionNow },
    { "CaCBase", "cac/cacbase.swf", eTransitionType_TransitionNow },
    { "CaCDetails", "cac/cacinfo.swf", eTransitionType_None },
    { "ExtrasMenu", "extras/extrasmenu.swf", eTransitionType_TransitionNow },
    { "BonusVideo", "extras/bonusvideo.swf", eTransitionType_None },
    { "Credits", "extras/credits.swf", eTransitionType_TransitionNow },
    { "MoviePlayer", "movieplayer/movieplayer.swf", eTransitionType_TransitionNow },
    { "MoviePlayerROP", "movieplayer/movieplayer.swf", eTransitionType_None },
    { "MoviePlayerNoTransition", "movieplayer/sponsormovieplayer.swf", eTransitionType_None },
    { "NIS", "movieplayer/nis.swf", eTransitionType_None },
    { "MatchingUpSkaters", "online/matchingupskaters.swf", eTransitionType_None },
    { "AdidasPromotion", "online/adidas_promotion.swf", eTransitionType_None },
    { "DebugFonts", "debug/Offset_master.swf", eTransitionType_None },
    { "TransitMap", "trainstation/transitmap.swf", eTransitionType_None },
    { "TestNIS", "nis/Pro_bio_overlay.swf", eTransitionType_None },
    { "Pro_Bio_Info", "nis/pro_bioinfo_overlay.swf", eTransitionType_None },
    { "Pro_Challenge", "nis/pro_challengeinfo_overlay.swf", eTransitionType_None },
    { "HUD_FollowMe_Challenge", "hud/hud_followme/hud_followme_challenge_overlay.swf", eTransitionType_None },
    { "EndChallengeOptions", "hudComponents/endchallengeoptions.swf", eTransitionType_None },
    { "MainMenuDemo", "demo/mainmenu.swf", eTransitionType_TransitionNow },
    { "HowToPlayMenu", "demo/tutorialmenu.swf", eTransitionType_None },
    { "ComingSoon", "demo/comingsoon.swf", eTransitionType_TransitionNow },
    { "SpotFound", "challenge/spotfound.swf", eTransitionType_None },
    { "SpotOwned", "challenge/ownthespot.swf", eTransitionType_None },
    { "PartyPlay", "main/partyplay.swf", eTransitionType_TransitionNow },
    { "Challenge101", "tutorials/skate101.swf", eTransitionType_None },
    { "TutorialEnd", "tutorials/tutorial_end.swf", eTransitionType_None },
    { "Imagesize_DoublePage_Large", "nis/imagesize_doublepage_large.swf", eTransitionType_None },
    { "Imagesize_FullPage_Tall", "nis/imagesize_fullpage_tall.swf", eTransitionType_None },
    { "Imagesize_HalfPage_Med", "nis/imagesize_halfpage_med.swf", eTransitionType_None },
    { "Imagesize_QuarterPage_Small", "nis/imagesize_quarterpage_small.swf", eTransitionType_None },
    { "Imagesize_SBMCover", "nis/imagesize_sbmcover.swf", eTransitionType_None },
    { "Imagesize_ThrasherCover", "nis/imagesize_thrashercover.swf", eTransitionType_None },
    { "SponsorLogo_Setup", "nis/sponsorlogo_setup.swf", eTransitionType_None },
    { "Tutorial_Grind", "nis/tutorial_nis/grind_tutorial.swf", eTransitionType_None },
    { "Tutorial_Grind_PS3", "nis/tutorial_nis/grind_tutorial_ps3.swf", eTransitionType_None },
    { "Tutorial_JDill", "nis/tutorial_nis/jdill_tutorial.swf", eTransitionType_None },
    { "Tutorial_JDill_PS3", "nis/tutorial_nis/jdill_tutorial_ps3.swf", eTransitionType_None },
    { "Tutorial_DWay", "nis/tutorial_nis/dway_tutorial.swf", eTransitionType_None },
    { "Tutorial_DWay_PS3", "nis/tutorial_nis/dway_tutorial_ps3.swf", eTransitionType_None },
    { "Tutorial_AdvancedFlips", "nis/tutorial_nis/advancedflips_tutorial.swf", eTransitionType_None },
    { "Tutorial_AdvancedFlips_PS3", "nis/tutorial_nis/advancedflips_tutorial_ps3.swf", eTransitionType_None },
    { "Tutorial_Airs", "nis/tutorial_nis/airs_tutorial.swf", eTransitionType_None },
    { "Tutorial_Airs_PS3", "nis/tutorial_nis/airs_tutorial_ps3.swf", eTransitionType_None },
    { "Tutorial_Basics", "nis/tutorial_nis/basics.swf", eTransitionType_None },
    { "Tutorial_Basics_PS3", "nis/tutorial_nis/basics_ps3.swf", eTransitionType_None },
    { "Tutorial_Prod", "nis/tutorial_nis/prod_tutorial.swf", eTransitionType_None },
    { "Tutorial_Prod_PS3", "nis/tutorial_nis/prod_tutorial_ps3.swf", eTransitionType_None },
    { "Tutorial_Timing", "nis/tutorial_nis/timing_tutorial.swf", eTransitionType_None },
    { "Tutorial_Timing_PS3", "nis/tutorial_nis/timing_tutorial_ps3.swf", eTransitionType_None },
    { "Tutorial_CHaslam", "nis/tutorial_nis/chaslam_tutorial_new.swf", eTransitionType_None },
    { "Tutorial_CHaslam_PS3", "nis/tutorial_nis/chaslam_tutorial_ps3.swf", eTransitionType_None },
    { "Tutorial_MCarroll", "nis/tutorial_nis/mcarroll_tutorial.swf", eTransitionType_None },
    { "Tutorial_MCarroll_PS3", "nis/tutorial_nis/mcarroll_tutorial_ps3.swf", eTransitionType_None },
    { "PhotoTreatment", "hudComponents/phototreatment.swf", eTransitionType_None },
    { "PartyPlayPressA", "challenge/partyplaypresscontinue.swf", eTransitionType_None },
    { "FreeSkateOption", "main/freeskate_options.swf", eTransitionType_TransitionNow },
    { "Teleporter", "popup/xgames_popup.swf", eTransitionType_None },
    { "NIS_Overlay", "nis/nis_overlay.swf", eTransitionType_None },
    { "JackedOverlay", "hudComponents/jacked.swf", eTransitionType_None },
    { "UnlockCoverageOverlay", "hudComponents/magcoverage.swf", eTransitionType_None },
    { "MainMenuOptions", "main/main_options.swf", eTransitionType_TransitionNow },
    { "MediaSaveSlotSelection", "sidekick/mediabrowser/mediasaveslot.swf", eTransitionType_None },
    { "MediaSaveSlotSelectionFromSidekick", "sidekick/mediabrowser/mediassfsk.swf", eTransitionType_None },
    { "ESRB", "main/esrb.swf", eTransitionType_TransitionNow }
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 (its table ends at ESRB, 0x844BE1A4) */
    ,
    { "TestHUD", "hud2/testhud.swf", eTransitionType_None },
    { "MiniMap", "hud2/minimap.swf", eTransitionType_None },
    { "TimerHUD", "hud2/hudtimer.swf", eTransitionType_None },
    { "ObjectiveHUD", "hud2/hudobjective2.swf", eTransitionType_None }
#endif
};

} // namespace FE
} // namespace Sk8

/// Multi-screen transitions: per target screen, the screens it may come from with their intro and outro labels.
sTransitionLUT gTransitionLUT[29] = {
    { Sk8::FE::eSk8FEScreenState_SkateShop_Clerk_Punk, { { Sk8::FE::eSk8FEScreenState_SkateShop_Shopping_Punk, "from_shopping", "to_clerk" }, { Sk8::FE::eSk8FEScreenState_SkateShop_Lounge_Punk, "from_lounge", "to_clerk" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_SkateShop_Shopping_Punk, { { Sk8::FE::eSk8FEScreenState_SkateShop_Clerk_Punk, "from_clerk", "to_shopping" }, { Sk8::FE::eSk8FEScreenState_SkateShop_Lounge_Punk, "from_lounge", "to_shopping" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_SkateShop_Lounge_Punk, { { Sk8::FE::eSk8FEScreenState_SkateShop_Clerk_Punk, "from_clerk", "to_lounge" }, { Sk8::FE::eSk8FEScreenState_SkateShop_Shopping_Punk, "from_shopping", "to_lounge" }, { Sk8::FE::eSk8FEScreenState_SkateShop_CoffeeTable_Punk, "from_coffeetable", "to_lounge" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_SkateShop_CoffeeTable_Punk, { { Sk8::FE::eSk8FEScreenState_SkateShop_Lounge_Punk, "from_lounge", "to_coffeetable" }, { Sk8::FE::eSk8FEScreenState_SkateShop_SponsorshipBrowser, "from_sponsors", "to_coffeetable" }, { Sk8::FE::eSk8FEScreenState_SkateShop_Magazine, "from_coverage", "to_coffeetable" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_SkateShop_Clerk_Street, { { Sk8::FE::eSk8FEScreenState_SkateShop_Shopping_Street, "from_shopping", "to_clerk" }, { Sk8::FE::eSk8FEScreenState_SkateShop_Lounge_Street, "from_lounge", "to_clerk" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_SkateShop_Shopping_Street, { { Sk8::FE::eSk8FEScreenState_SkateShop_Clerk_Street, "from_clerk", "to_shopping" }, { Sk8::FE::eSk8FEScreenState_SkateShop_Lounge_Street, "from_lounge", "to_shopping" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_SkateShop_Lounge_Street, { { Sk8::FE::eSk8FEScreenState_SkateShop_Clerk_Street, "from_clerk", "to_lounge" }, { Sk8::FE::eSk8FEScreenState_SkateShop_Shopping_Street, "from_shopping", "to_lounge" }, { Sk8::FE::eSk8FEScreenState_SkateShop_CoffeeTable_Street, "from_coffeetable", "to_lounge" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_SkateShop_CoffeeTable_Street, { { Sk8::FE::eSk8FEScreenState_SkateShop_Lounge_Street, "from_lounge", "to_coffeetable" }, { Sk8::FE::eSk8FEScreenState_SkateShop_SponsorshipBrowser, "from_sponsors", "to_coffeetable" }, { Sk8::FE::eSk8FEScreenState_SkateShop_Magazine, "from_coverage", "to_coffeetable" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_SkateShop_Magazine, { { Sk8::FE::eSk8FEScreenState_SkateShop_CoffeeTable_Punk, "from_coffeetable", "to_coverage" }, { Sk8::FE::eSk8FEScreenState_SkateShop_CoffeeTable_Street, "from_coffeetable", "to_coverage" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_SkateShop_SponsorshipBrowser, { { Sk8::FE::eSk8FEScreenState_SkateShop_CoffeeTable_Punk, "from_game", "to_sponsors" }, { Sk8::FE::eSk8FEScreenState_SkateShop_CoffeeTable_Street, "from_game", "to_sponsors" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_BackpackOverlay, { { Sk8::FE::eSk8FEScreenState_Logbook_Front, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Spotbible_Front, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Map_Main, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_TrickTutorial, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_CaCBase, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_SidekickOverlay, "from_other", "to_backpack" } } },
    { Sk8::FE::eSk8FEScreenState_Map_Main, { { Sk8::FE::eSk8FEScreenState_BackpackOverlay, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Logbook_Front, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Spotbible_Front, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_Logbook_Front, { { Sk8::FE::eSk8FEScreenState_BackpackOverlay, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Map_Main, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Spotbible_Front, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_Spotbible_Front, { { Sk8::FE::eSk8FEScreenState_BackpackOverlay, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Map_Main, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Logbook_Front, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_SidekickOverlay, "from_other", "to_backpack" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_TrickTutorial, { { Sk8::FE::eSk8FEScreenState_BackpackOverlay, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_SidekickOverlay, { { Sk8::FE::eSk8FEScreenState_BackpackOverlay, "from_backpack", "to_other" }, { Sk8::FE::eSk8FEScreenState_MainMenu, "from_game", "to_sidekick" }, { Sk8::FE::eSk8FEScreenState_Spotbible_Front, "from_game", "to_other" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_MoviePlayer, { { Sk8::FE::eSk8FEScreenState_MoviePlayer, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Loading_PressStart, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Loading_Tips, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_Loading_PressStart, { { Sk8::FE::eSk8FEScreenState_MoviePlayer, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_ExtrasMenu, { { Sk8::FE::eSk8FEScreenState_MainMenu, "from_mainmenu", "to_extras" }, { Sk8::FE::eSk8FEScreenState_Credits, "from_movie", "to_extras" }, { Sk8::FE::eSk8FEScreenState_MoviePlayer, "from_movie", "to_other" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_Credits, { { Sk8::FE::eSk8FEScreenState_ExtrasMenu, "from_extras", "to_movie" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_MainMenu, { { Sk8::FE::eSk8FEScreenState_ExtrasMenu, "from_extras", "to_mainmenu" }, { Sk8::FE::eSk8FEScreenState_MainMenuIntro, "from_mainintro", "to_mainmenu" }, { Sk8::FE::eSk8FEScreenState_PartyPlay, "from_partyplay", "to_menu" }, { Sk8::FE::eSk8FEScreenState_SidekickOverlay, "from_sidekick", "to_menu" }, { Sk8::FE::eSk8FEScreenState_FreeSkateOption, "from_freeskate", "to_other" }, { Sk8::FE::eSk8FEScreenState_MainMenuOptions, "from_freeskate", "to_other" } } },
    { Sk8::FE::eSk8FEScreenState_PartyPlay, { { Sk8::FE::eSk8FEScreenState_MainMenu, "from_menu", "to_partyplay" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_FreeSkateOption, { { Sk8::FE::eSk8FEScreenState_MainMenu, "from_other", "to_freeskate" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_MainMenuIntro, { { Sk8::FE::eSk8FEScreenState_Loading_PressStart, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_Loading_Tips, { { Sk8::FE::eSk8FEScreenState_MainMenu, "from_menu", "to_loading" }, { Sk8::FE::eSk8FEScreenState_PartyPlay, "from_menu", "to_loading" }, { Sk8::FE::eSk8FEScreenState_FreeSkateOption, "from_menu", "to_loading" }, { Sk8::FE::eSk8FEScreenState_SidekickOverlay, "from_menu", "to_loading" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_Loading_Welcome, { { Sk8::FE::eSk8FEScreenState_MainMenu, "from_menu", "to_loading" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_CaCBase, { { Sk8::FE::eSk8FEScreenState_BackpackOverlay, "from_other", "to_other" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_ComingSoon, { { Sk8::FE::eSk8FEScreenState_MoviePlayer, "from_movie", "to_other" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } },
    { Sk8::FE::eSk8FEScreenState_MainMenuOptions, { { Sk8::FE::eSk8FEScreenState_MainMenu, "from_other", "to_freeskate" }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL }, { Sk8::FE::eSk8FEScreenState_Ignore, NULL, NULL } } }
};
namespace Sk8 {
namespace FE {

/// Every popup (eSk8FEPopup order): style, title, description, cancellable, buttons, default selection, labels.
sPopupTemplates gPopupTemplate[184] = {
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_TEST_DESC", false, 2, 0, { "ID_OPTION1", "ID_OPTION2", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_POPUP_NO_HARD_DISC_AVAILABLE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_CONFIRM_CARD_REMOVED", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_PROMPT_SAVE_PROFILE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_AUTOSAVE_DISABLED", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_CONFIRM_AUTOSAVE_ERROR_PS3", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_CONFIRM_AUTOSAVE_ERROR_XENON", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_AUTOSAVE_DISABLED", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_SAVE", false, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_CONFIRM_DESTRUCTIVE_LOAD", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_NO_PROFILES_FOUND", false, 1, 0, { "ID_COMMON_CONTINUE", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_TOO_MANY_PROFILES_FOUND", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_TOO_MANY_PROFILES_FOUND_WARNING", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_MEMCARD_LOADING_SKATERS", false, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_BADMEDIA", false, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_CONFIRM_CANCEL_GAMERTAG_SIGN_IN", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_SIDEKICK_CATEGORY_SKATE_PROFILE", "MC_CHANGING_PROFILE", false, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_BACKPACK_MEDIA", "ID_COMMON_LOADING", false, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_PLEASE_SIGN_IN", false, 2, 0, { "ID_ONLINE_POPUP_SIGNIN", "ID_COMMON_CANCEL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_SIDEKICK_ONLINE_ERROR", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_SIDEKICK_ONLINE_DISCONNECT_ERROR", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_SIDEKICK_MEDIABROWSER_OPTIONS_TITLE", "ID_SIDEKICK_MEDIABROWSER_OPTIONS_MESSAGE", false, 3, 0, { "ID_SIDEKICK_MEDIABROWSER_VIEW", "ID_SIDEKICK_REMOVE", "ID_COMMON_CANCEL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_SIDEKICK_MEDIABROWSER_OPTIONS_TITLE", "ID_SIDEKICK_MEDIABROWSER_OPTIONS_MESSAGE", false, 4, 0, { "ID_SIDEKICK_MEDIABROWSER_VIEW", "ID_SIDEKICK_REPLACE", "ID_SIDEKICK_REMOVE", "ID_COMMON_CANCEL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_SIDEKICK_MEDIABROWSER_OPTIONS_TITLE", "ID_SIDEKICK_MEDIABROWSER_OPTIONS_MESSAGE", false, 2, 0, { "ID_SIDEKICK_MEDIABROWSER_UPLOAD_TO_SLOT", "ID_COMMON_CANCEL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_SIDEKICK_MEDIABROWSER_OPTIONS_TITLE", "ID_MEDIA_NOFOOTAGE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_SIDEKICK_MEDIABROWSER_OPTIONS_TITLE", "ID_SIDEKICK_MEDIABROWSER_OPTIONS_MESSAGE", false, 2, 0, { "ID_SIDEKICK_MEDIABROWSER_VIEW", "ID_COMMON_CANCEL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_SIDEKICK_MEDIABROWSER_OPTIONS_TITLE", "ID_SIDEKICK_MEDIABROWSER_OPTIONS_MESSAGE", false, 3, 0, { "ID_SIDEKICK_MEDIABROWSER_VIEW", "ID_SIDEKICK_MEDIABROWSER_DOWNLOAD", "ID_COMMON_CANCEL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_SIDEKICK_MEDIABROWSER_OPTIONS_TITLE", "ID_MEDIA_EMPTYREELSLOT", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_MUSIC_PLAYER_PLAYLIST", "ID_MUSIC_PLAYER_ONE_SONG_DESC", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_MUSIC_PLAYER_PLAYLIST", "ID_MUSIC_PLAYER_SAVE_CONFIRMATION", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_SKATESHOP_SKATESHOP", "ID_SKATESHOP_EXIT_CONFIRM", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_SKATESHOP_SKATESHOP", "ID_SPONSORSHIP_PENDING_STREET", false, 1, 0, { "ID_COMMON_BACK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_SKATESHOP_SKATESHOP", "ID_SPONSORSHIP_PENDING_STREET", false, 1, 0, { "ID_COMMON_BACK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_SKATESHOP_SKATESHOP", "ID_SKATESHOP_VIEW_PRIMARY_SPONSOR_CONFIRMATION", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_SKATESHOP_SKATESHOP", "ID_SKATESHOP_VIEW_SECONDARY_SPONSOR_CONFIRMATION", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_ADIDASPROMOTION_POPUP_TITLE", "ID_ADIDASPROMOTION_POPUP_MESSAGE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_TOS", "ID_ONLINE_PLEASE_SIGN_IN", false, 2, 1, { "ID_ONLINE_POPUP_SIGNIN", "ID_COMMON_CANCEL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_ONLINESETTINGS_SIGNOUT_CONFIRM_TITLE", "ID_ONLINESETTINGS_SIGNOUT_CONFIRM_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_MESSENGER_MESSENGER", "ID_ONLINE_GAME_INVITE_SENT", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_MESSENGER_MESSENGER", "ID_ONLINE_FRIEND_INVITE_SENT", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_SIDEKICK_START_PRIVATE_GAME", "ID_SIDEKICK_START_GAME_CONFIRM_BODY", false, 2, 1, { "ID_COMMON_YES", "ID_COMMON_NO", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_SIDEKICK_MAKE_GAME_PUBLIC", "ID_SIDEKICK_OPEN_PRIVATE_CONFIRM_BODY", false, 2, 1, { "ID_COMMON_YES", "ID_COMMON_NO", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_SIGNING_IN", true, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_SIGNING_IN", false, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_SIGNING_IN", true, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_SIGNING_IN", false, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_SIGNIN_CANCELLED", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_MATCHING_SKATERS", false, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_CONNECTING_GAME_SERVER", false, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_CREATING_SESSION", false, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_CONFIRM_DESTRUCTIVE_ACTION", false, 3, 0, { "ID_COMMON_SAVE_CONTINUE", "ID_COMMON_CONTINUE_NO_SAVE", "ID_COMMON_CANCEL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_ENTER_CONFIRM", false, 2, 0, { "ID_COMMON_YES", "ID_COMMON_NO", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_SKATETV_POPUP_FRIEND_LEFT", false, 2, 0, { "ID_SKATETV_POPUP_FRIEND_LEFT_STAY", "ID_SKATETV_POPUP_FRIEND_LEFT_EXIT", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_SKATETV_POPUP_NO_PARTICIPANT", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_SIGNIN_GAME_INVITE", false, 2, 1, { "ID_COMMON_YES", "ID_COMMON_NO", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_CONFIRM_GAME_INVITE", false, 2, 1, { "ID_COMMON_YES", "ID_COMMON_NO", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_CONFIRM_GAME_INVITE_MAIN_MENU", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "NULL", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_CONFIRM_DESTRUCTIVE_ACTION", false, 3, 2, { "ID_ONLINE_START_PRIVATE", "ID_ONLINE_START_PUBLIC", "ID_COMMON_CANCEL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_CONFIRM_CHANGE_ONLINE_GAME", false, 2, 1, { "ID_COMMON_YES", "ID_COMMON_NO", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_NEED_MORE_PLAYERS", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_KICKED_BY_GAME_HOST", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_KICKED_INACTIVITY", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_KICKED_DIRTY_DISC", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_GAME_LEFT", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_DISCONNECT_FROM_EA_SERVER", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_DISCONNECT_FROM_EA_SERVER_ONLINEGAME", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_DISCONNECT_NO_NETWORK_CABLE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_DISCONNECT_FROM_XBL", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_DISCONNECT_FROM_XBL_SP", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_DISCONNECT_FROM_PS3", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_DISCONNECT_FROM_PS3_SP", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_DISCONNECT_BY_USER", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_DISCONNECT_BANNED", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_DISCONNECT_FORCED_LOGOFF", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_DISCONNECT_FORCED_LOGOFF_ONLINEGAME", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_REPLAY_ERROR_NO_FILESERVER_FOR_UPLOAD", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_REPLAY_ERROR_NO_FILESERVER_FOR_UPLOAD_DEMO", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_REPLAY_ERROR_LOAD_PROFILE_FROM_GUIDE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_REPLAY_ERROR_LOAD_VIDEO_FROM_GUIDE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_REPLAY_ERROR_LOAD_SKATETV_FROM_GUIDE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_SIDEKICK_ONLINE_QUICK_MATCH_NO_MATCH", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_SIDEKICK_ONLINE_CANNOT_CONNECT_TO_GAME_ERROR", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_SIDEKICK_ONLINE_SESSION_FULL_ERROR", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_SIDEKICK_ONLINE_EVENT_STARTED_ERROR", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_SIDEKICK_ONLINE_ERROR", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_MEDIA_UPLOAD_POPUPTITLE", "NULL", true, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_MEDIA_DOWNLOAD_POPUPTITLE", "NULL", false, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_SIGN_IN_FAILED_XBOX2", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_SIGN_IN_FAILED_PS3", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_SIGNIN_FAILED_EA_SERVER", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_SIGN_IN_FAILED_XBOX2", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_SIGN_IN_FAILED_PS3", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_INVALID_GAMERTAG", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_INVALID_GAMERTAG_DEMO", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_ERROR_AGE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_ERROR_CREATE_ACCOUNT_GENERAL", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_ERROR_PS3_AGE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_ERROR_PS3_CHAT", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_ERROR_PS3_AGE_CONTENT", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_CANNOT_PLAY", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_CANNOT_VIEW_GAMERCARD", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_CANNOT_SEND_MESSAGE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_CANNOT_VIEW_CONTENT", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_NO_NETWORK_CABLE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_ONLINE_TOS_DECLINED", false, 2, 0, { "ID_ONLINESETTINGS_TOS", "ID_COMMON_CANCEL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_EANATION_DESC", false, 2, 1, { "ID_REPLAY_BUTTONS_SUBMIT", "ID_COMMON_CANCEL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_EANATION_CANCELLED", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_EANATION_CONTACT", false, 2, 1, { "ID_COMMON_YES", "ID_COMMON_NO", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_EANATION", "ID_EANATION_SHAREINFO", false, 2, 1, { "ID_COMMON_YES", "ID_COMMON_NO", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_SIDEKICK_MEDIABROWSER_MYMEDIA_HEADER", "ID_ONLINE_DELETING_MEDIA", false, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_EANATION", "ID_ONLINE_CANNOT_JOIN_SPECTATOR", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_MESSENGER_MESSENGER", "NULL", false, 2, 1, { "ID_COMMON_YES", "ID_COMMON_NO", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_MESSENGER_MESSENGER", "NULL", false, 2, 1, { "ID_COMMON_YES", "ID_COMMON_NO", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_MESSENGER_MESSENGER", "NULL", false, 3, 2, { "ID_COMMON_SAVE_CONTINUE", "ID_COMMON_CONTINUE_NO_SAVE", "ID_COMMON_CANCEL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_MESSENGER_MESSENGER", "NULL", false, 2, 1, { "ID_COMMON_YES", "ID_COMMON_NO", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_MESSENGER_MESSENGER", "NULL", false, 3, 2, { "ID_COMMON_SAVE_CONTINUE", "ID_COMMON_CONTINUE_NO_SAVE", "ID_COMMON_CANCEL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_TRANSITMAP_POPUP_TITLE", "NULL", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_TRANSITMAP_POPUP_TITLE", "ID_TRANSITMAP_CHALLENGE_POPUP_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_RENDERTOWEB_UPLOAD_POPUPTITLE", "NULL", true, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_REPLAY_TRANSITIONTOMEDIA_TEXT", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_LEADERBOARD_SELECT_POPUP_HEADER", "NULL", false, 3, 0, { "ID_LEADERBOARD_SELECT_SKATER_PROFILE", "ID_LEADERBOARD_SELECT_GAMER_CARD", "ID_COMMON_CANCEL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_LEADERBOARD_SELECT_POPUP_HEADER", "NULL", false, 4, 0, { "ID_ONLINE_HOMEPAGE_VIEW_PHOTO", "ID_LEADERBOARD_SELECT_SKATER_PROFILE", "ID_LEADERBOARD_SELECT_GAMER_CARD", "ID_COMMON_CANCEL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_LEADERBOARD_SELECT_POPUP_HEADER", "NULL", false, 3, 0, { "ID_ONLINE_HOMEPAGE_VIEW_PHOTO", "ID_LEADERBOARD_SELECT_SKATER_PROFILE", "ID_COMMON_CANCEL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_LEADERBOARD_SELECT_POPUP_HEADER", "NULL", false, 4, 0, { "ID_ONLINE_HOMEPAGE_VIEW_VIDEO", "ID_LEADERBOARD_SELECT_SKATER_PROFILE", "ID_LEADERBOARD_SELECT_GAMER_CARD", "ID_COMMON_CANCEL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_LEADERBOARD_SELECT_POPUP_HEADER", "NULL", false, 3, 0, { "ID_ONLINE_HOMEPAGE_VIEW_VIDEO", "ID_LEADERBOARD_SELECT_SKATER_PROFILE", "ID_COMMON_CANCEL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_PROFILE_SELECT_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_QUIT_DEMO_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_CHALLENGE_RETRY_QUESTION", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_ENABLE_CHEAT_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_DISABLE_CHEAT_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_QUIT_GAME_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_QUIT_GAME_MESSAGE_NO_DATA_LOSS", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_RESTART_EVENT_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_LEAVE_EVENT_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_SKIP_EVENT_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_EXIT_TUTORIAL_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_ONLINE_GAME_SIGNOUT_MESSAGE", false, 2, 1, { "ID_COMMON_YES", "ID_COMMON_NO", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_SESSION_EVENT_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_RENDERTOWEB_CONFIRMATION_TITLE", "ID_RENDERTOWEB_CONFIRMATION_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_RENDERTOWEB_CONFIRMATION_TITLE", "ID_RENDERTOWEB_EMPTYSLOT_CONFIRMATION_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_RENDERTOWEB_CONFIRMATION_TITLE", "ID_DEMO_UPLOAD_FOOTAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_PHOTOTOWEB_CONFIRMATION_TITLE", "ID_PHOTOTOWEB_CONFIRMATION_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_PHOTOTOWEB_CONFIRMATION_TITLE", "ID_PHOTOTOWEB_EMPTYSLOT_CONFIRMATION_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_PHOTOTOWEB_CONFIRMATION_TITLE", "ID_DEMO_UPLOAD_PHOTO", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_CHANGE_SKATER_CONFIRMATION_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_PARTY_PLAY_PLAYER_COUNT_TITLE", "ID_PARTY_PLAY_PLAYER_COUNT_MESSAGE", false, 3, 0, { "ID_PARTY_PLAY_2_PLAYERS", "ID_PARTY_PLAY_3_PLAYERS", "ID_PARTY_PLAY_4_PLAYERS", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_CAC_COMMIT_CONFIRMATION", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_CAC_COMMIT_NOSAVE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_CAC_NOITEMS", false, 1, 0, { "ID_COMMON_BACK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_CAC_NOPREVIEW", false, 1, 0, { "ID_COMMON_BACK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_SIDEKICK_BROWSE_COMMUNITY_MEDIA_POPUPTITLE", "ID_SIDEKICK_BROWSE_COMMUNITY_MEDIA_POPUPMESSAGE", false, 4, 0, { "ID_SIDEKICK_MEDIABROWSER_VIEW", "ID_SIDEKICK_BROWSE_COMMUNITY_MEDIA_DOWNLOAD", "ID_SIDEKICK_MEDIABROWSER_VIEW_PROFILE", "ID_COMMON_CANCEL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_SIDEKICK_BROWSE_COMMUNITY_MEDIA_POPUPTITLE", "ID_SIDEKICK_BROWSE_COMMUNITY_MEDIA_POPUPMESSAGE", false, 3, 0, { "ID_SIDEKICK_MEDIABROWSER_VIEW", "ID_SIDEKICK_MEDIABROWSER_VIEW_PROFILE", "ID_COMMON_CANCEL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_REPLAY_SAVEWARNING_TITLE", "ID_REPLAY_SAVEWARNING_MESSAGE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "MC_PROMPT_SAVE_PROFILE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_PROFILE_NOT_LOGGED_IN", "ID_PROFILE_NOTIFY_LOGGED_OUT", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_REPLAY_SAVEWARNING_TITLE", "ID_PROFILE_NOTIFY_LOGGEDIN", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_SPONSORSHIPBROWSER_CONFIRM_TITLE", "ID_SPONSORSHIPBROWSER_CONFIRM_TEXT", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_PAUSEMENU_GAME_PAUSED", false, 0, 0, { "NULL", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_REPLAY_EXIT_CONFIRMATION_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_REPLAY_UPLOAD_COMPLETE_TITLE", "ID_REPLAY_UPLOAD_COMPLETE_MESSAGE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_REPLAY_UPLOAD_COMPLETE_TITLE", "ID_REPLAY_UPLOAD_CANCELLED", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_REPLAY_UPLOAD_COMPLETE_TITLE", "ID_REPLAY_UPLOAD_ERROR", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_REPLAY_UPLOAD_COMPLETE_TITLE", "ID_REPLAY_ENCODE_CANCELLED", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_REPLAY_PHOTO_UPLOAD_SELECTION_TITLE", "ID_REPLAY_PHOTO_UPLOAD_SELECTION_MESSAGE", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_COMMON_VIEW_REPLAY", "ID_REPLAY_QUIT_CONF", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_COMMON_VIEW_REPLAY", "ID_REPLAY_CAREER_QUIT_CONF", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_DEMO_COMPLETED_TITLE", "ID_DEMO_COMPLETED_MESSAGE", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_TUTORIAL_COMPLETE_TITLE", "ID_TUTORIAL_COMPLETE_DESC", false, 2, 0, { "ID_COMMON_RETRY", "ID_COMMON_CONTINUE", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_TUTORIAL_CONFIRMATION", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_POPUP_MEDIA_PHOTOMAX", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_POPUP_MEDIA_REPLAYMAX", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_COMMON_WARNING_TITLE", "ID_POPUP_MEDIA_DLPHOTOMAX", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_COMMON_WARNING_TITLE", "ID_POPUP_MEDIA_DLREPLAYMAX", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_PHOTO_COVERAGE_CONFIRM", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_PAST_CHALLENGE_CONFIRM", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_PAST_CHALLENGE_ERROR", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_REPLAY_UPLOAD_LENGTH_EXCEEDED", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_COMMON_WARNING_TITLE", "ID_VIRTUALKEYBOARD_EMPTY_STRING_ERROR", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_COMMON_WARNING_TITLE", "ID_VIRTUALKEYBOARD_SAVE_PHOTO_ERROR", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_COMMON_WARNING_TITLE", "ID_VIRTUALKEYBOARD_SAVE_REPLAY_ERROR", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Sidekick, "ID_COMMON_WARNING_TITLE", "ID_VIRTUALKEYBOARD_PS3_MESSENGER_ERROR", false, 1, 0, { "ID_COMMON_OK", "NULL", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "ID_COMMON_WARNING_TITLE", "ID_DEVICECHANGE_MEDIA_WARNING", false, 2, 0, { "ID_COMMON_NO", "ID_COMMON_YES", "NULL", "NULL" } },
    { eSk8FEPopupStyle_Default, "NULL", "NULL", false, -1, 0, { "NULL", "NULL", "NULL", "NULL" } }
};

} // namespace FE
} // namespace Sk8

/// Counts the front-end screen loads in flight (OpenScreen with a loaded callback until OnScreenLoaded); the audio
/// streams stop their asynchronous loads while any is pending.
EA::Thread::AtomicInt<int> bobhack(0);
static cVarBoolRef kbEnableFESoundOutput("Audio", "kbEnableFESoundOutput", "Print FE sound ID to screen", false, NULL);
static cVarBoolRef kbEnableFERendering("FE", "kbEnableFERendering", "Enable Rendering of FE screens", true, NULL);
static cVarBoolRef kbEnableFirstsNotification("FE", "kbEnableFirstsNotification", "Enable 'Firsts' Notification", true, NULL);
static cVarBoolRef kbEnableBlackBackground("FE", "kbEnableBlackBackground", "Enable Black Background", true, NULL);
static cVarBoolRef kbPlatformUI("FE", "kbPlatformUI", "Change UI - X360(false), PS3(true)", false, NULL);
static cVarBoolRef kbShowNoSkateZoneMessage("FE", "kbShowNoSkateZoneMessage", "Show No Skate Zone Message", true, NULL);
const char *Sk8::FE::DEFAULT_SCREEN_LAYER = "screen";  // after the kb* cVars, as in the binary .data
const char *Sk8::FE::POPUP_SCREEN_LAYER = "popup";
const char *Sk8::FE::HUD_SCREEN_LAYER = "hud";

/// Longest screen template name an ActionScript call takes (OpenScreen asserts it).
#define FE_ACTIONSCRIPTCALL_LENGTH 128
/// Time (ms) after a "first" help (personal best, trick) before the next one may show.
#define FE_101_HELP_DELAY 3000
/// Entries of AptInputIntegration::mPlatformButtonMap.
#define FE_NUM_APT_INPUT_BUTTONS 56
/// mManualTimeCurrentFrame before any cMsgManualTimeCurrentFrame arrived.
#define FE_NO_MANUAL_TIME_FRAME 0x1FFFFFF

namespace Sk8 {

// Sk8::TheBackEndStateManager (the back-end state manager singleton the asserts below name) is
// declared in be/bestates/bestate_manager.h.


namespace FE {

/// The Apt integration singleton (the ActionScript side of the front end).
typedef SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> > TheAptIntegration;
/// The back-end state manager singleton (screen, HUD and popup states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;
/// The simulation singleton.
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
/// The audio system singleton.
typedef SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> > TheAudioSystem;
/// The audio asset manager singleton.
typedef SingletonHolder<Sk8::Audio::AudioAssetManager, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioAssetManager> > TheAudioAssetManager;
/// The pause manager singleton.
typedef SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> > ThePauseMan;
/// The create-a-character manager singleton.
typedef SingletonHolder<CaCManager, DynamicMemorySingletonTypeTraits<CaCManager> > TheCaCManager;
/// The progression manager singleton.
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > TheProgressionManager;
/// Juice's game messaging singleton (answers the Juice tool's queries).
typedef SingletonHolder<Juice::JuiceMessaging::SkateJuiceMessaging, DynamicMemorySingletonTypeTraits<Juice::JuiceMessaging::SkateJuiceMessaging> > TheSkateJuiceMessaging;
/// Juice's front-end manager singleton.
typedef SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> > TheJuiceSkateFEManager;

// 0x837F8058
/**
  \brief Creates the front end with no screens, callbacks or transitions; the render background follows
         kbEnableBlackBackground.
*/
FrontEndManager::FrontEndManager()
: mManualTimeControllerState(Sk8::ManualTimeController::kManualTimeControlState_None),
      mManualTimeCurrentFrame(FE_NO_MANUAL_TIME_FRAME),
      mFEState(FE_State_Default),
      mbRegisteredTemplates(false),
      mbRequestEffect(false),
      mbEnableEffect(false),
      mSoundPlayed(FE_SOUND_UNSPECIFIED),
      mNoSkateZone101Required(false),
      mNISLoading(false),
      mAlwaysAllowMovieSkip(false),
      mDoNoSkateZoneTime(false)
{
    mControllerPort = -1;
    mLastControllerPort = -1;
    mCurrentPlatformId = -1;
    mPopupPulledHandle = -1;
    mControllerRemoved.empty();
    mCurrentMultiTransitionScreen = eSk8FEScreenState_Unknown;
    m101HelpTimer = 0;
    mbMultiIntroDone = true;
    mbMultiOutroDone = true;
    mMultiTransitionIndex = -1;
    if (kbEnableBlackBackground)
        mbEnableRenderBackground = true;
    mbEnablePS3UIBackground = false;
    mbOkToShowPS3UIBackground = true;
    mbRenderBackgroundDrawn = false;
    mbRenderBackgroundRefCount = 0;
    mbStalledBackground = false;
    mAlwaysAllowMovieSkip = true;
}

// 0x837F8430
/**
  \brief Destroys the front end.
*/
FrontEndManager::~FrontEndManager()
{
}

// 0x837F8648
/**
  \brief Sets the kbShowNoSkateZoneMessage console variable.
  \param newValue  Whether entering a no-skate zone shows its help.
*/
void FrontEndManager::SetShowNoSkateZoneMessageConfVar(bool newValue)
{
    kbShowNoSkateZoneMessage.Set(newValue);
}

// 0x837F8678
/**
  \brief The kbShowNoSkateZoneMessage console variable.
  \return  Whether entering a no-skate zone shows its help.
*/
bool FrontEndManager::GetShowNoSkateZoneMessageConfVar()
{
    return kbShowNoSkateZoneMessage;
}

// 0x837F86A0
/**
  \brief Creates and initializes the Apt integration, registers the front end's message handlers, loads the
         memory card messages of the current language and the main movie, and initializes the messenger, the
         controllers and the USB keyboard.
*/
void FrontEndManager::Initialize()
{
#if !defined(EA_PLATFORM_XENON)
    PCPromptsInit();
#endif
    TheAptIntegration::CreateInstance();
    AptIntegration *aptInt = &TheAptIntegration::Get();
    aptInt->Initialize();

    mFrontEndNISEventListener = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveNISFEEventMsg, 0);
    mFrontEndNISFERequestPreload = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveNISFERequestPreloadStateMsg, 0);
    mTrickCalloutListener = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveTrickCalloutMsg, 0);
    mTrickCalloutDoneListener = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveTrickCalloutDoneMsg, 0);
    mOpenUnlockOverlayListener = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveOpenUnlockOverlayMsg, 0);
    mOpenUnlockCoverageOverlayListener = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveOpenUnlockCoverageOverlayMsg, 0);
    mReceiveSubtitleMsgListener = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveSubtitleMsg, 0);
    mReceiveShopSpeechEndedMsgListener = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveShopSpeechEndedMsg, 0);
    mReceiveFilmReplayAutoplayFinishedListener = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveFilmReplayAutoPlayFinishedMsg, 0);
    mReceiveRenderingPhotoStorageCompleteListener = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveRenderingPhotoStorageCompleteMsg, 0);
    mReceiveOpenDemoUploadPhotoPopup = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceivecOpenDemoUploadPhotoPopupMsg, 0);
    mReceiveOpenMaxMediaPopup = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveOpenMaxMediaPopupMsg, 0);
    mFrontEndNISPushListener = SK8App->GetSimThreadBroadcaster().AddHandler(this, &FrontEndManager::ReceiveNISFEPushStateMsg, 0);
    mReceiveStreamerFocusStatusListener = SK8App->GetSimThreadBroadcaster().AddHandler(this, &FrontEndManager::ReceiveStreamerFocusStatusMsg, 0);
    mReceiveManualTimeControllerState = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveManualTimeControllerStateMsg, 0);
    mReceiveManualTimeStartEndFrames = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveManualTimeStartEndFramesMsg, 0);
    mReceiveManualTimeCurrentFrame = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveManualTimeCurrentFrameMsg, 0);
    mReceiveStreamerStalledPresToFE = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveStreamerStalledPresToFEMsg, 0);
    mJuiceToFEHandle = GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveJuiceToFEMsg, 0);

    XenonSystemHudMonitor::Init();
    if (EA::Memcard::MemcardManager::Get() != NULL)
        EA::Memcard::MemcardManager::Get()->LoadRealmcMessages((LanguageManager::eLanguages)EA::Localizer::LocalizerManager::GetCurrentLanguage());

    AptLoadAnimation("source\\screens\\main", "_level0");
    mMessengerMan.Initialize();
    mControllerManager.Initialize();
    USBKeyboard::Init();
}

// 0x837F8B38
/**
  \brief Clears the states, unloads the core components, the back-end state manager and the main movie, drops
         the screen callbacks and the message handlers, waits for the Apt loads in flight and shuts the Apt
         integration down.
*/
void FrontEndManager::Shutdown()
{
    AptIntegration *aptInt;

    ClearStates();
    UnloadCoreComponents();
    TheStateManagerBackEnd::DestroyInstance();
    TheAptIntegration::Get().getAptLoadingInt()->UnloadAptScreen("source\\screens\\main");
    USBKeyboard::Shutdown();
    mPendingLoadedCallback.clear();
    mIntroDoneCallback.clear();
    mOutroDoneCallback.clear();
    mControllerManager.Shutdown();
    mJuiceToFEHandle.Release();
    XenonSystemHudMonitor::Close();

    while (!TheAptIntegration::Get().getAptLoadingInt()->IsLoadVectorClear())
        xcore::ThreadSleep(1);

    AptSetRenderThreadID();
    aptInt = &TheAptIntegration::Get();
    aptInt->DeInit();
    TheAptIntegration::DestroyInstance();
}

// 0x837F8C18
/**
  \brief Pops every back-end and HUD state and closes the popups.
*/
void FrontEndManager::ClearStates()
{
    Sk8::StateManagerBackEnd *be = &TheStateManagerBackEnd::Get();
    be->PopAllStates();
    be->PopAllHUDStates();
    be->CloseAllPopups();
}

// 0x837F8C60
/**
  \brief Updates the back end (and the play-time statistics in game), the Apt screens, the HUDs, the picture,
         the trick displays, the subtitles, the chyrons, the movie player, the controllers, the front-end queue,
         the sound, the memory card, the system HUD monitor, create-a-character and the back-end states. Most
         of it stops while a controller is pulled.
  \param dT  Elapsed time in milliseconds.
*/
#if !defined(EA_PLATFORM_XENON)
/// PC: SK8_FE_INPUT_TRACE=1 logs the front end's input path (StateManagerBackEnd::ReceiveInput, SetScreenInput,
/// ActionScript's OnMenuHilight) and its update rate, to time menu input.
bool Sk8PcFeInputTrace()
{
    static int on = -1;
    if (on < 0)
        on = (getenv("SK8_FE_INPUT_TRACE") != NULL && atoi(getenv("SK8_FE_INPUT_TRACE")) != 0) ? 1 : 0;
    return on != 0;
}

/// PC: the hud_spread setting last sent to the movie (-1: SetScreenSize not called yet).
static int sHudSpreadApplied = -1;
#endif

void FrontEndManager::Update(unsigned int dT)
{
#if !defined(EA_PLATFORM_XENON)
    // SK8_FE_INPUT_TRACE: the front end's update rate and dT, once a second.
    if (Sk8PcFeInputTrace())
    {
        static unsigned int calls = 0, sum = 0, lo = ~0u, hi = 0;
        static unsigned __int64 start = 0;
        const unsigned __int64 now = (unsigned __int64)clock();
        if (start == 0)
            start = now;
        ++calls; sum += dT; lo = dT < lo ? dT : lo; hi = dT > hi ? dT : hi;
        if (now - start >= 1000)
        {
            XCORE_PRINT("Default", "[fe input] FE updates: %u in %u ms, dT avg %u min %u max %u\n", calls, (unsigned int)(now - start), sum / calls, lo, hi);
            calls = 0; sum = 0; lo = ~0u; hi = 0; start = now;
        }
    }
#endif
#if !defined(EA_PLATFORM_XENON)
    // PC: hud_spread changed at run time (the settings menu): the edge offset again.
    // And after a live render size change (render/pc_resize.cpp): the aspect and so the offset changed.
    {
        static unsigned int seenGeneration = 0;
        const unsigned int generation = Sk8::Render::ViewCamera::RenderSizeGeneration();
        if (sHudSpreadApplied >= 0 &&
            (sHudSpreadApplied != (sk8pc::GetOptions().hudSpread ? 1 : 0) || generation != seenGeneration))
        {
            seenGeneration = generation;
            SetScreenSize((int)kAptScreenWidth, (int)kAptScreenHeight);
        }
    }
    // PC: the button prompts follow the controller used last.
    PCPromptsUpdate(*this);
#endif
    const Sk8::BE::FEBackEnd *feBackEnd;
    Sk8::BE::FEBackEnd::eFE_STATE feState;
#line 345
    PROFILE_FUNCTION();

    feBackEnd = (const Sk8::BE::FEBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE);
    feState = feBackEnd->GetFEState();

    if (!GetControllerManager().IsControllerPulled())
    {
#line 352
        PROFILE_SCOPE(BE);
        Sk8::BE::BackEndManager::SimUpdate();

        if (feState == Sk8::BE::FEBackEnd::eFE_STATE_IN_GAME && !TheStateManagerBackEnd::Get().IsPaused())
        {
            Sk8::BE::StatsBackEnd *statsBackEnd = (Sk8::BE::StatsBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_STATS);
            statsBackEnd->UpdateStats(Sk8::BE::StatsBackEnd::eStatistic_Time_Played, (float)dT / 1000.0f, false);
            if (mDoNoSkateZoneTime)
                statsBackEnd->UpdateStats(Sk8::BE::StatsBackEnd::eStatistic_Total_Time_in_No_Skate_Zones, (float)dT / 1000.0f, false);

            if (SimulationSingleton::IsValid() == true)
            {
                Sk8::Challenge::cActivityManager *activityManager = &SimulationSingleton::Get().GetChallengeSys().GetActivityManager();

                // The no-skate zone help waits until the player could start a challenge and nothing is paused.
                if (mNoSkateZone101Required == true && activityManager->CanStartMainChallenge() == true
                    && ThePauseMan::Get().GetOwner() == kPAUSE_STATE_INIT)
                {
                    sBEStateInfo beInfo;
                    beInfo.mSubState = eChallenge101_SecurityGuards;
                    TheStateManagerBackEnd::Instance().PushState(eSk8HUDState_Challenge101, beInfo);
                    mNoSkateZone101Required = false;
                }
            }
        }
    }

    {
#line 383
        PROFILE_SCOPE(Apt);
        AptIntegration *aptInt = &TheAptIntegration::Get();
        aptInt->Update(dT, true);
    }

    if (!GetControllerManager().IsControllerPulled())
    {
        if (feState == Sk8::BE::FEBackEnd::eFE_STATE_IN_GAME)
        {
            {
#line 394
                PROFILE_SCOPE(HUD);
                mHUDManager.Update(dT);
                mMiniMap.Update(dT);   // f 0x8243C930 (10/10: mHUDManager2.Update)
            }
            {
#line 405
                PROFILE_SCOPE(Picture);
                mPicture.Update(dT);
            }
            {
#line 411
                PROFILE_SCOPE(TrickBackEnd);
                Sk8::BE::TricksBackEnd *pTrickBE = (Sk8::BE::TricksBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS);
                pTrickBE->Update(dT);
            }
            {
#line 417
                PROFILE_SCOPE(TrickDisplay);
                mTrickDispMan.Update(dT);
            }

            if (!TheStateManagerBackEnd::Get().IsPaused())
                m101HelpTimer += dT;
        }

        {
#line 431
            PROFILE_SCOPE(SubTitles);
            mGenericSubtitles.Update(dT);
        }
        {
#line 436
            PROFILE_SCOPE(Chyron);
            mChyron.Update(dT);
        }
        {
#line 441
            PROFILE_SCOPE(InviteChyron);
            mInviteChyron.Update(dT);
        }
        {
#line 446
            PROFILE_SCOPE(Movie);
            mMoviePlayer.Update(dT);
        }
    }

    {
#line 453
        PROFILE_SCOPE(Controller);
        mControllerManager.Update(dT);
    }

    EventBroadcaster.Dispatch();

    {
#line 461
        PROFILE_SCOPE(Sound);
        TheAudioSystem::Get().UpdateFESimThread();
    }
    {
#line 470
        PROFILE_SCOPE(MemCard);
        EA::Memcard::MemcardManager::Get()->Update(dT);
    }
    {
#line 478
        PROFILE_SCOPE(XenonSystemHudMonitor);
        XenonSystemHudMonitor::Update();
    }
    {
#line 484
        PROFILE_SCOPE(CAC);
        TheCaCManager::Instance().Update(dT);
    }
    {
#line 490
        PROFILE_SCOPE(BEState);
        // The back-end states always step one simulation frame.
        TheStateManagerBackEnd::Get().Update((unsigned int)(kUpdateTime * 1000.0f));
        TheStateManagerBackEnd::Get().PostUpdate();
    }
}

// 0x837F9308
/**
  \brief Applies a render effect request (EnableRenderEffect); empty in this build.
*/
void FrontEndManager::UpdateRenderEffects()
{
}

// 0x837F9310
/**
  \brief Renders the movie playing and the Apt screens (unless kbEnableFERendering is off), and moves the
         front-end audio and the front-end state between their FE and game states.
  \param dT  Elapsed time in milliseconds.
*/
void FrontEndManager::Render(unsigned int dT)
{
    if (kbEnableFERendering)
    {
        Sk8::BE::FEBackEnd *feBackEnd;
        Sk8::BE::FEBackEnd::eFE_STATE feState;
        AptIntegration *aptInt;

        RenderMovie(dT);
        Sk8::BE::BackEndManager::RenderUpdate();
        UpdateRenderEffects();

        aptInt = &TheAptIntegration::Get();
        // The foreground also draws over a file error (the system message needs a backdrop).
        aptInt->Render(dT, mbEnableRenderBackground, (mbEnablePS3UIBackground && mbOkToShowPS3UIBackground) || SK8App->IsFileError());
        mbRenderBackgroundDrawn = mbEnableRenderBackground;

        feBackEnd = (Sk8::BE::FEBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE);
        feState = feBackEnd->GetFEState();
        if (feState == Sk8::BE::FEBackEnd::eFE_STATE_ENTER_FE)
        {
            TheAudioSystem::Get().EnterFE();
            feBackEnd->SetFEState(Sk8::BE::FEBackEnd::eFE_STATE_IN_FE);
        }
        else if (feState == Sk8::BE::FEBackEnd::eFE_STATE_EXIT_FE)
        {
            TheAudioSystem::Get().ExitFE();
            feBackEnd->SetFEState(Sk8::BE::FEBackEnd::eFE_STATE_NONE);
        }
        else if (feState == Sk8::BE::FEBackEnd::eFE_STATE_IN_FE)
        {
            TheAudioSystem::Get().UpdateFE((float)dT);
        }

        if (feState == Sk8::BE::FEBackEnd::eFE_STATE_ENTER_GAME)
            feBackEnd->SetFEState(Sk8::BE::FEBackEnd::eFE_STATE_IN_GAME);
        else if (feState == Sk8::BE::FEBackEnd::eFE_STATE_EXIT_GAME)
            feBackEnd->SetFEState(Sk8::BE::FEBackEnd::eFE_STATE_NONE);
    }
}

// 0x837F94C0
/**
  \brief Renders the movie playing.
  \param dT  Elapsed time in milliseconds.
  \return    What the Apt movie integration returns.
*/
bool FrontEndManager::RenderMovie(unsigned int dT)
{
    return TheAptIntegration::Get().getAptMovieInt()->Render(dT);
}

// 0x837F9508
/**
  \brief Sends the game flow the message that enters the game.
*/
void FrontEndManager::StartGameModule()
{
    SK8App->GetFlowMan().SendMessage(new Sk8::Flow::StateMessage_EnterGame());
}

// 0x837F9590
/**
  \brief Registers every screen template and the enumerations with the movie, sets the platform, the screen
         size, the PS3 accept button, the PAL and demo modes, then preloads the popup screens.
*/
void FrontEndManager::RegisterScreenTemplates()
{
    char FinalPath[256];

    for (int i = 0; i < eSk8FEScreenState_Max; ++i)
    {
        rw::core::stdc::Snprintf(FinalPath, sizeof(FinalPath), "%s%s", "source/screens/", gScreenTemplate[i].mScreenUrl);
        AptIntegration *aptInt = &TheAptIntegration::Get();
        aptInt->CallFunction(eASCall_RegisterTemplate, true, NULL, NULL, 2, gScreenTemplate[i].mScreenTemplate, FinalPath);
    }

    mbRegisteredTemplates = true;
    RegisterAptInputEnums();
    RegisterChallengeEnums();
    RegisterUnlockableEnums();
    RegisterSkeletonEnums();
#if !defined(EA_PLATFORM_XENON)
    // PC: the button art of the controller used last (pc_prompts.h); kbPlatformUI still forces the PS3 art.
    SetPlatform(kbPlatformUI ? 1 : PCPromptsPlatformId());
#else
    SetPlatform(kbPlatformUI ? 1 : 0);
#endif
    SetScreenSize((int)kAptScreenWidth, (int)kAptScreenHeight);
    mControllerManager.UpdatePS3AcceptButton();

    if (LanguageManager::IsPALRegion())
    {
        AptIntegration *aptInt = &TheAptIntegration::Get();
        aptInt->CallFunction(eASCall_UpdatePALMode, true, NULL, NULL, 1, "true");
    }

    if (kbEnableDownloadableDEMO)
    {
        AptIntegration *aptInt = &TheAptIntegration::Get();
        aptInt->CallFunction(eASCall_UpdateDEMOMode, true, NULL, NULL, 1, "true");
    }

    PreloadScreens();
    mGenericSubtitles.ClearSubtitle();
}

// 0x837F9788
/**
  \brief Initializes the popup back-end state, so its screen is ready before the first popup.
*/
void FrontEndManager::PreloadScreens()
{
    Sk8::StateManagerBackEnd *be = &TheStateManagerBackEnd::Get();
    Sk8::BackEndState *pPopup = be->GetBackEndState(eSk8HUDState_Popup);
    pPopup->Initialise();
}

// 0x837F97E0
/**
  \brief Initializes the HUD, the mini map and the picture (f 0x8243CE38: HudManager, then FrontEndMiniMap;
         the picture's Initialize is empty).
*/
void FrontEndManager::LoadCoreComponents()
{
    mHUDManager.Initialize();
    mMiniMap.Initialize();
    mPicture.Initialize();
}

// 0x837F9828
/**
  \brief Pops every HUD state, then shuts the HUDs and the picture down.
*/
void FrontEndManager::UnloadCoreComponents()
{
    Sk8::StateManagerBackEnd *be = &TheStateManagerBackEnd::Get();
    while (!be->IsHUDStackEmpty())
    {
        be->PopHUDState();
        be->PostUpdate();
    }

    mHUDManager.Shutdown();
    mMiniMap.Shutdown();
    mPicture.Shutdown();
}

// 0x837F98A0
/**
  \brief Enters the game: registers the world painter, NIS and security handlers, sets the front-end and game
         states, refreshes the map icons and the mini map's district, sends the rumble setting and, when asked,
         pops the loading state and shows the free-skate HUD.
  \param clearLoading  Pop the loading screen and show the in-game HUD.
*/
void FrontEndManager::StartInGame(bool clearLoading)
{
    Sk8::BE::MapBackEndManager *mapBackEnd;
    const Sk8::BE::ProfileBackEnd *profileBackEnd;
    Sk8::BE::FEBackEnd *feBackEnd;
    Sk8::BE::GameBackEnd *gameBackEnd;
    Sk8::BE::eMapDistrict district;

    mReceiveMsgListener = SimulationSingleton::Get().GetWorldPainter().GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveMsg, 0);
    mReceiveNISLoadFinnishedMsgListener = SimulationSingleton::Get().GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveNISLoadFinnishedMsg, 0);

    feBackEnd = (Sk8::BE::FEBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE);
    feBackEnd->SetFEState(Sk8::BE::FEBackEnd::eFE_STATE_ENTER_GAME);
    gameBackEnd = (Sk8::BE::GameBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME);
    gameBackEnd->SetGameState(Sk8::BE::GameBackEnd::eGameState_In_Game);
    mapBackEnd = (Sk8::BE::MapBackEndManager *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_MAP);
    mapBackEnd->RemoveAllIcons();
    TheProgressionManager::Get().UpdateMiniMapIcons();

    district = Sk8::BE::MapBackend::GetCurrentDistrict();
    mMiniMap.InitializeMiniMapDistrict(district);

    profileBackEnd = (const Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    cMsgRumbleState rumbleMsg(profileBackEnd->GetRumble());
    SimulationSingleton::Get().GetBroadcaster().SendMsg(rumbleMsg);

    if (SimulationSingleton::IsValid())
    {
        mFrontEndEventListener = SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().AddHandler(this, &FrontEndManager::ReceiveSecuritySpottedMsg, 0);
        mIncomingCallMan.Init();
    }

    if (clearLoading)
    {
        TheStateManagerBackEnd::Get().PopState();
        GetHudManager().ShowMiniMap(true);
        GetHudManager().ShowTrickDisplay(true);
        TheStateManagerBackEnd::Get().SetHUDState(eSk8HUDState_FreeSkate, -1);

        if (XenonSystemHudMonitor::IsSysUIActive())
            XenonSystemHudMonitor::ShowSysUIActive();
    }
}

// 0x837F9AD8
/**
  \brief A screen has loaded: gives its id to the opener's id reference, runs its loaded callback (one load
         less in flight; the last one lets the audio stream again) and drops the callbacks no intro or outro
         needs any more.
  \param screenId  The screen.
*/
void FrontEndManager::OnScreenLoaded(int screenId)
{
    if (!mPendingLoadedCallback.empty())
    {
        tScreenCallBackCollection::iterator it = mPendingLoadedCallback.find(screenId);
        if (it != mPendingLoadedCallback.end())
        {
            sScreenCallBack *pScreenCallBack = (*it).second;
            if (pScreenCallBack != NULL)
            {
                void (*cb)(int, void *);
                int *var;

                var = pScreenCallBack->GetIdReference();
                if (var != NULL)
                    *var = screenId;

                cb = pScreenCallBack->GetLoadedCallBack();
                if (cb != NULL)
                {
                    bobhack--;
#line 744
                    XCORE_ASSERT(bobhack>=0);
                    if (bobhack == 0)
                        TheAudioAssetManager::Get().EnableAsyncLoads();
                    cb(screenId, pScreenCallBack->GetCallBackObject());
                }

                if (pScreenCallBack->GetIntroCallBack() == NULL && pScreenCallBack->GetOutroCallBack() == NULL)
                    delete pScreenCallBack;
            }

            mPendingLoadedCallback.erase(it);
        }
    }
}

// 0x837F9C80
/**
  \brief A screen's intro has finished: runs its intro callback (unless bNoCallback) and drops the callbacks
         when no outro needs them.
  \param screenId     The screen.
  \param bNoCallback  Only forget the callback.
*/
void FrontEndManager::OnScreenIntroComplete(int screenId, bool bNoCallback)
{
    if (!mIntroDoneCallback.empty())
    {
        tScreenCallBackCollection::iterator it = mIntroDoneCallback.find(screenId);
        if (it != mIntroDoneCallback.end())
        {
            sScreenCallBack *pScreenCallBack = (*it).second;
            if (!bNoCallback && pScreenCallBack != NULL)
            {
                void (*cb)(int, void *) = pScreenCallBack->GetIntroCallBack();
                cb(screenId, pScreenCallBack->GetCallBackObject());
                if (pScreenCallBack->GetOutroCallBack() == NULL)
                    delete pScreenCallBack;
            }

            mIntroDoneCallback.erase(it);
        }
    }
}

// 0x837F9D98
/**
  \brief A screen's outro has finished: runs its outro callback (unless bNoCallback) and drops the callbacks.
  \param screenId     The screen.
  \param bNoCallback  Only forget the callback.
*/
void FrontEndManager::OnScreenOutroComplete(int screenId, bool bNoCallback)
{
    if (!mOutroDoneCallback.empty())
    {
        tScreenCallBackCollection::iterator it = mOutroDoneCallback.find(screenId);
        if (it != mOutroDoneCallback.end())
        {
            sScreenCallBack *pScreenCallBack = (*it).second;
            if (!bNoCallback && pScreenCallBack != NULL)
            {
                void (*cb)(int, void *) = pScreenCallBack->GetOutroCallBack();
                cb(screenId, pScreenCallBack->GetCallBackObject());
                delete pScreenCallBack;
            }

            mOutroDoneCallback.erase(it);
        }
    }
}

// 0x837F9EA0
/**
  \brief Restores the movie's background, or stores and hides it.
  \param bState  true to restore.
*/
void FrontEndManager::EnableBackground(bool bState)
{
    char Buff[128];
    AptIntegration *aptInt = &TheAptIntegration::Get();

    // Buff is passed (uninitialized) as an extra argument the zero-parameter calls never read.
    if (!bState)
        aptInt->CallFunction(eASCall_StoreAndHideBackground, true, NULL, NULL, 0, Buff);
    else
        aptInt->CallFunction(eASCall_RestoreBackground, true, NULL, NULL, 0, Buff);
}

// 0x837F9F20
/**
  \brief A screen's intro of the running multi-screen transition has finished.
  \param screenTemplate  The screen.
*/
void FrontEndManager::UpdateMultiTransitionIntroDone(eSk8FEScreenState screenTemplate)
{
    if (mCurrentMultiTransitionScreen == screenTemplate)
        mbMultiIntroDone = true;
}

// 0x837F9F50
/**
  \brief A screen's outro has finished: ends the outro half of the running multi-screen transition (and the
         transition itself when the screen is not one it comes from and the intro is done).
  \param screenTemplate  The screen.
*/
void FrontEndManager::UpdateMultiTransitionOutroDone(eSk8FEScreenState screenTemplate)
{
    if (mMultiTransitionIndex > -1)
    {
        sTransitionLUT *pLUT = &gTransitionLUT[mMultiTransitionIndex];
        bool bAnyTransitionsFound = false;

        for (int i = 0; i < 6; ++i)
        {
            if (pLUT->mFromScreen[i].mScreen == screenTemplate)
            {
                bAnyTransitionsFound = true;
                mbMultiOutroDone = true;
                mMultiTransitionIndex = -1;
                break;
            }
        }

        if (!bAnyTransitionsFound)
        {
            if (mbMultiIntroDone)
                mCurrentMultiTransitionScreen = eSk8FEScreenState_Unknown;
            mbMultiOutroDone = true;
            mMultiTransitionIndex = -1;
        }
    }
    else
    {
        mbMultiOutroDone = true;
        mCurrentMultiTransitionScreen = eSk8FEScreenState_Unknown;
    }
}

// 0x837FA058
/**
  \brief Whether the running multi-screen transition has finished both halves.
  \return  true when the intro and the outro are done.
*/
bool FrontEndManager::IsMultiTransitionComplete()
{
    return mbMultiIntroDone && mbMultiOutroDone;
}

// 0x837FA0A0
/**
  \brief Forgets the running multi-screen transition.
*/
void FrontEndManager::ResetTransitionFlags()
{
    mCurrentMultiTransitionScreen = eSk8FEScreenState_Unknown;
    mMultiTransitionIndex = -1;
}

// 0x837FA0C0
/**
  \brief Opens a screen from gScreenTemplate: a multi-screen transition when gTransitionLUT has one to it (from
         the screen of the running one), else the template's transition, else a plain open on the given (or
         default) layer; then keeps the opener's callbacks under the new screen's id.
  \param screenTemplate   The screen.
  \param pScreenCallBack  Load / intro / outro callbacks (copied).
  \param pScreenType      The layer for a screen without transition (NULL: DEFAULT_SCREEN_LAYER).
*/
void FrontEndManager::OpenScreen(eSk8FEScreenState screenTemplate, sScreenCallBack *pScreenCallBack, const char *pScreenType)
{
    char ScreenIdBuff[FE_ACTIONSCRIPTCALL_LENGTH];
    const char *pScreenTemplate;
    int ScreenId;
    sScreenCallBack *pInfo;
    AptIntegration *aptInt;
    bool bIsMultiTransition = false;

    for (int i = 0; i < gNumTransitionLUTs; ++i)
    {
        eSk8FEScreenState scr = gTransitionLUT[i].mToScreen;
        if (scr == screenTemplate)
        {
            mbMultiIntroDone = false;
            mbMultiOutroDone = false;
            bIsMultiTransition = true;
            mMultiTransitionIndex = i;
            break;
        }
    }

    pScreenTemplate = gScreenTemplate[screenTemplate].mScreenTemplate;
    Juice::JuiceHook::Instance()->AssetHit("SCREEN_NAME", pScreenTemplate, "", 1);
#line 936
    XCORE_ASSERT(strlen(pScreenTemplate)<FE_ACTIONSCRIPTCALL_LENGTH);

    ScreenId = -1;
    aptInt = &TheAptIntegration::Get();

    if (!bIsMultiTransition)
    {
        switch (gScreenTemplate[screenTemplate].mTransitionType)
        {
        case eTransitionType_None:
            if (pScreenType == NULL)
                aptInt->CallFunction(eASCall_OpenScreen, true, ScreenIdBuff, NULL, 2, pScreenTemplate, DEFAULT_SCREEN_LAYER);
            else
                aptInt->CallFunction(eASCall_OpenScreen, true, ScreenIdBuff, NULL, 2, pScreenTemplate, pScreenType);
            break;
        case eTransitionType_TransitionAtEnd:
            mCurrentMultiTransitionScreen = eSk8FEScreenState_Unknown;
            aptInt->CallFunction(eASCall_TransitionToScreen, true, ScreenIdBuff, NULL, 2, pScreenTemplate, "0");
            break;
        case eTransitionType_TransitionNow:
            mCurrentMultiTransitionScreen = eSk8FEScreenState_Unknown;
            aptInt->CallFunction(eASCall_TransitionToScreen, true, ScreenIdBuff, NULL, 2, pScreenTemplate, "1");
            break;
        }
    }
    else
    {
        sTransitionLUT *pLUT = &gTransitionLUT[mMultiTransitionIndex];
        const char *pOutro = "";
        const char *pIntro = "from_game";

        // The outro half is pending only when the screen being left is one the transition comes from.
        mbMultiOutroDone = true;
        if (mCurrentMultiTransitionScreen != eSk8FEScreenState_Unknown)
        {
            for (int i = 0; i < 6; ++i)
            {
                if (pLUT->mFromScreen[i].mScreen == mCurrentMultiTransitionScreen)
                {
                    mbMultiOutroDone = false;
                    pIntro = pLUT->mFromScreen[i].mIntro;
                    pOutro = pLUT->mFromScreen[i].mOutro;
                    break;
                }
            }
        }

        aptInt->CallFunction(eASCall_MultiTransitionToScreen, true, ScreenIdBuff, NULL, 3, pScreenTemplate, pIntro, pOutro);
        mCurrentMultiTransitionScreen = screenTemplate;
    }

    ScreenId = atoi(ScreenIdBuff);
    pInfo = new (kMemCategory_FE, "sScreenCallBack", 0) sScreenCallBack();

    if (pScreenCallBack != NULL)
    {
        pInfo->SetIdReference(pScreenCallBack->GetIdReference());
        pInfo->SetCallBackObject(pScreenCallBack->GetCallBackObject());
        pInfo->SetLoadedCallBack(pScreenCallBack->GetLoadedCallBack());
        if (pScreenCallBack->GetLoadedCallBack() != NULL)
        {
            // The first load in flight stops the audio's asynchronous loads until OnScreenLoaded.
            if (bobhack == 0)
                TheAudioAssetManager::Get().DisableAysncLoads();
            bobhack++;
        }
        pInfo->SetIntroCallBack(pScreenCallBack->GetIntroCallBack());
        pInfo->SetOutroCallBack(pScreenCallBack->GetOutroCallBack());
        mPendingLoadedCallback[ScreenId] = pInfo;
    }

    // The binary tests pScreenCallBack's intro and outro callbacks even when it is NULL.
    if (pScreenCallBack->GetIntroCallBack() != NULL)
        mIntroDoneCallback[ScreenId] = pInfo;
    if (pScreenCallBack->GetOutroCallBack() != NULL)
        mOutroDoneCallback[ScreenId] = pInfo;
}

// 0x837FA5C8
/**
  \brief Closes a screen (with its outro).
  \param screenId  The screen.
*/
void FrontEndManager::CloseScreen(int screenId)
{
    char screenIdBuff[128];
    AptIntegration *aptInt;

    rw::core::stdc::Snprintf(screenIdBuff, sizeof(screenIdBuff), "%d", screenId);
    aptInt = &TheAptIntegration::Get();
    aptInt->CallFunction(eASCall_CloseScreen, true, NULL, NULL, 1, screenIdBuff);
}

// 0x837FA630
/**
  \brief Destroys a screen at once and forgets its callbacks.
  \param screenId  The screen.
*/
void FrontEndManager::DestroyScreen(int screenId)
{
    char screenIdBuff[128];
    AptIntegration *aptInt;

    rw::core::stdc::Snprintf(screenIdBuff, sizeof(screenIdBuff), "%d", screenId);
    aptInt = &TheAptIntegration::Get();
    aptInt->CallFunction(eASCall_DestroyScreen, true, NULL, NULL, 1, screenIdBuff);

    if (!mPendingLoadedCallback.empty())
    {
        tScreenCallBackCollection::iterator it = mPendingLoadedCallback.find(screenId);
        if (it != mPendingLoadedCallback.end())
        {
            sScreenCallBack *pScreenCallBack = (*it).second;
            delete pScreenCallBack;
            mPendingLoadedCallback.erase(it);
        }
    }

    OnScreenIntroComplete(screenId, true);
    OnScreenOutroComplete(screenId, true);
}

// 0x837FA758
/**
  \brief Shows or hides the streaming-stall indicator.
  \param bShow            true to show.
  \param bShowBackground  Whether the stall may show its background (CanShowStalledBackground).
*/
void FrontEndManager::ShowStreamerStall(bool bShow, bool bShowBackground)
{
    AptIntegration *aptInt = &TheAptIntegration::Get();
    mbStalledBackground = bShowBackground;
    if (bShow)
        aptInt->CallFunction(eASCall_ShowStreamStall, true, NULL, NULL, 1, "true");
    else
        aptInt->CallFunction(eASCall_ShowStreamStall, true, NULL, NULL, 1, "false");
}

// 0x837FA7F0
/**
  \brief Shows or hides a screen.
  \param screenId  The screen.
  \param bVisible  true to show.
*/
void FrontEndManager::ShowScreen(int screenId, bool bVisible)
{
    char isVisibleBuff[8];
    char screenIdBuff[128];
    AptIntegration *aptInt;

    rw::core::stdc::Snprintf(screenIdBuff, sizeof(screenIdBuff), "%d", screenId);
    if (bVisible)
        rw::core::stdc::StringCopy(isVisibleBuff, "true");
    else
        rw::core::stdc::StringCopy(isVisibleBuff, "false");
    aptInt = &TheAptIntegration::Get();
    aptInt->CallFunction(eASCall_ShowScreen, true, NULL, NULL, 2, screenIdBuff, isVisibleBuff);
}

// 0x837FA890
/**
  \brief Sets a screen's state.
  \param screenId     The screen.
  \param screenState  Its new state (the screen's own numbering).
*/
void FrontEndManager::SetScreenState(int screenId, int screenState)
{
    char screenStateBuff[128];
    char screenIdBuff[128];
    AptIntegration *aptInt;

    rw::core::stdc::Snprintf(screenIdBuff, sizeof(screenIdBuff), "%d", screenId);
    rw::core::stdc::Snprintf(screenStateBuff, sizeof(screenStateBuff), "%d", screenState);
    aptInt = &TheAptIntegration::Get();
    aptInt->CallFunction(eASCall_SetScreenState, true, NULL, NULL, 2, screenIdBuff, screenStateBuff);
}

// 0x837FA918
/**
  \brief Passes a controller key to a screen.
  \param screenId    The screen.
  \param keycode     The key.
  \param controller  The controller port.
*/
void FrontEndManager::SetScreenInput(int screenId, int keycode, int controller)
{
#if !defined(EA_PLATFORM_XENON)
    if (Sk8PcFeInputTrace())
        XCORE_PRINT("Default", "[fe input] to ActionScript: screen %d key %d pad %d\n", screenId, keycode, controller);
#endif
    char controllerBuff[128];
    char screenIdBuff[128];
    char keyCodeBuff[128];
    AptIntegration *aptInt;

    rw::core::stdc::Snprintf(screenIdBuff, sizeof(screenIdBuff), "%d", screenId);
    rw::core::stdc::Snprintf(keyCodeBuff, sizeof(keyCodeBuff), "%d", keycode);
    rw::core::stdc::Snprintf(controllerBuff, sizeof(controllerBuff), "%d", controller);
    aptInt = &TheAptIntegration::Get();
    aptInt->CallFunction(eASCall_UpdateInput, true, NULL, NULL, 3, screenIdBuff, keyCodeBuff, controllerBuff);
}

// 0x837FA9C8
/**
  \brief Registers the Apt names of the platform buttons (AptInputIntegration::mPlatformButtonMap) as an
         enumeration of the movie.
*/
void FrontEndManager::RegisterAptInputEnums()
{
    char Scratch[32];
    AptIntegration *aptInt = &TheAptIntegration::Get();

    for (int i = 0; i < FE_NUM_APT_INPUT_BUTTONS; ++i)
    {
        rw::core::stdc::Snprintf(Scratch, sizeof(Scratch), "%d", i);
        const char *pText = AptInputIntegration::mPlatformButtonMap[i].aptName;
        aptInt->CallFunction(eASCall_RegisterAptInputEnum, true, NULL, NULL, 2, pText, Scratch);
    }
}

// Registers enumerator number i of an enumeration with the movie as <prefix><name>, then counts on.
#define FE_REGISTER_ENUM(format, name) \
    rw::core::stdc::Snprintf(Scratch, sizeof(Scratch), "%d", i); \
    rw::core::stdc::Snprintf(enumName, sizeof(enumName), format, name); \
    aptInt->CallFunction(eASCall_RegisterEnum, true, NULL, NULL, 2, enumName, Scratch); \
    i++

// 0x837FAA78
/**
  \brief Registers the challenge types (eChallengeTypes) with the movie.
*/
void FrontEndManager::RegisterChallengeEnums()
{
    char Scratch[32];
    char enumName[32];
    int i = 0;
    AptIntegration *aptInt = &TheAptIntegration::Get();

    FE_REGISTER_ENUM("eChallengeTypes_%s", "Tutorial");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "PointContest");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Demo");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Risk");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "SKATE");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "SKATE_Multi");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Photo");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Film");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "BestTrick");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "OwnTheSpot");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Slalom");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Slide");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Lap");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Gate");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Favour");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Jam");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Crash");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Security");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Point2PointRace");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "DeathRace");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "SpotRace");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "LastManStanding");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "OnlineFreeSkate");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Follow");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "TrainStation");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "SkateShop");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "MegaRamp");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "StreetSkating");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Pro");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Teleporter");
    FE_REGISTER_ENUM("eChallengeTypes_%s", "Goto");
}

// 0x837FB6C8
/**
  \brief Registers the unlockable kinds (eUNLOCK) with the movie.
*/
void FrontEndManager::RegisterUnlockableEnums()
{
    char Scratch[32];
    char enumName[32];
    int i;
    AptIntegration *aptInt = &TheAptIntegration::Get();

    i = 0;
    FE_REGISTER_ENUM("eUNLOCK_%s", "CLOTHING");
    FE_REGISTER_ENUM("eUNLOCK_%s", "BOARDACCESSORIES");
    FE_REGISTER_ENUM("eUNLOCK_%s", "LOCATIONS");
    FE_REGISTER_ENUM("eUNLOCK_%s", "CHALLENGES");
    FE_REGISTER_ENUM("eUNLOCK_%s", "CHARACTERS");
    FE_REGISTER_ENUM("eUNLOCK_%s", "FMV");
    FE_REGISTER_ENUM("eUNLOCK_%s", "COVERAGE");
    FE_REGISTER_ENUM("eUNLOCK_%s", "SPONSORSHIP");
    FE_REGISTER_ENUM("eUNLOCK_%s", "OWN_THE_SPOT");
    FE_REGISTER_ENUM("eUNLOCK_%s", "OWN_THE_SPOT_OWNED");
    FE_REGISTER_ENUM("eUNLOCK_%s", "SKATE_SHOPS");
    FE_REGISTER_ENUM("eUNLOCK_%s", "REPLAY");
    FE_REGISTER_ENUM("eUNLOCK_%s", "EGGS");
    FE_REGISTER_ENUM("eUNLOCK_%s", "SECURITY_SETTING");
}

// 0x837FBC78
/**
  \brief Registers the skeleton parts (eSkeletonPart) with the movie.
*/
void FrontEndManager::RegisterSkeletonEnums()
{
    char Scratch[32];
    char enumName[32];
    int i;
    AptIntegration *aptInt = &TheAptIntegration::Get();

    i = 0;
    FE_REGISTER_ENUM("eSkeletonPart_%s", "SKATEBOARD_ROOT");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "NECK1");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "NECK");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "LEFTHAND");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "LEFTFOREARM");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "LEFTARM");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "LEFTSHOULDER");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "RIGHTHAND");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "RIGHTFOREARM");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "RIGHTARM");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "RIGHTSHOULDER");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "SPINE3");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "SPINE2");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "SPINE1");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "SPINE");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "LEFTTOEBASE");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "LEFTFOOT");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "LEFTLEG");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "LEFTUPLEG");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "RIGHTTOEBASE");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "RIGHTFOOT");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "RIGHTLEG");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "RIGHTUPLEG");
    FE_REGISTER_ENUM("eSkeletonPart_%s", "HIPS");
}

#undef FE_REGISTER_ENUM

// 0x837FC610
/**
  \brief Swaps the depths of two screens.
  \param screen1Id  The first screen.
  \param screen2Id  The second screen.
*/
void FrontEndManager::SwapDepths(int screen1Id, int screen2Id)
{
    char screen1IdBuff[128];
    AptIntegration *aptInt;
    char screen2IdBuff[128];

    rw::core::stdc::Snprintf(screen1IdBuff, sizeof(screen1IdBuff), "%d", screen1Id);
    rw::core::stdc::Snprintf(screen2IdBuff, sizeof(screen2IdBuff), "%d", screen2Id);
    aptInt = &TheAptIntegration::Get();
    aptInt->CallFunction(eASCall_SwapDepths, true, NULL, NULL, 2, screen1IdBuff, screen2IdBuff);
}

// 0x837FC698
/**
  \brief Tells the movie the platform its button art follows, when it changed.
  \param platformId  0: Xbox 360, 1: PS3 (kbPlatformUI).
*/
void FrontEndManager::SetPlatform(int platformId)
{
    if (mCurrentPlatformId != platformId)
    {
        char platformBuff[6];
        AptIntegration *aptInt;

        rw::core::stdc::Snprintf(platformBuff, sizeof(platformBuff), "%d", platformId);
        aptInt = &TheAptIntegration::Get();
        aptInt->CallFunction(eASCall_SetPlatform, true, NULL, NULL, 1, platformBuff);
        mCurrentPlatformId = platformId;
    }
}

#if !defined(EA_PLATFORM_XENON)
void FrontEndManager::RefreshScreenSize()
{
    SetScreenSize((int)kAptScreenWidth, (int)kAptScreenHeight);
}

namespace {

/// PC: the edge offset the movie has (main.apt starts _global.Screen_EdgeOffset at 0).
int sEdgeOffsetSent = 0;

/// The clips the HUD movies place at the screen edges with _global.Screen_EdgeOffset, read once when each clip
/// is made (docs/video_settings.md, "HUD and menus (Apt)"): `x = x + offset` (left, +1) or `x = x - offset`
/// (right, -1). hudbase's constructor: trickdisplay, minimap; PrepareHUDComponent: the components of its
/// mHUDComponentInfo table with side "left" / "right" ("center": the timer, not moved). Paths from level 0.
const struct
{
    const char *path;
    int sign;
} kEdgeClipsPC[] =
{
    { "_global.hudbase.mScreen.trickdisplay._x", 1 },
    { "_global.hudbase.mScreen.minimap._x", -1 },
    { "_global.hudbase.mScreen.hudink._x", -1 },
    { "_global.hudbase.mScreen.hudobjective._x", -1 },
    { "_global.hudbase.mScreen.race._x", -1 },
    { "_global.hudbase.mScreen.onlinerace._x", -1 },
    { "_global.hudbase.mScreen.xgamesintro._x", 1 },
    { "_global.hudbase.mScreen.xgameslogo._x", -1 },
    { "_global.hudbase.mScreen.xgamescompetitors._x", 1 },
    { "_global.hudbase.mScreen.xgamesstandings._x", 1 },
    // hudobjective keeps the _x its clip had when it was made (mReplayHUDHack) and puts the clip back there in
    // every Play(): moved with the clip (the ObjectiveHUD hook is the hudobjective object).
    { "_global.HUDHooks.ObjectiveHUD.mReplayHUDHack", -1 },
};

/// Adds `delta` to a numeric Apt variable (a path from level 0); nothing when it is not a number (the clip or
/// object does not exist). Returns whether it was one.
bool AddToAptNumberPC(const char *path, float delta)
{
    char value[256];
    value[0] = '\0';
    AptGetInternalVariable(path, value);
    char *end = NULL;
    const double v = strtod(value, &end);
    if (value[0] == '\0' || end == value || *end != '\0')
    {
        return false;
    }
    char text[64];
    rw::core::stdc::Snprintf(text, sizeof(text), "%.3f", v + delta);
    AptSetInternalVariable(path, text);
    return true;
}

/**
  \brief PC: sets the movie's screen edge offset (_root.SetScreenEdgeOffset) when it changed. The HUD movies read
         the offset only when they make an edge clip, so the clips that exist already (the trick display, the mini
         map and the other hudbase components, which live as long as the HUD) are moved by the difference here:
         the same clips the movies move, by the same rule, so they end where a clip made with the new offset is.
  \param offset  The new offset (0: the 16:9 band; negative: out to a wider screen's edges; positive: 4:3).
*/
void SetScreenEdgeOffsetPC(int offset)
{
    if (offset == sEdgeOffsetSent)
    {
        return;
    }
    char offsetbuff[8];
    rw::core::stdc::Snprintf(offsetbuff, sizeof(offsetbuff), "%d", offset);
    AptIntegration &aptInt = TheAptIntegration::Get();
    aptInt.CallFunction(eASCall_SetScreenEdgeOffset, true, NULL, NULL, 1, offsetbuff);

    const float delta = (float)(offset - sEdgeOffsetSent);
    sEdgeOffsetSent = offset;
    Profile::AutoMutexTemplate<EA::Thread::Mutex> lock(aptInt.mAptMutex);
    int moved = 0;
    for (unsigned int i = 0; i < sizeof(kEdgeClipsPC) / sizeof(kEdgeClipsPC[0]); ++i)
    {
        moved += AddToAptNumberPC(kEdgeClipsPC[i].path, kEdgeClipsPC[i].sign * delta) ? 1 : 0;
    }
    // The action overlay (hud_action_overlay.swf: the "ENTER STATION" / "SPOT INFORMATION" prompt and its ink) is
    // a screen of the HUD layer, opened at boot and kept for the whole game; it places both clips at the left edge
    // when it opens. Left at the boot offset (a 1280x720 window that goes full screen), the prompt stayed in the 16:9
    // band and its hidden pose, parked just left of the 16:9 stage, hung on screen in the wider screen's left strip.
    for (int screen = 0; screen < 32; ++screen)
    {
        static const char *const kClips[] = { "actionoverlay", "actionink" };
        for (unsigned int i = 0; i < sizeof(kClips) / sizeof(kClips[0]); ++i)
        {
            char path[96];
            rw::core::stdc::Snprintf(path, sizeof(path), "_root.gHUD.Screen_%d.%s._x", screen, kClips[i]);
            moved += AddToAptNumberPC(path, delta) ? 1 : 0;
        }
    }
    sk8pc::Logf("[sk8pc] HUD edge offset %d (%d existing edge values moved)\n", offset, moved);
}

} // namespace
#endif

// 0x837FC720
/**
  \brief Tells the movie the screen size; on a 4:3 display also the offset of the 4:3 area's edges.
  \param width   Width in pixels.
  \param height  Height in pixels.
*/
void FrontEndManager::SetScreenSize(int width, int height)
{
    char widthbuff[6];
    char heightbuff[6];
    AptIntegration *aptInt;

    rw::core::stdc::Snprintf(widthbuff, sizeof(widthbuff), "%d", width);
    rw::core::stdc::Snprintf(heightbuff, sizeof(heightbuff), "%d", height);
    aptInt = &TheAptIntegration::Get();
    aptInt->CallFunction(eASCall_SetScreenSize, true, NULL, NULL, 2, widthbuff, heightbuff);

#if !defined(EA_PLATFORM_XENON)
    // PC, wider than 16:9 (hud_spread): the movie's own 4:3 mechanism the other way round: a negative
    // edge offset moves the HUD's edge-anchored elements out to the edges of the wider stage the Apt
    // camera shows (AptRenderingIntegration). 16:9, hud_spread off: 0 (the 16:9 band); the 4:3 layout:
    // the console's positive offset (below). Applied again when the setting or the aspect changes
    // (UpdateHudSpread, pc_settings.cpp); SetScreenEdgeOffsetPC also moves the clips placed with the old offset.
    {
        const float aspect = Sk8::Render::ViewCamera::ScreenAspect();
        sHudSpreadApplied = sk8pc::GetOptions().hudSpread ? 1 : 0;
        int offset = 0;
        if (!AptRenderingIntegration::IsWidescreen())
        {
            // The console's 4:3 offset (the Xenon block below).
            offset = ((int)kAptScreenWidth - (int)(kAptScreenHeight * (4.0f / 3.0f))) / 2 - 24;
        }
        else if (sHudSpreadApplied && aspect > kAptScreenWidth / kAptScreenHeight * 1.005f)
        {
            offset = -(int)((kAptScreenHeight * aspect - kAptScreenWidth) * 0.5f);
        }
        SetScreenEdgeOffsetPC(offset);
    }
#else
    if (!AptRenderingIntegration::IsWidescreen())
    {
        float fourByThreeWidth = kAptScreenHeight * (4.0f / 3.0f);
        // Half the margin a 4:3 picture leaves in the movie's width, less a 24 pixel safe border.
        int offset = ((int)kAptScreenWidth - (int)fourByThreeWidth) / 2 - 24;
        char offsetbuff[6];
        AptIntegration *aptInt;

        rw::core::stdc::Snprintf(offsetbuff, sizeof(offsetbuff), "%d", offset);
        aptInt = &TheAptIntegration::Get();
        aptInt->CallFunction(eASCall_SetScreenEdgeOffset, true, NULL, NULL, 1, offsetbuff);
    }
#endif
}

// 0x837FC860
/**
  \brief Whether the front end renders (kbEnableFERendering).
  \return  true when it does.
*/
bool FrontEndManager::IsFERendering()
{
    return kbEnableFERendering;
}

// 0x837FC890
/**
  \brief Shows a subtitle.
  \param msg  Carries the subtitle's HAL id.
*/
void FrontEndManager::ReceiveSubtitleMsg(const cMsgSetSubtitle &msg)
{
    mGenericSubtitles.SetSubtitleText(msg.GetHalID());
}

// 0x837FC8D0
/**
  \brief The film challenge's replay has played to its end: moves the film challenge HUD to its next sub-state.
  \param msg  Unused.
*/
void FrontEndManager::ReceiveFilmReplayAutoPlayFinishedMsg(const cMsgFilmReplayAutoplayFinished &msg)
{
    if (Sk8::BE::MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_Film)
    {
#line 1327
        XCORE_ASSERT(Sk8::TheBackEndStateManager::Instance().GetHUDState() == Sk8::FE::eSk8HUDState_MissionFilmChallenge);
        Sk8::TheBackEndStateManager::Instance().SetHUDState(eSk8HUDState_MissionFilmChallenge, eSk8HUDFilmState_Options);
    }
}

// 0x837FC940
/**
  \brief The photo of the photo challenge is stored: tells the challenge's back-end state.
  \param msg  Unused.
*/
void FrontEndManager::ReceiveRenderingPhotoStorageCompleteMsg(const cMsgRenderingPhotoStorageComplete &msg)
{
    if (Sk8::BE::MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_Photo)
    {
        Sk8::BackEndState_PhotoChallenge *pPhoto = (Sk8::BackEndState_PhotoChallenge *)TheStateManagerBackEnd::Get().GetBackEndState(eSk8HUDState_MissionPhotoChallenge);
        pPhoto->PhotoDone();
    }
}

// 0x837FC990
/**
  \brief Demo: opens the upload of the photo saved in replay slot 0.
  \param msg  Unused.
*/
void FrontEndManager::ReceivecOpenDemoUploadPhotoPopupMsg(const cMsgOpenDemoUploadPhotoPopup &msg)
{
    Sk8::BackEndState_Replay *replay = (Sk8::BackEndState_Replay *)TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay);
    int slotIndex = 0;
    replay->UploadSavedPhoto(slotIndex, replay->GetIsSlotFull(slotIndex));
}

// 0x837FC9E8
/**
  \brief Opens the "media storage full" popup of a media type.
  \param msg  Carries the media type.
*/
void FrontEndManager::ReceiveOpenMaxMediaPopupMsg(const cMsgOpenMaxMediaPopup &msg)
{
    // Media types: 0 photo, 1 replay, 2 downloaded photo, 3 downloaded video.
    int mediaType = msg.GetMediaType();
    switch (mediaType)
    {
    case 1:
        OpenPopup(eSk8FEPopup_Media_ReplayMediaAtMax);
        break;
    case 0:
        OpenPopup(eSk8FEPopup_Media_PhotoMediaAtMax);
        break;
    case 3:
        OpenPopup(eSk8FEPopup_Media_DLVideoMediaAtMax);
        break;
    case 2:
        OpenPopup(eSk8FEPopup_Media_DLPhotoMediaAtMax);
        break;
    }
}

// 0x837FCA98
/**
  \brief A security guard has spotted the player: starts the chase on the guard's map icon.
  \param msg  Carries the guard's id.
*/
void FrontEndManager::ReceiveSecuritySpottedMsg(const cMsgSecuritySpotted &msg)
{
    unsigned __int64 pedestrian_id = msg.GetID();
    Sk8::BE::MapBackEndManager *mapBackEnd = (Sk8::BE::MapBackEndManager *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_MAP);
    mapBackEnd->UpdatePedestrianIconChaseStarted(pedestrian_id);
}

// 0x837FCAE8
/**
  \brief An NIS event: puts the controllers in NIS mode and moves the NIS back-end state to the event.
  \param msg  Carries the event id.
*/
void FrontEndManager::ReceiveNISFEEventMsg(const cMsgNISFEEvent &msg)
{
    GetControllerManager().SetNISState(true);
    TheStateManagerBackEnd::Get().SetState(eSk8HUDState_NIS, msg.GetID());
}

// 0x837FCB48
/**
  \brief An NIS starts: pushes the NIS back-end state (and asks the game flow for the NIS loading screen when
         the NIS needs one); when the state is already up, ends the transition or waits for the load.
  \param msg  Whether the NIS needs a loading screen.
*/
void FrontEndManager::ReceiveNISFEPushStateMsg(const cMsgNISFEPushState &msg)
{
    Sk8::StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();

    if (be->IsStateInStack(eSk8HUDState_NIS) == true)
    {
        if (msg.GetLoadScreenRequired() == true)
            mNISLoading = true;
        else
            SimulationSingleton::Get().GetTransitionManager().EndTransition();
    }
    else
    {
        be->PushState(eSk8HUDState_NIS);
        if (msg.GetLoadScreenRequired() == true)
        {
            mNISLoading = true;
            SK8App->GetFlowMan().SendMessage(new Sk8::Flow::StateMessage_NIS());
        }
    }
}

// 0x837FCC58
/**
  \brief Ends an NIS: deletes the screens it preloaded and pops its back-end state, then takes the controllers
         out of NIS mode.
*/
void FrontEndManager::PopNIS()
{
    Sk8::StateManagerBackEnd *be = &TheStateManagerBackEnd::Get();

    if (be->IsStateInStack(eSk8HUDState_NIS))
    {
        Sk8::BackEndState_NIS *beNIS = (Sk8::BackEndState_NIS *)be->GetBackEndState(eSk8HUDState_NIS);
        beNIS->DeletePreloadedScreens();
        TheStateManagerBackEnd::Get().PopState();
    }

    GetControllerManager().SetNISState(false);
}

// 0x837FCCD0
/**
  \brief Preloads the NIS screens of the scene overlays an NIS uses.
  \param msg  Carries the scene's overlay usage (the overlay ids are NIS screen states).
*/
void FrontEndManager::ReceiveNISFERequestPreloadStateMsg(const cMsgNISFERequestPreload &msg)
{
    Sk8::StateManagerBackEnd *be = &TheStateManagerBackEnd::Get();
    Sk8::BackEndState_NIS *beNIS = (Sk8::BackEndState_NIS *)be->GetBackEndState(eSk8HUDState_NIS);
    eastl::vector<eSk8HUDNISState> nisStatesToLoad;

    for (int overlayIndex = 0; overlayIndex < msg.GetSceneOverlayUsage().numOverlays; ++overlayIndex)
    {
        eSk8HUDNISState nisState = (eSk8HUDNISState)msg.GetSceneOverlayUsage().overlayIDs[overlayIndex];
        nisStatesToLoad.push_back(nisState);
    }

    beNIS->PreloadNISStates(nisStatesToLoad);
}

// 0x837FCDA0
/**
  \brief Starts a trick callout on the HUD.
  \param msg  Carries the trick.
*/
void FrontEndManager::ReceiveTrickCalloutMsg(const cMsgTrickCallout &msg)
{
    int trickId = msg.GetTrickID();
    mHUDManager.StartTrickCallout(trickId);
}

// 0x837FCDE0
/**
  \brief Ends a player's trick callout on the HUD.
  \param msg  Carries the player.
*/
void FrontEndManager::ReceiveTrickCalloutDoneMsg(const cMsgTrickCalloutDone &msg)
{
    int playerId = msg.GetPlayerID();
    mHUDManager.EndTrickCallout(playerId);
}

// 0x837FCE20
/**
  \brief Opens the unlock overlay.
  \param msg  Unused.
*/
void FrontEndManager::ReceiveOpenUnlockOverlayMsg(const cMsgOpenUnlockOverlay &msg)
{
    Sk8::StateManagerBackEnd *be = &TheStateManagerBackEnd::Get();
    be->PushState(eSk8HUDState_UnlockOverlay);
}

// 0x837FCE60
/**
  \brief Opens the magazine coverage unlock overlay.
  \param msg  Unused.
*/
void FrontEndManager::ReceiveOpenUnlockCoverageOverlayMsg(const cMsgOpenUnlockCoverageOverlay &msg)
{
    Sk8::StateManagerBackEnd *be = &TheStateManagerBackEnd::Get();
    be->PushState(eSk8HUDState_UnlockCoverageOverlay);
}

// 0x837FCEA0
/**
  \brief The NIS has loaded: ends the loading transition.
  \param msg  Unused.
*/
void FrontEndManager::ReceiveNISLoadFinnishedMsg(const cMsgNISLoadFinish &msg)
{
    mNISLoading = false;
    SimulationSingleton::Get().GetTransitionManager().EndTransition();
}

// 0x837FCEE0
/**
  \brief The streamer paused the simulation: outside NIS and ICE scenes, and unless the game is paused anyway,
         tells the game flow streaming has stalled.
  \param msg  Whether the simulation pauses.
*/
void FrontEndManager::ReceiveStreamerFocusStatusMsg(const cMsgPauseSim &msg)
{
    if (!SimulationSingleton::Get().GetNISManager().IsInNIS() && !SimulationSingleton::Get().GetNISManager().IsInICE()
        && msg.GetPauseOn() && !TheStateManagerBackEnd::Get().IsPaused())
    {
        SK8App->GetFlowMan().SendMessage(new Sk8::Flow::StateMessage_StreamingStalled());
    }
}

// 0x837FCFD0
/**
  \brief Shows or hides the streaming-stall indicator (without background) as the presentation says.
  \param msg  Whether the streamer is stalled.
*/
void FrontEndManager::ReceiveStreamerStalledPresToFEMsg(const cMsgStreamerStalledPresToFE &msg)
{
    ShowStreamerStall(msg.GetStreamerIsStalled(), false);
}

// 0x837FD010
/**
  \brief Keeps the replay's manual time control state.
  \param msg  Carries the state.
*/
void FrontEndManager::ReceiveManualTimeControllerStateMsg(const cMsgManualTimeControllerState &msg)
{
    mManualTimeControllerState = msg.GetState();
}

// 0x837FD048
/**
  \brief Sets the replay timeline's start and end frames.
  \param msg  Carries the frames.
*/
void FrontEndManager::ReceiveManualTimeStartEndFramesMsg(const cMsgManualTimeStartEndFrames &msg)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = ((Sk8::BE::ReplayBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    replayTimeline->SetStartEndFrames(msg.GetStartFrame(), msg.GetEndFrame());
}

// 0x837FD0B8
/**
  \brief The replay's manual time control state.
  \return  The last state received.
*/
Sk8::ManualTimeController::eManualTimeControlState FrontEndManager::GetManualTimeControllerState()
{
    return mManualTimeControllerState;
}

// 0x837FD0C8
/**
  \brief Keeps the replay's current frame.
  \param msg  Carries the frame.
*/
void FrontEndManager::ReceiveManualTimeCurrentFrameMsg(const cMsgManualTimeCurrentFrame &msg)
{
    mManualTimeCurrentFrame = msg.GetCurrentFrame();
}

// 0x837FD100
/**
  \brief The replay's current frame.
  \return  The last frame received.
*/
unsigned int FrontEndManager::GetManualTimeCurrentFrame()
{
    return mManualTimeCurrentFrame;
}

// 0x837FD110
/**
  \brief The skate shop's speech has ended: stops the talking animation of the shop screen up (clerk, store or
         lounge).
  \param msg  Unused.
*/
void FrontEndManager::ReceiveShopSpeechEndedMsg(const cMsgShopSpeechEnded &msg)
{
    Sk8::StateManagerBackEnd *be = &TheStateManagerBackEnd::Get();
    eSk8HUDState hudState = be->GetState();

    if (hudState == eSk8HUDState_SkateShopClerk)
    {
        Sk8::BackEndState_ShopClerk *pShopClerk = (Sk8::BackEndState_ShopClerk *)TheStateManagerBackEnd::Get().GetBackEndState(eSk8HUDState_SkateShopClerk);
        pShopClerk->StopAnimation();
    }
    else if (hudState == eSk8HUDState_SkateShopStore)
    {
        Sk8::BackEndState_ShopStore *pShopStore = (Sk8::BackEndState_ShopStore *)TheStateManagerBackEnd::Get().GetBackEndState(eSk8HUDState_SkateShopStore);
        pShopStore->StopAnimation();
    }
    else if (hudState == eSk8HUDState_SkateShopLounge)
    {
        Sk8::BackEndState_ShopLounge *pShopLounge = (Sk8::BackEndState_ShopLounge *)TheStateManagerBackEnd::Get().GetBackEndState(eSk8HUDState_SkateShopLounge);
        pShopLounge->StopAnimation(false);
    }
}

// 0x837FD1D0
/**
  \brief A world painter key changed under the player: a district change updates the mini map's look; a
         security guard area shows or hides the no-skate zone message, counts no-skate zone time, and the first
         no-skate zone found in single player asks for its help.
  \param msg  The layer and the new key.
*/
void FrontEndManager::ReceiveMsg(const cMsgWorldPainter_KeyChange &msg)
{
    mDoNoSkateZoneTime = false;

    if (msg.GetLayerID() == WorldPainter::eDistricts)
    {
        mMiniMap.UpdateMiniMapLook(msg.GetKey());   // f 0x8243FC20
    }

    if (msg.GetLayerID() == WorldPainter::eSecurityGuardAreas)
    {
        if (WorldPainter::LayerMan::KeyIsNoSkateZoneKey(msg.GetKey()))
        {
            Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
            if (profileBackEnd->GetFirstNoSkateZoneFound() && Sk8::BE::MissionBackEndManager::IsSinglePlayerMission()
                && kbShowNoSkateZoneMessage)
            {
                profileBackEnd->SetFirstNoSkateZoneFound(false);
                mNoSkateZone101Required = true;
            }
            mDoNoSkateZoneTime = true;
            mHUDManager.ShowNoSkateZoneMessage(true);
        }
        else
        {
            mHUDManager.ShowNoSkateZoneMessage(false);
        }
    }
}

// 0x837FD2F0
/**
  \brief The popup back-end state.
  \return  The popup state.
*/
Sk8::BackEndState_Popup *FrontEndManager::GetActivePopup()
{
    return (Sk8::BackEndState_Popup *)TheStateManagerBackEnd::Get().GetBackEndState(eSk8HUDState_Popup);
}

// 0x837FD320
/**
  \brief Closes a popup.
  \param Id  The popup (OpenPopup's return).
*/
void FrontEndManager::ClosePopup(int Id)
{
    TheStateManagerBackEnd::Get().ClosePopup(Id);
}

// 0x837FD360
/**
  \brief Opens a popup through the back-end state manager.
  \param popupTemplate  The popup.
  \return               The popup's id.
*/
int FrontEndManager::OpenPopup(sPopupInfo *popupTemplate)
{
    return TheStateManagerBackEnd::Get().OpenPopup(popupTemplate);
}

// 0x837FD3A0
/**
  \brief Opens a popup as gPopupTemplate describes it, with no callbacks.
  \param popupTemplate  The popup.
  \return               The popup's id.
*/
int FrontEndManager::OpenPopup(eSk8FEPopup popupTemplate)
{
    sPopupInfo dialog;

    dialog.SetStyle(gPopupTemplate[popupTemplate].mStyle);
    dialog.SetTitle(gPopupTemplate[popupTemplate].mTitle);
    dialog.SetDescription(gPopupTemplate[popupTemplate].mDescription);
    dialog.SetNumOptions(gPopupTemplate[popupTemplate].mNumButtons);
    dialog.SetDefaultSelection(gPopupTemplate[popupTemplate].mDefaultSelection);
    dialog.SetIsCancellable(gPopupTemplate[popupTemplate].mIsCancellable);
    for (int i = 0; i < gPopupTemplate[popupTemplate].mNumButtons; ++i)
        dialog.SetOption(i, gPopupTemplate[popupTemplate].mButtons[i]);
    return OpenPopup(&dialog);
}

// 0x837FD508
/**
  \brief Opens a popup of gPopupTemplate with its own message and callbacks.
  \param popupTemplate   The popup.
  \param message         The description shown.
  \param selectCallBack  Called with the option selected.
  \param updateCallBack  Called every update.
  \return                The popup's id.
*/
int FrontEndManager::OpenPopup(eSk8FEPopup popupTemplate, char *message, void (*selectCallBack)(int, int, void *), void (*updateCallBack)(int, int, void *))
{
    sPopupInfo dialog;

    dialog.SetStyle(gPopupTemplate[popupTemplate].mStyle);
    dialog.SetTitle(gPopupTemplate[popupTemplate].mTitle);
    dialog.SetDescription(message);
    dialog.SetNumOptions(gPopupTemplate[popupTemplate].mNumButtons);
    dialog.SetSelectCallBack(selectCallBack);
    dialog.SetUpdateCallBack(updateCallBack);
    dialog.SetDefaultSelection(gPopupTemplate[popupTemplate].mDefaultSelection);
    dialog.SetIsCancellable(gPopupTemplate[popupTemplate].mIsCancellable);
    for (int i = 0; i < gPopupTemplate[popupTemplate].mNumButtons; ++i)
        dialog.SetOption(i, gPopupTemplate[popupTemplate].mButtons[i]);
    return OpenPopup(&dialog);
}

// 0x837FD680
/**
  \brief Opens a popup of gPopupTemplate with callbacks.
  \param popupTemplate   The popup.
  \param selectCallBack  Called with the option selected.
  \param updateCallBack  Called every update.
  \return                The popup's id.
*/
int FrontEndManager::OpenPopup(eSk8FEPopup popupTemplate, void (*selectCallBack)(int, int, void *), void (*updateCallBack)(int, int, void *))
{
    sPopupInfo dialog;

    dialog.SetStyle(gPopupTemplate[popupTemplate].mStyle);
    dialog.SetTitle(gPopupTemplate[popupTemplate].mTitle);
    dialog.SetDescription(gPopupTemplate[popupTemplate].mDescription);
    dialog.SetNumOptions(gPopupTemplate[popupTemplate].mNumButtons);
    dialog.SetDefaultSelection(gPopupTemplate[popupTemplate].mDefaultSelection);
    dialog.SetSelectCallBack(selectCallBack);
    dialog.SetUpdateCallBack(updateCallBack);
    dialog.SetIsCancellable(gPopupTemplate[popupTemplate].mIsCancellable);
    for (int i = 0; i < gPopupTemplate[popupTemplate].mNumButtons; ++i)
        dialog.SetOption(i, gPopupTemplate[popupTemplate].mButtons[i]);
    return OpenPopup(&dialog);
}

// 0x837FD808
/**
  \brief Opens a popup of gPopupTemplate with callbacks and the data they get.
  \param popupTemplate   The popup.
  \param userData        Passed to the callbacks.
  \param selectCallBack  Called with the option selected.
  \param updateCallBack  Called every update.
  \return                The popup's id.
*/
int FrontEndManager::OpenPopup(eSk8FEPopup popupTemplate, void *userData, void (*selectCallBack)(int, int, void *), void (*updateCallBack)(int, int, void *))
{
    sPopupInfo dialog;

    dialog.SetStyle(gPopupTemplate[popupTemplate].mStyle);
    dialog.SetTitle(gPopupTemplate[popupTemplate].mTitle);
    dialog.SetDescription(gPopupTemplate[popupTemplate].mDescription);
    dialog.SetNumOptions(gPopupTemplate[popupTemplate].mNumButtons);
    dialog.SetDefaultSelection(gPopupTemplate[popupTemplate].mDefaultSelection);
    dialog.SetSelectCallBack(selectCallBack);
    dialog.SetUpdateCallBack(updateCallBack);
    dialog.SetUserData(userData);
    dialog.SetIsCancellable(gPopupTemplate[popupTemplate].mIsCancellable);
    for (int i = 0; i < gPopupTemplate[popupTemplate].mNumButtons; ++i)
        dialog.SetOption(i, gPopupTemplate[popupTemplate].mButtons[i]);
    return OpenPopup(&dialog);
}

// 0x837FD9A0
/**
  \brief Opens a popup of gPopupTemplate that times out.
  \param popupTemplate    The popup.
  \param userData         Passed to the callback.
  \param timeoutCallBack  Called when the time is up.
  \param timeout          Time in milliseconds.
  \return                 The popup's id.
*/
int FrontEndManager::OpenPopup(eSk8FEPopup popupTemplate, void *userData, void (*timeoutCallBack)(int, int, void *), unsigned int timeout)
{
    sPopupInfo dialog;

    dialog.SetStyle(gPopupTemplate[popupTemplate].mStyle);
    dialog.SetTitle(gPopupTemplate[popupTemplate].mTitle);
    dialog.SetDescription(gPopupTemplate[popupTemplate].mDescription);
    dialog.SetNumOptions(gPopupTemplate[popupTemplate].mNumButtons);
    dialog.SetDefaultSelection(gPopupTemplate[popupTemplate].mDefaultSelection);
    dialog.SetTimeoutCallBack(timeoutCallBack);
    dialog.SetTimeoutMs(timeout);
    dialog.SetUserData(userData);
    dialog.SetIsCancellable(gPopupTemplate[popupTemplate].mIsCancellable);
    for (int i = 0; i < gPopupTemplate[popupTemplate].mNumButtons; ++i)
        dialog.SetOption(i, gPopupTemplate[popupTemplate].mButtons[i]);
    return OpenPopup(&dialog);
}

// 0x837FDB38
/**
  \brief The movie's screen width.
  \return  kAptScreenWidth.
*/
int FrontEndManager::GetScreenWidth()
{
    return (int)kAptScreenWidth;
}

// 0x837FDB60
/**
  \brief The movie's screen height.
  \return  kAptScreenWidth: the binary returns the width here too.
*/
int FrontEndManager::GetScreenHeight()
{
    return (int)kAptScreenWidth;
}

// 0x837FDB88
/**
  \brief The player's first personal best: in single player outside missions (not in the demo, with
         kbEnableFirstsNotification, and FE_101_HELP_DELAY after the last help) shows its help once.
*/
void FrontEndManager::FirstPersonalBestAchieved()
{
    if (kbEnableDownloadableDEMO)
        return;

    if (kbEnableFirstsNotification)
    {
        Sk8::BE::ProfileBackEnd *profileBackEnd;
        Sk8::BE::GameBackEnd *gameBackEnd;
        Sk8::StateManagerBackEnd *be;

        if (!Sk8::BE::MissionBackEndManager::IsMissionInactive())
            return;

        be = &TheStateManagerBackEnd::Get();
        gameBackEnd = (Sk8::BE::GameBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME);
        profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
        if (gameBackEnd->GetGameMode() == Sk8::BE::CommonBackEnd::GM_SinglePlayer && m101HelpTimer > FE_101_HELP_DELAY
            && profileBackEnd->GetFirstPersonalBest())
        {
            profileBackEnd->SetFirstPersonalBest(false);
            sBEStateInfo beInfo;
            beInfo.mSubState = eChallenge101_NewPersonalBest;
            be->PushState(eSk8HUDState_Challenge101, beInfo);
            m101HelpTimer = 0;
        }
    }
}

// 0x837FDC88
/**
  \brief Counts a request for the render background (bState) or the end of one; the background shows (with
         kbEnableBlackBackground) and the HUD hides while any is open.
  \param bState  true to request, false to end a request.
  \return        The number of requests open.
*/
int FrontEndManager::EnableRenderBackground(bool bState)
{
    if (bState)
    {
        xcore::ConsolePrintFunction("FrontEndManager: mbRenderBackgroundRefCount incremented to %d\n", ++mbRenderBackgroundRefCount);
    }
    else
    {
#line 1811
        XCORE_ASSERT(mbRenderBackgroundRefCount>0);
        xcore::ConsolePrintFunction("FrontEndManager: mbRenderBackgroundRefCount decremented to %d\n", --mbRenderBackgroundRefCount);
    }

    if (mbRenderBackgroundRefCount > 0)
    {
        if (kbEnableBlackBackground)
            mbEnableRenderBackground = true;
        mHUDManager.OverrideShow(false);
        xcore::ConsolePrintFunction("FrontEndManager: mbEnableRenderBackground set to true\n");
    }
    else
    {
        mbEnableRenderBackground = false;
        mHUDManager.OverrideShow(true);
        xcore::ConsolePrintFunction("FrontEndManager: mbEnableRenderBackground set to false\n");
    }

    return mbRenderBackgroundRefCount;
}

// 0x837FDDC0
/**
  \brief The player's first trick: in single player outside missions (not in the demo, with
         kbEnableFirstsNotification, and FE_101_HELP_DELAY after the last help) shows its help once.
*/
void FrontEndManager::FirstTrickPerformed()
{
    if (kbEnableDownloadableDEMO)
        return;

    if (kbEnableFirstsNotification)
    {
        Sk8::BE::ProfileBackEnd *profileBackEnd;
        Sk8::BE::GameBackEnd *gameBackEnd;
        Sk8::StateManagerBackEnd *be;

        if (!Sk8::BE::MissionBackEndManager::IsMissionInactive())
            return;

        be = &TheStateManagerBackEnd::Get();
        gameBackEnd = (Sk8::BE::GameBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME);
        profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
        if (gameBackEnd->GetGameMode() == Sk8::BE::CommonBackEnd::GM_SinglePlayer && m101HelpTimer > FE_101_HELP_DELAY
            && profileBackEnd->GetFirstTrickPerformed())
        {
            profileBackEnd->SetFirstTrickPerformed(false);
            sBEStateInfo beInfo;
            beInfo.mSubState = eChallenge101_NewTrick;
            be->PushState(eSk8HUDState_Challenge101, beInfo);
            m101HelpTimer = 0;
        }
    }
}

// 0x837FDEC0
/**
  \brief A trick was performed; nothing to do in this build.
  \param pTrickName     The trick's name.
  \param bSwitchStance  Whether it was done switch.
*/
void FrontEndManager::TrickPerformed(const char *pTrickName, bool bSwitchStance)
{
}

// 0x837FDED0
/**
  \brief Debug: adds a screen to the presentation's front-end screen stack display.
  \param screenName  The screen.
*/
void FrontEndManager::AddScreenToDebugList(const char *screenName)
{
    cMsgAddDebugFEScreenStack msg(screenName);
    const Sk8::Presentation *presentation = Sk8::Presentation::Get();
    if (presentation != NULL)
        presentation->GetBroadcaster().SendMsg(msg);
}

// 0x837FDF50
/**
  \brief Debug: removes a screen from the presentation's front-end screen stack display.
  \param screenName  The screen.
*/
void FrontEndManager::RemoveScreenFromDebugList(const char *screenName)
{
    cMsgRemoveDebugFEScreenStack msg(screenName);
    const Sk8::Presentation *presentation = Sk8::Presentation::Get();
    if (presentation != NULL)
        presentation->GetBroadcaster().SendMsg(msg);
}

// 0x837FDFD0
/**
  \brief Redraws the top subtitle when subtitles are on.
*/
void FrontEndManager::RefreshSubtitle()
{
    const Sk8::BE::ProfileBackEnd *profileBackEnd = (const Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    if (profileBackEnd->GetSubtitles())
    {
        AptIntegration *aptInt = &TheAptIntegration::Get();
        aptInt->CallFunction(eASCall_RefreshTopSubtitle, true, NULL, NULL, 0);
    }
}

// 0x837FE038
/**
  \brief The subtitle shown.
  \return  Its text.
*/
const char *FrontEndManager::GetSubtitleText()
{
    return mGenericSubtitles.GetSubtitleText();
}

// 0x837FE068
/**
  \brief A query or command of the Juice tool: most queries are answered by SkateJuiceMessaging (message id
         given back); the rest set cash, the language or the Juice front end's model and material.
  \param msg  The message type, id and value.
*/
void FrontEndManager::ReceiveJuiceToFEMsg(const cMsgJuiceToFE &msg)
{
    switch (msg.GetMsgType())
    {
    case Juice::JuiceMessaging::kGET_SCREEN_NAME:
        TheSkateJuiceMessaging::Get().GetScreenName(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kIS_IN_BACKEND:
        TheSkateJuiceMessaging::Get().IsInBackend(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_CURSOR_POSITION:
        TheSkateJuiceMessaging::Get().GetCursorPostion(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_MENU_NAME:
        TheSkateJuiceMessaging::Get().GetSelectedMenuName(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_SFX_VOLUME:
        TheSkateJuiceMessaging::Get().GetSFXVolume(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_DIALOGUE_VOLUME:
        TheSkateJuiceMessaging::Get().GetDialougeVolume(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_MUSIC_VOLUME:
        TheSkateJuiceMessaging::Get().GetMusicVolume(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_SCREEN_BRIGHTNESS:
        TheSkateJuiceMessaging::Get().GetScreenBrightness(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_HUD:
        TheSkateJuiceMessaging::Get().GetHudOption(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_SUBTITLES:
        TheSkateJuiceMessaging::Get().GetSubtitleOption(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_MINI_MAP:
        TheSkateJuiceMessaging::Get().GetMiniMapOption(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_AUTO_SAVE:
        TheSkateJuiceMessaging::Get().GetAutoSaveOption(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_UNITS:
        TheSkateJuiceMessaging::Get().GetUnitsOption(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_SILENTSIGNIN:
        TheSkateJuiceMessaging::Get().GetSilentSignIn(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_SKATER_NAME:
        TheSkateJuiceMessaging::Get().GetSkaterName(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kIS_FREE_SKATING:
        TheSkateJuiceMessaging::Get().IsFreeSkating(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kIS_POPUP_DISPLAYING:
        TheSkateJuiceMessaging::Get().IsPopUpDisplaying(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kSET_PROFILE_CASH:
    {
        Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
        profileBackEnd->AddToCash(msg.GetIntValue());
        break;
    }
    case Juice::JuiceMessaging::kENABLE_HUD_POPUP:
        TheSkateJuiceMessaging::Get().EnableHUDPopUp(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kDISABLE_HUD_POPUP:
        TheSkateJuiceMessaging::Get().DisableHUDPopUp(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kSET_LANGUAGE_ID:
    {
        int languageID = msg.GetIntValue();
        LanguageManager::eLanguages language = (LanguageManager::eLanguages)languageID;
        LanguageManager::SetLanguage(language);
        break;
    }
    case Juice::JuiceMessaging::kGET_LANGUAGE_ID:
        TheSkateJuiceMessaging::Get().GetLanguage(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_DISTRICT_NAME:
        TheSkateJuiceMessaging::Get().GetDistrictName(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kIS_MESSENGER_OPEN:
        TheSkateJuiceMessaging::Get().IsMessengerOpen(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kIS_USER_ONLINE:
        TheSkateJuiceMessaging::Get().IsUserOnline(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_AUDIO_MODE:
        TheSkateJuiceMessaging::Get().GetAudioMode(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_NUM_MESSAGES:
        TheSkateJuiceMessaging::Get().GetNumMessages(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_RUMBLE:
        TheSkateJuiceMessaging::Get().GetRumble(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_ONLINE_GAMETYPE:
        TheSkateJuiceMessaging::Get().GetOnlineGameType(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_NUM_SLOTPART:
        TheSkateJuiceMessaging::Get().GetNumCaCPartsForSlot(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kSET_ASSET_TO_LOAD:
        TheSkateJuiceMessaging::Get().LoadCaCAsset(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kGET_ASSET_INFO:
        TheSkateJuiceMessaging::Get().GetCaCAssetInfo(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_MORPH_ZONE:
        TheSkateJuiceMessaging::Get().GetCaCMorphZoneValue(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kSET_MODEL_ID:
        TheJuiceSkateFEManager::Get().SetModelID(msg.GetStringValue().GetString());
        break;
    case Juice::JuiceMessaging::kSET_MATERIAL_ID:
        TheJuiceSkateFEManager::Get().SetMaterialID(msg.GetStringValue().GetString());
        break;
    case Juice::JuiceMessaging::kGET_SLOT_PARTID:
    {
        // The slot and the part index come in the x and y of the matrix value's x axis.
        int partSlot = (int)(float)msg.GetMatrix44AffineValue().GetX().GetX();
        int partIndex = (int)(float)msg.GetMatrix44AffineValue().GetX().GetY();
        TheSkateJuiceMessaging::Get().GetCaCAssetID(msg.GetMsgId(), partSlot, partIndex);
        break;
    }
    case Juice::JuiceMessaging::kGET_SLOT_FROM_PARTID:
        TheSkateJuiceMessaging::Get().GetSlotFromAssetID(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_SELECTED_PARTID:
        TheSkateJuiceMessaging::Get().GetSelectedPartID(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_SELECTED_CACMENU:
        TheSkateJuiceMessaging::Get().GetSelectedCACMenu(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_SELECTED_CACSUBMENU:
        TheSkateJuiceMessaging::Get().GetSelectedCACSubMenu(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kSET_UNLOCK_ALL:
        TheSkateJuiceMessaging::Get().EnableUnlockAll(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_SELECTED_BRAND:
        TheSkateJuiceMessaging::Get().GetSelectedBrand(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kOPEN_POPUP:
        TheSkateJuiceMessaging::Get().OpenPopup(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kGET_FS_SKATERNAME:
        TheSkateJuiceMessaging::Get().SetFreeSkateSkaterName(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_FS_LOCATIONNAME:
        TheSkateJuiceMessaging::Get().SetFreeSkateLocationName(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_FS_PEDSETTING:
        TheSkateJuiceMessaging::Get().SetFreeSkatePedestrianSetting(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_FS_TRAFFICSETTING:
        TheSkateJuiceMessaging::Get().SetFreeSkateTrafficSetting(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_FS_SECURITYSETTING:
        TheSkateJuiceMessaging::Get().SetFreeSkateSecuritySetting(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_FS_UNLOCKSECURITYSETTING:
        TheSkateJuiceMessaging::Get().UnlockFreeSkateSecuritySetting(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_PP_NUMSKATER:
        TheSkateJuiceMessaging::Get().SetPartyPlayPlayerCount(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_PP_SKATERNAME:
        TheSkateJuiceMessaging::Get().SetPartyPlaySkaterName(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_PP_GAMENAME:
        TheSkateJuiceMessaging::Get().SetPartyPlayGameName(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_PP_LOCATIONNAME:
        TheSkateJuiceMessaging::Get().SetPartyPlayLocationName(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kENABLE_CACASSETINFO:
        TheSkateJuiceMessaging::Get().EnableCaCAssetInfo(msg.GetMsgId());
        break;
    }
}

} // namespace FE
} // namespace Sk8

/// Number of gTransitionLUT entries. Defined after OpenScreen: the binary reads it from memory there.
const int gNumTransitionLUTs = 29;
