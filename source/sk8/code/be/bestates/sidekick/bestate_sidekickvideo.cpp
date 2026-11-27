// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_SidekickVideo: the Sidekick video player (play/stop, buffering icon, rating).

#include "bestate_sidekickvideo.h"

#include "Localizer/localizer.hpp"
#include "fe/apt/aptmovieintegration.h"
#include "fe/fe.h"
#include "fe/fe_popup.h"
#include "main/modules/gamemodule.h"
#include "net/NetUtil.h"
#include "xcore/impl/xallocator.h"

// Range of a video rating (the assert in RateVideo names them).
#define MIN_VIDEO_RATING 1
#define MAX_VIDEO_RATING 10

namespace Sk8 {

// 0x838CFDB8
BackEndState_SidekickVideo::BackEndState_SidekickVideo()
    : mLoadedVideoPtr(NULL),
      mLoadedVideoPtrSize(0),
      mUseLoadedVideo(false),
      mBufferingIconVisible(false),
      mTextIsPlay(true),
      mIsClosing(false)
{
}

// 0x838CFE40
/**
  \brief Opens the video player screen in watch mode; a player cannot rate their own video.
*/
void BackEndState_SidekickVideo::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_SidekickVideoPlayer, NULL);
    mMode = eSidekickVideo_WatchVideo;
    mRating = 5;
    if (rw::core::stdc::StringCompare(mCreator, Net::GetLocalUserName()) == 0)
        mHasRated = true;
    else
        mHasRated = false;

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.EnableRenderBackground(true);
    fe.EnableBackground(false);
    mIsClosing = false;
}

// 0x838CFF00
/**
  \brief Frees the loaded video buffer, if any, and closes the screen.
*/
void BackEndState_SidekickVideo::OnLeave()
{
    if (mLoadedVideoPtr != NULL)
    {
        xcore::Allocator &coreAllocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_Memcard);
        coreAllocator.Free(mLoadedVideoPtr, mLoadedVideoPtrSize);
        mLoadedVideoPtr = NULL;
        mLoadedVideoPtrSize = 0;
        mUseLoadedVideo = false;
    }

    CloseScreen(false);
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.EnableRenderBackground(false);
    fe.EnableBackground(true);
    mIsClosing = false;
}

// 0x838CFFF0
/**
  \brief Starts streaming the online video once the screen is in (a loaded video plays by itself).
*/
void BackEndState_SidekickVideo::OnIntroDone()
{
    if (mUseLoadedVideo)
        return;

    RequestPlayVideo();
    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    aptInt.CallFunction(FE::eASCall_SetVideoPlayStopText, true, NULL, NULL, 1, "ID_ONLINE_STOP");
}

// 0x838D0060
/**
  \brief Back leaves rate mode or exits the player, Misc enters rate mode (once, not on the player's
         own video), Next submits the rating or toggles play/stop.
  \return true while the player is closing (input swallowed), false otherwise.
*/
bool BackEndState_SidekickVideo::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (mIsClosing)
        return true;

    if (keycode == FE::eAptInput_AptPrevious)
    {
        if (mMode == eSidekickVideo_WatchVideo)
        {
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_MovieExit();
            manager.SendMessage(message);
            mIsClosing = true;
        }
        else
        {
            GoToWatchMode();
        }
    }

    if (keycode == FE::eAptInput_AptMisc && mMode == eSidekickVideo_WatchVideo && !mHasRated)
        GoToRateMode();

    if (keycode == FE::eAptInput_AptNext)
    {
        if (mMode == eSidekickVideo_RateVideo)
        {
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *rate = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_RateCommunityMedia();
            manager.SendMessage(rate);
            OpenConfirmationPopup();
            mHasRated = true;
            GoToWatchMode();
        }
        else if (SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get().getAptMovieInt()->IsPlaying()
                 || SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get().getAptMovieInt()->IsBuffering())
        {
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *stop = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_MovieStop();
            manager.SendMessage(stop);
        }
        else
        {
            RequestPlayVideo();
        }
    }

    return false;
}

// 0x838D0320
/**
  \brief Asks the flow manager to start the video.
*/
void BackEndState_SidekickVideo::PlayVideo()
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *play = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_MoviePlay();
    manager.SendMessage(play);
}

// 0x838D03C8
void BackEndState_SidekickVideo::ShowBufferingIcon()
{
    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    aptInt.CallFunction(FE::eASCall_StartVideoLoad, true, NULL, NULL, 0);
    mBufferingIconVisible = true;
}

// 0x838D0420
void BackEndState_SidekickVideo::RequestPlayVideo()
{
    ShowBufferingIcon();
    PlayVideo();
}

