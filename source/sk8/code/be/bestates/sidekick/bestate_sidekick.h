// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Sidekick back-end state: the phone-style menu (music, online, media, incoming calls).

#ifndef BE_BESTATES_SIDEKICK_BESTATE_SIDEKICK_H
#define BE_BESTATES_SIDEKICK_BESTATE_SIDEKICK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_online.h"
#include "be/be_profile.h"
#include "be/bestates/bestate.h"
#include "challenge/challengestatus.h"
#include "EASTL/hash_map.h"
#include "fe/fe_thumbnail.h"
#include "fe/online/common/homepagemanager.h"
#include "fe/online/common/leaderboardmanager.h"
#include "fe/online/common/playhistorymanager.h"
#include "fe/online/common/progressionmanager.h"
#include "fe/online/common/skatereelmanager.h"

namespace Sk8 {

/// The back-end state behind the Sidekick menu: its main options (music, online, media, incoming call),
/// the messenger and profile overlays, the online pages (leaderboard, play history, homepage, skate reel,
/// progression), the media slots and the media browsed on the server.
class BackEndState_Sidekick : public BackEndState
{
public:
    enum eSidekickMainOptionState
    {
        eSidekick_Music = 0,
        eSidekick_Online = 1,
        eSidekick_Media = 2,
        eSidekick_IncomingCall = 3,
        MAX_SIDEKICK_STATES = 4,
    };

    enum eBrowseCommunityState
    {
        eBrowse_HIGHEST_RATED_VIDEOS = 0,
        eBrowse_HIGHEST_RATED_PHOTOS = 1,
        eBrowse_MOST_POPULAR_VIDEOS = 2,
        eBrowse_MOST_POPULAR_PHOTOS = 3,
        eBrowse_MOST_RECENT_VIDEOS = 4,
        eBrowse_MOST_RECENT_PHOTOS = 5,
        eBrowse_NONE = 6,
        MAX_BROWSECOMMUNITY_STATES = 7,
    };

    enum FE_Online_TrickChallengeMapping
    {
        FE_TrickChallenge_OwnTheSpot = 0,
        FE_TrickChallenge_BestTrick = 1,
        FE_TrickChallenge_Jam = 2,
        FE_TrickChallenge_SKATE = 3,
        FE_TrickChallenge_Count = 4,
    };

    enum FE_Online_RaceChallengeMapping
    {
        FE_RaceChallenge_DeathRace = 0,
        FE_RaceChallenge_SpotRace = 1,
        FE_RaceChallenge_Count = 2,
    };

    struct sServerMediaInfo
    {
        __int64 userId;
        __int64 blobId;
        __int64 thumbnailId;
        char userName[32];
        int views;
        int votes;
        float rating;

        // 0x838EF360 (userId and thumbnailId are left uninitialized)
        sServerMediaInfo() : views(0), votes(0), rating(0.0f) { userName[0] = '\0'; blobId = 0; }
    };

    enum eScreenState
    {
        INTRO = 0,
        MAIN = 1,
        POPUP = 2,
        OUTRO = 3,
    };

    static const int NUM_MEDIA_TO_GET = 21;

    BackEndState_Sidekick();
    virtual ~BackEndState_Sidekick();

    virtual void OnEnter();
    virtual void OnUpdate(unsigned int dT);
    virtual void OnLeave();
    virtual void OnGainFocus();
    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    int GetSidekickState() const { return mSidekickState; }
    void SetSidekickState(BackEndState_Sidekick::eSidekickMainOptionState sidekickState) { mSidekickState = sidekickState; }

    int GetSelectedIndex(const eastl::basic_string<char,eastl::allocator> &screenName) const;
    void SetSelectedIndex(const eastl::basic_string<char,eastl::allocator> &screenName, int selectedIndex);
    void ResetSelectedIndex();

    bool IsMessengerOn() const { return mMessengerOn; }
    void SetMessengerOn(bool messengerOn) { mMessengerOn = messengerOn; }

    bool IsProfileOn() const { return mProfileOn; }

    bool GetIsRoot() const { return mIsRoot; }
    void SetIsRoot(bool isRoot) { mIsRoot = isRoot; }

    bool GetGoToChallengeSelectScreen() const { return mGoToChallengeSelectScreen; }
    void SetGoToChallengeSelectScreen(bool flag) { mGoToChallengeSelectScreen = flag; }

