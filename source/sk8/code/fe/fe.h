// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::FrontEndManager: the front end (menus, popups, the HUD and the other overlays), which
/// drives the Apt (Flash) screens and owns the front-end subsystems.

#ifndef FE_FE_H
#define FE_FE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe_chyron.h"
#include "fe_controller.h"
#include "fe_eventbroadcaster.h"
#include "fe_incoming_call_manager.h"
#include "fe_movieplayer.h"
#include "fe_musicplayerman.h"
#include "fe_subtitle.h"
#include "fe/hud/hudmanager.h"
#include "fe/hud/trickdisplaymanager.h"
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 (no HUD2) */
#include "fe/hud2/hudmanager.h"
#endif
#include "fe/online/ps3/invite_chyron.h"
#include "fe/online/xbox2/messengermanager.h"
#include "main/simpres/manualtimecontroller.h"

// What this header uses directly (the headers above already lead to all of these).
#include "EASTL/list.h"
#include "EASTL/map.h"
#include "eathread/eathread_atomic.h"
#include "fe_indicator.h"
#include "fe_thumbnail.h"
#include "scaffold/core/confman/consolevar.h"

class cMsgFilmReplayAutoplayFinished;
class cMsgJuiceToFE;
class cMsgManualTimeControllerState;
class cMsgManualTimeCurrentFrame;
class cMsgManualTimeStartEndFrames;
class cMsgNISFEEvent;
class cMsgNISFEPushState;
class cMsgNISFERequestPreload;
class cMsgNISLoadFinish;
class cMsgOpenDemoUploadPhotoPopup;
class cMsgOpenMaxMediaPopup;
class cMsgOpenUnlockCoverageOverlay;
class cMsgOpenUnlockOverlay;
class cMsgPauseSim;
class cMsgRenderingPhotoStorageComplete;
class cMsgSecuritySpotted;
class cMsgSetSubtitle;
class cMsgShopSpeechEnded;
class cMsgStreamerStalledPresToFE;
class cMsgTrickCallout;
class cMsgTrickCalloutDone;
class cMsgWorldPainter_KeyChange;

namespace Sk8 {

class BackEndState_Popup;

namespace FE {

struct sPopupInfo;
struct sScreenCallBack;

} // namespace FE
} // namespace Sk8

/// Console variable FE / kbEnableDownloadableDEMO ("Enable Downloadable Demo", off by default):
/// runs the game as the downloadable demo (menus, game flow, uploads, achievements, ...).
/// Every file that includes this header has its own copy (and start-up initializer).
static cVarBoolRef kbEnableDownloadableDEMO("FE", "kbEnableDownloadableDEMO", "Enable Downloadable Demo", false, NULL);

namespace Sk8 {
namespace FE {

#if !defined(EA_PLATFORM_XENON)
/// PC: whether SK8_FE_INPUT_TRACE=1 (front-end input timing log, fe.cpp).
bool Sk8PcFeInputTrace();
#endif

/**
  \brief The front end: opens, shows and closes the Apt screens and popups (through
         AptIntegration and the back-end state manager), runs the callbacks registered for a
         screen's load, intro and outro, passes game messages (NIS, trick callouts, subtitles,
         unlocks, replay time control, Juice, ...) on to the screens, and owns the HUDs, the
         picture, the chyrons, the music and movie players, the direction indicator and the
         other front-end subsystems.
*/
class FrontEndManager
{
public:
    FrontEndManager();

    ~FrontEndManager();

    /// Console variable kbShowNoSkateZoneMessage: whether entering a no-skate zone says so.
    static void SetShowNoSkateZoneMessageConfVar(bool newValue);

    static bool GetShowNoSkateZoneMessageConfVar();

#if !defined(EA_PLATFORM_XENON)
    /// PC: tells the movie the screen size and edge offset again (the HUD spread setting changed in the options
    /// screens, be/bestates/options/pc_settings.cpp).
    void RefreshScreenSize();
#endif

    /// Creates and initializes the Apt integration, registers the message handlers and loads
    /// the main screen.
    void Initialize();