// 0x838D0450
void BackEndState_SidekickVideo::BufferingComplete()
{
    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    aptInt.CallFunction(FE::eASCall_VideoReady, true, NULL, NULL, 0);
    mBufferingIconVisible = false;
}

// 0x838D04A8
bool BackEndState_SidekickVideo::GetPlayerClosed()
{
    return mScreenState == FE::eScreenState_None;
}

// 0x838D04C8
void BackEndState_SidekickVideo::SetPlayerClosed()
{
    mScreenState = FE::eScreenState_None;
}

// 0x838D04E0
/**
  \brief Shows or hides the buffering icon as the movie buffers, and in watch mode keeps the
         play/stop button text in step with the movie.
*/
void BackEndState_SidekickVideo::OnUpdate(unsigned int dT)
{
    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    bool isPlaying = aptInt.getAptMovieInt()->IsPlaying();
    bool isBuffering = aptInt.getAptMovieInt()->IsBuffering();

    if (isBuffering && !mBufferingIconVisible)
        ShowBufferingIcon();
    else if (!isBuffering && mBufferingIconVisible)
        BufferingComplete();

    if (mMode == eSidekickVideo_WatchVideo)
    {
        FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
        if (isPlaying || isBuffering)
        {
            if (mTextIsPlay)
            {
                aptInt.CallFunction(FE::eASCall_SetVideoPlayStopText, true, NULL, NULL, 1, "ID_ONLINE_STOP");
                mTextIsPlay = false;
            }
        }
        else if (!mTextIsPlay)
        {
            aptInt.CallFunction(FE::eASCall_SetVideoPlayStopText, true, NULL, NULL, 1, "ID_ONLINE_PLAY");
            mTextIsPlay = true;
        }
    }
}

// 0x838D0638
/**
  \brief Opens the popup confirming the rating was sent to the video's creator.
*/
void BackEndState_SidekickVideo::OpenConfirmationPopup()
{
    FE::sPopupInfo popupInfo;
    // Localized string id (hashed label) of the popup body, which takes the creator's name; the
    // binary keeps the zero-initialization and the check for a missing label.
    unsigned int loc_id = 0;
    loc_id = 0x25A4DBE8;
    if (loc_id != 0)
        EA::Localizer::LocalizerManager::FormatString(mPopupBody, loc_id, mCreator);
    popupInfo.SetStyle(FE::eSk8FEPopupStyle_Sidekick);
    popupInfo.SetDescription(mPopupBody);
    popupInfo.SetNumOptions(1);
    popupInfo.SetOption(0, "ID_COMMON_OK");
    popupInfo.SetTitle("ID_SIDEKICK_VIDEO_SUBMIT_RATING");
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.OpenPopup(&popupInfo);
}

// 0x838D0700
/**
  \brief Stores the player's rating of the video.
  \param rating  The rating, MIN_VIDEO_RATING to MAX_VIDEO_RATING.
*/
void BackEndState_SidekickVideo::RateVideo(int rating)
{
    // An out-of-range rating only asserts; it is stored anyway.
    XCORE_ASSERT(rating <= MAX_VIDEO_RATING && rating >= MIN_VIDEO_RATING);
    mRating = rating;
}

// 0x838D0768
void BackEndState_SidekickVideo::SetCreatorName(const char *name)
{
    rw::core::stdc::StringnCopy(mCreator, name, sizeof(mCreator) - 1);
}

// 0x838D07A0
/**
  \brief Back to watch mode: sets the screen state and the play/stop text from the movie's state.
*/
void BackEndState_SidekickVideo::GoToWatchMode()
{
    mMode = eSidekickVideo_WatchVideo;
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.SetScreenState(mScreenId, eSidekickVideo_WatchVideo);

    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    if (aptInt.getAptMovieInt()->IsPlaying() || aptInt.getAptMovieInt()->IsBuffering())
    {
        aptInt.CallFunction(FE::eASCall_SetVideoPlayStopText, true, NULL, NULL, 1, "ID_ONLINE_STOP");
        mTextIsPlay = false;
    }
    else
    {
        aptInt.CallFunction(FE::eASCall_SetVideoPlayStopText, true, NULL, NULL, 1, "ID_ONLINE_PLAY");
        mTextIsPlay = true;
    }
}

// 0x838D0888
void BackEndState_SidekickVideo::GoToRateMode()
{
    mMode = eSidekickVideo_RateVideo;
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.SetScreenState(mScreenId, eSidekickVideo_RateVideo);
}

} // namespace Sk8
