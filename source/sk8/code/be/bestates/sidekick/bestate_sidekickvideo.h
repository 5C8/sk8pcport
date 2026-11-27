// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_SidekickVideo: back-end state of the Sidekick video player.

#ifndef BE_BESTATES_SIDEKICK_BESTATE_SIDEKICKVIDEO_H
#define BE_BESTATES_SIDEKICK_BESTATE_SIDEKICKVIDEO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "command/commanddata.h"

namespace Sk8 {

/// Back-end state of the Sidekick video player: watches an online video (by blob id, or from a loaded
/// buffer) and lets the player rate it.
class BackEndState_SidekickVideo : public BackEndState
{
    eSidekickVideoPlayerMode mMode;
    int mRating;
    char mCreator[33];
    __int64 mBlobId;
    char mPopupBody[256];
    bool mHasRated;
    void *mLoadedVideoPtr;
    unsigned int mLoadedVideoPtrSize;
    bool mUseLoadedVideo;
    bool mBufferingIconVisible;
    bool mTextIsPlay;
    bool mIsClosing;

public:
    BackEndState_SidekickVideo();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    void RateVideo(int rating);

    int GetVideoRating()
    {
        return mRating;
    }

    void SetCreatorName(const char *name);

    const char *GetCreatorName()
    {
        return mCreator;
    }

    void SetBlobId(__int64 blobId)
    {
        mBlobId = blobId;
    }

    __int64 GetBlobId()
    {
        return mBlobId;
    }

    bool GetHasRated()
    {
        return mHasRated;
    }

    void BufferingComplete();

    virtual void OnIntroDone();

    void RequestPlayVideo();

    void *GetLoadedVideoPtr()
    {
        return mLoadedVideoPtr;
    }

    void SetLoadedVideoPtrBufferSize(unsigned int videoSize)
    {
        mLoadedVideoPtrSize = videoSize;
    }

    void SetUseLoadedVideo(bool useLoaded)
    {
        mUseLoadedVideo = useLoaded;
    }

    bool GetPlayerClosed();

    void SetPlayerClosed();

private:
    void GoToWatchMode();

    void GoToRateMode();

    void OpenConfirmationPopup();

    virtual void OnUpdate(unsigned int dT);

    void ShowBufferingIcon();

    void PlayVideo();
};

} // namespace Sk8

#endif // BE_BESTATES_SIDEKICK_BESTATE_SIDEKICKVIDEO_H
