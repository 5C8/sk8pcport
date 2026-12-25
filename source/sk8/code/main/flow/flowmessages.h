// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Flow state messages: the requests and notifications sent to the game flow state machine.

#ifndef MAIN_FLOW_FLOWMESSAGES_H
#define MAIN_FLOW_FLOWMESSAGES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netforwards.h"
#include "netmessages.h"
#include "NetPtr.h"
#include "be/beMemoryCard/dev/include/fememcardinterface.hpp"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "EASTL/fixed_map.h"
#include "EASTL/fixed_string.h"
#include "entity/iskatermotiongraph.h"
#include "fe/fe_thumbnail.h"
#include "net/netinterfaces.h"
#include "realmemcard/interface.h"
#include "rw/core/stdc/string.h"
#include "rw/math/vpu/matrix44affine.h"

#include <string.h>
#include "recipes/characterrecipeloader.h"
namespace EA {
namespace Memcard {

class IMemcardFile;

} // namespace Memcard
} // namespace EA

namespace Schema {

class CharacterRecipeLoader;

} // namespace Schema

namespace Sk8 {
namespace Flow {

/// Result of the Adidas offer download.
enum AdidasErrorValue
{
    Error_AllOk = 0,
    Error_NoBlobs = 1,
    Error_BlobError = 2,
    Error_Unknown = 3,
};

/// Result of an online transfer.
enum ErrorValue
{
    Error_Ok = 0,
    Error_CantConnect = 1,
    Error_Cancelled = 2,
    Error_FileError = 3,
    Error_CantStart = 4,
    Error_Transmit = 5,
    Error_Disconnected = 6,
};

/// Events a flow state handles.
enum EventType
{
    Event_Enter = 0,
    Event_Update = 1,
    Event_SubstateExit = 2,
    Event_RequestExit = 3,
    Event_Exit = 4,
};

/// What a flow state does with a message: lets it through, drops it or queues it.
enum FilterResult
{
    FR_NotFiltered = 0,
    FR_Filtered = 1,
    FR_Queue = 2,
};

/// Result of loading a character recipe.
enum RecipeError
{
    RE_Ok = 0,
    RE_NoAllocator = 1,
    RE_NoFile = 2,
    RE_ConnectionError = 3,
    RE_SchemaLoadFailed = 4,
};

/// Type of a StateMessage (one per message class).
enum StateMessageType
{
    MESSAGE_Invalid = -1,
    MESSAGE_RestartChallenge = 0,
    MESSAGE_StreamingStalled = 1,
    MESSAGE_TeleportLocation = 2,
    MESSAGE_TeleportPosition = 3,
    MESSAGE_NIS = 4,
    MESSAGE_ReplayView = 5,
    MESSAGE_StartNewPartyPlayChallenge = 6,
    MESSAGE_TransitionManagerLoading = 7,
    MESSAGE_EnterOnlineGame = 8,
    MESSAGE_FindAndWatchGame = 9,
    MESSAGE_FindAndWatchNextGame = 10,
    MESSAGE_UploadRecipe = 11,
    MESSAGE_EnterOnline = 12,
    MESSAGE_JoinGameByUserId = 13,
    MESSAGE_JoinGameInvite = 14,
    MESSAGE_JoinGame = 15,
    MESSAGE_ChangeChallenge = 16,
    MESSAGE_ChallengeComplete = 17,
    MESSAGE_ChallengeLeaveGame = 18,
    MESSAGE_UploadFile = 19,
    MESSAGE_CancelUpload = 20,
    MESSAGE_DownloadContent = 21,
    MESSAGE_Adidas = 22,
    MESSAGE_EnterBootFlow = 23,
    MESSAGE_EnterDebugFE = 24,
    MESSAGE_EnterMainFE = 25,
    MESSAGE_EnterGame = 26,
    MESSAGE_EnterMainFE_OpenSmartPhone = 27,
    MESSAGE_ExitDemo = 28,
    MESSAGE_EnterReplay = 29,
    MESSAGE_ExitReplay = 30,
    MESSAGE_ReplayDataLoaded = 31,
    MESSAGE_Memcard_BootFlow = 32,
    MESSAGE_Memcard_BootFlow_SignedIn = 33,
    MESSAGE_Memcard_BootFlow_Complete = 34,
    MESSAGE_Memcard_Start_Flow = 35,
    MESSAGE_Memcard_Operation_Complete = 36,
    MESSAGE_Memcard_Profile_List = 37,
    MESSAGE_Memcard_List_All_Profiles = 38,
    MESSAGE_OpenSmartPhone = 39,
    MESSAGE_CloseSmartPhone = 40,
    MESSAGE_OpenPopup = 41,
    MESSAGE_ClosePopup = 42,
    MESSAGE_OpenUploadedPhotos = 43,
    MESSAGE_OpenMediaBrowsing = 44,
    MESSAGE_OpenMyMediaUploadedPhotos = 45,
    MESSAGE_OpenMyMediaUploadedFootage = 46,
    MESSAGE_OpenBrowseSelection = 47,
    MESSAGE_RateCommunityMedia = 48,
    MESSAGE_ToggleMessenger = 49,
    MESSAGE_FE_TOS_Response = 50,
    MESSAGE_FE_ConfirmTOSResponse = 51,
    MESSAGE_KickPlayer = 52,
    MESSAGE_ViewTOS = 53,
    MESSAGE_SetSmartPhoneState = 54,
    MESSAGE_SmartPhoneSelection = 55,
    MESSAGE_FE_GoBack = 56,
    MESSAGE_ViewGamercard = 57,
    MESSAGE_FE_OptionPressed = 58,
    MESSAGE_FE_OpenReplay = 59,
    MESSAGE_FE_CloseReplay = 60,
    MESSAGE_FE_RemoveReplayPhoto = 61,
    MESSAGE_FE_RemoveReplayVideo = 62,
    MESSAGE_FE_ReplaceReplayPhoto = 63,
    MESSAGE_FE_ReplaceReplayVideo = 64,
    MESSAGE_FE_ViewProfile = 65,
    MESSAGE_FE_ViewProfileFromGuide = 66,
    MESSAGE_FE_GetGameInviteDetails = 67,
    MESSAGE_FE_GameInviteResponse = 68,
    MESSAGE_FE_TriggerPhotoDownload = 69,
    MESSAGE_FE_OpenMaxDownloadedPhotoPopup = 70,
    MESSAGE_FE_OpenMaxDownloadedFootagePopup = 71,
    MESSAGE_FE_TriggerThumbnailDownload = 72,
    MESSAGE_FE_TriggerVideoDownload = 73,
    MESSAGE_FE_OpenOTSLeaderboard = 74,
    MESSAGE_FE_GetNextLeaderboard = 75,
    MESSAGE_FE_GetPreviousLeaderboard = 76,
    MESSAGE_FE_ErrorFromGuide = 77,
    MESSAGE_CAC_OpenCAC = 78,
    MESSAGE_ChangeSkaterProfile = 79,
    MESSAGE_FreeSkateTypeChosen = 80,
    MESSAGE_ConvertPrivateSession = 81,
    MESSAGE_DestructiveActionConfirmed = 82,
    MESSAGE_CancelSignIn = 83,
    MESSAGE_SignInFailedCallback = 84,
    MESSAGE_SetupRenderToWeb = 85,
    MESSAGE_SetupPhotoToWeb = 86,
    MESSAGE_MessengerClosed = 87,
    MESSAGE_FE_ConfirmGameInvite = 88,
    MESSAGE_FE_ClearGameInvite = 89,
    MESSAGE_MoviePlay = 90,
    MESSAGE_MovieStop = 91,
    MESSAGE_MovieExit = 92,
    MESSAGE_ViewMedia = 93,
    MESSAGE_MessengerJoinGame = 94,
    MESSAGE_OnlineDiscEjected = 95,
    MESSAGE_OnlineEnterReplay = 96,
    MESSAGE_OnlineExitReplay = 97,
    MESSAGE_Count = 98,
};

/// Base of the messages sent to the flow state machine (FlowMan::SendMessage): a reference-counted
/// object (Net::Ptr) tagged with its StateMessageType. The derived classes add the message
/// parameters.
class StateMessage : public Sk8::Net::PtrBase
{
public:
    StateMessageType mType;

