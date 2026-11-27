// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::AudioCmdTranslator: the "Audio" Apt command translator (front-end and HUD sounds, music, subtitles).

#ifndef FE_FECMDTRANS_AUDIOCMDTRANSLATOR_H
#define FE_FECMDTRANS_AUDIOCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash front end calls to play UI and HUD sounds and control audio.
class AudioCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_PlaySound;
    static AptNativeFunction *psMethod_PlayUpSound;
    static AptNativeFunction *psMethod_PlayDownSound;
    static AptNativeFunction *psMethod_PlayLeftSound;
    static AptNativeFunction *psMethod_PlayRightSound;
    static AptNativeFunction *psMethod_PlayStartSound;
    static AptNativeFunction *psMethod_PlaySelectSound;
    static AptNativeFunction *psMethod_PlayAcceptSound;
    static AptNativeFunction *psMethod_PlayBackSound;
    static AptNativeFunction *psMethod_PlayOptionSound;
    static AptNativeFunction *psMethod_PlayMiscSound;
    static AptNativeFunction *psMethod_PlayR1Sound;
    static AptNativeFunction *psMethod_PlayR2Sound;
    static AptNativeFunction *psMethod_PlayR3Sound;
    static AptNativeFunction *psMethod_PlayL1Sound;
    static AptNativeFunction *psMethod_PlayL2Sound;
    static AptNativeFunction *psMethod_PlayL3Sound;
    static AptNativeFunction *psMethod_PlayIntroTransitionSound;
    static AptNativeFunction *psMethod_PlayOutroTransitionSound;
    static AptNativeFunction *psMethod_PlayHUDTimerExpiredSound;
    static AptNativeFunction *psMethod_PlayHUDTimerBlinkSound;
    static AptNativeFunction *psMethod_PlayHUDNewBestSound;
    static AptNativeFunction *psMethod_PlayHUDChallengeLeaveAreaSound;
    static AptNativeFunction *psMethod_PlayHUDChallengeOverlayActibatedSound;
    static AptNativeFunction *psMethod_PlayHUDChallengeOverlayInSound;
    static AptNativeFunction *psMethod_PlayHUDChallengeOverlayOutSound;
    static AptNativeFunction *psMethod_PlayHUDChallengeCompletedSound;
    static AptNativeFunction *psMethod_PlayHUDChallengeFailedSound;
    static AptNativeFunction *psMethod_PlayHUDChallengeOverlayActivatedSound;
    static AptNativeFunction *psMethod_PlayHUDChallengeOverlayDeactivatedSound;
    static AptNativeFunction *psMethod_PlayHUDActionOverlayInSound;
    static AptNativeFunction *psMethod_PlayHUDActionOverlayOutSound;
    static AptNativeFunction *psMethod_PlayHUDCashSound;
    static AptNativeFunction *psMethod_PlayHUDPhotoShutterSound;
    static AptNativeFunction *psMethod_PlayHUDVideoCamOverlayInSound;
    static AptNativeFunction *psMethod_PlayHUDVideoCamOverlayOutSound;
    static AptNativeFunction *psMethod_PlayHUDScreenShotViewOverlayInSound;
    static AptNativeFunction *psMethod_PlayHUDScreenShotViewOverlayOutSound;
    static AptNativeFunction *psMethod_PlayHUDFilmTimerExpireSound;
    static AptNativeFunction *psMethod_PlayHUDOwnSpotAnimSound;
    static AptNativeFunction *psMethod_PlayHUDFranchiseSponsorSound;
    static AptNativeFunction *psMethod_PlayHUDFranchisePhotoInfoSound;
    static AptNativeFunction *psMethod_PlayHUDShowNextPhotoSound;
    static AptNativeFunction *psMethod_PlayHUDShowPreviousPhotoSound;
    static AptNativeFunction *psMethod_PlayBackpackIntroSound;
    static AptNativeFunction *psMethod_PlayBackpackOutroSound;
    static AptNativeFunction *psMethod_PlayBackpackUpDownSound;
    static AptNativeFunction *psMethod_PlayBackpackLeftRightSound;
    static AptNativeFunction *psMethod_PlayBackpackSelectedSound;
    static AptNativeFunction *psMethod_PlayLogBookSelectedSound;
    static AptNativeFunction *psMethod_PlaySpotBibleSelectedSound;
    static AptNativeFunction *psMethod_PlayMapSelectedSound;
    static AptNativeFunction *psMethod_PlayClothingSelectedSound;
    static AptNativeFunction *psMethod_PlayAccessoriesSelectedSound;
    static AptNativeFunction *psMethod_PlayBoardSelectedSound;
    static AptNativeFunction *psMethod_PlayOnlineSelectedSound;
    static AptNativeFunction *psMethod_PlayMediaSelectedSound;
    static AptNativeFunction *psMethod_PlayMusicSelectedSound;
    static AptNativeFunction *psMethod_PlayCallsSelectedSound;
    static AptNativeFunction *psMethod_PlayTrickTutorialSelectedSound;
    static AptNativeFunction *psMethod_PlayGenericSliderLeftSound;
    static AptNativeFunction *psMethod_PlayGenericSliderRightSound;
    static AptNativeFunction *psMethod_PlayMusicSliderLeftSound;
    static AptNativeFunction *psMethod_PlayMusicSliderRightSound;
    static AptNativeFunction *psMethod_PlaySoundFXSliderLeftSound;
    static AptNativeFunction *psMethod_PlaySoundFXSliderRightSound;
    static AptNativeFunction *psMethod_PlayDialogSliderLeftSound;
    static AptNativeFunction *psMethod_PlayDialogSliderRightSound;
    static AptNativeFunction *psMethod_PlayOptionsOnSound;
    static AptNativeFunction *psMethod_PlayOptionsOffSound;
    static AptNativeFunction *psMethod_PlayTainStationUpDownSound;
    static AptNativeFunction *psMethod_PlayTainStationLeftRightSound;
    static AptNativeFunction *psMethod_PlayTainStationSelectSound;
    static AptNativeFunction *psMethod_PlayTainStationSelectDisabledSound;
    static AptNativeFunction *psMethod_PlayTainStationIntroSound;
    static AptNativeFunction *psMethod_PlayTainStationOutroSound;
    static AptNativeFunction *psMethod_PlayLogBookUpDownSound;
    static AptNativeFunction *psMethod_PlayLogBookLeftRightSound;
    static AptNativeFunction *psMethod_PlayLogBookFlipPageSound;
    static AptNativeFunction *psMethod_PlayLogBookItemSelectSound;
    static AptNativeFunction *psMethod_PlayLogBookErrorSound;
    static AptNativeFunction *psMethod_PlayLogBookBackSound;
    static AptNativeFunction *psMethod_PlayLogBookIntroSound;
    static AptNativeFunction *psMethod_PlayTrickTutorialLeftRightSound;
    static AptNativeFunction *psMethod_PlayTrickTutorialUpDownSound;
    static AptNativeFunction *psMethod_PlayTrickTutorialNextSound;
    static AptNativeFunction *psMethod_PlayTrickTutorialPreviousSound;
    static AptNativeFunction *psMethod_PlayTrickTutorialInvalidInputSound;
    static AptNativeFunction *psMethod_PlayCACDetailsLeft;
    static AptNativeFunction *psMethod_PlayCACDetailsRight;
    static AptNativeFunction *psMethod_PlayCACDetailsUp;
    static AptNativeFunction *psMethod_PlayCACDetailsDown;
    static AptNativeFunction *psMethod_PlayCACDetailsError;
    static AptNativeFunction *psMethod_PlayCACDetailsIntro;
    static AptNativeFunction *psMethod_PlayCACDetailsOutro;
    static AptNativeFunction *psMethod_PlayCACDetailsAccept;
    static AptNativeFunction *psMethod_PlayCACDetailsCancel;
    static AptNativeFunction *psMethod_PlayReplayControlsHide;
    static AptNativeFunction *psMethod_PlayReplayControlsShow;
    static AptNativeFunction *psMethod_PlayReplayMarkerIn;
    static AptNativeFunction *psMethod_PlayReplayMarkerOut;
    static AptNativeFunction *psMethod_PlayReplayPlay;
    static AptNativeFunction *psMethod_PlayReplayPause;
    static AptNativeFunction *psMethod_PlayReplayCameraChange;
    static AptNativeFunction *psMethod_PlayReplayExtrasOptionOpen;
    static AptNativeFunction *psMethod_PlayReplayExtrasOptionClose;
    static AptNativeFunction *psMethod_PlayReplayJumpToStartEnd;
    static AptNativeFunction *psMethod_PlayReplayRenderToWebNext;
    static AptNativeFunction *psMethod_PlayReplayRenderToWebPrevious;
    static AptNativeFunction *psMethod_PlayReplayTutorialNext;
    static AptNativeFunction *psMethod_PlayReplayTutorialPrevious;
    static AptNativeFunction *psMethod_PlayOptionsMenuIntro;
    static AptNativeFunction *psMethod_PlayOptionsMenuOutro;
    static AptNativeFunction *psMethod_PlayOptionsMenuBack;
    static AptNativeFunction *psMethod_PlaySidekickUp;
    static AptNativeFunction *psMethod_PlaySidekickDown;
    static AptNativeFunction *psMethod_PlaySidekickAccept;
    static AptNativeFunction *psMethod_PlaySidekickBack;
    static AptNativeFunction *psMethod_PlaySidekickMediaScrollUp;
    static AptNativeFunction *psMethod_PlaySidekickMediaScrollDown;
    static AptNativeFunction *psMethod_PlaySidekickMediaScrollLeft;
    static AptNativeFunction *psMethod_PlaySidekickMediaScrollRight;
    static AptNativeFunction *psMethod_PlaySidekickMediaScrollAccept;
    static AptNativeFunction *psMethod_PlaySidekickMessengerUp;
    static AptNativeFunction *psMethod_PlaySidekickMessengerDown;
    static AptNativeFunction *psMethod_PlaySidekickMessengerAccept;
    static AptNativeFunction *psMethod_PlaySidekickMessengerOpen;
    static AptNativeFunction *psMethod_PlaySidekickMessengerClose;
    static AptNativeFunction *psMethod_PlaySidekickTriggers;
    static AptNativeFunction *psMethod_PlaySidekickProfileStats;
    static AptNativeFunction *psMethod_PlaySidekickHomepageUp;
    static AptNativeFunction *psMethod_PlaySidekickHomepageDown;
    static AptNativeFunction *psMethod_PlaySidekickFlipOpen;
    static AptNativeFunction *psMethod_PlaySidekickFlipClosed;
    static AptNativeFunction *psMethod_PlayMapUpSound;
    static AptNativeFunction *psMethod_PlayMapDownSound;
    static AptNativeFunction *psMethod_PlayMapRightSound;
    static AptNativeFunction *psMethod_PlayMapLeftSound;
    static AptNativeFunction *psMethod_PlayMapZoomInSound;
    static AptNativeFunction *psMethod_PlayMapZoomOutSound;
    static AptNativeFunction *psMethod_PlayMapMoveArrowSound;
    static AptNativeFunction *psMethod_PlayMapErrorSound;
    static AptNativeFunction *psMethod_PlayMapSelectSound;
    static AptNativeFunction *psMethod_PlayMapFlipCareerSound;
    static AptNativeFunction *psMethod_PlayMapBackSound;
    static AptNativeFunction *psMethod_PlayMapSetWayPointSound;
    static AptNativeFunction *psMethod_PlayMapPopupOpenSound;
    static AptNativeFunction *psMethod_PlayMapPopupCloseSound;
    static AptNativeFunction *psMethod_PlayMapIntroSound;
    static AptNativeFunction *psMethod_PlayIconHighlightSound;
    static AptNativeFunction *psMethod_PlayPartyPlayStart;
    static AptNativeFunction *psMethod_PlayPartyPlayBack;
    static AptNativeFunction *psMethod_PlayPartyPlayAdvance;
    static AptNativeFunction *psMethod_PlayPartyPlayNext;
    static AptNativeFunction *psMethod_PlayPartyPlayPrevious;
    static AptNativeFunction *psMethod_PlayShopClerkToLounge;
    static AptNativeFunction *psMethod_PlayShopClerkToShopping;
    static AptNativeFunction *psMethod_PlayShopClerkToGame;
    static AptNativeFunction *psMethod_PlayShopLoungeToClerk;
    static AptNativeFunction *psMethod_PlayShopLoungeToShopping;
    static AptNativeFunction *psMethod_PlayShopLoungeToCoffeeTable;
    static AptNativeFunction *psMethod_PlayShopLoungeToGame;
    static AptNativeFunction *psMethod_PlayShopShoppingToClerk;
    static AptNativeFunction *psMethod_PlayShopShoppingToLounge;
    static AptNativeFunction *psMethod_PlayShopShoppingToCAC;
    static AptNativeFunction *psMethod_PlayShopShoppingToGame;
    static AptNativeFunction *psMethod_PlayShopCoffeeTableToLounge;
    static AptNativeFunction *psMethod_PlayShopCoffeeTableToSponsor;
    static AptNativeFunction *psMethod_PlayShopCoffeeTableToCoverage;
    static AptNativeFunction *psMethod_PlayShopSponsorToCoffeeTable;
    static AptNativeFunction *psMethod_PlayShopCoverageToCoffeeTable;
    static AptNativeFunction *psMethod_PlayShopGameToClerk;
    static AptNativeFunction *psMethod_PlayPersonalBest;
    static AptNativeFunction *psMethod_PlayTrickUnlocked;
    static AptNativeFunction *psMethod_PlayMilestone;
    static AptNativeFunction *psMethod_PlayActionOverlay;
    static AptNativeFunction *psMethod_PlayActivateActionOverlay;
    static AptNativeFunction *psMethod_PlayTmobIncomingCall;
    static AptNativeFunction *psMethod_PlayTmobIncomingring;
    static AptNativeFunction *psMethod_PlayMiniMapTrans;
    static AptNativeFunction *psMethod_PlayChallengeComplete;
    static AptNativeFunction *psMethod_PlayChallengeFailed;
    static AptNativeFunction *psMethod_PlayChallengeKilled;
    static AptNativeFunction *psMethod_PlayGenCentralMsge;
    static AptNativeFunction *psMethod_PlayLeavingChallenge;
    static AptNativeFunction *psMethod_PlayLeftBumperPopup;
    static AptNativeFunction *psMethod_PlayLeftBumperSelect;
    static AptNativeFunction *psMethod_PlayLeftBumperSet;
    static AptNativeFunction *psMethod_PlayLeftBumperGo;
    static AptNativeFunction *psMethod_PlayEnableMM;
    static AptNativeFunction *psMethod_PlayDisableMM;
    static AptNativeFunction *psMethod_PlayUnlockOverlayIn;
    static AptNativeFunction *psMethod_PlayUnlockOverlayOut;
    static AptNativeFunction *psMethod_PlayMedicalBillIn;
    static AptNativeFunction *psMethod_PlayMedicalBillOut;
    static AptNativeFunction *psMethod_PlayMedicalBillScroll;
    static AptNativeFunction *psMethod_PlayMedicalBillSelect;
    static AptNativeFunction *psMethod_PlayMedicalBillError;
    static AptNativeFunction *psMethod_PlayMedicalBillback;
    static AptNativeFunction *psMethod_Play101OverlayIn;
    static AptNativeFunction *psMethod_Play101OverlayOut;
    static AptNativeFunction *psMethod_Play101OverlayScroll;
    static AptNativeFunction *psMethod_Play101OverlaySelect;
    static AptNativeFunction *psMethod_Play101OverlayBack;
    static AptNativeFunction *psMethod_Play101OverlayError;
    static AptNativeFunction *psMethod_PlaySignupIn;
    static AptNativeFunction *psMethod_PlaySignupOut;
    static AptNativeFunction *psMethod_PlaySignupScroll;
    static AptNativeFunction *psMethod_PlaySignupSelect;
    static AptNativeFunction *psMethod_PlaySignupBack;
    static AptNativeFunction *psMethod_PlaySignupError;
    static AptNativeFunction *psMethod_PlayABDOverlayIn;
    static AptNativeFunction *psMethod_PlayABDOverlayOut;
    static AptNativeFunction *psMethod_PlayLeaderboardIn;
    static AptNativeFunction *psMethod_PlayLeaderboardOut;
    static AptNativeFunction *psMethod_PlayLeaderboardShuffle;
    static AptNativeFunction *psMethod_PlayInterfaceOverlayIn;
    static AptNativeFunction *psMethod_PlayInterfaceOverlayOut;
    static AptNativeFunction *psMethod_PlayChlngCompleteIn;
    static AptNativeFunction *psMethod_PlayChlngCompleteOut;
    static AptNativeFunction *psMethod_PlayChlngCompleteCont;
    static AptNativeFunction *psMethod_PlayChlngCompleteView;
    static AptNativeFunction *psMethod_PlayChlngCompleteRetry;
    static AptNativeFunction *psMethod_PlayObjectiveComplete;
    static AptNativeFunction *psMethod_PlayObjectiveFailed;
    static AptNativeFunction *psMethod_PlayFirstPlaceIn;
    static AptNativeFunction *psMethod_PlayOutofFirst;
    static AptNativeFunction *psMethod_PlayFollowMe;
    static AptNativeFunction *psMethod_PlayReposition;
    static AptNativeFunction *psMethod_PlayKnockout;
    static AptNativeFunction *psMethod_Play15XMultiplayer;
    static AptNativeFunction *psMethod_Play2XMultiplayer;
    static AptNativeFunction *psMethod_Play3XMultiplayer;
    static AptNativeFunction *psMethod_PlayFilmingCntdwn;
    static AptNativeFunction *psMethod_PlayPhotoCeleb;
    static AptNativeFunction *psMethod_PlayPhotosScroll;
    static AptNativeFunction *psMethod_PlayProChallenge;
    static AptNativeFunction *psMethod_PlaySpotFound;
    static AptNativeFunction *psMethod_PlaySpotOwned;
    static AptNativeFunction *psMethod_PlayDeathRace;
    static AptNativeFunction *psMethod_PlayDeathRaceGateCompleteSound;
    static AptNativeFunction *psMethod_PlayDemo;
    static AptNativeFunction *psMethod_PlayBestTrick;
    static AptNativeFunction *psMethod_PlayJam;
    static AptNativeFunction *psMethod_PlayGetLetter;
    static AptNativeFunction *psMethod_PlayPlayerEliminated;
    static AptNativeFunction *psMethod_PlayFollowLeaderIn;
    static AptNativeFunction *psMethod_PlayFollowLeaderOut;
    static AptNativeFunction *psMethod_PlayTutorial;
    static AptNativeFunction *psMethod_PlayXGamesIntro;
    static AptNativeFunction *psMethod_PlayXGamesCompAsset;
    static AptNativeFunction *psMethod_PlayXGamesLdrbrdSmllAsset;
    static AptNativeFunction *psMethod_PlayXGamesLdrbrdLrgAsset;
    static AptNativeFunction *psMethod_PlayTmobMusicScrollUp;
    static AptNativeFunction *psMethod_PlayTmobMusicScrollDown;
    static AptNativeFunction *psMethod_PlayTmobMusicScrollLeft;
    static AptNativeFunction *psMethod_PlayTmobMusicScrollRight;
    static AptNativeFunction *psMethod_PlayTmobMusicShuffle;
    static AptNativeFunction *psMethod_PlayTmobMusicSongOnOff;
    static AptNativeFunction *psMethod_PlayTmobMusicVolumeUp;
    static AptNativeFunction *psMethod_PlayTmobMusicVolumeDown;
    static AptNativeFunction *psMethod_PlayExtrasMenuIntro;
    static AptNativeFunction *psMethod_PlayExtrasMenuOutro;
    static AptNativeFunction *psMethod_PlayExtrasMenuCredits;
    static AptNativeFunction *psMethod_PlayExtrasMenuMovie;
    static AptNativeFunction *psMethod_PlayCreditsToExtras;
    static AptNativeFunction *psMethod_PlayBrightnessLeft;
    static AptNativeFunction *psMethod_PlayBrightnessRight;
    static AptNativeFunction *psMethod_PlayMusicUp;
    static AptNativeFunction *psMethod_PlayMusicDown;
    static AptNativeFunction *psMethod_PlaySFXUp;
    static AptNativeFunction *psMethod_PlaySFXDown;
    static AptNativeFunction *psMethod_PlaySpeechUp;
    static AptNativeFunction *psMethod_PlaySpeechDown;
    static AptNativeFunction *psMethod_PlayPressStartPressed;
    static AptNativeFunction *psMethod_PlayPressStartIntro;
    static AptNativeFunction *psMethod_PlayPressStartOutro;
    static AptNativeFunction *psMethod_PlaySponsorUpSound;
    static AptNativeFunction *psMethod_PlaySponsorDownSound;
    static AptNativeFunction *psMethod_PlaySponsorLeftSound;
    static AptNativeFunction *psMethod_PlaySponsorRightSound;
    static AptNativeFunction *psMethod_PlaySponsorSelectSound;
    static AptNativeFunction *psMethod_PlaySponsorViewVideoSound;
    static AptNativeFunction *psMethod_PlayCoffeeTableUpSound;
    static AptNativeFunction *psMethod_PlayCoffeeTableDownSound;
    static AptNativeFunction *psMethod_PlayMagazineRightSound;
    static AptNativeFunction *psMethod_PlayMagazineLeftSound;
    static AptNativeFunction *psMethod_PlayCrowdMeterIntro;
    static AptNativeFunction *psMethod_CrowdMeterStartSignal;
    static AptNativeFunction *psMethod_CrowdMeterStopSignal;
    static AptNativeFunction *psMethod_PlayCrowdMeterOutro;
    static AptNativeFunction *psMethod_PlayMainMenuIntro;
    static AptNativeFunction *psMethod_PlayMainMenuOutro;
    static AptNativeFunction *psMethod_PlayMainMenuFromSubmenu;
    static AptNativeFunction *psMethod_PlayMainMenuFromMovie;
    static AptNativeFunction *psMethod_PlayMainMenuToSubmenu;
    static AptNativeFunction *psMethod_PlayMainMenuToMovie;
    static AptNativeFunction *psMethod_PlayMainMenuToFreeskate;
    static AptNativeFunction *psMethod_PlayFreeskateToMainMenu;
    static AptNativeFunction *psMethod_PlayIntroToMainMenu;
    static AptNativeFunction *psMethod_PlayMainMenuToOnline;
    static AptNativeFunction *psMethod_PlayOnlineToMainMenu;
    static AptNativeFunction *psMethod_PlayMainMenuToPartyPlay;
    static AptNativeFunction *psMethod_PlayPartyPlayToMainMenu;
    static AptNativeFunction *psMethod_PlayMainMenuToExtra;
    static AptNativeFunction *psMethod_PlayExtraToMainMenu;
    static AptNativeFunction *psMethod_PlayIntroPopup;
    static AptNativeFunction *psMethod_PlayCACIntroSound;
    static AptNativeFunction *psMethod_PlayCACOutroSound;
    static AptNativeFunction *psMethod_PlayCACPurchaseItem;
    static AptNativeFunction *psMethod_PlayCACBack;
    static AptNativeFunction *psMethod_PlayCACRingBack;
    static AptNativeFunction *psMethod_PlayCACRingForward;
    static AptNativeFunction *psMethod_PlayCACMenuNext;
    static AptNativeFunction *psMethod_PlayCACMenuPrevious;
    static AptNativeFunction *psMethod_PlayCACError;
    static AptNativeFunction *psMethod_PlayCACMenuSelect;
    static AptNativeFunction *psMethod_PlayCACCancelAll;
    static AptNativeFunction *psMethod_PlayCACTightenTrucks;
    static AptNativeFunction *psMethod_PlayCACHardenWheels;
    static AptNativeFunction *psMethod_PlayCACSoftenWheels;
    static AptNativeFunction *psMethod_PlayCACLoosenTrucks;
    static AptNativeFunction *psMethod_PlayCACAcceptTuning;
    static AptNativeFunction *psMethod_PlayCACCancelTuning;
    static AptNativeFunction *psMethod_PlayCACRotateCharacterPos;
    static AptNativeFunction *psMethod_PlayCACRotateCharacterNeg;
    static AptNativeFunction *psMethod_PlayCACBlendTargetPosY;
    static AptNativeFunction *psMethod_PlayCACBlendTargetPosX;
    static AptNativeFunction *psMethod_PlayCACBlendTargetNegY;
    static AptNativeFunction *psMethod_PlayCACBlendTargetNegX;
    static AptNativeFunction *psMethod_PlayKeyboardAdvance;
    static AptNativeFunction *psMethod_PlayKeyboardBackspace;
    static AptNativeFunction *psMethod_PlayKeyboardBack;
    static AptNativeFunction *psMethod_PlayKeyboardCaps;
    static AptNativeFunction *psMethod_PlayKeyboardSelectLetter;
    static AptNativeFunction *psMethod_PlayKeyboardIntro;
    static AptNativeFunction *psMethod_PlayKeyboardOutro;
    static AptNativeFunction *psMethod_PlaySpotBibleFlipPageSound;
    static AptNativeFunction *psMethod_PlaySpotBibleScrollSound;
    static AptNativeFunction *psMethod_PlaySpotBibleSelectSound;
    static AptNativeFunction *psMethod_PlaySpotBibleBackSound;
    static AptNativeFunction *psMethod_PlaySpotBibleErrorSound;
    static AptNativeFunction *psMethod_PlaySpotBibleOnlineLeaderBoardSound;
    static AptNativeFunction *psMethod_PlaySpotBibleIntroSound;
    static AptNativeFunction *psMethod_PlayLoadingWelcome;
    static AptNativeFunction *psMethod_PlayLoadingTips;
    static AptNativeFunction *psMethod_PlayLoadingController;
    static AptNativeFunction *psMethod_PlayLoadingTrain;
    static AptNativeFunction *psMethod_PlayLoadingQuick;
    static AptNativeFunction *psMethod_PlayLoadingStop;
    static AptNativeFunction *psMethod_PlayJackedIntroSound;
    static AptNativeFunction *psMethod_PlayJackedOutroSound;
    static AptNativeFunction *psMethod_PlayUnlockRewardSound;
    static AptNativeFunction *psMethod_PlayCountDown3Sound;
    static AptNativeFunction *psMethod_PlayCountDown2Sound;
    static AptNativeFunction *psMethod_PlayCountDown1Sound;
    static AptNativeFunction *psMethod_PlayCountDownGoSound;
    static AptNativeFunction *psMethod_PlayCountDownGenSound;
    static AptNativeFunction *psMethod_PlayCountDownGenGoSound;
    static AptNativeFunction *psMethod_PlayPartyPlayRoundsIntroSound;
    static AptNativeFunction *psMethod_PlayPartyPlayRoundsOutroSound;
    static AptNativeFunction *psMethod_PlayPersBestFinalIntroSound;
    static AptNativeFunction *psMethod_PlayPersBestFinalOutroSound;
    static AptNativeFunction *psMethod_PlayOLSpotCompleteoSound;
    static AptNativeFunction *psMethod_PlayMediaSwitchFootagePhoto;
    static AptNativeFunction *psMethod_PlayReplayAddMarker;
    static AptNativeFunction *psMethod_PlayReplayRemoveMarker;
    static AptNativeFunction *psMethod_PlayReplayAddMarkerFail;
    static AptNativeFunction *psMethod_PlayReplayRemoveMarkerFail;
    static AptNativeFunction *psMethod_PlayReplayExitConfirmationOpen;
    static AptNativeFunction *psMethod_PlayReplayOptionsback;
    static AptNativeFunction *psMethod_PlayReplayOptionsAccept;
    static AptNativeFunction *psMethod_PlayReplayOptionsUpDown;
    static AptNativeFunction *psMethod_PlayReplayOptionsSlider;
    static AptNativeFunction *psMethod_PlayTeleporterIntroSound;
    static AptNativeFunction *psMethod_PlayTeleporterOutroSound;
    static AptNativeFunction *psMethod_PlayMagazineOverlayIn;
    static AptNativeFunction *psMethod_PlayMagazineOverlayOut;
    static AptNativeFunction *psMethod_PlayDeathRaceGateMissedSound;
    static AptNativeFunction *psMethod_PlayProgressBarSound;
    static AptNativeFunction *psMethod_ChyronIntroDone;
    static AptNativeFunction *psMethod_ChyronOutroDone;

    AudioCmdTranslator()
    : AptBaseCmdTranslator("Audio")
    {
    }

    virtual ~AudioCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_PlaySound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayUpSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayDownSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLeftSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayRightSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayStartSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySelectSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayAcceptSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayBackSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayOptionSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMiscSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayR1Sound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayR2Sound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayR3Sound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayL1Sound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayL2Sound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayL3Sound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayIntroTransitionSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayOutroTransitionSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDTimerExpiredSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDTimerBlinkSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDNewBestSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDChallengeLeaveAreaSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDChallengeOverlayActibatedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDChallengeOverlayInSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDChallengeOverlayOutSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDChallengeCompletedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDChallengeFailedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDChallengeOverlayActivatedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDChallengeOverlayDeactivatedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDActionOverlayInSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDActionOverlayOutSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDCashSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDPhotoShutterSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDVideoCamOverlayInSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDVideoCamOverlayOutSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDScreenShotViewOverlayInSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDScreenShotViewOverlayOutSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDFilmTimerExpireSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDOwnSpotAnimSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDFranchiseSponsorSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDFranchisePhotoInfoSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDShowNextPhotoSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayHUDShowPreviousPhotoSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayBackpackIntroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayBackpackOutroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayBackpackUpDownSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayBackpackLeftRightSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayBackpackSelectedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLogBookSelectedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySpotBibleSelectedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapSelectedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayClothingSelectedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayAccessoriesSelectedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayBoardSelectedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayOnlineSelectedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMediaSelectedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMusicSelectedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCallsSelectedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTrickTutorialSelectedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayGenericSliderLeftSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayGenericSliderRightSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMusicSliderLeftSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMusicSliderRightSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySoundFXSliderLeftSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySoundFXSliderRightSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayDialogSliderLeftSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayDialogSliderRightSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayOptionsOnSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayOptionsOffSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTainStationUpDownSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTainStationLeftRightSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTainStationSelectSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTainStationSelectDisabledSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTainStationIntroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTainStationOutroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLogBookUpDownSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLogBookLeftRightSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLogBookFlipPageSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLogBookItemSelectSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLogBookErrorSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLogBookBackSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLogBookIntroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTrickTutorialLeftRightSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTrickTutorialUpDownSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTrickTutorialNextSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTrickTutorialPreviousSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTrickTutorialInvalidInputSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACDetailsLeft(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACDetailsRight(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACDetailsUp(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACDetailsDown(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACDetailsError(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACDetailsIntro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACDetailsOutro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACDetailsAccept(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACDetailsCancel(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayControlsHide(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayControlsShow(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayMarkerIn(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayMarkerOut(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayPlay(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayPause(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayCameraChange(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayExtrasOptionOpen(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayExtrasOptionClose(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayJumpToStartEnd(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayRenderToWebNext(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayRenderToWebPrevious(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayTutorialNext(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayTutorialPrevious(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayOptionsMenuIntro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayOptionsMenuOutro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayOptionsMenuBack(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickUp(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickDown(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickAccept(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickBack(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickMediaScrollUp(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickMediaScrollDown(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickMediaScrollLeft(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickMediaScrollRight(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickMediaScrollAccept(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickMessengerUp(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickMessengerDown(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickMessengerAccept(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickMessengerOpen(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickMessengerClose(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickTriggers(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickProfileStats(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickHomepageUp(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickHomepageDown(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickFlipOpen(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySidekickFlipClosed(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapUpSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapDownSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapRightSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapLeftSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapZoomInSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapZoomOutSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapMoveArrowSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapErrorSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapSelectSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapFlipCareerSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapBackSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapSetWayPointSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapPopupOpenSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapPopupCloseSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMapIntroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayIconHighlightSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPartyPlayStart(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPartyPlayBack(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPartyPlayAdvance(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPartyPlayNext(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPartyPlayPrevious(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopClerkToLounge(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopClerkToShopping(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopClerkToGame(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopLoungeToClerk(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopLoungeToShopping(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopLoungeToCoffeeTable(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopLoungeToGame(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopShoppingToClerk(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopShoppingToLounge(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopShoppingToCAC(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopShoppingToGame(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopCoffeeTableToLounge(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopCoffeeTableToSponsor(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopCoffeeTableToCoverage(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopSponsorToCoffeeTable(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopCoverageToCoffeeTable(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayShopGameToClerk(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPersonalBest(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTrickUnlocked(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMilestone(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayActionOverlay(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayActivateActionOverlay(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTmobIncomingCall(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTmobIncomingring(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMiniMapTrans(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayChallengeComplete(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayChallengeFailed(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayChallengeKilled(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayGenCentralMsge(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLeavingChallenge(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLeftBumperPopup(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLeftBumperSelect(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLeftBumperSet(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLeftBumperGo(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayEnableMM(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayDisableMM(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayUnlockOverlayIn(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayUnlockOverlayOut(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMedicalBillIn(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMedicalBillOut(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMedicalBillScroll(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMedicalBillSelect(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMedicalBillError(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMedicalBillback(AptValue *pThis, int nParams);

    static AptValue *sMethod_Play101OverlayIn(AptValue *pThis, int nParams);

    static AptValue *sMethod_Play101OverlayOut(AptValue *pThis, int nParams);

    static AptValue *sMethod_Play101OverlayScroll(AptValue *pThis, int nParams);

    static AptValue *sMethod_Play101OverlaySelect(AptValue *pThis, int nParams);

    static AptValue *sMethod_Play101OverlayBack(AptValue *pThis, int nParams);

    static AptValue *sMethod_Play101OverlayError(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySignupIn(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySignupOut(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySignupScroll(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySignupSelect(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySignupBack(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySignupError(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayABDOverlayIn(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayABDOverlayOut(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLeaderboardIn(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLeaderboardOut(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLeaderboardShuffle(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayInterfaceOverlayIn(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayInterfaceOverlayOut(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayChlngCompleteIn(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayChlngCompleteOut(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayChlngCompleteCont(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayChlngCompleteView(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayChlngCompleteRetry(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayObjectiveComplete(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayObjectiveFailed(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayFirstPlaceIn(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayOutofFirst(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayFollowMe(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReposition(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayKnockout(AptValue *pThis, int nParams);

    static AptValue *sMethod_Play15XMultiplayer(AptValue *pThis, int nParams);

    static AptValue *sMethod_Play2XMultiplayer(AptValue *pThis, int nParams);

    static AptValue *sMethod_Play3XMultiplayer(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayFilmingCntdwn(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPhotoCeleb(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPhotosScroll(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayProChallenge(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySpotFound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySpotOwned(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayDeathRace(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayDeathRaceGateCompleteSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayDemo(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayBestTrick(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayJam(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayGetLetter(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPlayerEliminated(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayFollowLeaderIn(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayFollowLeaderOut(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTutorial(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayXGamesIntro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayXGamesCompAsset(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayXGamesLdrbrdSmllAsset(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayXGamesLdrbrdLrgAsset(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTmobMusicScrollUp(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTmobMusicScrollDown(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTmobMusicScrollLeft(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTmobMusicScrollRight(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTmobMusicShuffle(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTmobMusicSongOnOff(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTmobMusicVolumeUp(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTmobMusicVolumeDown(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayExtrasMenuIntro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayExtrasMenuOutro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayExtrasMenuCredits(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayExtrasMenuMovie(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCreditsToExtras(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayBrightnessLeft(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayBrightnessRight(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMusicUp(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMusicDown(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySFXUp(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySFXDown(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySpeechUp(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySpeechDown(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPressStartPressed(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPressStartIntro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPressStartOutro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySponsorUpSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySponsorDownSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySponsorLeftSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySponsorRightSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySponsorSelectSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySponsorViewVideoSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCoffeeTableUpSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCoffeeTableDownSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMagazineRightSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMagazineLeftSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCrowdMeterIntro(AptValue *pThis, int nParams);

    static AptValue *sMethod_CrowdMeterStartSignal(AptValue *pThis, int nParams);

    static AptValue *sMethod_CrowdMeterStopSignal(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCrowdMeterOutro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMainMenuIntro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMainMenuOutro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMainMenuFromSubmenu(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMainMenuFromMovie(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMainMenuToSubmenu(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMainMenuToMovie(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMainMenuToFreeskate(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayFreeskateToMainMenu(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayIntroToMainMenu(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMainMenuToOnline(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayOnlineToMainMenu(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMainMenuToPartyPlay(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPartyPlayToMainMenu(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMainMenuToExtra(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayExtraToMainMenu(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayIntroPopup(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACIntroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACOutroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACPurchaseItem(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACBack(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACRingBack(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACRingForward(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACMenuNext(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACMenuPrevious(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACError(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACMenuSelect(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACCancelAll(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACTightenTrucks(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACHardenWheels(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACSoftenWheels(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACLoosenTrucks(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACAcceptTuning(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACCancelTuning(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACRotateCharacterPos(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACRotateCharacterNeg(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACBlendTargetPosY(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACBlendTargetPosX(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACBlendTargetNegY(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCACBlendTargetNegX(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayKeyboardAdvance(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayKeyboardBackspace(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayKeyboardBack(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayKeyboardCaps(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayKeyboardSelectLetter(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayKeyboardIntro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayKeyboardOutro(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySpotBibleFlipPageSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySpotBibleScrollSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySpotBibleSelectSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySpotBibleBackSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySpotBibleErrorSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySpotBibleOnlineLeaderBoardSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySpotBibleIntroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLoadingWelcome(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLoadingTips(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLoadingController(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLoadingTrain(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLoadingQuick(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayLoadingStop(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayJackedIntroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayJackedOutroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayUnlockRewardSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCountDown3Sound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCountDown2Sound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCountDown1Sound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCountDownGoSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCountDownGenSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayCountDownGenGoSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPartyPlayRoundsIntroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPartyPlayRoundsOutroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPersBestFinalIntroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPersBestFinalOutroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayOLSpotCompleteoSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMediaSwitchFootagePhoto(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayAddMarker(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayRemoveMarker(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayAddMarkerFail(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayRemoveMarkerFail(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayExitConfirmationOpen(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayOptionsback(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayOptionsAccept(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayOptionsUpDown(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayReplayOptionsSlider(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTeleporterIntroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayTeleporterOutroSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMagazineOverlayIn(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayMagazineOverlayOut(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayDeathRaceGateMissedSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayProgressBarSound(AptValue *pThis, int nParams);

    static AptValue *sMethod_ChyronIntroDone(AptValue *pThis, int nParams);

    static AptValue *sMethod_ChyronOutroDone(AptValue *pThis, int nParams);
};

extern const char *POPUP_SCREEN_LAYER;
extern const char *gEMPTY_STRING;
extern int currentStation;

} // namespace FE
} // namespace Sk8

extern bool gShowSubtitleInfo;
extern bool gAlwaysSubtitleMovie;

#endif // FE_FECMDTRANS_AUDIOCMDTRANSLATOR_H
