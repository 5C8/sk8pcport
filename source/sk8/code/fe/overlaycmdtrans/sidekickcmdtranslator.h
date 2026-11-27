// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::SidekickCmdTranslator: Apt command translator of the Sidekick (phone) overlay.

#ifndef FE_OVERLAYCMDTRANS_SIDEKICKCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_SIDEKICKCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FESidekick" object: calls, messenger, media files, online state, best skaters.
class SidekickCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetMainOptionState;
    static AptNativeFunction *psMethod_GetIsMessengerOn;
    static AptNativeFunction *psMethod_SetMessengerOn;
    static AptNativeFunction *psMethod_SetMessengerOff;
    static AptNativeFunction *psMethod_GetIsProfileOn;
    static AptNativeFunction *psMethod_GetIsProfileOnMessenger;
    static AptNativeFunction *psMethod_GetMessengerBarText;
    static AptNativeFunction *psMethod_ExitSidekick;
    static AptNativeFunction *psMethod_GetIsRoot;
    static AptNativeFunction *psMethod_SetIsRoot;
    static AptNativeFunction *psMethod_GetSelected;
    static AptNativeFunction *psMethod_SetSelected;
    static AptNativeFunction *psMethod_GetOnlineGameType;
    static AptNativeFunction *psMethod_SetOnlineGameType;
    static AptNativeFunction *psMethod_GetOnlineChallengeType;
    static AptNativeFunction *psMethod_SetOnlineChallengeType;
    static AptNativeFunction *psMethod_GetNumTrickChallenges;
    static AptNativeFunction *psMethod_GetTrickChallenge;
    static AptNativeFunction *psMethod_GetNumRaceChallenges;
    static AptNativeFunction *psMethod_GetRaceChallenge;
    static AptNativeFunction *psMethod_GetNumOnlineChallenges;
    static AptNativeFunction *psMethod_GetOnlineChallenge;
    static AptNativeFunction *psMethod_GetOnlineFreeskateChallenge;
    static AptNativeFunction *psMethod_NotifyRankedEventSelected;
    static AptNativeFunction *psMethod_NotifyMyProfileSelected;
    static AptNativeFunction *psMethod_NotifyExternalProfileSelected;
    static AptNativeFunction *psMethod_OpenReplayPhoto;
    static AptNativeFunction *psMethod_OpenReplayVideo;
    static AptNativeFunction *psMethod_OpenReplayFMV;
    static AptNativeFunction *psMethod_GetNumFriends;
    static AptNativeFunction *psMethod_GetNumMessages;
    static AptNativeFunction *psMethod_GetShowNumMessages;
    static AptNativeFunction *psMethod_GetQuickMatchText;
    static AptNativeFunction *psMethod_NotifySelection;
    static AptNativeFunction *psMethod_NotifySelectionString;
    static AptNativeFunction *psMethod_NotifyPopupOpen;
    static AptNativeFunction *psMethod_ResetSidekickSelected;
    static AptNativeFunction *psMethod_GetNumberOfMyReplayVideos;
    static AptNativeFunction *psMethod_GetNameOfMyReplayVideoSelected;
    static AptNativeFunction *psMethod_GetNumberOfMyPhotoVideos;
    static AptNativeFunction *psMethod_GetNameOfMyPhotoVideoSelected;
    static AptNativeFunction *psMethod_GetNameOfMediaSelected;
    static AptNativeFunction *psMethod_GetNumberOfLocations;
    static AptNativeFunction *psMethod_GetLocationString;
    static AptNativeFunction *psMethod_GetEventName;
    static AptNativeFunction *psMethod_GetIsConnected;
    static AptNativeFunction *psMethod_GetIsHomepageReady;
    static AptNativeFunction *psMethod_GetIsHomepageShown;
    static AptNativeFunction *psMethod_SetIsHomepageShown;
    static AptNativeFunction *psMethod_GetBestOverallSkaterName;
    static AptNativeFunction *psMethod_GetBestRaceSkaterName;
    static AptNativeFunction *psMethod_GetBestTrickSkaterName;
    static AptNativeFunction *psMethod_GetTVSkaterName;
    static AptNativeFunction *psMethod_IsHomepageFocusOnMenu;
    static AptNativeFunction *psMethod_LockInputs;
    static AptNativeFunction *psMethod_UnlockInputs;
    static AptNativeFunction *psMethod_GetCurrentTrickLevel;
    static AptNativeFunction *psMethod_GetNextTrickLevel;
    static AptNativeFunction *psMethod_GetPointsToNextTrickLevel;
    static AptNativeFunction *psMethod_GetCurrentRaceLevel;
    static AptNativeFunction *psMethod_GetNextRaceLevel;
    static AptNativeFunction *psMethod_GetPointsToNextRaceLevel;
    static AptNativeFunction *psMethod_GetFileUserName;
    static AptNativeFunction *psMethod_GetFileViews;
    static AptNativeFunction *psMethod_GetFileVotes;
    static AptNativeFunction *psMethod_GetFileRating;
    static AptNativeFunction *psMethod_GetFileLocalizedDateString;
    static AptNativeFunction *psMethod_SetDialogueReplayType;
    static AptNativeFunction *psMethod_GetLocalizedFileUserName;
    static AptNativeFunction *psMethod_GetLocalizedFileViews;
    static AptNativeFunction *psMethod_GetLocalizedFileVotes;
    static AptNativeFunction *psMethod_GetLocalizedFileRating;
    static AptNativeFunction *psMethod_GetLocalizedDate;
    static AptNativeFunction *psMethod_GetFileLocalizedSlot;
    static AptNativeFunction *psMethod_GetLocalizedNameOfMediaSelected;
    static AptNativeFunction *psMethod_OpenSidekickPopupDialogue;
    static AptNativeFunction *psMethod_GetIsOnlineGame;
    static AptNativeFunction *psMethod_GetOnlineGameLocation;
    static AptNativeFunction *psMethod_GetOnlineGameEventName;
    static AptNativeFunction *psMethod_GetOnlineGameDescription;
    static AptNativeFunction *psMethod_GetShowHostOptions;
    static AptNativeFunction *psMethod_GetShowChallengeSelectScreen;
    static AptNativeFunction *psMethod_GetShowMyMediaScreen;
    static AptNativeFunction *psMethod_ResetShowMyMediaScreen;
    static AptNativeFunction *psMethod_ResetShowChallengeSelectScreen;
    static AptNativeFunction *psMethod_RefreshIncomingCalls;
    static AptNativeFunction *psMethod_GetNumberIncomingCalls;
    static AptNativeFunction *psMethod_GetIncomingCall;
    static AptNativeFunction *psMethod_PlayIncomingCall;
    static AptNativeFunction *psMethod_GetIsIncomingCallFromProgression;
    static AptNativeFunction *psMethod_GetLastPlayedCallIndex;
    static AptNativeFunction *psMethod_GetIsCallPlaying;
    static AptNativeFunction *psMethod_OpenMediaReplayNotify;
    static AptNativeFunction *psMethod_OpenMediaPhotoNotify;
    static AptNativeFunction *psMethod_OpenDLMediaReplayNotify;
    static AptNativeFunction *psMethod_OpenDLMediaPhotoNotify;
    static AptNativeFunction *psMethod_OpenBCMediaReplayNotify;
    static AptNativeFunction *psMethod_OpenBCMediaPhotoNotify;
    static AptNativeFunction *psMethod_OpenSharedReplayNotify;
    static AptNativeFunction *psMethod_OpenSharedPhotoNotify;
    static AptNativeFunction *psMethod_GetCurrentBrowsingState;
    static AptNativeFunction *psMethod_OpenMediaFMVNotify;
    static AptNativeFunction *psMethod_GetFMVName;
    static AptNativeFunction *psMethod_GetMediaDeletionReload;
    static AptNativeFunction *psMethod_ResetMediaDeletionReload;
    static AptNativeFunction *psMethod_PrepareBrowsingForState;
    static AptNativeFunction *psMethod_OpenBrowsebcvideosPopup;
    static AptNativeFunction *psMethod_OpenBrowsebcphotosPopup;
    static AptNativeFunction *psMethod_RateMedia;
    static AptNativeFunction *psMethod_PrepareDownloadedMediaFootageScreen;
    static AptNativeFunction *psMethod_PrepareDownloadedMediaPhotoScreen;
    static AptNativeFunction *psMethod_OpenBrowseCommunityMedia;
    static AptNativeFunction *psMethod_OpenSharedMediaSelection;
    static AptNativeFunction *psMethod_GetScreenToLoad;
    static AptNativeFunction *psMethod_GetProfileScreenToLoad;
    static AptNativeFunction *psMethod_ShouldIgnoreIncomingCalls;
    static AptNativeFunction *psMethod_GetIsPartyPlay;
    static AptNativeFunction *psMethod_SetupBCMedia;
    static AptNativeFunction *psMethod_ShutdownBCMedia;
    static AptNativeFunction *psMethod_GetLocationImageSwf;

    SidekickCmdTranslator()
    : AptBaseCmdTranslator("FESidekick")
    {
    }

    virtual ~SidekickCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetMainOptionState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsMessengerOn(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetMessengerOn(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetMessengerOff(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsProfileOn(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsProfileOnMessenger(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMessengerBarText(AptValue *pThis, int nParams);

    static AptValue *sMethod_ExitSidekick(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsRoot(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetIsRoot(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSelected(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetSelected(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOnlineGameType(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetOnlineGameType(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOnlineChallengeType(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetOnlineChallengeType(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumTrickChallenges(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTrickChallenge(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumRaceChallenges(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRaceChallenge(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumOnlineChallenges(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOnlineChallenge(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOnlineFreeskateChallenge(AptValue *pThis, int nParams);

    static AptValue *sMethod_NotifyRankedEventSelected(AptValue *pThis, int nParams);

    static AptValue *sMethod_NotifyMyProfileSelected(AptValue *pThis, int nParams);

    static AptValue *sMethod_NotifyExternalProfileSelected(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenReplayPhoto(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenReplayVideo(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenReplayFMV(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumFriends(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumMessages(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetShowNumMessages(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetQuickMatchText(AptValue *pThis, int nParams);

    static AptValue *sMethod_NotifySelection(AptValue *pThis, int nParams);

    static AptValue *sMethod_NotifySelectionString(AptValue *pThis, int nParams);

    static AptValue *sMethod_NotifyPopupOpen(AptValue *pThis, int nParams);

    static AptValue *sMethod_ResetSidekickSelected(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumberOfMyReplayVideos(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNameOfMyReplayVideoSelected(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumberOfMyPhotoVideos(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNameOfMyPhotoVideoSelected(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNameOfMediaSelected(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumberOfLocations(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocationString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetEventName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsConnected(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsHomepageReady(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsHomepageShown(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetIsHomepageShown(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBestOverallSkaterName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBestRaceSkaterName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBestTrickSkaterName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTVSkaterName(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsHomepageFocusOnMenu(AptValue *pThis, int nParams);

    static AptValue *sMethod_LockInputs(AptValue *pThis, int nParams);

    static AptValue *sMethod_UnlockInputs(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentTrickLevel(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNextTrickLevel(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPointsToNextTrickLevel(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentRaceLevel(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNextRaceLevel(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPointsToNextRaceLevel(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFileUserName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFileViews(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFileVotes(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFileRating(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFileLocalizedDateString(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetDialogueReplayType(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalizedFileUserName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalizedFileViews(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalizedFileVotes(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalizedFileRating(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalizedDate(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFileLocalizedSlot(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalizedNameOfMediaSelected(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenSidekickPopupDialogue(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsOnlineGame(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOnlineGameLocation(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOnlineGameEventName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOnlineGameDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetShowHostOptions(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetShowChallengeSelectScreen(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetShowMyMediaScreen(AptValue *pThis, int nParams);

    static AptValue *sMethod_ResetShowMyMediaScreen(AptValue *pThis, int nParams);

    static AptValue *sMethod_ResetShowChallengeSelectScreen(AptValue *pThis, int nParams);

    static AptValue *sMethod_RefreshIncomingCalls(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumberIncomingCalls(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIncomingCall(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayIncomingCall(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsIncomingCallFromProgression(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLastPlayedCallIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsCallPlaying(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenMediaReplayNotify(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenMediaPhotoNotify(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenDLMediaReplayNotify(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenDLMediaPhotoNotify(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenBCMediaReplayNotify(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenBCMediaPhotoNotify(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenSharedReplayNotify(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenSharedPhotoNotify(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentBrowsingState(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenMediaFMVNotify(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFMVName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMediaDeletionReload(AptValue *pThis, int nParams);

    static AptValue *sMethod_ResetMediaDeletionReload(AptValue *pThis, int nParams);

    static AptValue *sMethod_PrepareBrowsingForState(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenBrowsebcvideosPopup(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenBrowsebcphotosPopup(AptValue *pThis, int nParams);

    static AptValue *sMethod_RateMedia(AptValue *pThis, int nParams);

    static AptValue *sMethod_PrepareDownloadedMediaFootageScreen(AptValue *pThis, int nParams);

    static AptValue *sMethod_PrepareDownloadedMediaPhotoScreen(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenBrowseCommunityMedia(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenSharedMediaSelection(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetScreenToLoad(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetProfileScreenToLoad(AptValue *pThis, int nParams);

    static AptValue *sMethod_ShouldIgnoreIncomingCalls(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsPartyPlay(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetupBCMedia(AptValue *pThis, int nParams);

    static AptValue *sMethod_ShutdownBCMedia(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocationImageSwf(AptValue *pThis, int nParams);
};

extern const char *gSkaterNames[42];

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_SIDEKICKCMDTRANSLATOR_H
