// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::ReplayBackEnd: the front end's replay editor module (saving replays and photos, rendering
/// and uploading movies, the replay popups) and its keyframe timeline, ReplayEditingTimeline.

#ifndef BE_BE_REPLAY_H
#define BE_BE_REPLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/replay/bestate_replay.h"

namespace Sk8 {
namespace BE {

struct tBasicKeyframes;
struct tReplayKeyframe;

} // namespace BE

class MovieEncoder;

// Every file that includes this header has its own copy (the binary has 6 dynamic initializers).
static cVarIntRef kMinProximityMarkerCreation("FE", "kMinProximityMarkerCreation", "REPLAYTIMELINE - Min frames for frames between key markers", 30, 10, 240, NULL);

namespace BE {

/// The keyframes of the replay being edited (camera, effect and speed changes at frames, at least
/// kMinProximityMarkerCreation frames apart) and the edited start and end frames; sent to the
/// presentation and to the movie encoder.
class ReplayEditingTimeline
{
    static const eSk8_REPLAYMODIFIER_CAMERA DEFAULT_CAMERA = eSk8_REPLAYMODIFIER_CAMERA_1;
    static const int DEFAULT_EFFECT = 0;
    static const int DEFAULT_SPEED = 100;
    eastl::list<tReplayKeyframe *,eastl::allocator> mReplayKeyframeList;
    bool mTimelineLoaded;
    int mStartFrame;
    int mEndFrame;

public:
    ReplayEditingTimeline();

    // 0x838E7460
    virtual ~ReplayEditingTimeline()
    {
    }

    virtual void Init();

    virtual void Reset();

    virtual bool AddKeyframe(int frame, const char *aptName);

    virtual bool DeleteNearestKeyframe(int frame);

    virtual void SetNearestKeyframe(int frame, eSk8_REPLAYMODIFIER_CAMERA camera, int effect, int speed);

    // 0x838E74A0
    virtual void SetNearestKeyframe(int frame, int camera, int effect, int speed)
    {
        SetNearestKeyframe(frame, (eSk8_REPLAYMODIFIER_CAMERA)camera, effect, speed);
    }

    virtual tReplayKeyframe *GetNearestKeyframe(int frame);

    virtual tReplayKeyframe *GetNextKeyframe(int frame, bool &end);

    virtual int GetNextKeyframeFrame(int frame);

    virtual int GetPrevKeyframeFrame(int frame);

    virtual int GetBeginKeyframeFrame();

    virtual void SendTimelineToMovieEncoder();

    virtual void SendTimelineToPresentation();

    virtual void GetBasicKeyframesForSending(tBasicKeyframes *basicKeyframes);

    virtual void GetBasicKeyframes(tBasicKeyframes &basicKeyframes);

    virtual void LoadNewTimeline(tBasicKeyframes newTimeline);

    // 0x838E74F8
    virtual void SetStartEndFrames(int start, int end)
    {
        mStartFrame = start;
        mEndFrame = end;
    }

    // 0x83835340
    int GetStartFrame()
    {
        return mStartFrame;
    }

    // 0x83835360
    int GetEndFrame()
    {
        return mEndFrame;
    }

    // 0x838355E0
    void SetTimeLineLoaded(bool loaded)
    {
        mTimelineLoaded = loaded;
    }

    // 0x838355D0
    bool GetTimelineLoaded()
    {
        return mTimelineLoaded;
    }

    int GetFootageLengthInFrames(int startFrame, int endFrame);

private:
    virtual eastl::ListIterator<tReplayKeyframe *,tReplayKeyframe * *,tReplayKeyframe * &> GetNearestKeyframeItr(int frame);

    virtual void PrintReplayEditingTimelineList();
};

/// The replay back-end module: replay state flags for the front end, saving replays and photos
/// (with their keyboard and warning popups), rendering a replay to a movie and uploading it, the
/// photo taken from a replay frame, and the editing timeline.
class ReplayBackEnd : public IBackEndModule
{
public:
    static sReplayEffectsTemplates gReplayEffectsTemplate[11];
private:
    bool mIsInReplay;
    bool mbExtrasOpen;
    Sk8::BackEndState_Replay::eReplayType mDialogueReplayOpenType;
    Sk8::MovieEncoder *mMovieEncoder;
    int mStartFrame;
    int mEndFrame;
    int mThumbnailFrame;
    bool mTookThumbnail;
    int mInitialStartFrame;
    char mValue[32];
    char mTempHead[32];
    int mPopupID;
    bool mRenderReplayFinished;
    bool mTakePhoto;
    bool mReplaySaveThumbnail;
    JPEG::tImageData mTakenPhotoImage;
    unsigned int mTakenPhotoBufferSize;
    int mSlotSelected;
    bool mOpenRTWPopup;
    bool mCloseReplayPopupResult;
    int mTimeControllerStart;
    int mTimeControllerEnd;
    bool mMemCheckPassed;
    char mCacheFilePath[256];
    bool mStoreMagazinePhoto;
    UnlockablesBackEnd::eUNLOCK_COVERAGETYPES mCoverageType;
    JPEG::tImageBuffer mImageBuffer;
    EA::Thread::Mutex mMutex;
    ReplayEditingTimeline mReplayTimeline;
    bool mIsMainGUIEnabled;
    int mPreEncoderStart;
    int mPreEncoderEnd;
    char *mPhotoBuffer;

public:
    ReplayBackEnd();