    /// Clears the states, unloads the core components and the main screen and releases the
    /// message handlers.
    void Shutdown();

    /// Pops every back-end and HUD state and closes the popups.
    void ClearStates();

    /// Renders the movie playing and the Apt screens (unless kbEnableFERendering is off) and
    /// moves the front-end audio between its FE and game states.
    void Render(unsigned int dT);

    /// Renders the movie playing. \return  What the movie player returns.
    bool RenderMovie(unsigned int dT);

    /// Updates the back end, the Apt screens, the HUDs and the picture.
    void Update(unsigned int dT);

    /// The front end's message queue.
    // 0x828C3F28
    cFrontEndEventBroadcaster &GetBroadcaster() { return EventBroadcaster; }

    const cFrontEndEventBroadcaster &GetBroadcaster() const { return EventBroadcaster; }

    /**
      \brief Opens a screen from gScreenTemplate (with the transition gTransitionLUT gives).
      \param screenTemplate   The screen.
      \param pScreenCallBack  Load / intro / outro callbacks (owned by the front end from here).
      \param pScreenType      Passed on to the screen.
    */
    void OpenScreen(eSk8FEScreenState screenTemplate, sScreenCallBack *pScreenCallBack, const char *pScreenType);

    /// Opens a popup through the back-end state manager.
    /// \return  The popup's id (for ClosePopup).
    int OpenPopup(sPopupInfo *popupTemplate);

    /// Opens a popup as gPopupTemplate describes it, with no callbacks.
    int OpenPopup(eSk8FEPopup popupTemplate);

    /// Opens a popup from gPopupTemplate with message as its description.
    int OpenPopup(eSk8FEPopup popupTemplate, char *message, void (*selectCallBack)(int, int, void *), void (*updateCallBack)(int, int, void *) = NULL);

    /// Opens a popup from gPopupTemplate with the select and update callbacks.
    int OpenPopup(eSk8FEPopup popupTemplate, void (*selectCallBack)(int, int, void *), void (*updateCallBack)(int, int, void *) = NULL);

    /// The same, with userData passed to the callbacks.
    /// Most callers have no update callback and leave it out: an explicit NULL there would be
    /// ambiguous with the timeout overload below (0 converts to the pointer and to unsigned int).
    int OpenPopup(eSk8FEPopup popupTemplate, void *userData, void (*selectCallBack)(int, int, void *), void (*updateCallBack)(int, int, void *) = NULL);

    /// Opens a popup from gPopupTemplate that calls timeoutCallBack after timeout ms.
    int OpenPopup(eSk8FEPopup popupTemplate, void *userData, void (*timeoutCallBack)(int, int, void *), unsigned int timeout);

    void ClosePopup(int Id);

    /// \return  The popup back-end state.
    Sk8::BackEndState_Popup *GetActivePopup();

    void CloseScreen(int screenId);

    /// Removes the screen and drops its callbacks.
    void DestroyScreen(int screenId);

    /// Apt calls these when a screen has loaded / finished its intro / its outro: run the
    /// callbacks registered for it (unless bNoCallback) and drop them.
    void OnScreenLoaded(int screenId);

    void OnScreenIntroComplete(int screenId, bool bNoCallback);

    void OnScreenOutroComplete(int screenId, bool bNoCallback);

    /// Tell the screen (through Apt) its state, an input, whether it shows; swap two screens'
    /// depths.
    void SetScreenState(int screenId, int screenState);

    void SetScreenInput(int screenId, int keycode, int controller);

    void ShowScreen(int screenId, bool bVisible);

    void SwapDepths(int screen1Id, int screen2Id);

    /// Initializes / shuts down the HUD, the second HUD and the picture.
    void LoadCoreComponents();

    void UnloadCoreComponents();

    /// Whether an NIS (cut-scene) is loading: from cMsgNISFEPushState to cMsgNISLoadFinish.
    // 0x82C1F0B0
    bool IsNISLoading() const { return mNISLoading; }

    // 0x838EE3A8
    bool IsAlwaysAllowMovieSkip() const { return mAlwaysAllowMovieSkip; }