    bool GetGoToMyMediaScreen() const { return mGoToMyMediaScreen; }
    void SetGoToMyMediaScreen(bool flag) { mGoToMyMediaScreen = flag; }

    void RankedEventSelected();

    virtual void Show(bool bShow);

    FE::eMessageType GetCurrentMessageType() { return mCurrentMessageType; }
    void SetCurrentMessageType(FE::eMessageType messageType) { mCurrentMessageType = messageType; }

    void UpdateMessengerBar(BE::eOnlineConnectionState connectionState);
    void SwitchSidekickSubScreen(const char *screenName);
    void OpenProfile();
    void CloseProfile();
    void SwitchProfileScreen(const char *screenName);

    void PrepareBrowsingForState(BackEndState_Sidekick::eBrowseCommunityState browseState);
    BackEndState_Sidekick::eBrowseCommunityState GetCurrentBrowsingState() { return mCurrentBrowsingState; }
    void SetCurrentBrowsingState(BackEndState_Sidekick::eBrowseCommunityState newState) { mCurrentBrowsingState = newState; }
    void ResetCurrentBrowsingState() { mCurrentBrowsingState = eBrowse_NONE; }

    // Popups.
    void OpenBrowseCommunityVideosPopup();
    void OpenBrowseCommunityPhotosPopup();
    void RateMedia();
    void ResetCommunityMenu();
    void OpenOneSongPopup();
    void OpenSavePlaylistPopup();
    void OpenSignInPromptPopup();
    void OpenXboxProfileChoicePopup(const char *name);
    void OpenHomepagePhotoChoicePopup(const char *name);
    void OpenHomepageVideoChoicePopup(const char *name);
    void OpenMyProfilePhotoPopup();
    void OpenMyProfileNoPhotoPopup();
    void OpenExternalProfilePhotoPopup();
    void OpenMyProfileVideoPopup();
    void OpenMyProfileNoVideoPopup();
    void OpenExternalProfileVideoPopup();
    void OpenExternalProfileNoMediaPopup();
    void OpenStartOnlineChallengePopup();
    void OpenConvertPrivateSessionPopup();
    void OpenConfirmDestructiveActionPopup();
    void OpenStartFreeskatePopup();
    void OpenChangeUnrankedGamePopup();
    void OpenNeedMorePlayersPopup();
    void OpenDeletingMediaPopup();
    void CloseDeletingMediaPopup();

    void HighlightLT();
    void HighlightRT();
    void RefreshPlaylist();
    void SavePlaylist();

    // Media slots.
    void EnterPhotoSlotSelectionMode();
    void EnterTransitionFromSlotsToPhoto();
    void OpenBrowseCommunitySubscreen();
    void OpenBrowseCommunityMedia();
    void OpenSharedMediaSelection();
    void SetupSlotReplace(int slot, int selectedIndex) { mSelectedMediaSlot = slot; mSelectedMediaIndex = selectedIndex; }
    int GetSelectedMediaSlot() { return mSelectedMediaSlot; }
    int GetSelectedMediaIndex() { return mSelectedMediaIndex; }

    void OpenCannotViewGamerCardForUserPopup();
    void OpenUserCannotPlayOnlinePopup();
    void OpenCannotSendMessageToUserPopup();
    void OpenCannotViewContentPopup();

    // The online pages' managers.
    FE::LeaderboardManager &GetLeaderboardManager() { return mLeaderboard; }
    FE::PlayHistoryManager *GetPlayHistoryManager() { return &mPlayHistory; }
    FE::HomepageManager *GetHomepageManager() { return &mHomePage; }
    FE::SkateReelManager *GetSkateReelManager() { return &mSkateReelPage; }
    FE::ProgressionManager *GetProgressionManager() { return &mOnlineProgMan; }

    void SetMediaSelectedIndex(int index) { mMediaSelectedIndex = index; }
    int GetMediaSelectedIndex() { return mMediaSelectedIndex; }
    void SetMediaSelectedRating(int rating) { mMediaSelectedRating = rating; }
    int GetMediaSelectedRating() { return mMediaSelectedRating; }

