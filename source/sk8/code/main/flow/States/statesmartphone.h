// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateSmartPhone: the online flow state behind the in-game smartphone menus.

#ifndef MAIN_FLOW_STATES_STATESMARTPHONE_H
#define MAIN_FLOW_STATES_STATESMARTPHONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"
#include "main/modules/debugfe.h"

namespace Sk8 {
namespace Flow {

class Manager;

} // namespace Flow

namespace Net {

class OutputEvent;
class OutputEvent_FriendList;
class OutputEvent_PlayersSkatingWith;

} // namespace Net

namespace Flow {

/// Predicate that finds a location name (string pointer) equal to mLocation.
struct FindLocation
{
private:
    const char *mLocation;

public:
    FindLocation(const char *location);

    bool operator()(const eastl::basic_string<char,eastl::allocator> *loc) const;
};

/// Runs the smartphone's online pages: sign-in, home page, play now and custom matches, community footage,
/// leaderboards (also on the street, OTS), uploads and the memory card flows they need.
class StateSmartPhone : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 42,
    };

    /// Options of the smartphone pages, and the kinds of sign-in error.
    enum eOnlineHomePageOptions
    {
        eOHPO_QUICK_MATCH = 0,
        eOHPO_UNRANKED_QUICK_MATCH = 1,
        eOHPO_CUSTOM_MATCH = 2,
        eOHPO_COMMUNITY = 3,
        eOHPO_NEWS = 4,
        eOHPO_MAX = 5,
    };

    enum eOnlineHomePageNewsOptions
    {
        eOHPNO_ANNOUNCEMENTS = 0,
        eOHPNO_TV = 1,
        eOHPNO_OVERALL_PROFILE = 2,
        eOHPNO_TRICK_PROFILE = 3,
        eOHPNO_RACE_PROFILE = 4,
        eOHPNO_REPLAY = 5,
        eOHPNO_PHOTO = 6,
        eOHPNO_MAX = 7,
    };

    enum eOnlineMatchSelectOptions
    {
        eOMSO_RANKED = 0,
        eOMSO_UNRANKED = 1,
        eOMSO_FREESKATE = 2,
        eOMSO_MAX = 3,
    };

    enum eOnlineRankedChallengeSelectOptions
    {
        eORCSO_TRICK = 0,
        eORCSO_RACE = 1,
        eORCSO_RANKED_HISTORY = 2,
        eORCSO_MAX = 3,
    };

    enum eOnlineUnrankedChallengeSelectOptions
    {
        eOUCSO_PUBLIC_TRICK = 0,
        eOUCSO_PUBLIC_RACE = 1,
        eOUCSO_PRIVATE_TRICK = 2,
        eOUCSO_PRIVATE_RACE = 3,
        eOUCSO_UNRANKED_HISTORY = 4,
        eOUCSO_MAX = 5,
    };

    enum eCommunityHomePageOptions
    {
        eCHPO_FOOTAGE = 0,
        eCHPO_TV = 1,
        eCHPO_LEADERBOARD = 2,
        eCHPO_MY_PROFILE = 3,
        eCHPO_MAX = 4,
    };

    enum eCommunityFootageSelectOptions
    {
        eCFSO_VIDEOS1 = 0,
        eCFSO_PHOTOS1 = 1,
        eCFSO_VIDEOS2 = 2,
        eCFSO_PHOTOS2 = 3,
        eCFSO_VIDEOS3 = 4,
        eCFSO_PHOTOS3 = 5,
        eCFSO_MAX = 6,
    };

    enum eCommunityLeaderboardsSelectOptions
    {
        eCLSO_OVERALL = 0,
        eCLSO_TRICK = 1,
        eCLSO_RACE = 2,
        eCLSO_OTS = 3,
        eCLSO_MAX = 4,
    };

    enum eSiginErrorType
    {
        eSET_NoError = 0,
        eSET_ConnectionError = 1,
        eSET_SignInError = 2,
    };

    /// One media slot of the player's online profile: the uploaded blob and whether the slot is used.
    struct sSlotStatus
    {
        __int64 blobId;
        bool isUsed;

        // 0x82C1F0E8
        sSlotStatus()
        : isUsed(false)
        {
        }
    };