    /// Asks the flow manager to enter the game (Flow::StateMessage_EnterGame).
    void StartGameModule();

    /// Tells the screens whether subtitles are on (the profile setting).
    void RefreshSubtitle();

    /**
      \brief Counts a request for the render background (bState) or the end of one; the
             background shows (kbEnableBlackBackground) and the HUD hides while any is open.
      \return  The number of requests open.
    */
    int EnableRenderBackground(bool bState);

    void EnablePS3UIBackground(bool bState);

    /// Does nothing in this build.
    // 0x82C1F0C0
    void OkToShowPS3UIBackground(bool bState) { }

    /// Whether the last Render drew the render background.
    // 0x82C1F0C8
    bool GetRenderBackgoundDrawn() const { return mbRenderBackgroundDrawn; }

    /// Enters the in-game front end: subscribes to the world painter's key changes and to
    /// cMsgNISLoadFinish and sets the front-end and game states.
    void StartInGame(bool clearLoading);

    /// Multi-screen transitions: screenTemplate has finished its intro / its outro.
    void UpdateMultiTransitionIntroDone(eSk8FEScreenState screenTemplate);

    void UpdateMultiTransitionOutroDone(eSk8FEScreenState screenTemplate);

    /// \return  Whether the current multi-screen transition has finished its intro and outro.
    bool IsMultiTransitionComplete();

    /// The subsystems the front end owns.
    // 0x82E48200
    DirectionIndicator &GetDirectionIndicator() { return mIndicator; }

    const DirectionIndicator &GetDirectionIndicator() const { return mIndicator; }

    // 0x82C1F0D8
    FrontEndPicture *GetPicture() { return &mPicture; }

    const FrontEndPicture &GetPicture() const { return mPicture; }

    // 0x83835088
    TrickDisplayManager &GetTrickDisplayManager() { return mTrickDispMan; }

    // 0x829E7598
    HudManager &GetHudManager() { return mHUDManager; }

    // 0x82A946F0
    MessengerManager &GetMessengerManager() { return mMessengerMan; }

    // 0x828C3F38
    Chyron &GetChyron() { return mChyron; }

    // 0x838375E8
    InviteChyron *GetInviteChyron() { return &mInviteChyron; }

    // 0x828C3F48
    MusicPlayerManager &GetMusicPlayerManager() { return mMusicPlayerMan; }

    // 0x829E75A8
    IncomingCallManager *GetIncomingCallManager() { return &mIncomingCallMan; }

    // 0x82BE9F78
    FEControllerManager &GetControllerManager() { return mControllerManager; }

    // 0x82BE9F88
    FEMoviePlayer &GetMoviePlayer() { return mMoviePlayer; }

    // 0x83836DB0
    FESubtitle &GetSubtitler() { return mGenericSubtitles; }

#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 (no HUD2) */
    // 0x829E75B8
    Sk8::HUD::HUDManager2 &GetHUDManager2() { return mHUDManager2; }

    const Sk8::HUD::HUDManager2 &GetHUDManager2() const { return mHUDManager2; }
#endif

    // f 0x824037B0 (inline): the HUD mini map (10/11; the 10/10 link had the HUD2 MiniMap component instead).
    FrontEndMiniMap *GetMiniMap() { return &mMiniMap; }

    /// A security guard has spotted the player: the map marks the chase.
    void ReceiveSecuritySpottedMsg(const cMsgSecuritySpotted &msg);

    /// Shows or hides the screens' background.
    void EnableBackground(bool bState);

    // 0x82BE9F98
    bool AreTemplatesRegistered() { return mbRegisteredTemplates; }

    /// Registers the screen templates and the enums (input, challenges, unlockables,
    /// skeleton parts) with Apt and sets the platform and screen size.
    void RegisterScreenTemplates();

    /// Asks for the render effect on or off (UpdateRenderEffects does nothing in this build).
    // 0x83834E50
    void EnableRenderEffect(bool bEnable)
    {
        mbRequestEffect = true;
        mbEnableEffect = bEnable;
    }