    static void SidekickPopupReplayCallback(int popupId, int buttonIndex, void *pObject);
    static void SidekickPopupPhotoCallback(int popupId, int buttonIndex, void *pObject);
    static void SidekickPopupDLReplayCallback(int popupId, int buttonIndex, void *pObject);
    static void SidekickPopupDLPhotoCallback(int popupId, int buttonIndex, void *pObject);
    static void SidekickPopupFMVCallback(int popupId, int buttonIndex, void *pObject);
    static void SidekickPopupPhotoSlotCallback(int popupId, int buttonIndex, void *pObject);
    static void BrowseCommunityVideosPopupCallback(int popupId, int buttonIndex, void *pObject);
    static void BrowseCommunityPhotosPopupCallback(int popupId, int buttonIndex, void *pObject);

    void ShowOnlineLoadingIcon();
    void RemoveOnlineLoadingIcon();
    void SetupMyMediaScreen(BE::ProfileBackEnd::eBrowserMode mode);

    void SetMediaDeletionReload(bool reload) { mMediaDeletionReload = reload; }
    bool GetMediaDeletionReload() { return mMediaDeletionReload; }
    void ResetMediaDeletionReload() { mMediaDeletionReload = false; }
    void DeleteSetMediaIndex(int mode);

    void CloseOnlinePopup();
    void MarkOnlinePopupClosed() { mOnlinePopupId = -1; }

    // Media found on the server (browse community).
    void SetServerMediaInfo(unsigned int index, __int64 userId, __int64 blobId, __int64 thumbnailId, const char *name, int views, int votes, float rating);
    void ResetServerMediaInfo();
    // The asserts below report the original header's line numbers.
#line 263
    __int64 GetServerMediaCreatorID(unsigned int index) { XCORE_ASSERT(index < mServerMediaInfo.size()); return mServerMediaInfo[index].userId; }
    __int64 GetServerMediaBlobID(unsigned int index) { XCORE_ASSERT(index < mServerMediaInfo.size()); return mServerMediaInfo[index].blobId; }
    __int64 GetServerMediaThumbnailBlobID(unsigned int index) { XCORE_ASSERT(index < mServerMediaInfo.size()); return mServerMediaInfo[index].thumbnailId; }
    int GetServerMediaBlobIDSlotsFilled();
    const char *GetServerMediaCreator(unsigned int index) { XCORE_ASSERT(index < mServerMediaInfo.size()); return mServerMediaInfo[index].userName; }
    int GetServerMediaViews(unsigned int index) { XCORE_ASSERT(index < mServerMediaInfo.size()); return mServerMediaInfo[index].views; }
    int GetServerMediaVotes(unsigned int index) { XCORE_ASSERT(index < mServerMediaInfo.size()); return mServerMediaInfo[index].votes; }
    float GetServerMediaRating(unsigned int index) { XCORE_ASSERT(index < mServerMediaInfo.size()); return mServerMediaInfo[index].rating; }

    void GoLeft(BackEndState_Sidekick::eSidekickMainOptionState newState);
    void GoRight(BackEndState_Sidekick::eSidekickMainOptionState newState);

    const char *GetScreenToLoad() { return mScreenToLoad; }
    const char *GetProfileScreenToLoad() { return mProfileScreenToLoad; }

    bool IsProfileOnMessenger() const { return mProfileOnMessenger; }
    void SetProfileOnMessenger(bool flag) { mProfileOnMessenger = flag; }

    void UpdateTimerText(const char *text);
    bool ShouldIgnoreIncomingCalls();

    void CreateVideoThumbnailToSidekick(const void *data, unsigned int dataSize);
    void *GetVideoThumbnail() { return mVideoThumbnailData; }
    unsigned int GetVideoThumbnailSize() { return mVideoThumbnailDataSize; }
    void DeleteVideoThumbnailFromSidekick();

    bool GetIsIncomingCallFromProgression() { return mIsIncomingCallFromProgression; }
    void SetIsIncomingCallFromProgression(bool flag) { mIsIncomingCallFromProgression = flag; }

