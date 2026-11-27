// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SkateCmdTranslatorMan: creates the game's Apt command translators and registers each one as an Apt
/// extension object.

#include "sk8cmdtranslatorman.h"

#include "fe/fecmdtrans/audiocmdtranslator.h"
#include "fe/fecmdtrans/extrascmdtranslator.h"
#include "fe/fecmdtrans/freeskateoptioncmdtranslator.h"
#include "fe/fecmdtrans/languagecmdtranslator.h"
#include "fe/fecmdtrans/musicplayercmdtranslator.h"
#include "fe/fecmdtrans/partyplaycmdtranslator.h"
#include "fe/globalcmdtrans/debugcmdtranslator.h"
#include "fe/globalcmdtrans/flowcmdtranslator.h"
#include "fe/globalcmdtrans/gamecmdtranslator.h"
#include "fe/globalcmdtrans/inputcmdtranslator.h"
#include "fe/globalcmdtrans/loadcmdtranslator.h"
#include "fe/globalcmdtrans/mediascrollercmdtranslator.h"
#include "fe/globalcmdtrans/memorycardcmdtranslator.h"
#include "fe/globalcmdtrans/messengercmdtranslator.h"
#include "fe/globalcmdtrans/missioncmdtranslator.h"
#include "fe/globalcmdtrans/onlineleaderboardcmdtranslator.h"
#include "fe/globalcmdtrans/onlineprofilecmdtranslator.h"
#include "fe/globalcmdtrans/playercmdtranslator.h"
#include "fe/globalcmdtrans/playhistorycmdtranslator.h"
#include "fe/globalcmdtrans/popupcmdtranslator.h"
#include "fe/globalcmdtrans/profilecmdtranslator.h"
#include "fe/globalcmdtrans/progressioncmdtranslator.h"
#include "fe/globalcmdtrans/rendercmdtranslator.h"
#include "fe/globalcmdtrans/sidekickvideocmdtranslator.h"
#include "fe/globalcmdtrans/statisticcmdtranslator.h"
#include "fe/globalcmdtrans/toscmdtranslator.h"
#include "fe/globalcmdtrans/trickdisplaycmdtranslator.h"
#include "fe/globalcmdtrans/utilcmdtranslator.h"
#include "fe/globalcmdtrans/virtualkeyboardcmdtranslator.h"
#include "fe/hud/eventlogcmdtranslator.h"
#include "fe/hud/hudcmdtranslator.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/components/hudcomponentscmdtrans.h"
#include "fe/missioncmdtrans/besttrickmissioncmdtranslator.h"
#include "fe/missioncmdtrans/deathracemissioncmdtranslator.h"
#include "fe/missioncmdtrans/demomissioncmdtranslator.h"
#include "fe/missioncmdtrans/filmmissioncmdtranslator.h"
#include "fe/missioncmdtrans/followmemissioncmdtranslator.h"
#include "fe/missioncmdtrans/jammissioncmdtranslator.h"
#include "fe/missioncmdtrans/ownthespotmissioncmdtranslator.h"
#include "fe/missioncmdtrans/photomissioncmdtranslator.h"
#include "fe/missioncmdtrans/signuppostercmdtranslator.h"
#include "fe/missioncmdtrans/skatemissioncmdtranslator.h"
#include "fe/missioncmdtrans/tutorialmissioncmdtranslator.h"
#include "fe/missioncmdtrans/xgamescmdtranslator.h"
#include "fe/overlaycmdtrans/adidaspromotioncmdtranslator.h"
#include "fe/overlaycmdtrans/backpackcmdtranslator.h"
#include "fe/overlaycmdtrans/caccmdtranslator.h"
#include "fe/overlaycmdtrans/creditscmdtranslator.h"
#include "fe/overlaycmdtrans/leaderboardcmdtranslator.h"
#include "fe/overlaycmdtrans/logbookcmdtranslator.h"
#include "fe/overlaycmdtrans/mainmenuoptionscmdtranslator.h"
#include "fe/overlaycmdtrans/mapcmdtranslator.h"
#include "fe/overlaycmdtrans/niscmdtranslator.h"
#include "fe/overlaycmdtrans/pausemenucmdtranslator.h"
#include "fe/overlaycmdtrans/replaymenucmdtranslator.h"
#include "fe/overlaycmdtrans/sessionmarkercmdtranslator.h"
#include "fe/overlaycmdtrans/sidekickcmdtranslator.h"
#include "fe/overlaycmdtrans/skateshopcmdtranslator.h"
#include "fe/overlaycmdtrans/spotbiblecmdtranslator.h"
#include "fe/overlaycmdtrans/transitmapcmdtranslator.h"
#include "fe/overlaycmdtrans/tricktutorialcmdtranslator.h"
#include "fe/overlaycmdtrans/unlockcmdtranslator.h"
#include "apt.h"