    void PrintAudioDebugInfo(eFESoundMessage soundMessage);

    /// No multi-screen transition is running.
    void ResetTransitionFlags();

    /// Tells the screens the platform (when it changes).
    void SetPlatform(int platformId);
    /// PC: the platform the screens show (SetPlatform's; -1 before the first).
    int GetPlatform() const { return mCurrentPlatformId; }

    /// \return  Whether the front end renders (console variable kbEnableFERendering).
    bool IsFERendering();

    /// Pass the enumerators to Apt by name ("eChallengeTypes_%s", "eUNLOCK_%s",
    /// "eSkeletonPart_%s", ...).
    void RegisterAptInputEnums();

    void RegisterChallengeEnums();

    void RegisterUnlockableEnums();

    void RegisterSkeletonEnums();

    /// The world painter's key changed (the player entered or left a region): updates the
    /// mini map and, for no-skate zones, the no-skate zone help.
    void ReceiveMsg(const cMsgWorldPainter_KeyChange &msg);

    /// NIS (cut-scene) messages: switch to the state the NIS asks for, push the NIS state
    /// (with or without a load screen), preload the NIS screens; PopNIS leaves the NIS state.
    void ReceiveNISFEEventMsg(const cMsgNISFEEvent &msg);

    void ReceiveNISFEPushStateMsg(const cMsgNISFEPushState &msg);

    void PopNIS();

    void ReceiveNISFERequestPreloadStateMsg(const cMsgNISFERequestPreload &msg);

    /// Start / end the HUD's callout of a trick.
    void ReceiveTrickCalloutMsg(const cMsgTrickCallout &msg);

    void ReceiveTrickCalloutDoneMsg(const cMsgTrickCalloutDone &msg);

    /// The shop clerk has finished talking: the shop states stop the clerk's animation.
    void ReceiveShopSpeechEndedMsg(const cMsgShopSpeechEnded &msg);

    /// Push the unlock overlay states.
    void ReceiveOpenUnlockOverlayMsg(const cMsgOpenUnlockOverlay &msg);

    void ReceiveOpenUnlockCoverageOverlayMsg(const cMsgOpenUnlockCoverageOverlay &msg);

    /// The NIS has loaded: the transition ends.
    void ReceiveNISLoadFinnishedMsg(const cMsgNISLoadFinish &msg);

    /// The streamer lost or got back the focus (cMsgPauseSim): tells the flow the streaming
    /// stalled (outside NIS and ICE scenes).
    void ReceiveStreamerFocusStatusMsg(const cMsgPauseSim &msg);

    /// The replay editor's manual time control: its state, the clip's start and end frames
    /// (to the replay timeline) and the current frame.
    void ReceiveManualTimeControllerStateMsg(const cMsgManualTimeControllerState &msg);

    Sk8::ManualTimeController::eManualTimeControlState GetManualTimeControllerState();

    void ReceiveManualTimeStartEndFramesMsg(const cMsgManualTimeStartEndFrames &msg);

    void ReceiveManualTimeCurrentFrameMsg(const cMsgManualTimeCurrentFrame &msg);

    unsigned int GetManualTimeCurrentFrame();

    /// The generic subtitles: sets / gets the text.
    void ReceiveSubtitleMsg(const cMsgSetSubtitle &msg);

    const char *GetSubtitleText();

    /// A film challenge's replay has finished playing: back to its HUD state.
    void ReceiveFilmReplayAutoPlayFinishedMsg(const cMsgFilmReplayAutoplayFinished &msg);

    /// A photo challenge's photo is stored.
    void ReceiveRenderingPhotoStorageCompleteMsg(const cMsgRenderingPhotoStorageComplete &msg);

    /// Uploads the saved photo (the demo's upload popup), unless the slots are full.
    void ReceivecOpenDemoUploadPhotoPopupMsg(const cMsgOpenDemoUploadPhotoPopup &msg);

    /// Opens the popup saying the maximum number of photos / videos is reached.
    void ReceiveOpenMaxMediaPopupMsg(const cMsgOpenMaxMediaPopup &msg);

