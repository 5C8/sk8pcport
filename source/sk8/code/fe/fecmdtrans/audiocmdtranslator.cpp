// (c) Electronic Arts. All Rights Reserved.
/// \file
/// AudioCmdTranslator: the "Audio" ActionScript object. One native method per front-end sound (Play...Sound, each
/// plays its eFESoundMessage through GlobalFEPlaySound), plus PlaySound (does nothing) and the chyron intro/outro
/// notifications. The sound methods were written with one list macro: the binary has all 379 on line 48.

#include "audiocmdtranslator.h"

#include "aptvaluefactory.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"

/// The front-end sounds ActionScript can play, in eFESoundMessage order: X(method name without sMethod_, sound
/// name without FE_SOUND_). The comment on each entry is the address of its sMethod_ function.
#define AUDIOCMDTRANSLATOR_SOUNDS(X) \
    X(PlayUpSound, UP)                                                         /* 0x837D1D80 */ \
    X(PlayDownSound, DOWN)                                                     /* 0x837D1DF8 */ \
    X(PlayLeftSound, LEFT)                                                     /* 0x837D1E70 */ \
    X(PlayRightSound, RIGHT)                                                   /* 0x837D1EE8 */ \
    X(PlayStartSound, START)                                                   /* 0x837D1F60 */ \
    X(PlaySelectSound, SELECT)                                                 /* 0x837D1FD8 */ \
    X(PlayAcceptSound, ACCEPT)                                                 /* 0x837D2050 */ \
    X(PlayBackSound, BACK)                                                     /* 0x837D20C8 */ \
    X(PlayOptionSound, OPTION)                                                 /* 0x837D2140 */ \
    X(PlayMiscSound, MISC)                                                     /* 0x837D21B8 */ \
    X(PlayR1Sound, R1)                                                         /* 0x837D2230 */ \
    X(PlayR2Sound, R2)                                                         /* 0x837D22A8 */ \
    X(PlayR3Sound, R3)                                                         /* 0x837D2320 */ \
    X(PlayL1Sound, L1)                                                         /* 0x837D2398 */ \
    X(PlayL2Sound, L2)                                                         /* 0x837D2410 */ \
    X(PlayL3Sound, L3)                                                         /* 0x837D2488 */ \
    X(PlayIntroTransitionSound, INTRO_TRANSITION)                              /* 0x837D2500 */ \
    X(PlayOutroTransitionSound, OUTRO_TRANSITION)                              /* 0x837D2578 */ \
    X(PlayHUDTimerExpiredSound, HUD_TIMER_EXPIRED)                             /* 0x837D25F0 */ \
    X(PlayHUDTimerBlinkSound, HUD_TIMER_BLINK)                                 /* 0x837D2668 */ \
    X(PlayHUDNewBestSound, HUD_NEW_BEST)                                       /* 0x837D26E0 */ \
    X(PlayHUDChallengeLeaveAreaSound, HUD_CHALLENGE_LEAVE_AREA)                /* 0x837D2758 */ \
    X(PlayHUDChallengeOverlayActibatedSound, HUD_CHALLENGE_OVERLAY_ACTIVATED)  /* 0x837D27D0 */ \
    X(PlayHUDChallengeOverlayInSound, HUD_CHALLENGE_OVERLAY_IN)                /* 0x837D2848 */ \
    X(PlayHUDChallengeOverlayOutSound, HUD_CHALLENGE_OVERLAY_OUT)              /* 0x837D28C0 */ \
    X(PlayHUDChallengeCompletedSound, HUD_CHALLENGE_COMPLETED)                 /* 0x837D2938 */ \
    X(PlayHUDChallengeFailedSound, HUD_CHALLENGE_FAILED)                       /* 0x837D29B0 */ \
    X(PlayHUDChallengeOverlayActivatedSound, HUD_ACTION_OVERLAY_ACTIVATED)     /* 0x837D2A28 */ \
    X(PlayHUDChallengeOverlayDeactivatedSound, HUD_ACTION_OVERLAY_DEACTIVATED) /* 0x837D2AA0 */ \
    X(PlayHUDActionOverlayInSound, HUD_ACTION_OVERLAY_IN)                      /* 0x837D2B18 */ \
    X(PlayHUDActionOverlayOutSound, HUD_ACTION_OVERLAY_OUT)                    /* 0x837D2B90 */ \
    X(PlayHUDCashSound, HUD_CASH)                                              /* 0x837D2C08 */ \
    X(PlayHUDPhotoShutterSound, HUD_PHOTO_SHUTTER)                             /* 0x837D2C80 */ \
    X(PlayHUDVideoCamOverlayInSound, HUD_VIDEO_CAM_OVERLAY_IN)                 /* 0x837D2CF8 */ \
    X(PlayHUDVideoCamOverlayOutSound, HUD_VIDEO_CAM_OVERLAY_OUT)               /* 0x837D2D70 */ \
    X(PlayHUDScreenShotViewOverlayInSound, HUD_SCREENSHOT_VIEW_OVERLAY_IN)     /* 0x837D2DE8 */ \
    X(PlayHUDScreenShotViewOverlayOutSound, HUD_SCREENSHOT_VIEW_OVERLAY_OUT)   /* 0x837D2E60 */ \
    X(PlayHUDFilmTimerExpireSound, HUD_FILM_TIMER_EXPIRE)                      /* 0x837D2ED8 */ \
    X(PlayHUDOwnSpotAnimSound, HUD_OWN_SPOT_ANIM)                              /* 0x837D2F50 */ \
    X(PlayHUDFranchiseSponsorSound, HUD_FRANCHISE_SPONSORSHIP)                 /* 0x837D2FC8 */ \
    X(PlayHUDFranchisePhotoInfoSound, HUD_FRANCHISE_PHOTO_INFO)                /* 0x837D3040 */ \
    X(PlayHUDShowNextPhotoSound, HUD_SCREENSHOT_VIEW_FORWARD)                  /* 0x837D30B8 */ \
    X(PlayHUDShowPreviousPhotoSound, HUD_SCREENSHOT_VIEW_BACKWARD)             /* 0x837D3130 */ \
    X(PlayBackpackIntroSound, BACKPACK_INTRO)                                  /* 0x837D31A8 */ \
    X(PlayBackpackOutroSound, BACKPACK_OUTRO)                                  /* 0x837D3220 */ \
    X(PlayBackpackUpDownSound, BACKPACK_UPDOWN)                                /* 0x837D3298 */ \
    X(PlayBackpackLeftRightSound, BACKPACK_LEFTRIGHT)                          /* 0x837D3310 */ \
    X(PlayBackpackSelectedSound, BACKPACK_SELECTED)                            /* 0x837D3388 */ \
    X(PlayLogBookSelectedSound, BACKPACK_LOGBOOK_SELECTED)                     /* 0x837D3400 */ \
    X(PlaySpotBibleSelectedSound, BACKPACK_SPOTBIBLE_SELECTED)                 /* 0x837D3478 */ \
    X(PlayMapSelectedSound, BACKPACK_MAP_SELECTED)                             /* 0x837D34F0 */ \
    X(PlayClothingSelectedSound, BACKPACK_CLOTHING_SELECTED)                   /* 0x837D3568 */ \
    X(PlayAccessoriesSelectedSound, BACKPACK_ACCESSORIES_SELECTED)             /* 0x837D35E0 */ \
    X(PlayBoardSelectedSound, BACKPACK_BOARD_SELECTED)                         /* 0x837D3658 */ \
    X(PlayOnlineSelectedSound, BACKPACK_ONLINE_SELECTED)                       /* 0x837D36D0 */ \
    X(PlayMediaSelectedSound, BACKPACK_MEDIA_SELECTED)                         /* 0x837D3748 */ \
    X(PlayMusicSelectedSound, BACKPACK_MUSIC_SELECTED)                         /* 0x837D37C0 */ \
    X(PlayCallsSelectedSound, BACKPACK_CALLS_SELECTED)                         /* 0x837D3838 */ \
    X(PlayTrickTutorialSelectedSound, BACKPACK_TRICKTUTORIAL_SELECTED)         /* 0x837D38B0 */ \
    X(PlayGenericSliderLeftSound, GENERIC_SLIDER_LEFT)                         /* 0x837D3928 */ \
    X(PlayGenericSliderRightSound, GENERIC_SLIDER_RIGHT)                       /* 0x837D39A0 */ \
    X(PlayMusicSliderLeftSound, MUSIC_SLIDER_LEFT)                             /* 0x837D3A18 */ \
    X(PlayMusicSliderRightSound, MUSIC_SLIDER_RIGHT)                           /* 0x837D3A90 */ \
    X(PlaySoundFXSliderLeftSound, SOUNDFX_SLIDER_LEFT)                         /* 0x837D3B08 */ \
    X(PlaySoundFXSliderRightSound, SOUNDFX_SLIDER_RIGHT)                       /* 0x837D3B80 */ \
    X(PlayDialogSliderLeftSound, DIALOG_SLIDER_LEFT)                           /* 0x837D3BF8 */ \
    X(PlayDialogSliderRightSound, DIALOG_SLIDER_RIGHT)                         /* 0x837D3C70 */ \
    X(PlayOptionsOnSound, OPTIONS_ON)                                          /* 0x837D3CE8 */ \
    X(PlayOptionsOffSound, OPTIONS_OFF)                                        /* 0x837D3D60 */ \
    X(PlayTainStationUpDownSound, TRAINSTATION_UPDOWN)                         /* 0x837D3DD8 */ \
    X(PlayTainStationLeftRightSound, TRAINSTATION_LEFTRIGHT)                   /* 0x837D3E50 */ \
    X(PlayTainStationSelectSound, TRAINSTATION_SELECT)                         /* 0x837D3EC8 */ \
    X(PlayTainStationSelectDisabledSound, TRAINSTATION_SELECT_DISABLED)        /* 0x837D3F40 */ \
    X(PlayTainStationIntroSound, TRAINSTATION_INTRO)                           /* 0x837D3FB8 */ \
    X(PlayTainStationOutroSound, TRAINSTATION_OUTRO)                           /* 0x837D4030 */ \
    X(PlayLogBookUpDownSound, LOGBOOK_UPDOWN)                                  /* 0x837D40A8 */ \
    X(PlayLogBookLeftRightSound, LOGBOOK_LEFTRIGHT)                            /* 0x837D4120 */ \
    X(PlayLogBookFlipPageSound, LOGBOOK_FLIPPAGE)                              /* 0x837D4198 */ \
    X(PlayLogBookItemSelectSound, LOGBOOK_SELECT)                              /* 0x837D4210 */ \
    X(PlayLogBookErrorSound, LOGBOOK_ERROR)                                    /* 0x837D4288 */ \
    X(PlayLogBookBackSound, LOGBOOK_BACK)                                      /* 0x837D4300 */ \
    X(PlayLogBookIntroSound, LOGBOOK_INTRO)                                    /* 0x837D4378 */ \
    X(PlayTrickTutorialLeftRightSound, TRICKTUTORIAL_LEFTRIGHT)                /* 0x837D43F0 */ \
    X(PlayTrickTutorialUpDownSound, TRICKTUTORIAL_UPDOWN)                      /* 0x837D4468 */ \
    X(PlayTrickTutorialNextSound, TRICKTUTORIAL_NEXT)                          /* 0x837D44E0 */ \
    X(PlayTrickTutorialPreviousSound, TRICKTUTORIAL_PREV)                      /* 0x837D4558 */ \
    X(PlayTrickTutorialInvalidInputSound, TRICKTUTORIAL_INVALIDINPUT)          /* 0x837D45D0 */ \
    X(PlayCACDetailsLeft, CACDETAILS_SELECTIONLEFT)                            /* 0x837D4648 */ \
    X(PlayCACDetailsRight, CACDETAILS_SELECTIONRIGHT)                          /* 0x837D46C0 */ \
    X(PlayCACDetailsUp, CACDETAILS_SCROLLUP)                                   /* 0x837D4738 */ \
    X(PlayCACDetailsDown, CACDETAILS_SCROLLDOWN)                               /* 0x837D47B0 */ \
    X(PlayCACDetailsError, CACDETAILS_SELECTIONERROR)                          /* 0x837D4828 */ \
    X(PlayCACDetailsIntro, CACDETAILS_INTRO)                                   /* 0x837D48A0 */ \
    X(PlayCACDetailsOutro, CACDETAILS_OUTRO)                                   /* 0x837D4918 */ \
    X(PlayCACDetailsAccept, CACDETAILS_ACCEPT)                                 /* 0x837D4990 */ \
    X(PlayCACDetailsCancel, CACDETAILS_CANCEL)                                 /* 0x837D4A08 */ \
    X(PlayReplayControlsHide, REPLAY_CONTROLS_HIDE)                            /* 0x837D4A80 */ \
    X(PlayReplayControlsShow, REPLAY_CONTROLS_SHOW)                            /* 0x837D4AF8 */ \
    X(PlayReplayMarkerIn, REPLAY_MARKER_IN)                                    /* 0x837D4B70 */ \
    X(PlayReplayMarkerOut, REPLAY_MARKER_OUT)                                  /* 0x837D4BE8 */ \
    X(PlayReplayPlay, REPLAY_PLAY)                                             /* 0x837D4C60 */ \
    X(PlayReplayPause, REPLAY_PAUSE)                                           /* 0x837D4CD8 */ \
    X(PlayReplayCameraChange, REPLAY_CAMERA_CHANGE)                            /* 0x837D4D50 */ \
    X(PlayReplayExtrasOptionOpen, REPLAY_EXTRAS_OPTION_OPEN)                   /* 0x837D4DC8 */ \
    X(PlayReplayExtrasOptionClose, REPLAY_EXTRAS_OPTION_CLOSE)                 /* 0x837D4E40 */ \
    X(PlayReplayJumpToStartEnd, REPLAY_JUMP_TO_START_END)                      /* 0x837D4EB8 */ \
    X(PlayReplayRenderToWebNext, REPLAY_RENDERTOWEB_NEXT)                      /* 0x837D4F30 */ \
    X(PlayReplayRenderToWebPrevious, REPLAY_RENDERTOWEB_PREVIOUS)              /* 0x837D4FA8 */ \
    X(PlayReplayTutorialNext, REPLAY_TUTORIAL_NEXT)                            /* 0x837D5020 */ \
    X(PlayReplayTutorialPrevious, REPLAY_TUTORIAL_PREVIOUS)                    /* 0x837D5098 */ \
    X(PlayOptionsMenuIntro, OPTIONS_MENU_INTRO)                                /* 0x837D5110 */ \
    X(PlayOptionsMenuOutro, OPTIONS_MENU_OUTRO)                                /* 0x837D5188 */ \
    X(PlayOptionsMenuBack, OPTIONS_MENU_CANCEL)                                /* 0x837D5200 */ \
    X(PlaySidekickUp, SIDEKICK_SCROLLUP)                                       /* 0x837D5278 */ \
    X(PlaySidekickDown, SIDEKICK_SCROLLDOWN)                                   /* 0x837D52F0 */ \
    X(PlaySidekickAccept, SIDEKICK_ACCEPT)                                     /* 0x837D5368 */ \
    X(PlaySidekickBack, SIDEKICK_BACK)                                         /* 0x837D53E0 */ \
    X(PlaySidekickMediaScrollUp, SIDEKICK_MEDIASCROLL_UP)                      /* 0x837D5458 */ \
    X(PlaySidekickMediaScrollDown, SIDEKICK_MEDIASCROLL_DOWN)                  /* 0x837D54D0 */ \
    X(PlaySidekickMediaScrollLeft, SIDEKICK_MEDIASCROLL_LEFT)                  /* 0x837D5548 */ \
    X(PlaySidekickMediaScrollRight, SIDEKICK_MEDIASCROLL_RIGHT)                /* 0x837D55C0 */ \
    X(PlaySidekickMediaScrollAccept, SIDEKICK_MEDIASCROLL_ACCEPT)              /* 0x837D5638 */ \
    X(PlaySidekickMessengerUp, SIDEKICK_MESSENGER_UP)                          /* 0x837D56B0 */ \
    X(PlaySidekickMessengerDown, SIDEKICK_MESSENGER_DOWN)                      /* 0x837D5728 */ \
    X(PlaySidekickMessengerAccept, SIDEKICK_MESSENGER_SELECT)                  /* 0x837D57A0 */ \
    X(PlaySidekickMessengerOpen, SIDEKICK_MESSENGER_OPEN)                      /* 0x837D5818 */ \
    X(PlaySidekickMessengerClose, SIDEKICK_MESSENGER_CLOSE)                    /* 0x837D5890 */ \
    X(PlaySidekickTriggers, SIDEKICK_TRIGGERS)                                 /* 0x837D5908 */ \
    X(PlaySidekickProfileStats, SIDEKICK_PROFILE_STATS)                        /* 0x837D5980 */ \
    X(PlaySidekickHomepageUp, SIDEKICK_HOMEPAGE_UP)                            /* 0x837D59F8 */ \
    X(PlaySidekickHomepageDown, SIDEKICK_HOMEPAGE_DOWN)                        /* 0x837D5A70 */ \
    X(PlaySidekickFlipOpen, SIDEKICK_FLIP_OPEN)                                /* 0x837D5AE8 */ \
    X(PlaySidekickFlipClosed, SIDEKICK_FLIP_CLOSED)                            /* 0x837D5B60 */ \
    X(PlayMapUpSound, MAP_MAPUP)                                               /* 0x837D5BD8 */ \
    X(PlayMapDownSound, MAP_MAPDOWN)                                           /* 0x837D5C50 */ \
    X(PlayMapRightSound, MAP_MAPRIGHT)                                         /* 0x837D5CC8 */ \
    X(PlayMapLeftSound, MAP_MAPLEFT)                                           /* 0x837D5D40 */ \
    X(PlayMapZoomInSound, MAP_ZOOMIN)                                          /* 0x837D5DB8 */ \
    X(PlayMapZoomOutSound, MAP_ZOOMOUT)                                        /* 0x837D5E30 */ \
    X(PlayMapMoveArrowSound, MAP_MOVEARROW)                                    /* 0x837D5EA8 */ \
    X(PlayMapErrorSound, MAP_ERROR)                                            /* 0x837D5F20 */ \
    X(PlayMapSelectSound, MAP_SELECT)                                          /* 0x837D5F98 */ \
    X(PlayMapFlipCareerSound, MAP_FLIPCAREER)                                  /* 0x837D6010 */ \
    X(PlayMapBackSound, MAP_BACK)                                              /* 0x837D6088 */ \
    X(PlayMapSetWayPointSound, MAP_SETWAYPOINT)                                /* 0x837D6100 */ \
    X(PlayMapPopupOpenSound, MAP_POPUPOPEN)                                    /* 0x837D6178 */ \
    X(PlayMapPopupCloseSound, MAP_POPUPCLOSE)                                  /* 0x837D61F0 */ \
    X(PlayMapIntroSound, MAP_INTRO)                                            /* 0x837D6268 */ \
    X(PlayIconHighlightSound, MAP_ICONHIGHLIGHT)                               /* 0x837D62E0 */ \
    X(PlayPartyPlayStart, PARTY_PLAY_START)                                    /* 0x837D6358 */ \
    X(PlayPartyPlayBack, PARTY_PLAY_BACK)                                      /* 0x837D63D0 */ \
    X(PlayPartyPlayAdvance, PARTY_PLAY_ADVANCE)                                /* 0x837D6448 */ \
    X(PlayPartyPlayNext, PARTY_PLAY_NEXT)                                      /* 0x837D64C0 */ \
    X(PlayPartyPlayPrevious, PARTY_PLAY_PREVIOUS)                              /* 0x837D6538 */ \
    X(PlayShopClerkToLounge, SHOP_CLERKTOLOUNGE)                               /* 0x837D65B0 */ \
    X(PlayShopClerkToShopping, SHOP_CLERKTOSHOPPING)                           /* 0x837D6628 */ \
    X(PlayShopClerkToGame, SHOP_CLERKTOGAME)                                   /* 0x837D66A0 */ \
    X(PlayShopLoungeToClerk, SHOP_LOUNGETOCLERK)                               /* 0x837D6718 */ \
    X(PlayShopLoungeToShopping, SHOP_LOUNGETOSHOPPING)                         /* 0x837D6790 */ \
    X(PlayShopLoungeToCoffeeTable, SHOP_LOUNGETOCOFFETABLE)                    /* 0x837D6808 */ \
    X(PlayShopLoungeToGame, SHOP_LOUNGETOCGAME)                                /* 0x837D6880 */ \
    X(PlayShopShoppingToClerk, SHOP_SHOPPINGTOCLERK)                           /* 0x837D68F8 */ \
    X(PlayShopShoppingToLounge, SHOP_SHOPPINGTOLOUNGE)                         /* 0x837D6970 */ \
    X(PlayShopShoppingToCAC, SHOP_SHOPPINGTOCAC)                               /* 0x837D69E8 */ \
    X(PlayShopShoppingToGame, SHOP_SHOPPINGTOGAME)                             /* 0x837D6A60 */ \
    X(PlayShopCoffeeTableToLounge, SHOP_COFFETABLETOLOUNGE)                    /* 0x837D6AD8 */ \
    X(PlayShopCoffeeTableToSponsor, SHOP_COFFETABLETOSPONSOR)                  /* 0x837D6B50 */ \
    X(PlayShopCoffeeTableToCoverage, SHOP_COFFETABLETOCOVERAGE)                /* 0x837D6BC8 */ \
    X(PlayShopSponsorToCoffeeTable, SHOP_SPONSORTOCOFFETABLE)                  /* 0x837D6C40 */ \
    X(PlayShopCoverageToCoffeeTable, SHOP_COVERAGETOCOFFETABLE)                /* 0x837D6CB8 */ \
    X(PlayShopGameToClerk, SHOP_GAMETOCLERK)                                   /* 0x837D6D30 */ \
    X(PlayPersonalBest, PERSONAL_BEST)                                         /* 0x837D6DA8 */ \
    X(PlayTrickUnlocked, TRICK_UNLOCKED)                                       /* 0x837D6E20 */ \
    X(PlayMilestone, MILESTONE)                                                /* 0x837D6E98 */ \
    X(PlayActionOverlay, ACTION_OVERLAY)                                       /* 0x837D6F10 */ \
    X(PlayActivateActionOverlay, ACTIVATE_ACTION_OVERLAY)                      /* 0x837D6F88 */ \
    X(PlayTmobIncomingCall, TMOB_INCOMING_CALL)                                /* 0x837D7000 */ \
    X(PlayTmobIncomingring, TMOB_INCOMING_RING)                                /* 0x837D7078 */ \
    X(PlayMiniMapTrans, MINI_MAP_TRANS)                                        /* 0x837D70F0 */ \
    X(PlayChallengeComplete, CHALLENGE_COMPLETE)                               /* 0x837D7168 */ \
    X(PlayChallengeFailed, CHALLENGE_FAILED)                                   /* 0x837D71E0 */ \
    X(PlayChallengeKilled, CHALLENGE_KILLED)                                   /* 0x837D7258 */ \
    X(PlayGenCentralMsge, GEN_CENTRAL_MSGE)                                    /* 0x837D72D0 */ \
    X(PlayLeavingChallenge, LEAVING_CHALLENGE)                                 /* 0x837D7348 */ \
    X(PlayLeftBumperPopup, LEFT_BUMPER_POPUP)                                  /* 0x837D73C0 */ \
    X(PlayLeftBumperSelect, LEFT_BUMPER_SELECT)                                /* 0x837D7438 */ \
    X(PlayLeftBumperSet, LEFT_BUMPER_SET)                                      /* 0x837D74B0 */ \
    X(PlayLeftBumperGo, LEFT_BUMPER_GO)                                        /* 0x837D7528 */ \
    X(PlayEnableMM, ENABLE_MM)                                                 /* 0x837D75A0 */ \
    X(PlayDisableMM, DISABLE_MM)                                               /* 0x837D7618 */ \
    X(PlayUnlockOverlayIn, UNLOCK_OVERLAY_IN)                                  /* 0x837D7690 */ \
    X(PlayUnlockOverlayOut, UNLOCK_OVERLAY_OUT)                                /* 0x837D7708 */ \
    X(PlayMedicalBillIn, MEDICAL_BILL_IN)                                      /* 0x837D7780 */ \
    X(PlayMedicalBillOut, MEDICAL_BILL_OUT)                                    /* 0x837D77F8 */ \
    X(PlayMedicalBillScroll, MEDICAL_BILL_SCROLL)                              /* 0x837D7870 */ \
    X(PlayMedicalBillSelect, MEDICAL_BILL_SELECT)                              /* 0x837D78E8 */ \
    X(PlayMedicalBillError, MEDICAL_BILL_ERROR)                                /* 0x837D7960 */ \
    X(PlayMedicalBillback, MEDICAL_BILL_BACK)                                  /* 0x837D79D8 */ \
    X(Play101OverlayIn, CHLNG_101_OVERLAY_IN)                                  /* 0x837D7A50 */ \
    X(Play101OverlayOut, CHLNG_101_OVERLAY_OUT)                                /* 0x837D7AC8 */ \
    X(Play101OverlayScroll, CHLNG_101_OVERLAY_SCROLL)                          /* 0x837D7B40 */ \
    X(Play101OverlaySelect, CHLNG_101_OVERLAY_SELECT)                          /* 0x837D7BB8 */ \
    X(Play101OverlayBack, CHLNG_101_OVERLAY_BACK)                              /* 0x837D7C30 */ \
    X(Play101OverlayError, CHLNG_101_OVERLAY_ERROR)                            /* 0x837D7CA8 */ \
    X(PlaySignupIn, SIGNUP_IN)                                                 /* 0x837D7D20 */ \
    X(PlaySignupOut, SIGNUP_OUT)                                               /* 0x837D7D98 */ \
    X(PlaySignupScroll, SIGNUP_SCROLL)                                         /* 0x837D7E10 */ \
    X(PlaySignupSelect, SIGNUP_SELECT)                                         /* 0x837D7E88 */ \
    X(PlaySignupBack, SIGNUP_BACK)                                             /* 0x837D7F00 */ \
    X(PlaySignupError, SIGNUP_ERROR)                                           /* 0x837D7F78 */ \
    X(PlayABDOverlayIn, ABD_OVERLAY_IN)                                        /* 0x837D7FF0 */ \
    X(PlayABDOverlayOut, ABD_OVERLAY_OUT)                                      /* 0x837D8068 */ \
    X(PlayLeaderboardIn, LEADERBOARD_IN)                                       /* 0x837D80E0 */ \
    X(PlayLeaderboardOut, LEADERBOARD_OUT)                                     /* 0x837D8158 */ \
    X(PlayLeaderboardShuffle, LEADERBOARD_SHUFFLE)                             /* 0x837D81D0 */ \
    X(PlayInterfaceOverlayIn, INTERFACE_OVERLAY_IN)                            /* 0x837D8248 */ \
    X(PlayInterfaceOverlayOut, INTERFACE_OVERLAY_OUT)                          /* 0x837D82C0 */ \
    X(PlayChlngCompleteIn, CHLNG_COMPLETE_IN)                                  /* 0x837D8338 */ \
    X(PlayChlngCompleteOut, CHLNG_COMPLETE_OUT)                                /* 0x837D83B0 */ \
    X(PlayChlngCompleteCont, CHLNG_COMPLETE_CONT)                              /* 0x837D8428 */ \
    X(PlayChlngCompleteView, CHLNG_COMPLETE_VIEW)                              /* 0x837D84A0 */ \
    X(PlayChlngCompleteRetry, CHLNG_COMPLETE_RETRY)                            /* 0x837D8518 */ \
    X(PlayObjectiveComplete, OBJECTIVE_COMPLETE)                               /* 0x837D8590 */ \
    X(PlayObjectiveFailed, OBJECTIVE_FAILED)                                   /* 0x837D8608 */ \
    X(PlayFirstPlaceIn, FIRST_PLACE_IN)                                        /* 0x837D8680 */ \
    X(PlayOutofFirst, OUT_OF_FIRST)                                            /* 0x837D86F8 */ \
    X(PlayFollowMe, FOLLOW_ME)                                                 /* 0x837D8770 */ \
    X(PlayReposition, REPOSITION)                                              /* 0x837D87E8 */ \
    X(PlayKnockout, KNOCKOUT)                                                  /* 0x837D8860 */ \
    X(Play15XMultiplayer, HUD_1_5X_MULTIPLAYER)                                /* 0x837D88D8 */ \
    X(Play2XMultiplayer, HUD_2X_MULTIPLAYER)                                   /* 0x837D8950 */ \
    X(Play3XMultiplayer, HUD_3X_MULTIPLAYER)                                   /* 0x837D89C8 */ \
    X(PlayFilmingCntdwn, FILMING_CNTDWN)                                       /* 0x837D8A40 */ \
    X(PlayPhotoCeleb, PHOTO_CELEB)                                             /* 0x837D8AB8 */ \
    X(PlayPhotosScroll, PHOTOS_SCROLL)                                         /* 0x837D8B30 */ \
    X(PlayProChallenge, PRO_CHALLENGE)                                         /* 0x837D8BA8 */ \
    X(PlaySpotFound, SPOT_FOUND)                                               /* 0x837D8C20 */ \
    X(PlaySpotOwned, SPOT_OWNED)                                               /* 0x837D8C98 */ \
    X(PlayDeathRace, DEATHRACE)                                                /* 0x837D8D10 */ \
    X(PlayDeathRaceGateCompleteSound, DEATHRACE_GATE_COMPLETE)                 /* 0x837D8D88 */ \
    X(PlayDemo, DEMO)                                                          /* 0x837D8E00 */ \
    X(PlayBestTrick, BEST_TRICK)                                               /* 0x837D8E78 */ \
    X(PlayJam, JAM)                                                            /* 0x837D8EF0 */ \
    X(PlayGetLetter, GET_LETTER)                                               /* 0x837D8F68 */ \
    X(PlayPlayerEliminated, PLAYER_ELIMINATED)                                 /* 0x837D8FE0 */ \
    X(PlayFollowLeaderIn, FOLLOW_LEADER_IN)                                    /* 0x837D9058 */ \
    X(PlayFollowLeaderOut, FOLLOW_LEADER_OUT)                                  /* 0x837D90D0 */ \
    X(PlayTutorial, TUTORIAL)                                                  /* 0x837D9148 */ \
    X(PlayXGamesIntro, X_GAMES_INTRO)                                          /* 0x837D91C0 */ \
    X(PlayXGamesCompAsset, X_GAMES_COMP_ASSET)                                 /* 0x837D9238 */ \
    X(PlayXGamesLdrbrdSmllAsset, X_GAMES_LDRBRD_SMLL_ASSET)                    /* 0x837D92B0 */ \
    X(PlayXGamesLdrbrdLrgAsset, X_GAMES_LDRBRD_LRG_ASSET)                      /* 0x837D9328 */ \
    X(PlayTmobMusicScrollUp, TMOB_MUSIC_SCROLL_UP)                             /* 0x837D93A0 */ \
    X(PlayTmobMusicScrollDown, TMOB_MUSIC_SCROLL_DOWN)                         /* 0x837D9418 */ \
    X(PlayTmobMusicScrollLeft, TMOB_MUSIC_SCROLL_LEFT)                         /* 0x837D9490 */ \
    X(PlayTmobMusicScrollRight, TMOB_MUSIC_SCROLL_RIGHT)                       /* 0x837D9508 */ \
    X(PlayTmobMusicShuffle, TMOB_MUSIC_SHUFFLE)                                /* 0x837D9580 */ \
    X(PlayTmobMusicSongOnOff, TMOB_MUSIC_SONG_ONOFF)                           /* 0x837D95F8 */ \
    X(PlayTmobMusicVolumeUp, TMOB_MUSIC_VOLUME_UP)                             /* 0x837D9670 */ \
    X(PlayTmobMusicVolumeDown, TMOB_MUSIC_VOLUME_DOWN)                         /* 0x837D96E8 */ \
    X(PlayExtrasMenuIntro, EXTRAS_MENU_INTRO)                                  /* 0x837D9760 */ \
    X(PlayExtrasMenuOutro, EXTRAS_MENU_OUTRO)                                  /* 0x837D97D8 */ \
    X(PlayExtrasMenuCredits, EXTRAS_MENU_CREDITS)                              /* 0x837D9850 */ \
    X(PlayExtrasMenuMovie, EXTRAS_MENU_MOVIE)                                  /* 0x837D98C8 */ \
    X(PlayCreditsToExtras, CREDITS_TO_EXTRAS)                                  /* 0x837D9940 */ \
    X(PlayBrightnessLeft, OPTIONS_BRIGHTNESS_LEFT)                             /* 0x837D99B8 */ \
    X(PlayBrightnessRight, OPTIONS_BRIGHTNESS_RIGHT)                           /* 0x837D9A30 */ \
    X(PlayMusicUp, OPTIONS_MUSIC_UP)                                           /* 0x837D9AA8 */ \
    X(PlayMusicDown, OPTIONS_MUSIC_DOWN)                                       /* 0x837D9B20 */ \
    X(PlaySFXUp, OPTIONS_SFX_UP)                                               /* 0x837D9B98 */ \
    X(PlaySFXDown, OPTIONS_SFX_DOWN)                                           /* 0x837D9C10 */ \
    X(PlaySpeechUp, OPTIONS_SPEECH_UP)                                         /* 0x837D9C88 */ \
    X(PlaySpeechDown, OPTIONS_SPEECH_DOWN)                                     /* 0x837D9D00 */ \
    X(PlayPressStartPressed, PRESS_START_PRESSED)                              /* 0x837D9D78 */ \
    X(PlayPressStartIntro, PRESS_START_INTRO)                                  /* 0x837D9DF0 */ \
    X(PlayPressStartOutro, PRESS_START_OUTRO)                                  /* 0x837D9E68 */ \
    X(PlaySponsorUpSound, SPONSOR_UP)                                          /* 0x837D9EE0 */ \
    X(PlaySponsorDownSound, SPONSOR_DOWN)                                      /* 0x837D9F58 */ \
    X(PlaySponsorLeftSound, SPONSOR_LEFT)                                      /* 0x837D9FD0 */ \
    X(PlaySponsorRightSound, SPONSOR_RIGHT)                                    /* 0x837DA048 */ \
    X(PlaySponsorSelectSound, SPONSOR_SELECT)                                  /* 0x837DA0C0 */ \
    X(PlaySponsorViewVideoSound, SPONSOR_VIEWVIDEO)                            /* 0x837DA138 */ \
    X(PlayCoffeeTableUpSound, COFFEETABLE_UP)                                  /* 0x837DA1B0 */ \
    X(PlayCoffeeTableDownSound, COFFEETABLE_DOWN)                              /* 0x837DA228 */ \
    X(PlayMagazineRightSound, MAGAZINE_RIGHT)                                  /* 0x837DA2A0 */ \
    X(PlayMagazineLeftSound, MAGAZINE_LEFT)                                    /* 0x837DA318 */ \
    X(PlayCrowdMeterIntro, CROWD_METER_INTRO)                                  /* 0x837DA390 */ \
    X(CrowdMeterStartSignal, CROWD_METER_NUMBERS_START)                        /* 0x837DA408 */ \
    X(CrowdMeterStopSignal, CROWD_METER_NUMBERS_STOP)                          /* 0x837DA480 */ \
    X(PlayCrowdMeterOutro, CROWD_METER_OUTRO)                                  /* 0x837DA4F8 */ \
    X(PlayMainMenuIntro, MAIN_MENU_INTRO)                                      /* 0x837DA570 */ \
    X(PlayMainMenuOutro, MAIN_MENU_OUTRO)                                      /* 0x837DA5E8 */ \
    X(PlayMainMenuFromSubmenu, MAIN_MENU_FROM_SUBMENU)                         /* 0x837DA660 */ \
    X(PlayMainMenuFromMovie, MAIN_MENU_FROM_MOVIE)                             /* 0x837DA6D8 */ \
    X(PlayMainMenuToSubmenu, MAIN_MENU_TO_SUBMENU)                             /* 0x837DA750 */ \
    X(PlayMainMenuToMovie, MAIN_MENU_TO_MOVIE)                                 /* 0x837DA7C8 */ \
    X(PlayMainMenuToFreeskate, MAIN_MENU_TO_FREESKATE)                         /* 0x837DA840 */ \
    X(PlayFreeskateToMainMenu, MAIN_FREESKATE_TO_MAINMENU)                     /* 0x837DA8B8 */ \
    X(PlayIntroToMainMenu, MAIN_INTRO_TO_MAINMENU)                             /* 0x837DA930 */ \
    X(PlayMainMenuToOnline, MAINMENU_TO_ONLINE)                                /* 0x837DA9A8 */ \
    X(PlayOnlineToMainMenu, ONLINE_TO_MAINMENU)                                /* 0x837DAA20 */ \
    X(PlayMainMenuToPartyPlay, MAINMENU_TO_PARTYPLAY)                          /* 0x837DAA98 */ \
    X(PlayPartyPlayToMainMenu, PARTYPLAY_TO_MAINMENU)                          /* 0x837DAB10 */ \
    X(PlayMainMenuToExtra, MAINMENU_TO_EXTRA)                                  /* 0x837DAB88 */ \
    X(PlayExtraToMainMenu, EXTRA_TO_MAINMENU)                                  /* 0x837DAC00 */ \
    X(PlayIntroPopup, INTRO_POPUP)                                             /* 0x837DAC78 */ \
    X(PlayCACIntroSound, CAC_INTRO)                                            /* 0x837DACF0 */ \
    X(PlayCACOutroSound, CAC_OUTRO)                                            /* 0x837DAD68 */ \
    X(PlayCACPurchaseItem, CAC_PURCHASE_ITEM)                                  /* 0x837DADE0 */ \
    X(PlayCACBack, CAC_BACK)                                                   /* 0x837DAE58 */ \
    X(PlayCACRingBack, CAC_SCROLL_RING_BACK)                                   /* 0x837DAED0 */ \
    X(PlayCACRingForward, CAC_SCROLL_RING_FORWARD)                             /* 0x837DAF48 */ \
    X(PlayCACMenuNext, CAC_NEXT_MENU_ITEM)                                     /* 0x837DAFC0 */ \
    X(PlayCACMenuPrevious, CAC_PREV_MENU_ITEM)                                 /* 0x837DB038 */ \
    X(PlayCACError, CAC_ERROR)                                                 /* 0x837DB0B0 */ \
    X(PlayCACMenuSelect, CAC_MENU_SELECT)                                      /* 0x837DB128 */ \
    X(PlayCACCancelAll, CAC_CANCEL_ALL)                                        /* 0x837DB1A0 */ \
    X(PlayCACTightenTrucks, CAC_TIGHTEN_TRUCKS)                                /* 0x837DB218 */ \
    X(PlayCACHardenWheels, CAC_HARDEN_WHEELS)                                  /* 0x837DB290 */ \
    X(PlayCACSoftenWheels, CAC_SOFTEN_WHEELS)                                  /* 0x837DB308 */ \
    X(PlayCACLoosenTrucks, CAC_LOOSEN_TRUCKS)                                  /* 0x837DB380 */ \
    X(PlayCACAcceptTuning, CAC_ACCEPT_TUNING)                                  /* 0x837DB3F8 */ \
    X(PlayCACCancelTuning, CAC_CANCEL_TUNING)                                  /* 0x837DB470 */ \
    X(PlayCACRotateCharacterPos, CAC_ROTATE_CHARACTER_POS)                     /* 0x837DB4E8 */ \
    X(PlayCACRotateCharacterNeg, CAC_ROTATE_CHARACTER_NEG)                     /* 0x837DB560 */ \
    X(PlayCACBlendTargetPosY, CAC_BLEND_TARGET_POSY)                           /* 0x837DB5D8 */ \
    X(PlayCACBlendTargetPosX, CAC_BLEND_TARGET_POSX)                           /* 0x837DB650 */ \
    X(PlayCACBlendTargetNegY, CAC_BLEND_TARGET_NEGY)                           /* 0x837DB6C8 */ \
    X(PlayCACBlendTargetNegX, CAC_BLEND_TARGET_NEGX)                           /* 0x837DB740 */ \
    X(PlayKeyboardAdvance, KEYBOARD_ADVANCE)                                   /* 0x837DB7B8 */ \
    X(PlayKeyboardBackspace, KEYBOARD_BACKSPACE)                               /* 0x837DB830 */ \
    X(PlayKeyboardBack, KEYBOARD_BACK)                                         /* 0x837DB8A8 */ \
    X(PlayKeyboardCaps, KEYBOARD_CAPS)                                         /* 0x837DB920 */ \
    X(PlayKeyboardSelectLetter, KEYBOARD_SELECTLETTER)                         /* 0x837DB998 */ \
    X(PlayKeyboardIntro, KEYBOARD_INTRO)                                       /* 0x837DBA10 */ \
    X(PlayKeyboardOutro, KEYBOARD_OUTRO)                                       /* 0x837DBA88 */ \
    X(PlaySpotBibleFlipPageSound, SPOTBIBLE_FLIPPAGE)                          /* 0x837DBB00 */ \
    X(PlaySpotBibleScrollSound, SPOTBIBLE_SCROLL)                              /* 0x837DBB78 */ \
    X(PlaySpotBibleSelectSound, SPOTBIBLE_SELECT)                              /* 0x837DBBF0 */ \
    X(PlaySpotBibleBackSound, SPOTBIBLE_BACK)                                  /* 0x837DBC68 */ \
    X(PlaySpotBibleErrorSound, SPOTBIBLE_ERROR)                                /* 0x837DBCE0 */ \
    X(PlaySpotBibleOnlineLeaderBoardSound, SPOTBIBLE_ONLINE_LEADERBOARD)       /* 0x837DBD58 */ \
    X(PlaySpotBibleIntroSound, SPOTBIBLE_INTRO)                                /* 0x837DBDD0 */ \
    X(PlayLoadingWelcome, LOADING_WELCOME)                                     /* 0x837DBE48 */ \
    X(PlayLoadingTips, LOADING_TIPS)                                           /* 0x837DBEC0 */ \
    X(PlayLoadingController, LOADING_CONTROLLER)                               /* 0x837DBF38 */ \
    X(PlayLoadingTrain, LOADING_TRAIN)                                         /* 0x837DBFB0 */ \
    X(PlayLoadingQuick, LOADING_QUICK)                                         /* 0x837DC028 */ \
    X(PlayLoadingStop, LOADING_STOP)                                           /* 0x837DC0A0 */ \
    X(PlayJackedIntroSound, JACKED_INTRO)                                      /* 0x837DC118 */ \
    X(PlayJackedOutroSound, JACKED_OUTRO)                                      /* 0x837DC190 */ \
    X(PlayUnlockRewardSound, UNLOCK_REWARD)                                    /* 0x837DC208 */ \
    X(PlayCountDown3Sound, COUNTDOWN_3)                                        /* 0x837DC280 */ \
    X(PlayCountDown2Sound, COUNTDOWN_2)                                        /* 0x837DC2F8 */ \
    X(PlayCountDown1Sound, COUNTDOWN_1)                                        /* 0x837DC370 */ \
    X(PlayCountDownGoSound, COUNTDOWN_GO)                                      /* 0x837DC3E8 */ \
    X(PlayCountDownGenSound, COUNTDOWN_GEN)                                    /* 0x837DC460 */ \
    X(PlayCountDownGenGoSound, COUNTDOWN_GEN_GO)                               /* 0x837DC4D8 */ \
    X(PlayPartyPlayRoundsIntroSound, PARTYPLAY_ROUNDS_INTRO)                   /* 0x837DC550 */ \
    X(PlayPartyPlayRoundsOutroSound, PARTYPLAY_ROUNDS_OUTRO)                   /* 0x837DC5C8 */ \
    X(PlayPersBestFinalIntroSound, PERSBESTFINAL_INTRO)                        /* 0x837DC640 */ \
    X(PlayPersBestFinalOutroSound, PERSBESTFINAL_OUTRO)                        /* 0x837DC6B8 */ \
    X(PlayOLSpotCompleteoSound, OL_SPOT_COMPLETE)                              /* 0x837DC730 */ \
    X(PlayMediaSwitchFootagePhoto, MEDIA_SWITCHPHOTOFOOTAGE)                   /* 0x837DC7A8 */ \
    X(PlayReplayAddMarker, REPLAY_ADDMARKER)                                   /* 0x837DC820 */ \
    X(PlayReplayRemoveMarker, REPLAY_REMOVEMARKER)                             /* 0x837DC898 */ \
    X(PlayReplayAddMarkerFail, REPLAY_ADDMARKERFAIL)                           /* 0x837DC910 */ \
    X(PlayReplayRemoveMarkerFail, REPLAY_REMOVEMARKERFAIL)                     /* 0x837DC988 */ \
    X(PlayReplayExitConfirmationOpen, REPLAY_EXITCONFIRMATIONOPEN)             /* 0x837DCA00 */ \
    X(PlayReplayOptionsback, REPLAY_XOPTIONSBACK)                              /* 0x837DCA78 */ \
    X(PlayReplayOptionsAccept, REPLAY_XOPTIONSACCEPT)                          /* 0x837DCAF0 */ \
    X(PlayReplayOptionsUpDown, REPLAY_XOPTIONSUPDOWN)                          /* 0x837DCB68 */ \
    X(PlayReplayOptionsSlider, REPLAY_XOPTIONSSLIDER)                          /* 0x837DCBE0 */ \
    X(PlayTeleporterIntroSound, TELEPORTER_INTRO)                              /* 0x837DCC58 */ \
    X(PlayTeleporterOutroSound, TELEPORTER_OUTRO)                              /* 0x837DCCD0 */ \
    X(PlayMagazineOverlayIn, MAGAZINE_OVERLAY_IN)                              /* 0x837DCD48 */ \
    X(PlayMagazineOverlayOut, MAGAZINE_OVERLAY_OUT)                            /* 0x837DCDC0 */ \
    X(PlayDeathRaceGateMissedSound, DEATHRACE_GATE_MISSED)                     /* 0x837DCE38 */ \
    X(PlayProgressBarSound, PROGRESS_BAR)                                      /* 0x837DCEB0 */