    static const char *gSmartphoneScreens[27];
private:
    Sk8::BackEndState_Sidekick::eSidekickMainOptionState mSmartPhoneState;
    bool mAutoSaveComplete;
    eSmartphoneScreens mCurrentScreen;
    bool mScreenLoaded;
    bool mMessengerOpen;
    bool mSelectionPending;
    int mSelectedIndex;
    bool mGoBack;
    bool mCloseBackpack;
    bool mIsKicked;
    int mSignInErrorCode;
    StateSmartPhone::eSiginErrorType mSignInErrorType;
    bool mIsIdle;
    bool mIsExitSubStateAndTransitToIdle;
    bool mDoSignIn;
    bool mAllowCancelSignIn;
    bool mAnnouncementsOpen;
    bool mDestructiveActionConfirmed;
    Sk8::Net::SpectatorModeFilter mSkateTVFilter;
    bool mStartPrivateGame;
    eFreeskateTypeSelected mFreeSkateType;
    bool mViewTOS;
    bool mSwitchingSmartPhoneStates;
    Sk8::Net::Ptr<Sk8::Net::IPresenceHandle> mPresenceHandler;
    bool mHomepageComponentReady[7];
    int mPopupId;
    int mConnectingPopupId;
    int mTopPhotoTransactionId;
    int mTopReplayTransactionId;
    int mReelTRPhotoTransactionId;
    int mReelTRReplayTransactionId;
    int mReelTDPhotoTransactionId;
    int mReelTDReplayTransactionId;
    int mReelMRPhotoTransactionId;
    int mReelMRReplayTransactionId;
    int mGetVideoThumbnailBlobTransactionId;
    int mNumPictures;
    Sk8::Net::ContentType mCurrentContentType;
    static const int NUM_MEDIA_TO_GET;
    static const int MAX_ONLINE_SLOT_SIZE;
    eastl::vector<StateSmartPhone::sSlotStatus,eastl::allocator> mPhotoSlots;
    eastl::vector<StateSmartPhone::sSlotStatus,eastl::allocator> mReplaySlots;
    bool mWaitForRenderToWeb;
    bool mTriggerRenderToWeb;
    bool mTriggerPhotoToWeb;
    bool mRenderWebWaitVideo;
    bool mBrowseCommunitySelectionScreen;
    bool mBrowsingCommunityMedia;
    bool mStartPhotoDownload;
    bool mShowMaxDownloadedPhotoPopup;
    bool mShowMaxDownloadedFootagePopup;
    bool mStartThumbnailDownload;
    bool mStartVideoDownload;
    bool mFromOnline;
    bool mOpenReplay;
    bool mStartMemCardFlow;
    bool mRating;
    int mGotoCACCommand;
    Sk8::Net::Ptr<StateMessage_Memcard_Start_Flow> mpMemcardMsg;
    Sk8::Net::Ptr<StateMessage_UploadFile> mpUploadFileMsg;
    bool mViewProfile;
    __int64 mUserId;
    char mProfileName[32];
    bool mViewMedia;
    bool mViewGamerCard;
    Sk8::Net::GameInvite mGameInvite;
    ePreviousState mPreviousState;
    unsigned __int64 mOTSChallengeKey;
    bool mTosRejected;
    bool mCreateAccountFailed;
    bool mViewProfileFromGuide;
    bool mGotoProfileFootage;
    bool mIsEnteringOnlineGame;
    bool mIsEnteringReplayGame;
    bool mErrorJoiningGame;
    bool mOnlineDiscReadError;
    bool mOpenUploadedPhotos;
    bool mWaitingToOpenUploadedPhotos;
    bool mOpenMyMediaUploadedPhotos;
    bool mOpenMyMediaUploadedFootage;
    bool mFromProgression;
    bool mDoUpload;
    bool mOptionPressed;

public:
    // 0x82C741F0
    virtual StateType GetType() const
    {
        return STATE_SmartPhone;
    }

    virtual const char *GetName() const
    {
        return "StateSmartPhone";
    }

    StateSmartPhone(Manager *manager);

    void DoActivateSmartPhone();

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void OnEnterState();

    virtual void OnLeaveState();

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    virtual void OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &msg, __int64 srcId);