    /// The presentation says whether the streamer is stalled: ShowStreamerStall.
    void ReceiveStreamerStalledPresToFEMsg(const cMsgStreamerStalledPresToFE &msg);

    /// \return  (int)kAptScreenWidth; GetScreenHeight returns the width too in the shipped code.
    int GetScreenWidth();

    int GetScreenHeight();

    /// The first personal best / first trick: push the notification state once per profile
    /// (kbEnableFirstsNotification, not during missions).
    void FirstPersonalBestAchieved();

    void FirstTrickPerformed();

    /// Does nothing in this build.
    void TrickPerformed(const char *pTrickName, bool bSwitchStance);

    bool GetIsInNoSkateZone();

    /// Debug: the presentation's list of open screens (cMsgAdd/RemoveDebugFEScreenStack).
    void AddScreenToDebugList(const char *screenName);

    void RemoveScreenFromDebugList(const char *screenName);

    /// Shows or hides the "streaming stalled" screen, with or without its background.
    void ShowStreamerStall(bool bShow, bool bShowBackground);

    // 0x838349A0
    bool CanShowStalledBackground() { return mbStalledBackground; }

private:
    /// Tells the screens the size of the display (and whether it is widescreen).
    void SetScreenSize(int width, int height);

    void SetScreenOffset(int offset);

    /// Requests from Juice (the debug tool) to the front end.
    void ReceiveJuiceToFEMsg(const cMsgJuiceToFE &msg);

    Hermes::SmartHandle mJuiceToFEHandle;

    /// Initializes the popup state ahead of its first use.
    void PreloadScreens();

    /// Does nothing in this build.
    void UpdateRenderEffects();

    cFrontEndEventBroadcaster EventBroadcaster;             ///< The front end's message queue.

    // Message handler registrations.
    Hermes::SmartHandle mFrontEndEventListener;
    Hermes::SmartHandle mFrontEndNISEventListener;
    Hermes::SmartHandle mFrontEndNISPushListener;
    Hermes::SmartHandle mFrontEndNISPopListener;
    Hermes::SmartHandle mFrontEndNISFERequestPreload;
    Hermes::SmartHandle mTrickCalloutListener;
    Hermes::SmartHandle mTrickCalloutDoneListener;
    Hermes::SmartHandle mOpenUnlockOverlayListener;
    Hermes::SmartHandle mOpenUnlockCoverageOverlayListener;
    Hermes::SmartHandle mReceiveShopSpeechEndedMsgListener;
    Hermes::SmartHandle mReceiveSubtitleMsgListener;
    Hermes::SmartHandle mReceiveNISLoadStartedMsgListener;
    Hermes::SmartHandle mReceiveNISLoadFinnishedMsgListener;
    Hermes::SmartHandle mReceiveMsgListener;
    Hermes::SmartHandle mReceiveStreamerFocusStatusListener;
    Hermes::SmartHandle mReceiveManualTimeControllerState;
    Hermes::SmartHandle mReceiveManualTimeCurrentFrame;
    Hermes::SmartHandle mReceiveFilmReplayAutoplayFinishedListener;
    Hermes::SmartHandle mReceiveRenderingPhotoStorageCompleteListener;
    Hermes::SmartHandle mReceiveOpenDemoUploadPhotoPopup;
    Hermes::SmartHandle mReceiveManualTimeStartEndFrames;
    Hermes::SmartHandle mReceiveOpenMaxMediaPopup;
    Hermes::SmartHandle mReceiveStreamerStalledPresToFE;

    Sk8::ManualTimeController::eManualTimeControlState mManualTimeControllerState;
    unsigned int mManualTimeCurrentFrame;

    FrontEndMiniMap mMiniMap;                               ///< 10/11 and final build (f PDB: +0x0C0).
    FrontEndPicture mPicture;
    TrickDisplayManager mTrickDispMan;
    HudManager mHUDManager;
    MessengerManager mMessengerMan;
    Chyron mChyron;
    InviteChyron mInviteChyron;
    MusicPlayerManager mMusicPlayerMan;
    IncomingCallManager mIncomingCallMan;
    FEControllerManager mControllerManager;
    FEMoviePlayer mMoviePlayer;
    DirectionIndicator mIndicator;
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 (no HUD2) */
    Sk8::HUD::HUDManager2 mHUDManager2;
#endif
    FESubtitle mGenericSubtitles;
    FEState mFEState;