    // 0x829F04F0
    StateMessage(StateMessageType type) : mType(type) { }
};

/// Starts the Adidas offer of download slot mSlot.
class StateMessage_AdidasOffer : public StateMessage
{
public:
    int mSlot;

    // 0x829F0548
    StateMessage_AdidasOffer(int slot) : StateMessage(MESSAGE_Adidas), mSlot(slot) { }
};

/// The player cancelled the online sign-in.
class StateMessage_CancelSignIn : public StateMessage
{
public:
    // 0x82C3DAD8
    StateMessage_CancelSignIn() : StateMessage(MESSAGE_CancelSignIn) { }
};

/// Cancels the current upload.
class StateMessage_CancelUpload : public StateMessage
{
public:
    // 0x838E5F90
    StateMessage_CancelUpload() : StateMessage(MESSAGE_CancelUpload) { }
};

/// The current challenge is complete.
class StateMessage_ChallengeComplete : public StateMessage
{
public:
    // 0x82FAEC80
    StateMessage_ChallengeComplete() : StateMessage(MESSAGE_ChallengeComplete) { }
};

/// Leaves the online game of the current challenge.
class StateMessage_ChallengeLeaveGame : public StateMessage
{
public:
    // 0x82FAECE0
    StateMessage_ChallengeLeaveGame() : StateMessage(MESSAGE_ChallengeLeaveGame) { }
};

/// Switches to another challenge (type and key).
class StateMessage_ChangeChallenge : public StateMessage
{
public:
    Sk8::Net::ChallengeType mChallengeType;
    unsigned __int64 mChallengeKey;

    // 0x82C3D678
    StateMessage_ChangeChallenge(Sk8::Net::ChallengeType type, unsigned __int64 challengeKey)
    : StateMessage(MESSAGE_ChangeChallenge), mChallengeType(type), mChallengeKey(challengeKey)
    {
    }
};

/// Changes the skater profile.
class StateMessage_ChangeSkaterProfile : public StateMessage
{
public:
    // 0x838EDFF0
    StateMessage_ChangeSkaterProfile() : StateMessage(MESSAGE_ChangeSkaterProfile) { }
};

/// Closes the front-end popup.
class StateMessage_ClosePopup : public StateMessage
{
public:
    // 0x82C3D958
    StateMessage_ClosePopup() : StateMessage(MESSAGE_ClosePopup) { }
};

/// Closes the smartphone menu.
class StateMessage_CloseSmartPhone : public StateMessage
{
public:
    // 0x82C3D9B8
    StateMessage_CloseSmartPhone() : StateMessage(MESSAGE_CloseSmartPhone) { }
};

/// Converts the private online session.
class StateMessage_ConvertPrivateSession : public StateMessage
{
public:
    // 0x838F00A0
    StateMessage_ConvertPrivateSession() : StateMessage(MESSAGE_ConvertPrivateSession) { }
};

/// The player confirmed a destructive action.
class StateMessage_DestructiveActionConfirmed : public StateMessage
{
public:
    // 0x838F0150
    StateMessage_DestructiveActionConfirmed() : StateMessage(MESSAGE_DestructiveActionConfirmed) { }
};

/// Downloads online content (screenshot, replay or video) into a slot.
class StateMessage_DownloadContent : public StateMessage
{
public:
    Sk8::Net::ContentType mContentType;
    int mContentSlot;
    Sk8::Net::Ptr<Sk8::Net::IDownloadable> mDownloadable;