private:
    void SmartPhoneIdle(EventType event);

    void FileUploadState(EventType event);

    void DownloadContentState(EventType event);

    void AdidasState(EventType event);

    void UploadRecipeState(EventType);

    void PlayNowState(EventType event);

    void SmartPhoneOnline(EventType event);

    void SmartPhoneOffline(EventType event);

    void MusicHome(EventType event);

    void MediaHome(EventType event);

    void MessengerOpen(EventType event);

    void ConnectOnline(EventType event);

    void SignInSubState(EventType event);

    void MatchTypeSelect(EventType event);

    void ChallengeTypeSelect(EventType event);

    void EventTypeSelect(EventType event);

    void LocationSelectUnranked(EventType event);

    void LocationSelectFreeskate(EventType event);

    void PlayHistory(EventType event);

    void CommunityHome(EventType event);

    void BrowseCommunityMedia(EventType event);

    void CommunityPhotos(EventType event);

    void CommunityVideos(EventType event);

    void FindGameForSkateTV(EventType event);

    void SkateTV(EventType event);

    void LeaderboardHome(EventType event);

    void Leaderboard(EventType event);

    void OTSLeaderboard(EventType event);

    void MyProfile(EventType event);

    void HomepageNews(EventType event);
    SK8_ONLINE(void LobbyBrowser(EventType event);)   // PC (port/online/game/browser.cpp): the public games, joined from a list
    void HomepageNewsProfile(EventType event);

    void AnnouncementsOpen(EventType event);

    void OnlineGame(EventType event);

    void OnlineGameLocationSelect(EventType event);

    void OnlineGameNewChallengeSelect(EventType event);

    void OnlineGameChallengeLocationSelect(EventType event);

    void MediaOnline(EventType event);

    void IncomingCalls(EventType event);

    void RenderToWebWait(EventType event);

    void PhotoToWebWait(EventType event);

    void RenderToWebSignIn(EventType event);

    void PhotoToWebSignIn(EventType event);

    void RenderToWebSignInWait(EventType event);

    void PhotoToWebSignInWait(EventType event);

    void DownloadingMediaState(EventType event);

    void ViewPhotos(EventType event);

    void ViewVideos(EventType event);

    void MediaSignInSubState(EventType event);

    void WaitForLocalSave(EventType event);

    void InCAC(EventType event);

    void MemcardState(EventType event);

    void ProfileOpenFromMedia(EventType event);

    void ProfileOpenFromOnline(EventType event);

    void LoadScreen(eSmartphoneScreens screen, bool ignoreCheck);

    void TransitionToRootScreen();

    void TransitionToMemcardState();

    void ExitSubStateAndTransitionToIdle();

    void LoadCommunityMedia(const Sk8::Net::OutputEvent &event);

    void OnOpenSmartPhone();

    void OnCloseSmartPhone();

    void HandleSigninError();

    void ProcessDestructiveAction();

    void TriggerAutoSave();

    void Reset();

    void DoSignIn(const Sk8::Net::Ptr<StateMessage> &);

    void GetFriendListSkill(const Sk8::Net::OutputEvent_FriendList &myFriendListEvent);

    void GetFriendAddedSkill(const Sk8::Net::NetUserData &data);

    void GetSkatingWithSkill(const Sk8::Net::OutputEvent_PlayersSkatingWith &skatersListEvent);

    void GetPlayerJoinSkill(const Sk8::Net::NetUserData &data);

    void RefreshHomepage();

    void GetBestOverallSkater();

    void GetBestRaceSkater();

    void GetBestTrickSkater();

    Sk8::Net::ChallengeType GetLeaderboardEventType(int);

    void GetOnlineProgressionData();

    bool FindWorldForChallenge(unsigned __int64, eastl::basic_string<char,eastl::allocator> &challengeKey);

    void GenerateWorldFileName(eastl::basic_string<char,eastl::allocator> &locationFile, const char *worldFile);

    void HandleHomepageViewGamerCard(__int64 userId);

    void OTSLeaderboardsSubState(EventType event);

    void OTSLeaderboardSignIn(EventType event);

    void OTSLeaderboardSignInWait(EventType event);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATESMARTPHONE_H