    // 0x838E7410
    virtual ~ReplayBackEnd()
    {
    }

    virtual void Init();

    // 0x838E73C0
    virtual void Purge()
    {
    }

    virtual void RenderUpdate();

    // 0x838ECDF0
    bool IsReplayState() const
    {
        return mIsInReplay;
    }

    // 0x83835380
    void SetReplayState(bool inReplay)
    {
        mIsInReplay = inReplay;
    }

    void SaveReplay(int startFrame, int endFrame);

    void RenderToWeb(int startFrame, int endFrame, int slot);

    void TakePhoto(int currentFrame, bool magazinePhoto, UnlockablesBackEnd::eUNLOCK_COVERAGETYPES covergaeType);

    // 0x838E7670
    int GetStartReplayFrame()
    {
        return mStartFrame;
    }

    // 0x838E7680
    int GetEndReplayFrame()
    {
        return mEndFrame;
    }

    // 0x838E7690
    int GetInitialStartReplayFrame()
    {
        return mInitialStartFrame;
    }

    // 0x838E7660
    bool GetRenderReplayFinished()
    {
        return mRenderReplayFinished;
    }

    // 0x82C1FBF0
    int GetPopupID()
    {
        return mPopupID;
    }

    // 0x838E76A0
    void SetPopupID(int popupId)
    {
        mPopupID = popupId;
    }

    // 0x83835398
    void SetReplayExtrasOpen(bool open)
    {
        mbExtrasOpen = open;
    }

    // 0x838353C8
    bool IsReplayExtrasOpen()
    {
        return mbExtrasOpen;
    }

    // 0x838E76B8
    void SetDialogueReplayOpenType(Sk8::BackEndState_Replay::eReplayType state)
    {
        mDialogueReplayOpenType = state;
    }

    // 0x838E76D0
    Sk8::BackEndState_Replay::eReplayType GetDialogueReplayOpenType()
    {
        return mDialogueReplayOpenType;
    }

    // 0x838F15B0
    JPEG::tImageData GetPhotoImageData()
    {
        return mTakenPhotoImage;
    }

    unsigned int GetPhotoImageBufferSize();

    static void StaticSetDialogueReplayOpenType(Sk8::BackEndState_Replay::eReplayType state);

    static Sk8::BackEndState_Replay::eReplayType StaticGetDialogueReplayOpenType();

    static void CancelRenderUploadPopup(int screenId, int buttonIndex, void *pObject);

    static void SetRenderToWebPercentDialogue(int screenId, int buttonIndex, void *pObject);

    static void SetUploadToWebPercentDialogue(int screenId, int buttonIndex, void *pObject);

    void OpenRTWPopup();

    void OpenExitReplayConfirmation();

    static void ExitReplayConfirmationCallback(int screenId, int buttonIndex, void *pObject);

    // 0x83835608
    void SetCloseReplayPopupResult(bool result)
    {
        mCloseReplayPopupResult = result;
    }

    // 0x838355F8
    bool GetCloseReplayPopupResult()
    {
        return mCloseReplayPopupResult;
    }

    static void PhotoKeyboardCallback(int screenId, const char *buffer);

    static void ReplayKeyboardCallback(int screenId, const char *buffer);

    static void ReplaySaveWarningPopupCallback(int screenId, int buttonIndex, void *pObject);

    void SavePhotoFile(const char *buffer);

    void SaveReplayFile(const char *buffer);

    bool GetStoreMagazinePhoto();

    void SetStoreMagazinePhoto(bool);

    UnlockablesBackEnd::eUNLOCK_COVERAGETYPES GetCoverageType();

    JPEG::tImageData *GetUncompressedPhoto();

    // 0x83835350
    ReplayEditingTimeline *GetReplayTimeline()
    {
        return &mReplayTimeline;
    }

    void SetTimeControllerInput(bool inputEnabled);

    void SetCamSelectionMode(bool modeEnabled, int value, eSk8_REPLAYEFFECT_TYPES effect);

    static void PhotoUploadSelectionCallback(int screenid, int buttonIndex, void *pObject);

    void SendMainGUIEnabled(bool enabled);

    bool GetIsMainGUIEnabled();

    void CancelMovieRendering();

    void ClosePopup();

    void FreePhotoBuffer();

    bool IsReadyForPhotoSave() const;

private:
    int CalcThumbnailFrame(int startFrame, int endFrame);

    void StorePhotoCoverageTexture();
};

extern const char *kBaseFileName;

} // namespace BE
} // namespace Sk8

#endif // BE_BE_REPLAY_H
