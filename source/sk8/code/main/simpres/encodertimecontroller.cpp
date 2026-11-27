// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::EncoderTimeController: time controller of replay video encoding.

#include "encodertimecontroller.h"

#include "presthreadbroadcaster.h"
#include "EASTL/algorithm.h"
#include "generated/eventsys/messages/cmsgadvancetime.h"
#include "generated/eventsys/messages/cmsgreceiveencodertimeline.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "main/sk8appman.h"
#include "presentation/presentation.h"

namespace Sk8 {

// The original file had the constructor body on these lines (the assert passes __LINE__ 20).
#line 7
// 0x82CB9C78
EncoderTimeController::EncoderTimeController(const IDataSysClient &datasys, unsigned int startframe, unsigned int endframe, int videoFrameStride)
    : mDataSys(datasys)
    , mCurrentReplayFrame(startframe)
    , mStartFrame(startframe)
    , mEndFrame(endframe)
    , mCurrentReplayFrameDelta(1.0f)
    , mStateIsPlay(true)
    , mfAdvanceFrames(0.0f)
    , mLastSpeed(100)
    , mVideoFrameStride(videoFrameStride)
{
    Presentation *pres = Presentation::Get();
    XCORE_ASSERT(pres);
    mReceiveEncoderTimelineMsg = pres->GetBroadcaster().AddHandler(this, &EncoderTimeController::ReceiveEncoderTimelineMsg, 0);
    mReceiveAdvanceTimeMsg = SK8App->GetPresThreadBroadcaster().AddHandler(this, &EncoderTimeController::ReceiveAdvanceTimeMsg, 0);
}

/**
  \brief Clears the replay effect the timeline set; the handles unregister the handlers.
*/
// 0x82CAFF80
EncoderTimeController::~EncoderTimeController()
{
    Presentation::Get()->GetPostfxPresentation().SetReplayFXState(-1);
}

/**
  \brief The current replay frame, played forward at the current keyframe's speed (a percentage).
*/
// 0x82CAE120
ITimeController::TimeInfo EncoderTimeController::GetTickCount() const
{
    return ITimeController::TimeInfo(mCurrentReplayFrame, mCurrentReplayFrameDelta, mLastSpeed * 0.01f, ITimeController::kTimeControllerTimeDirection_Advancing);
}

/**
  \brief While playing: stops at the end frame, and applies the camera and effect of the timeline
         keyframe at the current frame to the presentation.
  \param dT  Unused: the encoder advances the time (ReceiveAdvanceTimeMsg).
*/
// 0x82CB0030
void EncoderTimeController::Update(float dT)
{
    if (mStateIsPlay)
    {
        if (mCurrentReplayFrame >= mEndFrame || mEndFrame < mStartFrame)
        {
            mStateIsPlay = false;
        }

        SetNearestKeyframe(mCurrentReplayFrame);
        Presentation::Get()->GetCameraPresentation().SetCurrentCamera(mNextKeyframe.mCamera);
        Presentation::Get()->GetPostfxPresentation().SetReplayFXState(mNextKeyframe.mEffect);
        mLastSpeed = mNextKeyframe.mSpeed;
    }
}

// 0x82CAE178
bool EncoderTimeController::IsInReplay() const
{
    return true;
}

/**
  \brief Takes over the replay editor's timeline (frames before the start become unused keyframes)
         and frees the copy the message carried.
  \param msg  The timeline message; it owns its keyframes.
*/
// 0x82CAE188
void EncoderTimeController::ReceiveEncoderTimelineMsg(const cMsgReceiveEncoderTimeline &msg)
{
    const BE::tBasicKeyframes *keyFrames = msg.GetKeyFrames();

    BE::tBasicReplayKeyframe *keyframe = mPresentationTimelineInfo.keyframes;
    for (int i = 0; i < BE::kNumTimelineKeyframes; ++i, ++keyframe)
    {
        const BE::tBasicReplayKeyframe &source = keyFrames->keyframes[i];

        // Frames before the start of the recording mark unused keyframes.
        if (source.mFrame < 0)
        {
            keyframe->mFrame = -1;
        }
        else
        {
            keyframe->mFrame = source.mFrame;
        }

        keyframe->mCamera = source.mCamera;
        keyframe->mEffect = source.mEffect;
        keyframe->mSpeed = source.mSpeed;
    }

    delete msg.GetKeyFrames();
}

/**
  \brief Advances the replay by one video frame: the stride scaled by the current keyframe's
         speed, carrying the fraction of a frame over to the next video frame.
  \param msg  The encoder's advance-time message.
*/
// 0x82CB00C8
void EncoderTimeController::ReceiveAdvanceTimeMsg(const cMsgAdvanceTime &msg)
{
    mfAdvanceFrames += mNextKeyframe.mSpeed * 0.01f * mVideoFrameStride;

    int FullFrames = static_cast<int>(mfAdvanceFrames);
    if (FullFrames > 0)
    {
        mfAdvanceFrames -= FullFrames;
        mCurrentReplayFrame = eastl::min_alt(mDataSys.SkipForward(mCurrentReplayFrame, FullFrames), mEndFrame);
    }
}

/**
  \brief Finds the timeline keyframe in effect at a frame: the last used keyframe at or before it.
         An empty timeline gives the default keyframe.
  \param frame  The replay frame.
*/
// 0x82CAE200
void EncoderTimeController::SetNearestKeyframe(int frame)
{
    BE::tBasicReplayKeyframe *keyframes = mPresentationTimelineInfo.keyframes;

    if (keyframes[0].mFrame == -1)
    {
        mNextKeyframe.Default();
        return;
    }

    bool found = false;
    for (int i = 0; i < BE::kNumTimelineKeyframes && !found; ++i)
    {
        // The last keyframe, or the last used one (unused keyframes have negative frames).
        if (keyframes[i].mFrame <= frame && (i + 1 == BE::kNumTimelineKeyframes || keyframes[i + 1].mFrame < 0))
        {
            found = true;
            mNextKeyframe = keyframes[i];
        }

        // Note: for the last keyframe this reads one past the timeline (mNextKeyframe.mFrame), as
        // the binary does.
        if (keyframes[i].mFrame <= frame && keyframes[i + 1].mFrame > frame)
        {
            found = true;
            mNextKeyframe = keyframes[i];
        }
    }
}

} // namespace Sk8