    // 0x82CD6260
    StateMessage_DownloadContent()
    : StateMessage(MESSAGE_DownloadContent), mContentType(Sk8::Net::CT_Unknown), mContentSlot(-1)
    {
    }
};

/// Enters the boot flow, with or without the splash screens.
class StateMessage_EnterBootFlow : public StateMessage
{
public:
    bool mShowSplash;

    // 0x82BF84C8
    StateMessage_EnterBootFlow(bool showSplash)
    : StateMessage(MESSAGE_EnterBootFlow), mShowSplash(showSplash)
    {
    }
};

/// Enters the debug front end.
class StateMessage_EnterDebugFE : public StateMessage
{
public:
    // 0x829F05B0
    StateMessage_EnterDebugFE() : StateMessage(MESSAGE_EnterDebugFE) { }
};

/// Enters the game.
class StateMessage_EnterGame : public StateMessage
{
public:
    // 0x82BF8598
    StateMessage_EnterGame() : StateMessage(MESSAGE_EnterGame) { }
};

/// Enters the main front end, optionally skipping the loading screen.
class StateMessage_EnterMainFE : public StateMessage
{
public:
    bool mSkipLoading;

    // 0x82BF8530
    StateMessage_EnterMainFE() : StateMessage(MESSAGE_EnterMainFE), mSkipLoading(false) { }
};

/// Enters the main front end with the smartphone open.
class StateMessage_EnterMainFE_OpenSmartPhone : public StateMessage
{
public:
    // 0x82C3DA78
    StateMessage_EnterMainFE_OpenSmartPhone() : StateMessage(MESSAGE_EnterMainFE_OpenSmartPhone) { }
};

/// Enters online play (sign-in, silent or not, cancellable or not).
class StateMessage_EnterOnline : public StateMessage
{
public:
    bool mSilentLogin;
    bool mAllowCancel;

    // 0x82BF8458
    StateMessage_EnterOnline()
    : StateMessage(MESSAGE_EnterOnline), mSilentLogin(false), mAllowCancel(true)
    {
    }
};

/// Starts an online game: challenge type and key (invalid by default), world file (DIST_Suburbs by
/// default) and the quick match, private and ranked flags.
class StateMessage_EnterOnlineGame : public StateMessage
{
public:
    Sk8::Net::ChallengeType mChallengeType;
    unsigned __int64 mChallengeKey;
    eastl::basic_string<char,eastl::allocator> mWorldFile;
    bool mDevVersion;
    bool mIsQuickMatch;
    bool mIsPrivate;
    bool mIsRanked;

    // 0x82C07728
    StateMessage_EnterOnlineGame()
    : StateMessage(MESSAGE_EnterOnlineGame), mChallengeType(Sk8::Net::Challenge_Invalid),
      mChallengeKey((unsigned __int64)-1), mWorldFile("DIST_Suburbs"), mDevVersion(false),
      mIsQuickMatch(false), mIsPrivate(false), mIsRanked(true)
    {
    }
};

/// Enters the replay viewer, with the character recipes to load and a position.
class StateMessage_EnterReplay : public StateMessage
{
public:
    eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> mRecipesToLoad;
    float mPosX;
    float mPosY;
    float mPosZ;

    // 0x838F16D8
    StateMessage_EnterReplay() : StateMessage(MESSAGE_EnterReplay) { }
};

/// Exits the demo.
class StateMessage_ExitDemo : public StateMessage
{
public:
    StateMessage_ExitDemo();
};

/// Exits the replay viewer.
class StateMessage_ExitReplay : public StateMessage
{
public:
    // 0x838EE688
    StateMessage_ExitReplay() : StateMessage(MESSAGE_ExitReplay) { }
};

/// Front end: clears the pending game invite.
class StateMessage_FE_ClearGameInvite : public StateMessage
{
public:
    // 0x838E71D0
    StateMessage_FE_ClearGameInvite() : StateMessage(MESSAGE_FE_ClearGameInvite) { }
};

/// Front end: closes the replay.
class StateMessage_FE_CloseReplay : public StateMessage
{
public:
    // 0x838EE738
    StateMessage_FE_CloseReplay() : StateMessage(MESSAGE_FE_CloseReplay) { }
};

/// Front end: asks the player to confirm a game invite.
class StateMessage_FE_ConfirmGameInvite : public StateMessage
{
public:
    Sk8::Net::GameInvite mGameInvite;

    // 0x82C3D4D8
    StateMessage_FE_ConfirmGameInvite(Sk8::Net::GameInvite gameInvite)
    : StateMessage(MESSAGE_FE_ConfirmGameInvite), mGameInvite(gameInvite)
    {
    }
};

/// Front end: the player confirmed the terms of service answer.
class StateMessage_FE_ConfirmTOSResponse : public StateMessage
{
public:
    bool mTOSRejected;

    // 0x838E7290
    StateMessage_FE_ConfirmTOSResponse() : StateMessage(MESSAGE_FE_ConfirmTOSResponse) { }
};

/// Front end: an action started from the Xbox Guide failed (loading a profile, a video or Skate
/// TV).
class StateMessage_FE_ErrorFromGuide : public StateMessage
{
public:
    /// What failed to load.
    enum GuideError
    {
        GE_LOAD_PROFILE = 0,
        GE_LOAD_VIDEO = 1,
        GE_LOAD_SKATE_TV = 2,
    };