    void SetupBCMedia();
    void PrepareDownloadedMediaPhotoScreen();
    void PrepareDownloadedMediaFootageScreen();
    void OpenMediaPhotoNotify();
    void OpenMediaReplayNotify();
    void RefreshMediaThumbnails();
    void SetSidekickCategoryText(const char *text);

protected:
    void RequestGoRight();
    void RequestGoLeft();
    void ExitConfirm();
    void Exit();
    void DoAction();
private:
    void CallActionScript(FE::eASCall asFunc);
    void OnScreenReady(int screenId);
    void OpenScreen();
    static void OnScreenIntroCallBack(int screenId, void *pObject);
    static void ErrorPopupCallback(int screenId, int buttonIndex, void *pObject);
    static void RankedEventCallback(int screenId, int buttonIndex, void *pObject);
    static void XboxProfileChoiceCallback(int screenId, int buttonIndex, void *pObject);
    static void HomepageMediaChoiceCallback(int screenId, int buttonIndex, void *pObject);
    static void MyProfilePhotosCallback(int popupId, int buttonIndex, void *pObject);
    static void MyProfileNoPhotosCallback(int popupId, int buttonIndex, void *pObject);
    static void MyProfileVideosCallback(int popupId, int buttonIndex, void *pObject);
    static void ExternalProfilePhotosCallback(int popupId, int buttonIndex, void *pObject);
    static void ExternalProfileVideosCallback(int popupId, int buttonIndex, void *pObject);
    static void SavePlaylistCallback(int popupId, int buttonIndex, void *pObject);
    static void StartOnlineChallengeCallback(int popupId, int buttonIndex, void *pObject);
    static void ConvertPrivateSessionCallback(int popupId, int buttonIndex, void *pObject);
    static void ConfirmDestructiveActionCallback(int popupId, int buttonindex, void *pObject);
    static void StartFreeskateCallback(int popupId, int buttonindex, void *pObject);
    static void ChangeUnrankedGameCallback(int popupId, int buttonindex, void *pObject);
    static void SignInPromptCallback(int popupId, int buttonIndex, void *pObject);
    static void PopupClosedCallback(int screenId, int buttonIndex, void *pObject);
    static void ViewReplayCheck(int popupId, int buttonIndex, void *pObject);
    void ToggleMessenger();
    void GoBack();
    void NotifySelection();
    void NotifyMiscPressed();

private:
    BackEndState_Sidekick::eSidekickMainOptionState mSidekickState;
    bool mMessengerOn;
    bool mProfileOn;
    bool mProfileOnMessenger;
    bool mIsRoot;
    bool mGoToChallengeSelectScreen;
    bool mGoToMyMediaScreen;
    char mScreenToLoad[256];
    char mProfileScreenToLoad[256];
    eastl::hash_map<eastl::basic_string<char,eastl::allocator>,int,eastl::hash<eastl::basic_string<char,eastl::allocator> >,eastl::equal_to<eastl::basic_string<char,eastl::allocator> >,eastl::allocator,0> mSelectedIndexMap;
    int mNumScreens;
    unsigned int mSwitchModeTimer;
    BackEndState_Sidekick::eScreenState mSidekickScreenState;
    static const unsigned int sSwitchModeDelay;
    FE::eMessageType mCurrentMessageType;
    FE::LeaderboardManager mLeaderboard;
    FE::PlayHistoryManager mPlayHistory;
    FE::HomepageManager mHomePage;
    FE::SkateReelManager mSkateReelPage;
    FE::ProgressionManager mOnlineProgMan;
    int mMediaSelectedIndex;
    int mMediaSelectedRating;
    bool mMediaDeletionReload;
    int mOnlinePopupId;
    int mDeletingMediaPopupId;
    int mSelectedMediaSlot;
    int mSelectedMediaIndex;
    eastl::basic_string<char,eastl::allocator> mMediaFileName;
    BackEndState_Sidekick::eBrowseCommunityState mCurrentBrowsingState;
    eastl::vector<BackEndState_Sidekick::sServerMediaInfo,eastl::allocator> mServerMediaInfo;
    void *mVideoThumbnailData;
    unsigned int mVideoThumbnailDataSize;
    bool mIsIncomingCallFromProgression;
    eastl::basic_string<char,eastl::allocator> mCurrentScreenName;
};

const char *GetOnlineChallengeName(Net::ChallengeType netChallengeType);

const char *GetOnlineChallengeDesc(Net::ChallengeType netChallengeType);

const char *GetOnlineChallengeName(Challenge::eChallengeTypes sk8ChallengeType);

const char *GetOnlineChallengeDesc(Challenge::eChallengeTypes sk8ChallengeType);

extern sOnlineChallengeTemplates gOnlineTrickChallengeTemplates[4];
extern sOnlineChallengeTemplates gOnlineRaceChallengeTemplates[2];

} // namespace Sk8

#endif // BE_BESTATES_SIDEKICK_BESTATE_SIDEKICK_H