    /// Callbacks by screen id.
    typedef eastl::map<int, sScreenCallBack *, eastl::less<int>, eastl::allocator> tScreenCallBackCollection;

    tScreenCallBackCollection mPendingLoadedCallback;       ///< Run by OnScreenLoaded.
    tScreenCallBackCollection mIntroDoneCallback;           ///< Run by OnScreenIntroComplete.
    tScreenCallBackCollection mOutroDoneCallback;           ///< Run by OnScreenOutroComplete.
    bool mbRegisteredTemplates;                             ///< RegisterScreenTemplates has run.
    bool mbRequestEffect;                                   ///< EnableRenderEffect's request.
    bool mbEnableEffect;
    eFESoundMessage mSoundPlayed;
    int mCurrentPlatformId;                                 ///< SetPlatform's (-1: none yet).
    bool mbEnableBackground;
    int mPopupPulledHandle;
    eastl::list<int, eastl::allocator> mControllerRemoved;
    int mControllerPort;
    int mLastControllerPort;
    eSk8FEScreenState mCurrentMultiTransitionScreen;       ///< The multi-screen transition running.
    bool mbMultiIntroDone;
    bool mbMultiOutroDone;
    bool mbFirstPersonalBest;
    bool mbFirstTrickPerformed;
    int m101HelpTimer;                                      ///< ms since the last "first" help.
    bool mNoSkateZone101Required;                           ///< The no-skate zone help is due.
    int mMultiTransitionIndex;                              ///< In gTransitionLUT (-1: none).
    bool mNISLoading;
    bool mAlwaysAllowMovieSkip;
    bool mDoNoSkateZoneTime;

    // Shared with the render thread.
    volatile bool mbEnableRenderBackground;
    volatile bool mbEnablePS3UIBackground;
    volatile bool mbOkToShowPS3UIBackground;
    volatile bool mbRenderBackgroundDrawn;
    int mbRenderBackgroundRefCount;                         ///< EnableRenderBackground's count.
    bool mbStalledBackground;                               ///< ShowStreamerStall's bShowBackground.
};

/// The screens: Apt template, URL and transition type, by eSk8FEScreenState.
extern sScreenTemplates gScreenTemplate[eSk8FEScreenState_Max];

/// The popups: style, title, description, buttons, by eSk8FEPopup.
extern sPopupTemplates gPopupTemplate[eSk8FEPopup_Max];

/// Names of the Apt layers OpenScreen puts a screen on (its pScreenType): "screen", "popup", "hud".
/// Defined in fe.cpp, after its console variables (fe_lib .data and literal order).
extern const char *DEFAULT_SCREEN_LAYER;
extern const char *POPUP_SCREEN_LAYER;
extern const char *HUD_SCREEN_LAYER;

} // namespace FE
} // namespace Sk8

/// A transition into a screen from mScreen, with the Apt animation labels it plays ("from_lounge",
/// "to_clerk"); sTransitionLUT: the transitions into mToScreen.
struct sTransition
{
    Sk8::FE::eSk8FEScreenState mScreen;
    const char *mIntro;
    const char *mOutro;
};

struct sTransitionLUT
{
    Sk8::FE::eSk8FEScreenState mToScreen;
    sTransition mFromScreen[6];
};

/// The transitions between screens: for each screen, the screens it can come from and how.
extern sTransitionLUT gTransitionLUT[29];
extern const int gNumTransitionLUTs;                        ///< 29.

/// Front-end loads in progress: OpenScreen and AptLoadingIntegration::LoadAnimation count
/// up, OnScreenLoaded and AptLoadingIntegration::CompleteLoad count down; the asset
/// streamers wait while it is not 0.
extern EA::Thread::AtomicInt<int> bobhack;

#endif // FE_FE_H