    StateMessage_FE_ErrorFromGuide::GuideError mError;

    // 0x8383BAB8
    StateMessage_FE_ErrorFromGuide(StateMessage_FE_ErrorFromGuide::GuideError err)
    : StateMessage(MESSAGE_FE_ErrorFromGuide), mError(err)
    {
    }
};

/// Front end: the player accepted or declined the game invite of mUserName.
class StateMessage_FE_GameInviteResponse : public StateMessage
{
public:
    eastl::fixed_string<char,32,0,eastl::allocator> mUserName;
    bool mAccepted;

    // 0x838F0A50
    StateMessage_FE_GameInviteResponse() : StateMessage(MESSAGE_FE_GameInviteResponse) { }
};

/// Front end: requests the details of the game invite of mUserId.
class StateMessage_FE_GetGameInviteDetails : public StateMessage
{
public:
    __int64 mUserId;

    // 0x838F0960
    StateMessage_FE_GetGameInviteDetails() : StateMessage(MESSAGE_FE_GetGameInviteDetails) { }
};

/// Front end: shows the next leaderboard.
class StateMessage_FE_GetNextLeaderboard : public StateMessage
{
public:
    // 0x838EF6E0
    StateMessage_FE_GetNextLeaderboard() : StateMessage(MESSAGE_FE_GetNextLeaderboard) { }
};

/// Front end: shows the previous leaderboard.
class StateMessage_FE_GetPreviousLeaderboard : public StateMessage
{
public:
    // 0x838EF630
    StateMessage_FE_GetPreviousLeaderboard() : StateMessage(MESSAGE_FE_GetPreviousLeaderboard) { }
};

/// Front end: goes back one screen.
class StateMessage_FE_GoBack : public StateMessage
{
public:
    // 0x838EF4D0
    StateMessage_FE_GoBack() : StateMessage(MESSAGE_FE_GoBack) { }
};

/// Front end: opens the Own The Spot leaderboard of a challenge.
class StateMessage_FE_OpenOTSLeaderboard : public StateMessage
{
public:
    unsigned __int64 mChallengeKey;

    // 0x83837528
    StateMessage_FE_OpenOTSLeaderboard(unsigned __int64 challengeKey)
    : StateMessage(MESSAGE_FE_OpenOTSLeaderboard), mChallengeKey(challengeKey)
    {
    }
};

/// Front end: opens a replay.
class StateMessage_FE_OpenReplay : public StateMessage
{
public:
    StateMessage_FE_OpenReplay();
};

/// Front end: removes a replay photo.
class StateMessage_FE_RemoveReplayPhoto : public StateMessage
{
public:
    // 0x838EFD38
    StateMessage_FE_RemoveReplayPhoto() : StateMessage(MESSAGE_FE_RemoveReplayPhoto) { }
};

/// Front end: removes a replay video.
class StateMessage_FE_RemoveReplayVideo : public StateMessage
{
public:
    // 0x838EFE00
    StateMessage_FE_RemoveReplayVideo() : StateMessage(MESSAGE_FE_RemoveReplayVideo) { }
};

/// Front end: replaces a replay photo.
class StateMessage_FE_ReplaceReplayPhoto : public StateMessage
{
public:
    // 0x838EFC88
    StateMessage_FE_ReplaceReplayPhoto() : StateMessage(MESSAGE_FE_ReplaceReplayPhoto) { }
};

/// Front end: replaces a replay video.
class StateMessage_FE_ReplaceReplayVideo : public StateMessage
{
public:
    StateMessage_FE_ReplaceReplayVideo();
};

/// Front end: the player accepted or declined the terms of service.
class StateMessage_FE_TOS_Response : public StateMessage
{
public:
    bool mAccepted;

    // 0x82C3DA18
    StateMessage_FE_TOS_Response() : StateMessage(MESSAGE_FE_TOS_Response) { }
};

/// Front end: shows the profile of user mUserId.
class StateMessage_FE_ViewProfile : public StateMessage
{
public:
    __int64 mUserId;
    char mProfileName[33];

    StateMessage_FE_ViewProfile(__int64 userId, const char *profileName);

    // 0x83839CC0
    StateMessage_FE_ViewProfile() : StateMessage(MESSAGE_FE_ViewProfile) { }
};

/// Front end: shows a profile picked in the Xbox Guide, optionally going to its footage.
class StateMessage_FE_ViewProfileFromGuide : public StateMessage
{
public:
    __int64 mUserId;
    bool mGoToFootage;
    char mProfileName[33];

    // 0x8383BB78
    StateMessage_FE_ViewProfileFromGuide(__int64 peerId, const char *name, bool gotoFootage)
    : StateMessage(MESSAGE_FE_ViewProfileFromGuide), mUserId(peerId), mGoToFootage(gotoFootage)
    {
        rw::core::stdc::StringnCopy(mProfileName, name, sizeof(mProfileName));
    }
};

/// Finds an online game to watch, with a spectator mode filter.
class StateMessage_FindAndWatchGame : public StateMessage
{
public:
    Sk8::Net::SpectatorModeFilter mFilter;

    // 0x82CD60F8
    StateMessage_FindAndWatchGame(Sk8::Net::SpectatorModeFilter filter)
    : StateMessage(MESSAGE_FindAndWatchGame), mFilter(filter)
    {
    }
};

/// Finds the next online game to watch, with a spectator mode filter.
class StateMessage_FindAndWatchNextGame : public StateMessage
{
public:
    Sk8::Net::SpectatorModeFilter mFilter;