namespace Sk8 {
namespace FE {

// 0x837BE280
/**
  \brief Creates every command translator of the front end and registers it with Apt.
*/












SkateCmdTranslatorMan::SkateCmdTranslatorMan()
{



    FlowCmdTranslator *pFlowHandler = new FlowCmdTranslator;
    AptRegisterExtension(pFlowHandler);

    InputCmdTranslator *pInputHandler = new InputCmdTranslator;
    AptRegisterExtension(pInputHandler);

    GameCmdTranslator *pGameCmdHandler = new GameCmdTranslator;
    AptRegisterExtension(pGameCmdHandler);

    LoadCmdTranslator *pLoadCmdHandler = new LoadCmdTranslator;
    AptRegisterExtension(pLoadCmdHandler);

    PlayerCmdTranslator *pPlayerCmdHandler = new PlayerCmdTranslator;
    AptRegisterExtension(pPlayerCmdHandler);

    OnlineProfileCmdTranslator *pOnlineProfileCmdHandler = new OnlineProfileCmdTranslator;
    AptRegisterExtension(pOnlineProfileCmdHandler);

    MediaScrollerCmdTranslator *pMediaScrollerCmdHandler = new MediaScrollerCmdTranslator;
    AptRegisterExtension(pMediaScrollerCmdHandler);

    UtilCmdTranslator *pUtilCmdHandler = new UtilCmdTranslator;
    AptRegisterExtension(pUtilCmdHandler);

    PopupCmdTranslator *pPopupHandler = new PopupCmdTranslator;
    AptRegisterExtension(pPopupHandler);

    VirtualKeyboardCmdTranslator *pVBCmdTranslator = new VirtualKeyboardCmdTranslator;
    AptRegisterExtension(pVBCmdTranslator);

    MemoryCardCmdTranslator *pMemCardHandler = new MemoryCardCmdTranslator;
    AptRegisterExtension(pMemCardHandler);

    MissionCmdTranslator *pMissionHandler = new MissionCmdTranslator;
    AptRegisterExtension(pMissionHandler);

    AudioCmdTranslator *pAudioCmdTranslator = new AudioCmdTranslator;
    AptRegisterExtension(pAudioCmdTranslator);

    LanguageCmdTranslator *pLangHandler = new LanguageCmdTranslator;
    AptRegisterExtension(pLangHandler);

    PartyPlayCmdTranslator *pPartyPlayHandler = new PartyPlayCmdTranslator;
    AptRegisterExtension(pPartyPlayHandler);

    ExtrasCmdTranslator *pExtraHandler = new ExtrasCmdTranslator;
    AptRegisterExtension(pExtraHandler);

    PauseMenuCmdTranslator *pPauseMenuCmdTranslator = new PauseMenuCmdTranslator;
    AptRegisterExtension(pPauseMenuCmdTranslator);

    BackpackCmdTranslator *pBackpackCmdTranslator = new BackpackCmdTranslator;
    AptRegisterExtension(pBackpackCmdTranslator);

    ReplayMenuCmdTranslator *pReplayMenuCmdTranslator = new ReplayMenuCmdTranslator;
    AptRegisterExtension(pReplayMenuCmdTranslator);

    SidekickCmdTranslator *pSidekickCmdTranslator = new SidekickCmdTranslator;
    AptRegisterExtension(pSidekickCmdTranslator);

    MusicPlayerCmdTranslator *pMusicPlayerCmdTranslator = new MusicPlayerCmdTranslator;
    AptRegisterExtension(pMusicPlayerCmdTranslator);

    HUDCmdTranslator *pHUDHandler = new HUDCmdTranslator;
    AptRegisterExtension(pHUDHandler);

    RenderCmdTranslator *pRenderCmdTranslator = new RenderCmdTranslator;
    AptRegisterExtension(pRenderCmdTranslator);

    ProfileCmdTranslator *pProfileCmdTranslator = new ProfileCmdTranslator;
    AptRegisterExtension(pProfileCmdTranslator);

    MapCmdTranslator *pMapCmdTranslator = new MapCmdTranslator;
    AptRegisterExtension(pMapCmdTranslator);

    SpotBibleCmdTranslator *pSpotBibleCmdTranslator = new SpotBibleCmdTranslator;
    AptRegisterExtension(pSpotBibleCmdTranslator);

    LogBookCmdTranslator *pLogBookCmdTranslator = new LogBookCmdTranslator;
    AptRegisterExtension(pLogBookCmdTranslator);

    MessengerCmdTranslator *pMessengerHandler = new MessengerCmdTranslator;
    AptRegisterExtension(pMessengerHandler);

    EventLogCmdTranslator *pEvetnLogCmdTranslator = new EventLogCmdTranslator;
    AptRegisterExtension(pEvetnLogCmdTranslator);

    SkateShopCmdTranslator *pSkateShopHandler = new SkateShopCmdTranslator;
    AptRegisterExtension(pSkateShopHandler);

    SessionMarkerCmdTranslator *pSessionMarkerCmdTranlator = new SessionMarkerCmdTranslator;
    AptRegisterExtension(pSessionMarkerCmdTranlator);

    AdidasPromotionCmdTranslator *pAdidasPromotionCmsTranslator = new AdidasPromotionCmdTranslator;
    AptRegisterExtension(pAdidasPromotionCmsTranslator);

    TransitMapCmdTranslator *pTransitMapCmdTranslator = new TransitMapCmdTranslator;
    AptRegisterExtension(pTransitMapCmdTranslator);

    TOSCmdTranslator *pTosCmdTranslator = new TOSCmdTranslator;
    AptRegisterExtension(pTosCmdTranslator);

    DebugCmdTranslator *pDebugHandler = new DebugCmdTranslator;
    AptRegisterExtension(pDebugHandler);


    FilmMissionCmdTranslator *pFilmMissionHandler = new FilmMissionCmdTranslator;
    AptRegisterExtension(pFilmMissionHandler);

    PhotoMissionCmdTranslator *pPhotoMissionHandler = new PhotoMissionCmdTranslator;
    AptRegisterExtension(pPhotoMissionHandler);

    OwnTheSpotMissionCmdTranslator *pOwnTheSpotMissionHandler = new OwnTheSpotMissionCmdTranslator;
    AptRegisterExtension(pOwnTheSpotMissionHandler);

    DeathRaceMissionCmdTranslator *pDeathRaceMissionHandler = new DeathRaceMissionCmdTranslator;
    AptRegisterExtension(pDeathRaceMissionHandler);

    BestTrickMissionCmdTranslator *pBestTrickMissionHandler = new BestTrickMissionCmdTranslator;
    AptRegisterExtension(pBestTrickMissionHandler);

    JamMissionCmdTranslator *pJamMissionHandler = new JamMissionCmdTranslator;
    AptRegisterExtension(pJamMissionHandler);

    DemoMissionCmdTranslator *pDemoMissionHandler = new DemoMissionCmdTranslator;
    AptRegisterExtension(pDemoMissionHandler);


    SkateMissionCmdTranslator *pSkateMissionHandler = new SkateMissionCmdTranslator;
    AptRegisterExtension(pSkateMissionHandler);


    TrickTutorialCmdTranslator *pTrickTutorialCmdTranlator = new TrickTutorialCmdTranslator;
    AptRegisterExtension(pTrickTutorialCmdTranlator);

    CreditsCmdTranslator *pCreditsCmdTranlator = new CreditsCmdTranslator;
    AptRegisterExtension(pCreditsCmdTranlator);

    LeaderBoardCmdTranslator *pLeaderBoardCmdTranlator = new LeaderBoardCmdTranslator;
    AptRegisterExtension(pLeaderBoardCmdTranlator);

    SignUpPosterCmdTranslator *pSignUpPosterCmdTranslator = new SignUpPosterCmdTranslator;
    AptRegisterExtension(pSignUpPosterCmdTranslator);

    XGamesCmdTranslator *pXGamesCmdTranslator = new XGamesCmdTranslator;
    AptRegisterExtension(pXGamesCmdTranslator);

    UnlockCmdTranslator *pUnlockCmdTranslator = new UnlockCmdTranslator;
    AptRegisterExtension(pUnlockCmdTranslator);

    OnlineLeaderboardCmdTranslator *pOnlineLeaderboardCmdTranslator = new OnlineLeaderboardCmdTranslator;
    AptRegisterExtension(pOnlineLeaderboardCmdTranslator);

    PlayHistoryCmdTranslator *pPlayHistoryCmdTranslator = new PlayHistoryCmdTranslator;
    AptRegisterExtension(pPlayHistoryCmdTranslator);

    CaCCmdTranslator *pCaCCmdTranlator = new CaCCmdTranslator;
    AptRegisterExtension(pCaCCmdTranlator);

    FollowMeMissionCmdTranslator *pFollowMeMissionHandler = new FollowMeMissionCmdTranslator;
    AptRegisterExtension(pFollowMeMissionHandler);

    TutorialMissionCmdTranslator *pTutorialMissionHandler = new TutorialMissionCmdTranslator;
    AptRegisterExtension(pTutorialMissionHandler);

    StatisticCmdTranslator *pStatisticCmdTranslator = new StatisticCmdTranslator;
    AptRegisterExtension(pStatisticCmdTranslator);

    SidekickVideoCmdTranslator *pSidekickVideoCmdTranslator = new SidekickVideoCmdTranslator;
    AptRegisterExtension(pSidekickVideoCmdTranslator);

    ProgressionCmdTranslator *pProgressionCmdTranslator = new ProgressionCmdTranslator;
    AptRegisterExtension(pProgressionCmdTranslator);

    TrickDisplayCmdTranslator *pTrickDisplayCmdTranslator = new TrickDisplayCmdTranslator;
    AptRegisterExtension(pTrickDisplayCmdTranslator);

    FreeSkateOptionCmdTranslator *pFreeSkateOptionCmdTranslator = new FreeSkateOptionCmdTranslator;
    AptRegisterExtension(pFreeSkateOptionCmdTranslator);

    NISCmdTranslator *pNISCmdTranslator = new NISCmdTranslator;
    AptRegisterExtension(pNISCmdTranslator);

    MainMenuOptionsCmdTranslator *pMainMenuOptionsCmdTranslator = new MainMenuOptionsCmdTranslator;
    AptRegisterExtension(pMainMenuOptionsCmdTranslator);

    // 10/10 only (HUD2, absent from sk8_na_zd 10/11): Sk8::HUD::HUDComponentsCmdTranslator *pHUDComponentsCmdTranslator = new Sk8::HUD::HUDComponentsCmdTranslator;
    // 10/10 only (HUD2, absent from sk8_na_zd 10/11): AptRegisterExtension(pHUDComponentsCmdTranslator);
}

} // namespace FE
} // namespace Sk8