namespace Sk8 {
namespace FE {

/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;

// Unreferenced in the binary; which fe_lib source defined them is not proven.
const char *gEMPTY_STRING = " ";
int currentStation;

// The native function objects, in the binary's .bss order.
#define AUDIOCMDTRANSLATOR_METHOD_POINTER(name, sound) AptNativeFunction *AudioCmdTranslator::psMethod_##name;
AptNativeFunction *AudioCmdTranslator::psMethod_PlaySound;
AUDIOCMDTRANSLATOR_SOUNDS(AUDIOCMDTRANSLATOR_METHOD_POINTER)
AptNativeFunction *AudioCmdTranslator::psMethod_ChyronIntroDone;
AptNativeFunction *AudioCmdTranslator::psMethod_ChyronOutroDone;
#undef AUDIOCMDTRANSLATOR_METHOD_POINTER

} // namespace FE
} // namespace Sk8

// Unreferenced in the binary; which fe_lib source defined them is not proven.
bool gShowSubtitleInfo;
bool gAlwaysSubtitleMovie;

/// Creates the native function of method name and adds it to the object under its own name.
#define AUDIOCMDTRANSLATOR_REGISTER(name) \
    psMethod_##name = AptExtObject::CreateNewAptFunction(sMethod_##name); \
    SetFunction(#name, psMethod_##name);
#define AUDIOCMDTRANSLATOR_REGISTER_SOUND(name, sound) AUDIOCMDTRANSLATOR_REGISTER(name)

/// Defines the method that plays one front-end sound (the print passes line 48, where the methods are expanded).
#define AUDIOCMDTRANSLATOR_SOUND_METHOD(name, sound) \
    AptValue *AudioCmdTranslator::sMethod_##name(AptValue *pThis, int nParams) \
    { \
        XCORE_PRINT("FE", "[AudioCmdTranslator] Playing FE_SOUND_%s!\n", #sound); \
        GlobalFEPlaySound(FE_SOUND_##sound); \
        return AptValueFactory::CreateUndefined(); \
    }

namespace Sk8 {
namespace FE {

// 0x837CCFA0
/**
  \brief Creates the object's native functions: PlaySound, one per front-end sound, ChyronIntroDone, ChyronOutroDone.
*/
#line 20
void AudioCmdTranslator::Initialize()
{

    AUDIOCMDTRANSLATOR_REGISTER(PlaySound)



    AUDIOCMDTRANSLATOR_SOUNDS(AUDIOCMDTRANSLATOR_REGISTER_SOUND)


    AUDIOCMDTRANSLATOR_REGISTER(ChyronIntroDone)
    AUDIOCMDTRANSLATOR_REGISTER(ChyronOutroDone)
}

// 0x837D1D58
AptValue *AudioCmdTranslator::sMethod_PlaySound(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

/**
  \brief The sound methods: each prints and plays its FE_SOUND_ message (addresses in AUDIOCMDTRANSLATOR_SOUNDS).
  \param pThis    The Audio object (not used).
  \param nParams  Number of ActionScript arguments (not used).
  \return        undefined.
*/


AUDIOCMDTRANSLATOR_SOUNDS(AUDIOCMDTRANSLATOR_SOUND_METHOD)

// 0x837DCF28
// ChyronIntroDone / ChyronOutroDone: tell the chyron its ActionScript intro / outro finished.
AptValue *AudioCmdTranslator::sMethod_ChyronIntroDone(AptValue *pThis, int nParams)
{
    FrontEndManager *fe = &TheFrontEndManager::Instance();
    Chyron *chyron = &fe->GetChyron();
    chyron->AptIntroDone();
    return AptValueFactory::CreateUndefined();
}
// 0x837DCF70
AptValue *AudioCmdTranslator::sMethod_ChyronOutroDone(AptValue *pThis, int nParams)
{
    FrontEndManager *fe = &TheFrontEndManager::Instance();
    Chyron *chyron = &fe->GetChyron();
    chyron->AptOutroDone();
    return AptValueFactory::CreateUndefined();
}

} // namespace FE
} // namespace Sk8