    // 0x82C3D6E0
    StateMessage_FindAndWatchNextGame(Sk8::Net::SpectatorModeFilter filter)
    : StateMessage(MESSAGE_FindAndWatchNextGame), mFilter(filter)
    {
    }
};

/// The player chose a private or public free skate.
class StateMessage_FreeSkateTypeChosen : public StateMessage
{
public:
    bool mIsPrivate;

    // 0x838F0200
    StateMessage_FreeSkateTypeChosen(bool isPrivate)
    : StateMessage(MESSAGE_FreeSkateTypeChosen), mIsPrivate(isPrivate)
    {
    }
};

/// Joins game mGameRef of lobby mLobbyRef as a participant or a spectator.
class StateMessage_JoinGame : public StateMessage
{
public:
    int mLobbyRef;
    int mGameRef;
    bool mIsParticipant;
    char mUserName[32];
    Sk8::Net::SpectatorModeFilter mFilter;

    // 0x82C3D5A0
    StateMessage_JoinGame(int lobby, int game, bool isParticipant, const char *userName, Sk8::Net::SpectatorModeFilter filter)
    : StateMessage(MESSAGE_JoinGame), mLobbyRef(lobby), mGameRef(game), mIsParticipant(isParticipant),
      mFilter(filter)
    {
        if (userName != NULL)
            rw::core::stdc::StringnCopy(mUserName, userName, sizeof(mUserName));
        else
            mUserName[0] = '\0';
    }
};

/// Joins the game of user mUserId.
class StateMessage_JoinGameByUserId : public StateMessage
{
public:
    __int64 mUserId;
    bool mIsParticipant;

    // 0x82C3D3A8
    StateMessage_JoinGameByUserId(__int64 userId, bool isParticipant)
    : StateMessage(MESSAGE_JoinGameByUserId), mUserId(userId), mIsParticipant(isParticipant)
    {
    }
};

/// Joins the game of a game invite.
class StateMessage_JoinGameInvite : public StateMessage
{
public:
    Sk8::Net::GameInvite mGameInvite;

    // 0x82C3D410
    StateMessage_JoinGameInvite(Sk8::Net::GameInvite gameInvite)
    : StateMessage(MESSAGE_JoinGameInvite), mGameInvite(gameInvite)
    {
    }
};

/// Kicks player mPeerId out of the online game.
class StateMessage_KickPlayer : public StateMessage
{
public:
    __int64 mPeerId;

    // 0x83839D70
    StateMessage_KickPlayer() : StateMessage(MESSAGE_KickPlayer) { }
};

/// Starts the memory card boot flow.
class StateMessage_Memcard_BootFlow : public StateMessage
{
public:
    StateMessage_Memcard_BootFlow();
};

/// The memory card boot flow is complete (results of the boot checks).
class StateMessage_Memcard_BootFlow_Complete : public StateMessage
{
public:
    RealmcIface::BootupCheckResults mBootResults;

    // 0x838F20D0
    StateMessage_Memcard_BootFlow_Complete() : StateMessage(MESSAGE_Memcard_BootFlow_Complete) { }
};

/// A profile signed in during the memory card boot flow.
class StateMessage_Memcard_BootFlow_SignedIn : public StateMessage
{
public:
    // 0x838F2180
    StateMessage_Memcard_BootFlow_SignedIn() : StateMessage(MESSAGE_Memcard_BootFlow_SignedIn) { }
};

/// Lists all profiles on the memory card.
class StateMessage_Memcard_List_All_Profiles : public StateMessage
{
public:
    StateMessage_Memcard_List_All_Profiles();
};

/// A memory card operation is complete (its flow and result).
class StateMessage_Memcard_Operation_Complete : public StateMessage
{
public:
    EA::Memcard::MemcardEntryState mFlowType;
    EA::Memcard::MemcardTaskResult mResult;

    // 0x82C3D7B0
    StateMessage_Memcard_Operation_Complete()
    : StateMessage(MESSAGE_Memcard_Operation_Complete), mFlowType(EA::Memcard::MEMCARD_NONE),
      mResult(EA::Memcard::MEMCARD_RESULT_NONE)
    {
    }
};

/// Shows the memory card profile list.
class StateMessage_Memcard_Profile_List : public StateMessage
{
public:
    // 0x82C3D820
    StateMessage_Memcard_Profile_List() : StateMessage(MESSAGE_Memcard_Profile_List) { }
};

/// Starts a memory card flow at an entry state, on a file.
class StateMessage_Memcard_Start_Flow : public StateMessage
{
public:
    EA::Memcard::MemcardEntryState mEntryState;
    EA::Memcard::IMemcardFile *mMemcardFile;

    // 0x82C3D748
    StateMessage_Memcard_Start_Flow() : StateMessage(MESSAGE_Memcard_Start_Flow), mMemcardFile(NULL) { }
};

/// The messenger was closed.
class StateMessage_MessengerClosed : public StateMessage
{
public:
    StateMessage_MessengerClosed();
};

/// Joins the game of user mUserId from the messenger, optionally saving first.
class StateMessage_MessengerJoinGame : public StateMessage
{
public:
    bool mDoManualSave;
    __int64 mUserId;
    bool mIsParticipant;

