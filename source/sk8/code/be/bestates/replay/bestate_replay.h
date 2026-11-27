// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Front-end state of the replay editor: playback, photos, saved replays, media viewing and web uploads.

#ifndef BE_BESTATES_REPLAY_BESTATE_REPLAY_H
#define BE_BESTATES_REPLAY_BESTATE_REPLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "rw/math/vpu/detail/vector3_type_inline.h"
#include "xcore/impl/assert.h"

namespace Sk8 {

/// Back-end (front-end menu) state active while a replay or photo is shown: drives the replay
/// playback controls, the extras menu (photo, save replay, render movie, my media), uploads of
/// replays and photos to the web with their slot selectors and popups, and the photo slideshow.
class BackEndState_Replay : public BackEndState
{
public:
    /// Playback direction of the replay controls (single frame or continuous).
    enum eReplayState
    {
        eReplayState_FRAME_FORWARD = 0,
        eReplayState_FRAME_REWIND = 1,
        eReplayState_FORWARD = 2,
        eReplayState_REWIND = 3,
        eReplayState_NONE = 4,
    };

    /// What is being viewed, which selects the replay bar shown: the replay buffer, an FMV, or a
    /// saved/online photo or replay.
    enum eReplayType
    {
        eReplayType_REPLAY_BUFFER = 0,
        eReplayType_FMV = 1,
        eReplayType_SAVED_ONLINE_PHOTO = 2,
        eReplayType_MYMEDIA_MYSAVEDPHOTO = 3,
        eReplayType_MYMEDIA_MYSAVEDREPLAY = 4,
        eReplayType_FOOTAGE_VIEWER = 5,
        eReplayType_VIEW_ONLINE_PHOTO = 6,
        eReplayType_TOP_PHOTO = 7,
    };

    /// Items of the replay extras menu.
    enum eStateExtrasOptions
    {
        eStateExtrasOptions_Photo = 0,
        eStateExtrasOptions_SaveReplay = 1,
        eStateExtrasOptions_RenderMovie = 2,
        eStateExtrasOptions_MyMedia = 3,
        eStateExtrasOptions_ReplayTutorial = 4,
        eStateExtrasOptions_DEBUG = 5,
        eStateExtrasOptions_Count = 6,
        eStateExtrasOptions_None = -1,
    };

    /// Answer to the render-to-web confirmation popup.
    enum eStateRTWConfirmation
    {
        eStateRTWConfirmation_None = 0,
        eStateRTWConfirmation_No = 1,
        eStateRTWConfirmation_Yes = 2,
    };

private:
    BackEndState_Replay::eReplayState mReplayState;
    BackEndState_Replay::eReplayType mReplayBarType;
    bool mShowingRatingBar;
    BackEndState_Replay::eStateExtrasOptions mLastExtrasOption;
    bool mLastUploadedFiletypeWasReplay;
    static const int MAX_RTW_SLOTS = 6;
    bool mSlotsFull[6];
    __int64 mThumbnailBlobIds[6];
    BackEndState_Replay::eStateRTWConfirmation mRTWResult;
    bool mIsAtLeftMarker;
    bool mIsAtRightMarker;
    static const int kReplayASCallMax = 256;
    char asCall_renderToWebDone[256];
    char asCall_replayPhotoUploadSelectedDone[256];
    int mLastPhotoSlotSelected;
    rw::math::vpu::Vector3 mPositionForReplay;
    int mDemoUploadStartFrame;
    int mDemoUploadEndFrame;
    bool mOpenPhotoPercentPopup;
    bool mOpenUploadingPhotoPercentPopup;
    bool mOpenReplayRenderToWebPopup;
    bool mPhotoSwitchLock;
    bool mSlideShowEnabled;
    static const int kSLIDESHOW_SWITCH_TIMEOUT = 150;
    int mSlideShowTimer;
    bool mMediaDownloadCompleteSetup;
    bool mFromLeaderboard;
    int mMediaSaveSlotSelected;
    bool mRenderBackground;
    bool mWaitingForRenderSlotSelect;

public:
    BackEndState_Replay();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnGainFocus();

    virtual bool OnMenuGetItemEnabled(int menuId, int index);

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    bool IsPlaying() const;

    // 0x83835370
    BackEndState_Replay::eReplayState GetReplayState() const
    {
        return mReplayState;
    }

    void SetReplayState(BackEndState_Replay::eReplayState);

    // 0x82C1F9C0
    BackEndState_Replay::eReplayType GetReplayBar() const
    {
        return mReplayBarType;
    }

    // 0x82BEC4C0
    void SetReplayBar(BackEndState_Replay::eReplayType state)
    {
        mReplayBarType = state;
    }

    bool GetRatingBar() const;

    // 0x838353B0
    void SetRatingBar(bool state)
    {
        mShowingRatingBar = state;
    }

    void SaveReplay(int startFrame, int endFrame);

    void RenderToWeb(int startFrame, int endFrame, int slot);

    void TakePhoto(int currentFrame);

    void SaveReplaySkaterAnim(int startFrame, int endFrame);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    // 0x83835568
    int GetLastExtrasOption()
    {
        return mLastExtrasOption;
    }

    // 0x83835578
    void SetExtrasOption(int option)
    {
        mLastExtrasOption = static_cast<BackEndState_Replay::eStateExtrasOptions>(option);
    }