    // 0x83839E20
    StateMessage_MessengerJoinGame(bool doManualSave, __int64 userId, bool isParticipant)
    : StateMessage(MESSAGE_MessengerJoinGame), mDoManualSave(doManualSave), mUserId(userId),
      mIsParticipant(isParticipant)
    {
    }
};

/// Exits the movie.
class StateMessage_MovieExit : public StateMessage
{
public:
    // 0x838F0390
    StateMessage_MovieExit() : StateMessage(MESSAGE_MovieExit) { }
};

/// Plays the movie.
class StateMessage_MoviePlay : public StateMessage
{
public:
    // 0x838F0500
    StateMessage_MoviePlay() : StateMessage(MESSAGE_MoviePlay) { }
};

/// Stops the movie.
class StateMessage_MovieStop : public StateMessage
{
public:
    // 0x838F0440
    StateMessage_MovieStop() : StateMessage(MESSAGE_MovieStop) { }
};

/// Plays a non-interactive sequence.
class StateMessage_NIS : public StateMessage
{
public:
    // 0x83836840
    StateMessage_NIS() : StateMessage(MESSAGE_NIS) { }
};

/// Front end: the option button was pressed.
class StateMessage_NotifyOptionPressed : public StateMessage
{
public:
    // 0x838EF9B0
    StateMessage_NotifyOptionPressed() : StateMessage(MESSAGE_FE_OptionPressed) { }
};

/// The disc was ejected during online play.
class StateMessage_OnlineDiscEjected : public StateMessage
{
public:
    StateMessage_OnlineDiscEjected();
};

/// Enters the replay viewer during online play.
class StateMessage_OnlineEnterReplay : public StateMessage
{
public:
    // 0x838F05B0
    StateMessage_OnlineEnterReplay() : StateMessage(MESSAGE_OnlineEnterReplay) { }
};

/// Exits the replay viewer during online play.
class StateMessage_OnlineExitReplay : public StateMessage
{
public:
    // 0x838EE7E8
    StateMessage_OnlineExitReplay() : StateMessage(MESSAGE_OnlineExitReplay) { }
};

/// Smartphone: opens the browse selection.
class StateMessage_OpenBrowseSelection : public StateMessage
{
public:
    // 0x838EF850
    StateMessage_OpenBrowseSelection() : StateMessage(MESSAGE_OpenBrowseSelection) { }
};

/// Opens create-a-character with a command.
class StateMessage_OpenCAC : public StateMessage
{
public:
    int mCommand;

    // 0x83835280
    StateMessage_OpenCAC(int command) : StateMessage(MESSAGE_CAC_OpenCAC), mCommand(command) { }
};

/// Opens the popup saying that no more footage can be downloaded.
class StateMessage_OpenMaxDownloadedFootagePopup : public StateMessage
{
public:
    StateMessage_OpenMaxDownloadedFootagePopup();
};

/// Opens the popup saying that no more photos can be downloaded.
class StateMessage_OpenMaxDownloadedPhotoPopup : public StateMessage
{
public:
    StateMessage_OpenMaxDownloadedPhotoPopup();
};

/// Smartphone: opens media browsing.
class StateMessage_OpenMediaBrowsing : public StateMessage
{
public:
    // 0x838EFB28
    StateMessage_OpenMediaBrowsing() : StateMessage(MESSAGE_OpenMediaBrowsing) { }
};

/// Smartphone: opens my uploaded footage.
class StateMessage_OpenMyMediaUploadedFootage : public StateMessage
{
public:
    // 0x83835BD0
    StateMessage_OpenMyMediaUploadedFootage() : StateMessage(MESSAGE_OpenMyMediaUploadedFootage) { }
};

/// Smartphone: opens my uploaded photos.
class StateMessage_OpenMyMediaUploadedPhotos : public StateMessage
{
public:
    // 0x83835C80
    StateMessage_OpenMyMediaUploadedPhotos() : StateMessage(MESSAGE_OpenMyMediaUploadedPhotos) { }
};

/// Opens front-end popup mPopup.
class StateMessage_OpenPopup : public StateMessage
{
public:
    Sk8::FE::eSk8FEPopup mPopup;

    // 0x82C3D8F0
    StateMessage_OpenPopup(Sk8::FE::eSk8FEPopup popup) : StateMessage(MESSAGE_OpenPopup), mPopup(popup) { }
};

/// Opens the smartphone menu (online match setup, my media, from progression).
class StateMessage_OpenSmartPhone : public StateMessage
{
public:
    Sk8::BackEndState_Sidekick::eSidekickMainOptionState mSmartPhoneState;
    bool mGoToOnlineMatchSetup;
    bool mGoToMyMedia;
    bool mFromProgression;

    // 0x82C3D880
    StateMessage_OpenSmartPhone()
    : StateMessage(MESSAGE_OpenSmartPhone), mGoToOnlineMatchSetup(false), mGoToMyMedia(false),
      mFromProgression(false)
    {
    }
};

/// Smartphone: opens the uploaded photos.
class StateMessage_OpenUploadedPhotos : public StateMessage
{
public:
    // 0x838EFFF0
    StateMessage_OpenUploadedPhotos() : StateMessage(MESSAGE_OpenUploadedPhotos) { }
};

/// Smartphone: rates community media.
class StateMessage_RateCommunityMedia : public StateMessage
{
public:
    // 0x838EFBD8
    StateMessage_RateCommunityMedia() : StateMessage(MESSAGE_RateCommunityMedia) { }
};

/// The replay data is loaded.
class StateMessage_ReplayDataLoaded : public StateMessage
{
public:
    // 0x838F1628
    StateMessage_ReplayDataLoaded() : StateMessage(MESSAGE_ReplayDataLoaded) { }
};

/// Shows the replay view.
class StateMessage_ReplayView : public StateMessage
{
public:
    StateMessage_ReplayView();
};

/// Restarts the current challenge.
class StateMessage_RestartChallenge : public StateMessage
{
public:
    // 0x838EE468
    StateMessage_RestartChallenge() : StateMessage(MESSAGE_RestartChallenge) { }
};

/// Sets the smartphone menu state, with a key code.
class StateMessage_SetSmartPhoneState : public StateMessage
{
public:
    Sk8::BackEndState_Sidekick::eSidekickMainOptionState mSmartPhoneState;
    int mKeycode;

    // 0x838EF7A0
    StateMessage_SetSmartPhoneState() : StateMessage(MESSAGE_SetSmartPhoneState) { }
};

/// Sets up uploading a photo to the web.
class StateMessage_SetupPhotoToWeb : public StateMessage
{
public:
    // 0x838EEA50
    StateMessage_SetupPhotoToWeb() : StateMessage(MESSAGE_SetupPhotoToWeb) { }
};

/// Sets up uploading a rendered video to the web.
class StateMessage_SetupRenderToWeb : public StateMessage
{
public:
    // 0x838EE9A0
    StateMessage_SetupRenderToWeb() : StateMessage(MESSAGE_SetupRenderToWeb) { }
};

/// The online sign-in failed.
class StateMessage_SignInFailedCallback : public StateMessage
{
public:
    // 0x82C3DB38
    StateMessage_SignInFailedCallback() : StateMessage(MESSAGE_SignInFailedCallback) { }
};

/// An entry of the smartphone menu was selected.
class StateMessage_SmartPhoneSelection : public StateMessage
{
public:
    int mSelectedIndex;

    // 0x838EF900
    StateMessage_SmartPhoneSelection() : StateMessage(MESSAGE_SmartPhoneSelection) { }
};

/// Starts a new party play challenge.
class StateMessage_StartNewPartyPlayChallenge : public StateMessage
{
public:
    // 0x838EE220
    StateMessage_StartNewPartyPlayChallenge() : StateMessage(MESSAGE_StartNewPartyPlayChallenge) { }
};

/// World streaming stalled.
class StateMessage_StreamingStalled : public StateMessage
{
public:
    // 0x83836938
    StateMessage_StreamingStalled() : StateMessage(MESSAGE_StreamingStalled) { }
};

/// Teleports the skater to a named location.
class StateMessage_TeleportToLocation : public StateMessage
{
public:
    char mLocation[128];

    // 0x83835FD0
    StateMessage_TeleportToLocation(const char *location)
    : StateMessage(MESSAGE_TeleportLocation)
    {
        rw::core::stdc::StringCopy(mLocation, location);
    }

    const rw::math::vpu::Matrix44Affine &GetTransform() const;
};

/// Teleports the skater to a transform, with a foot forward.
class StateMessage_TeleportToPosition : public StateMessage
{
    rw::math::vpu::Matrix44Affine mTransform;
    Sk8::Skater::FootForward mFootForward;

public:
    // 0x82E51618
    StateMessage_TeleportToPosition(const rw::math::vpu::Matrix44Affine &transform, Sk8::Skater::FootForward footForward)
    : StateMessage(MESSAGE_TeleportPosition), mTransform(transform), mFootForward(footForward)
    {
    }

    // 0x82C1AE38
    const rw::math::vpu::Matrix44Affine &GetTransform() const { return mTransform; }
    // 0x82C1AE48
    const Sk8::Skater::FootForward GetFootForward() const { return mFootForward; }
};

/// Opens or closes the messenger.
class StateMessage_ToggleMessenger : public StateMessage
{
public:
    // 0x838EF420
    StateMessage_ToggleMessenger() : StateMessage(MESSAGE_ToggleMessenger) { }
};

/// The transition manager is loading.
class StateMessage_TransitionManagerLoading : public StateMessage
{
public:
    // 0x82FC6228
    StateMessage_TransitionManagerLoading() : StateMessage(MESSAGE_TransitionManagerLoading) { }
};

/// Starts downloading a photo.
class StateMessage_TriggerPhotoDownload : public StateMessage
{
public:
    // 0x838EEB60
    StateMessage_TriggerPhotoDownload() : StateMessage(MESSAGE_FE_TriggerPhotoDownload) { }
};

/// Starts downloading a thumbnail.
class StateMessage_TriggerThumbnailDownload : public StateMessage
{
public:
    StateMessage_TriggerThumbnailDownload();
};

/// Starts downloading a video.
class StateMessage_TriggerVideoDownload : public StateMessage
{
public:
    // 0x838EFEB0
    StateMessage_TriggerVideoDownload() : StateMessage(MESSAGE_FE_TriggerVideoDownload) { }
};

/// Uploads a file (mUploadable).
class StateMessage_UploadFile : public StateMessage
{
public:
    Sk8::Net::Ptr<Sk8::Net::IUploadable> mUploadable;