    // The slot accessors keep their original lines (82-86), so the asserts report the binary's
    // __LINE__ values.
#line 82
    bool GetIsSlotFull(int index) { XCORE_ASSERT(index >= 0 && index < MAX_RTW_SLOTS); return mSlotsFull[index]; } // 0x82C1F9D0
    void SetSlot(int index, bool full) { XCORE_ASSERT(index >= 0 && index < MAX_RTW_SLOTS); mSlotsFull[index] = full; } // 0x82C1FA58
    void ResetSlots();
    __int64 GetThumbnailBlobId(int index) { XCORE_ASSERT(index >= 0 && index < MAX_RTW_SLOTS); return mThumbnailBlobIds[index]; } // 0x82C1FAC8
    void SetThumbnailBlobId(int index, __int64 blobID) { XCORE_ASSERT(index >= 0 && index < MAX_RTW_SLOTS); mThumbnailBlobIds[index] = blobID; } // 0x82C1FB50

    void SetupRenderToWeb();

    void SetupPhotoToWeb();

    void UploadSavedPhoto(int slot, bool slotFull);

    static void UploadPhotoConfirmCallback(int popupId, int index, void *pObject);

    static void UpdatePhotoUploadPopupStatus(int screenId, int buttonIndex, void *pObject);

    void SetUploadPopupText(unsigned int loc_id);

    // 0x838EEB00
    int GetLastPhotoSlotSelected()
    {
        return mLastPhotoSlotSelected;
    }

    void CloseRTWPopup();

    void OpenRTWPopup();

    void OpenRTWConfimationPopup(bool full);

    void OpenDEMORTWConfimationPopup(bool full);

    // 0x83835590
    int GetRTWConfimationResult()
    {
        return mRTWResult;
    }

    // 0x838355A0
    void SetRTWResult(BackEndState_Replay::eStateRTWConfirmation result)
    {
        mRTWResult = result;
    }

    void CloseRTWSlotSelector();

    static void ExitConfirmCallback(int popupId, int index, void *pObject);

    static void DemoRTWCallback(int popupId, int index, void *pObject);

    static void ReplayToSidekickPopupCallback(int popupId, int index, void *pObject);

    static void PhotoUploadPopupCancel(int popupId, int index, void *pObject);

    static void MaxUploadLengthExceededPopupCallback(int popupId, int index, void *pObject);

    void SetIsAtRightMarker(bool flag);

    void SetIsAtLeftMarker(bool flag);

    void ShowEncodingCancelledPopup();

    void ShowUploadingCancelledPopup();

    void ShowUploadingDonePopup();

    void ShowUploadingErrorPopup();

    static void RenderToWebCompleteCallback(int popupId, int index, void *pObject);

    void NextPhoto();

    void PrevPhoto();

    void MyProfilePhotoNextPhoto();

    void MyProfilePhotoPrevPhoto();

    void OnlineMediaPhotoNextPhoto();

    void OnlineMediaPhotoPrevPhoto();

    void DownloadedMediaPhotoNextPhoto();

    void DownloadedMediaPhotoPrevPhoto();

    // 0x82C1FBC0
    void SetLastUploadWasReplay(bool wasReplay)
    {
        mLastUploadedFiletypeWasReplay = wasReplay;
    }

    // 0x82CC7F88
    bool GetLastUploadWasReplay()
    {
        return mLastUploadedFiletypeWasReplay;
    }

    // 0x838F1578
    const rw::math::vpu::Vector3 GetInitialReplayPlayerPosition()
    {
        return mPositionForReplay;
    }

    int GetDemoStartFrame();

    int GetDemoEndFrame();

    // 0x838EEB10
    void SetOpenPhotoPercentPopup(bool openPopup)
    {
        mOpenPhotoPercentPopup = openPopup;
    }

    // 0x838EEB48
    void SetOpenReplayRenderToWebPopup(bool openPopup)
    {
        mOpenReplayRenderToWebPopup = openPopup;
    }

    // 0x838EE5D0
    void LockPhotoSwitching()
    {
        mPhotoSwitchLock = true;
        mSlideShowTimer = kSLIDESHOW_SWITCH_TIMEOUT;
    }

    // 0x82C1FBD0
    void UnlockPhotoSwitching()
    {
        mPhotoSwitchLock = false;
    }

    // 0x838EE910
    bool IsPhotoLockedState()
    {
        return mPhotoSwitchLock;
    }

    // 0x838EE980
    bool IsPhotoSwitchAllowed()
    {
        return !mPhotoSwitchLock;
    }

    // 0x838EE920
    bool IsSlideShowPhotoSwitchAllowed()
    {
        return IsPhotoSwitchAllowed() && mSlideShowTimer <= 0;
    }

    void ToggleSlideShow();

    // 0x838355B8
    void StopSlideShow()
    {
        mSlideShowEnabled = false;
    }

    // 0x838356A8
    bool GetIsSlideShowEnabled()
    {
        return mSlideShowEnabled;
    }

    void MediaDownloadCompleteSetup();

    // 0x838ECFB8
    void SetIsFromLeaderboard()
    {
        mFromLeaderboard = true;
    }

    // 0x838356B8
    void SetSaveMediaSlotSelected(int slot)
    {
        mMediaSaveSlotSelected = slot;
    }

    // 0x838F0660
    int GetSaveMediaSlotSelected()
    {
        return mMediaSaveSlotSelected;
    }

    // 0x82C1FBE0
    void SetWaitingForRenderSlotSelect()
    {
        mWaitingForRenderSlotSelect = true;
    }
};

} // namespace Sk8

#endif // BE_BESTATES_REPLAY_BESTATE_REPLAY_H