    // 0x82CD6160
    StateMessage_UploadFile() : StateMessage(MESSAGE_UploadFile) { }
};

/// Uploads a character recipe.
class StateMessage_UploadRecipe : public StateMessage
{
public:
    StateMessage_UploadRecipe();
};

/// Shows a gamercard.
class StateMessage_ViewGamercard : public StateMessage
{
public:
    // 0x838EF580
    StateMessage_ViewGamercard() : StateMessage(MESSAGE_ViewGamercard) { }
};

/// Shows a media item.
class StateMessage_ViewMedia : public StateMessage
{
public:
    // 0x838EFA78
    StateMessage_ViewMedia() : StateMessage(MESSAGE_ViewMedia) { }
};

/// Shows the terms of service.
class StateMessage_ViewTOS : public StateMessage
{
public:
    // 0x83837478
    StateMessage_ViewTOS() : StateMessage(MESSAGE_ViewTOS) { }
};

/// States of the flow state machine.
enum StateType
{
    STATE_Invalid = -1,
    STATE_Begin = 0,
    STATE_GameRootFlow = 0,
    STATE_MainGameFlow = 1,
    STATE_OnlineSignIn = 2,
    STATE_OnlineGame = 3,
    STATE_OnlineUpload = 4,
    STATE_OnlineDownload = 5,
    STATE_OnlinePlayNow = 6,
    STATE_OnlineRecentSkaters = 7,
    STATE_OnlineAdidas = 8,
    STATE_OnlineRecipe = 9,
    STATE_OnlineSkateTV = 10,
    STATE_OnlineAchievements = 11,
    STATE_OnlineMovie = 12,
    STATE_Loading = 13,
    STATE_BootFlow = 14,
    STATE_DebugFE = 15,
    STATE_MainFE = 16,
    STATE_GameUnload = 17,
    STATE_GodIntro = 18,
    STATE_Memcard = 19,
    STATE_Memcard_BootFlow = 20,
    STATE_Memcard_SaveFlow = 21,
    STATE_CAC = 22,
    STATE_Memcard_ReplaySaveFlow = 23,
    STATE_Memcard_PhotoSaveFlow = 24,
    STATE_Memcard_OnlinePhotoSaveFlow = 25,
    STATE_Memcard_OnlineFootageSaveFlow = 26,
    STATE_Memcard_AutoSaveFlow = 27,
    STATE_Memcard_LoadFlow = 28,
    STATE_Memcard_ReplayLoadFlow = 29,
    STATE_Memcard_PhotoLoadFlow = 30,
    STATE_Memcard_OnlinePhotoLoadFlow = 31,
    STATE_Memcard_OnlineFootageLoadFlow = 32,
    STATE_Memcard_AutoLoadFlow = 33,
    STATE_Memcard_FindEntryFlow = 34,
    STATE_Memcard_LoadAllHeaders = 35,
    STATE_Memcard_LoadAllMediaThumbConversionFlow = 36,
    STATE_Memcard_LoadAllReplayHeadersFlow = 37,
    STATE_Memcard_LoadAllOnlinePhotoFlow = 38,
    STATE_Memcard_Delete = 39,
    STATE_Memcard_Delete_Profile_And_Data_Flow = 40,
    STATE_Memcard_ChangeDevice = 41,
    STATE_SmartPhone = 42,
    STATE_Messenger = 43,
    STATE_ViewTOS = 44,
    STATE_OnlineLeaderboard = 45,
    STATE_OnlineProfile = 46,
    STATE_PlayHistory = 47,
    STATE_Replay = 48,
    STATE_End = 49,
    STATE_Count = 49,
};

/// Free skate type the player picked.
enum eFreeskateTypeSelected
{
    eFTS_NONE = 0,
    eFTS_PRIVATE = 1,
    eFTS_PUBLIC = 2,
};

/// Smartphone screen to return to.
enum ePreviousState
{
    EPS_Invalid = 0,
    EPS_Idle = 1,
    EPS_MusicHome = 2,
    EPS_MediaHome = 3,
    EPS_CommunityHome = 4,
    EPS_OnlineHomepage = 5,
    EPS_CommunityPhoto = 6,
    EPS_CommunityVideo = 7,
    EPS_ViewPhoto = 8,
    EPS_OnlineMenu = 9,
    EPS_PublicChallengeSelect = 10,
    EPS_PrivateChallengeSelect = 11,
    EPS_FreeSkateSelect = 12,
    EPS_SkateTV = 13,
    SK8_ONLINE(EPS_LobbyBrowser = 14,)   ///< PC: the lobby browser (port/online/game/browser.cpp)
};

/// Screens of the smartphone menu.
enum eSmartphoneScreens
{
    eSMARTPHONE_SCREEN_MusicHome = 0,
    eSMARTPHONE_SCREEN_MusicPlaylistEdit = 1,
    eSMARTPHONE_SCREEN_MediaHome = 2,
    eSMARTPHONE_SCREEN_IncomingCalls = 3,
    eSMARTPHONE_SCREEN_OnlineHome = 4,
    eSMARTPHONE_SCREEN_MatchSelect = 5,
    eSMARTPHONE_SCREEN_ChallengeSelect = 6,
    eSMARTPHONE_SCREEN_EventSelect = 7,
    eSMARTPHONE_SCREEN_LocationSelect = 8,
    eSMARTPHONE_SCREEN_PlayHistory = 9,
    eSMARTPHONE_SCREEN_CommunityHome = 10,
    eSMARTPHONE_SCREEN_BrowseCommunityMedia = 11,
    eSMARTPHONE_SCREEN_LeaderboardHome = 12,
    eSMARTPHONE_SCREEN_MyProfile = 13,
    eSMARTPHONE_SCREEN_CommunityPhotos = 14,
    eSMARTPHONE_SCREEN_CommunityVideos = 15,
    eSMARTPHONE_SCREEN_SkateTV = 16,
    eSMARTPHONE_SCREEN_Leaderboard = 17,
    eSMARTPHONE_SCREEN_ProfilePhotos = 18,
    eSMARTPHONE_SCREEN_ProfileVideos = 19,
    eSMARTPHONE_SCREEN_ProfileStats = 20,
    eSMARTPHONE_SCREEN_MediaOnline = 21,
    eSMARTPHONE_SCREEN_OnlineGame = 22,
    eSMARTPHONE_SCREEN_BrowseMyPhotos = 23,
    eSMARTPHONE_SCREEN_BrowseMyVideos = 24,
    eSMARTPHONE_SCREEN_ReplaceOnlinePhoto = 25,
    eSMARTPHONE_SCREEN_OTSLeaderboard = 26,
    eSMARTPHONE_SCREEN_Count = 27,
};

/// Null message pointer (const in the binary: ...@@3V?$Ptr@VStateMessage@Flow@Sk8@@@Net@2@B).
extern const Sk8::Net::Ptr<StateMessage> NULL_MSG;

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_FLOWMESSAGES_H
