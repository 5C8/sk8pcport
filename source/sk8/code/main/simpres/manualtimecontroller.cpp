// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ManualTimeController: time controller of the replay editor, steered by the player's pad.

#include "manualtimecontroller.h"

#include "presthreadbroadcaster.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "generated/attribsys/classes/presentationmanager.h"
#include "generated/eventsys/messages/cmsgfetimeline.h"
#include "generated/eventsys/messages/cmsgmanualtimecontrollerstate.h"
#include "generated/eventsys/messages/cmsgmanualtimecurrentframe.h"
#include "generated/eventsys/messages/cmsgmanualtimestartendframes.h"
#include "generated/eventsys/messages/cmsgreplayinmainguimode.h"
#include "generated/eventsys/messages/cmsgreplaysetcurrentframe.h"
#include "generated/eventsys/messages/cmsgreplaysetmanualtcinput.h"
#include "generated/eventsys/messages/cmsgreplaysetreplayselection.h"
#include "generated/eventsys/messages/cmsgreplaysetstartendframe.h"
#include "generated/eventsys/messages/cmsgreplaysetstate.h"
#include "generated/eventsys/messages/cmsgreplayusereplaycameras.h"
#include "generated/eventsys/messages/cmsgstreamerstalledprestopres.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "main/sk8appman.h"
#include "physics/phystypes.h"
#include "presentation/presentation.h"
#include "scaffold/core/input/inputpad.h"

/// Dead zone of the marker sticks.
static const float kTHRESHOLD = 0.05f;
namespace Sk8 {

unsigned int ManualTimeController::Implementation::mRibbonSetRefCount;

} // namespace Sk8

static cVarFloatRef kRatioBetweenStartEnd("FE_Replay", "kRatioBetweenStartEnd", "Ratio to maintain between locked beginning and end frames in editor", 0.05f, 0.0, 1.0, NULL);

namespace Sk8 {

typedef SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> > FrontEndManagerSingleton;

/// Key of the attribute collection "default" (Attrib::StringToKey("default")).
static const unsigned __int64 kDefaultCollectionKey = 0xD7EDBD362D7D2152ull;

enum
{
    /// Frames a dragged marker keeps from the far end of the recording.
    kMarkerEndMargin = 30,
};

/**
  \brief Starts on the whole recording (start marker at startframe, end marker and current frame
         at the last frame written), hides the ribbons while any manual time controller exists, and
         registers the replay message handlers.
  \param datasys     The presentation data system the replay is read from.
  \param startframe  The first start-marker frame.
*/
// 0x82CBA9B0
ManualTimeController::Implementation::Implementation(const IDataSysClient &datasys, unsigned int startframe)
    : mAttribs(kDefaultCollectionKey, 0)
    , mDataSys(datasys)
    , mCurrentReplayFrameDelta(1.0f)
    , mPlayBackTime(0.0f)
    , mStateIsPlay(false)
    , mInputEnabled(true)
    , mReplayStateMainGUI(false)
    , mCurrentUpdateDTBeforeChangeFrames(0.0f)
    , mUnaccountedDT(0.0f)
    , mSkipForward(true)
    , mState(kManualTimeControlState_None)
    , mLastStickState(kManualTimeControlState_None)
    , mStreamerIsStalled(false)
    , mSelectionCamera(0)
    , mSelectionEffect(0)
    , mCameraSelectionModeEnabled(false)
    , mEffectSelectionModeEnabled(false)
    , mLastSpeed(100)
    , mUseReplayCameras(true)
{
    mEndFrame = datasys.GetLastFrameNumberWritten();
    mLastPossibleFrame = mEndFrame;
    mStartFrame = datasys.GetOldestFrameNumberWritten();
    mFirstPossibleFrame = mStartFrame;
    SetEndFrame(datasys.GetLastFrameNumberWritten());
    SetStartFrame(startframe);
    mCurrentReplayFrame = datasys.GetLastFrameNumberWritten();

    Presentation::Get()->GetRibbonPresentation().SetRenderTypes(RibbonPresentation::kRenderType_None);
    ++mRibbonSetRefCount;

    AddManualTimeControllerTimelineListener();
}

/**
  \brief Shows the ribbons again when the last manual time controller goes and clears the replay
         effect; the handles unregister the handlers.
*/
// 0x82CAFD78
ManualTimeController::Implementation::~Implementation()
{
    if (--mRibbonSetRefCount == 0)
    {
        Presentation::Get()->GetRibbonPresentation().SetRenderTypes(RibbonPresentation::kRenderType_All);
    }

    Presentation::Get()->GetPostfxPresentation().SetReplayFXState(-1);
}

/**
  \brief The current replay frame and the fraction of it played; the rate is how many frames pass
         per update (zero while the position stands still), and only a rewind runs backward.
*/
// 0x82CADA68
ITimeController::TimeInfo ManualTimeController::Implementation::GetTickCount() const
{
    float rate = 0.0f;
    if (mCurrentUpdateDTBeforeChangeFrames > 0.0f)
    {
        rate = kUpdateTime / mCurrentUpdateDTBeforeChangeFrames;
    }

    return ITimeController::TimeInfo(mCurrentReplayFrame, mCurrentReplayFrameDelta, rate,
                                     mState != kManualTimeControlState_Rewind ? ITimeController::kTimeControllerTimeDirection_Advancing
                                                                              : ITimeController::kTimeControllerTimeDirection_Rewinding);
}

/**
  \brief Reads the pad: in the editor's main screen the left stick drags the start marker and the
         right stick the end marker; otherwise a rewind or fast-forward follows the frame triggers
         of either pad, and releasing the sticks ends a marker drag.
  \param dT      Time since the last update.
  \param input1  The pad of the player editing the replay.
  \param input2  A second pad that may steer a rewind or fast-forward, or NULL.
*/
// 0x82CBAC18
void ManualTimeController::Implementation::ReadInput(float dT, Input::InputSK8 *input1, Input::InputSK8 *input2)
{
    if (!mInputEnabled)
    {
        return;
    }

    const float startMarkerStick = input1->getManualLStickXValue();
    const float endMarkerStick = input1->getManualRStickXValue();

    if ((fabsf(startMarkerStick) >= kTHRESHOLD || fabsf(endMarkerStick) >= kTHRESHOLD) && mReplayStateMainGUI)
    {
        // The stick pushed further picks the marker, its direction the way the marker moves; the
        // drag starts on the marker.
        if (fabsf(startMarkerStick) > fabsf(endMarkerStick))
        {
            if (startMarkerStick > 0.0f)
            {
                mState = kManualTimeControlState_StartMarkerForward;
                SetCurrentFrame(mStartFrame);
                mStateIsPlay = false;
                mSkipForward = true;

                cMsgManualTimeControllerState msg(mState);
                FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
            }
            else
            {
                mState = kManualTimeControlState_StartMarkerRewind;
                SetCurrentFrame(mStartFrame);
                mStateIsPlay = false;
                mSkipForward = false;

                cMsgManualTimeControllerState msg(mState);
                FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
            }
        }
        else
        {
            if (endMarkerStick > 0.0f)
            {
                mState = kManualTimeControlState_EndMarkerForward;
                SetCurrentFrame(mEndFrame);
                mStateIsPlay = false;
                mSkipForward = true;

                cMsgManualTimeControllerState msg(mState);
                FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
            }
            else
            {
                mState = kManualTimeControlState_EndMarkerRewind;
                SetCurrentFrame(mEndFrame);
                mStateIsPlay = false;
                mSkipForward = false;

                cMsgManualTimeControllerState msg(mState);
                FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
            }
        }

        ReadStickInput(dT, input1);
    }
    else
    {
        const ManualTimeController::eManualTimeControlState state = mState;
        if (state == kManualTimeControlState_Rewind || state == kManualTimeControlState_Forward)
        {
            if (!ReadInput(dT, input1) && input2 != NULL)
            {
                ReadInput(dT, input2);
            }
        }
        else if (startMarkerStick < kTHRESHOLD && endMarkerStick < kTHRESHOLD
                 && (state == kManualTimeControlState_StartMarkerForward || state == kManualTimeControlState_StartMarkerRewind
                     || state == kManualTimeControlState_EndMarkerForward || state == kManualTimeControlState_EndMarkerRewind))
        {
            // The sticks were let go: the marker drag ends.
            mCurrentUpdateDTBeforeChangeFrames = 0.0f;
            mStateIsPlay = false;
            mState = kManualTimeControlState_None;

            cMsgManualTimeControllerState msg(mState);
            FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);

            mLastStickState = mState;
        }
    }
}

/**
  \brief Moves the dragged marker by stick pressure: sets the time per frame step from the stick's
         deflection and the direction from which way it is pushed. A marker cannot be pushed closer
         than kMarkerEndMargin frames to the far end of the recording.
  \param dT     Unused.
  \param input  The pad of the player editing the replay.
  \return       Whether the stick was deflected far enough to move the marker.
*/
// 0x82CB6808
bool ManualTimeController::Implementation::ReadStickInput(float dT, Input::InputSK8 *input)
{
    using rw::math::vpu::Pow;
    using rw::math::vpu::Sqrt;
    using rw::math::vpu::VecFloat;

    bool moved = false;

    if (mStateIsPlay || mLastStickState != mState)
    {
        // A new drag starts at rest, from the marker itself.
        const ManualTimeController::eManualTimeControlState state = mState;
        mUnaccountedDT = 0.0f;
        mCurrentUpdateDTBeforeChangeFrames = 0.0f;

        if (state == kManualTimeControlState_StartMarkerForward || state == kManualTimeControlState_StartMarkerRewind)
        {
            SetCurrentFrame(mStartFrame);
        }
        else if (state == kManualTimeControlState_EndMarkerForward || state == kManualTimeControlState_EndMarkerRewind)
        {
            SetCurrentFrame(mEndFrame);
        }
    }
    else
    {
        float forwardAmount = 0.0f;
        float rewindAmount = 0.0f;
        float lStickX = fabsf(input->getManualLStickXValue());
        float rStickX = fabsf(input->getManualRStickXValue());
        float lStickY = fabsf(input->getManualLStickYValue());
        float rStickY = fabsf(input->getManualRStickYValue());

        // The deflection of the marker's stick (left: start marker, right: end marker).
        if (mState == kManualTimeControlState_StartMarkerForward || mState == kManualTimeControlState_StartMarkerRewind)
        {
            if (mState == kManualTimeControlState_StartMarkerForward)
            {
                forwardAmount = Sqrt(Pow(VecFloat(lStickX), VecFloat(2.0f)) + Pow(VecFloat(lStickY), VecFloat(2.0f)));
            }
            else
            {
                rewindAmount = Sqrt(Pow(VecFloat(lStickX), VecFloat(2.0f)) + Pow(VecFloat(lStickY), VecFloat(2.0f)));
            }
        }
        else
        {
            if (mState == kManualTimeControlState_EndMarkerForward)
            {
                forwardAmount = Sqrt(Pow(VecFloat(rStickX), VecFloat(2.0f)) + Pow(VecFloat(rStickY), VecFloat(2.0f)));
            }
            else
            {
                rewindAmount = Sqrt(Pow(VecFloat(rStickX), VecFloat(2.0f)) + Pow(VecFloat(rStickY), VecFloat(2.0f)));
            }
        }

        mCurrentUpdateDTBeforeChangeFrames = 0.0f;
        const float amount = rw::math::fpu::Min(rewindAmount + forwardAmount, 1.0f);

        if (amount > 0.01f)
        {
            // The deflection maps to a step time between the slowest and the fastest.
            const float ratio = mAttribs.TriggerToDTRatio().Evaluate(amount);
            mCurrentUpdateDTBeforeChangeFrames = (mAttribs.FastestdT() - mAttribs.SlowestdT()) * ratio + mAttribs.SlowestdT();
            if (mCurrentUpdateDTBeforeChangeFrames < 0.0f)
            {
                mCurrentUpdateDTBeforeChangeFrames = kUpdateTime;
            }

            // A marker stops kMarkerEndMargin frames short of the far end of the recording.
            if (forwardAmount > rewindAmount)
            {
                if ((mState == kManualTimeControlState_StartMarkerForward && mDataSys.GetCurrentRestoredFrame() + kMarkerEndMargin < mEndFrame)
                    || (mState == kManualTimeControlState_EndMarkerForward && mDataSys.GetCurrentRestoredFrame() < mDataSys.GetLastFrameNumberWritten()))
                {
                    mSkipForward = true;
                    moved = true;
                }
                else
                {
                    mCurrentUpdateDTBeforeChangeFrames = 0.0f;
                    moved = true;
                    mUnaccountedDT = 0.0f;
                }
            }
            else
            {
                if ((mState == kManualTimeControlState_StartMarkerRewind && mDataSys.GetCurrentRestoredFrame() > mDataSys.GetOldestFrameNumberWritten())
                    || (mState == kManualTimeControlState_EndMarkerRewind && mDataSys.GetCurrentRestoredFrame() - kMarkerEndMargin > mStartFrame))
                {
                    mSkipForward = false;
                    moved = true;
                }
                else
                {
                    mCurrentUpdateDTBeforeChangeFrames = 0.0f;
                    moved = true;
                    mUnaccountedDT = 0.0f;
                }
            }
        }
    }

    mLastStickState = mState;
    return moved;
}

/**
  \brief Starts a rewind or fast-forward by the frame triggers (time per frame step from the trigger
         pressure), unless playing or already at that end of the recording.
  \param dT     Unused.
  \param input  A pad.
  \return       Whether the triggers were pressed far enough to count.
*/
// 0x82CB8E98
bool ManualTimeController::Implementation::ReadInput(float dT, Input::InputSK8 *input)
{
    bool triggered = false;

    if (!mStateIsPlay)
    {
        const float forwardTrigger = input->getManualReplayForwardFrameValue();
        const float reverseTrigger = input->getManualReplayReverseFrameValue();
        mCurrentUpdateDTBeforeChangeFrames = 0.0f;

        const float amount = rw::math::fpu::Min(reverseTrigger + forwardTrigger, 1.0f);
        if (amount > 0.01f)
        {
            triggered = true;

            // The trigger pressure maps to a step time between the slowest and the fastest.
            const float ratio = mAttribs.TriggerToDTRatio().Evaluate(amount);
            mCurrentUpdateDTBeforeChangeFrames = (mAttribs.FastestdT() - mAttribs.SlowestdT()) * ratio + mAttribs.SlowestdT();
            if (mCurrentUpdateDTBeforeChangeFrames < 0.0f)
            {
                mCurrentUpdateDTBeforeChangeFrames = kUpdateTime;
            }

            if (forwardTrigger > reverseTrigger && mCurrentReplayFrame < mDataSys.GetLastFrameNumberWritten())
            {
                mStateIsPlay = false;
                mState = kManualTimeControlState_Forward;

                cMsgManualTimeControllerState msg(mState);
                FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);

                mSkipForward = true;
            }
            else if (forwardTrigger < reverseTrigger && mCurrentReplayFrame > mDataSys.GetOldestFrameNumberWritten())
            {
                mState = kManualTimeControlState_Rewind;
                mStateIsPlay = false;

                cMsgManualTimeControllerState msg(mState);
                FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);

                mSkipForward = false;
            }
            else
            {
                // At that end of the recording already.
                mUnaccountedDT = 0.0f;
                mCurrentUpdateDTBeforeChangeFrames = 0.0f;
            }
        }
    }
    else
    {
        mUnaccountedDT = 0.0f;
        mCurrentUpdateDTBeforeChangeFrames = 0.0f;
    }

    return triggered;
}

/**
  \brief Where a frame lies in the recording, from 0 (oldest frame) to 1 (last frame); 100 when the
         recording has no length.
  \param frame  A replay frame.
*/
// 0x82CADAD0
float ManualTimeController::Implementation::GetRatioPosition(unsigned int frame) const
{
    if (mLastPossibleFrame > mFirstPossibleFrame)
    {
        return static_cast<float>(frame - mFirstPossibleFrame) / static_cast<float>(mLastPossibleFrame - mFirstPossibleFrame);
    }

    return 100.0f;
}

/**
  \brief Advances the replay position: while playing, by the current keyframe's speed up to the end
         marker; while rewinding, fast-forwarding or dragging a marker, one frame per step time
         (a dragged marker follows the position and keeps kRatioBetweenStartEnd from the other one).
         Then applies the camera, effect and speed of the keyframe at the position and reports the
         frame to the front end.
  \param dT  Time since the last update.
*/
// 0x82CB91C8
void ManualTimeController::Implementation::Update(float dT)
{
    if (!mStreamerIsStalled)
    {
        if (!mStateIsPlay)
        {
            const ManualTimeController::eManualTimeControlState state = mState;
            if (state == kManualTimeControlState_Rewind || state == kManualTimeControlState_FrameRewind
                || state == kManualTimeControlState_Forward || state == kManualTimeControlState_FrameForward
                || state == kManualTimeControlState_StartMarkerForward || state == kManualTimeControlState_StartMarkerRewind
                || state == kManualTimeControlState_EndMarkerForward || state == kManualTimeControlState_EndMarkerRewind)
            {
                // No step time (nothing pressed): the position stays.
                if (!rw::math::vpu::IsSimilar(mCurrentUpdateDTBeforeChangeFrames, rw::math::fpu::SMALL_FLOAT))
                {
                    mUnaccountedDT += dT;

                    if (mSkipForward)
                    {
                        while (mUnaccountedDT >= mCurrentUpdateDTBeforeChangeFrames)
                        {
                            if (mState == kManualTimeControlState_StartMarkerForward)
                            {
                                const unsigned int frame = mCurrentReplayFrame;
                                if (GetRatioPosition(mEndFrame) - GetRatioPosition(frame + 1) > kRatioBetweenStartEnd)
                                {
                                    mCurrentReplayFrame = mDataSys.SkipForward(frame, 1);
                                }
                                else
                                {
                                    // The start marker reached the end marker: drop the step.
                                    mUnaccountedDT = mCurrentUpdateDTBeforeChangeFrames;
                                }
                            }
                            else
                            {
                                mCurrentReplayFrame = mDataSys.SkipForward(mCurrentReplayFrame, 1);
                            }

                            mUnaccountedDT -= mCurrentUpdateDTBeforeChangeFrames;
                        }

                        mCurrentReplayFrameDelta = mUnaccountedDT / mCurrentUpdateDTBeforeChangeFrames;
                    }
                    else
                    {
                        while (mUnaccountedDT >= mCurrentUpdateDTBeforeChangeFrames)
                        {
                            if (mState == kManualTimeControlState_EndMarkerRewind)
                            {
                                const unsigned int frame = mCurrentReplayFrame;
                                if (GetRatioPosition(frame - 1) - GetRatioPosition(mStartFrame) > kRatioBetweenStartEnd)
                                {
                                    mCurrentReplayFrame = mDataSys.SkipBackward(frame, 1);
                                }
                                else
                                {
                                    // The end marker reached the start marker: drop the step.
                                    mUnaccountedDT = mCurrentUpdateDTBeforeChangeFrames;
                                }
                            }
                            else
                            {
                                mCurrentReplayFrame = mDataSys.SkipBackward(mCurrentReplayFrame, 1);
                            }

                            mUnaccountedDT -= mCurrentUpdateDTBeforeChangeFrames;
                        }

                        mCurrentReplayFrameDelta = 1.0f - mUnaccountedDT / mCurrentUpdateDTBeforeChangeFrames;
                    }
                }

                // A dragged marker follows the position.
                if (mState == kManualTimeControlState_StartMarkerForward || mState == kManualTimeControlState_StartMarkerRewind)
                {
                    SetStartFrame(mCurrentReplayFrame);
                }
                else if (mState == kManualTimeControlState_EndMarkerForward || mState == kManualTimeControlState_EndMarkerRewind)
                {
                    SetEndFrame(mCurrentReplayFrame);
                }
            }
        }
        else
        {
            if (mCurrentReplayFrame >= mEndFrame || mEndFrame < mStartFrame)
            {
                // The end marker was reached: stop (what SetState(kManualTimeControlState_Stop) does).
                mStateIsPlay = false;
                FE::GlobalFEPlaySound(FE::FE_SOUND_REPLAY_PAUSE);
                mState = kManualTimeControlState_None;
                mCurrentUpdateDTBeforeChangeFrames = 0.0f;
                mStateIsPlay = false;

                cMsgManualTimeControllerState msg(mState);
                FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
            }
            else
            {
                mUnaccountedDT += dT;

                // The keyframe speed is a percentage.
                const float speed = mLastSpeed * 0.01f;
                // The original file had the assert on this line.
#line 420
                XCORE_ASSERT_MSG(speed != 0.0f, "DIVIDE BY ZERO !!! CAN'T HAVE ZERO AS YOUR SPEED !!! mCurrentUpdateDTBeforeChangeFrames = Sk8::kUpdateTime * 1.0f / SPEED;");
                mCurrentUpdateDTBeforeChangeFrames = kUpdateTime * 1.0f / speed;
                mPlayBackTime += dT;

                while (mUnaccountedDT >= mCurrentUpdateDTBeforeChangeFrames)
                {
                    mCurrentReplayFrame = mDataSys.SkipForward(mCurrentReplayFrame, 1);
                    mUnaccountedDT -= mCurrentUpdateDTBeforeChangeFrames;
                }

                mCurrentReplayFrameDelta = mUnaccountedDT / mCurrentUpdateDTBeforeChangeFrames;
            }
        }
    }

    SetNearestKeyframe(mCurrentReplayFrame);

    if (mUseReplayCameras)
    {
        Presentation::Get()->GetCameraPresentation().SetCurrentCamera(mCameraSelectionModeEnabled ? mSelectionCamera : mNextKeyframe.mCamera);
    }

    Presentation::Get()->GetPostfxPresentation().SetReplayFXState(mEffectSelectionModeEnabled ? mSelectionEffect : mNextKeyframe.mEffect);
    mLastSpeed = mNextKeyframe.mSpeed;

    cMsgManualTimeCurrentFrame msg(mCurrentReplayFrame);
    FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
}

// 0x82CADB40
ManualTimeController::eManualTimeControlState ManualTimeController::Implementation::GetState()
{
    return mState;
}

/**
  \brief Switches what the player does to the replay (the input may not start playback while it is
         disabled) and reports the new state to the front end. Frame steps move the position at
         once, marker states put it on the marker, Play restarts from the start marker when the
         position is outside the markers, and Stop and None stand still.
  \param state  The new state.
*/
// 0x82CB6FB0
void ManualTimeController::Implementation::SetState(ManualTimeController::eManualTimeControlState state)
{
    if (!mInputEnabled && state == kManualTimeControlState_Play)
    {
        return;
    }

    mState = state;

    switch (state)
    {
        case kManualTimeControlState_Play:
            if (mCurrentReplayFrame < mStartFrame || mCurrentReplayFrame >= mEndFrame)
            {
                mCurrentReplayFrame = mStartFrame;
            }

            mStateIsPlay = true;
            FE::GlobalFEPlaySound(FE::FE_SOUND_REPLAY_PLAY);
            mPlayBackTime = 0.0f;
            break;

        case kManualTimeControlState_FrameRewind:
            mSkipForward = false;
            mCurrentUpdateDTBeforeChangeFrames = 0.0f;
            mUnaccountedDT = 0.0f;
            mCurrentReplayFrameDelta = 1.0f;
            mCurrentReplayFrame = mDataSys.SkipBackward(mCurrentReplayFrame, 1);
            break;

        case kManualTimeControlState_FrameForward:
            mCurrentUpdateDTBeforeChangeFrames = 0.0f;
            mSkipForward = true;
            mUnaccountedDT = 0.0f;
            mCurrentReplayFrameDelta = 1.0f;
            mCurrentReplayFrame = mDataSys.SkipForward(mCurrentReplayFrame, 1);
            break;

        case kManualTimeControlState_StartMarkerForward:
            SetCurrentFrame(mStartFrame);
            mSkipForward = true;
            mStateIsPlay = false;
            break;

        case kManualTimeControlState_StartMarkerRewind:
            SetCurrentFrame(mStartFrame);
            mSkipForward = false;
            mStateIsPlay = false;
            break;

        case kManualTimeControlState_EndMarkerForward:
            SetCurrentFrame(mEndFrame);
            mSkipForward = true;
            mStateIsPlay = false;
            break;

        case kManualTimeControlState_EndMarkerRewind:
            SetCurrentFrame(mEndFrame);
            mSkipForward = false;
            mStateIsPlay = false;
            break;

        case kManualTimeControlState_Stop:
            FE::GlobalFEPlaySound(FE::FE_SOUND_REPLAY_PAUSE);
            // Stopping leaves the replay standing still (None).
        case kManualTimeControlState_None:
            mState = kManualTimeControlState_None;
            mCurrentUpdateDTBeforeChangeFrames = 0.0f;
            // Falls through: no state but Play plays.
        case kManualTimeControlState_Rewind:
        case kManualTimeControlState_Forward:
            mStateIsPlay = false;
            break;

        default:
            break;
    }

    cMsgManualTimeControllerState msg(mState);
    FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
}

/**
  \brief Moves the replay position and reports it to the front end.
  \param frame  The new current frame.
*/
// 0x82CB5380
void ManualTimeController::Implementation::SetCurrentFrame(unsigned int frame)
{
    mCurrentReplayFrame = frame;

    cMsgManualTimeCurrentFrame msg(frame);
    FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
}

/**
  \brief Moves the start marker, and the position with it, to a recorded frame before the end
         marker; reports the markers to the front end. Other frames are ignored.
  \param frame  The new start frame.
*/
// 0x82CB5428
void ManualTimeController::Implementation::SetStartFrame(unsigned int frame)
{
    if (frame >= mDataSys.GetOldestFrameNumberWritten() && frame <= mDataSys.GetLastFrameNumberWritten() && frame < mEndFrame)
    {
        mStartFrame = frame;

        cMsgManualTimeStartEndFrames msg(frame, mEndFrame);
        FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);

        SetCurrentFrame(frame);
    }
}

/**
  \brief Finds the timeline keyframe in effect at a frame: the last used keyframe at or before it.
         An empty timeline gives the default keyframe.
  \param frame  The replay frame.
*/
// 0x82CADB50
void ManualTimeController::Implementation::SetNearestKeyframe(int frame)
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

/**
  \brief Registers the handlers of the replay editor's messages: timeline, input, main screen,
         camera/effect selection and replay cameras on the presentation's broadcaster, frame,
         marker, state and streamer stalls on the presentation thread's.
*/
// 0x82CB97D0
void ManualTimeController::Implementation::AddManualTimeControllerTimelineListener()
{
    if (Presentation::Get() != NULL)
    {
        GamePresentationBroadcaster &presBroadcaster = Presentation::Get()->GetBroadcaster();

        mReceiveFETimelineMsg = presBroadcaster.AddHandler(this, &ManualTimeController::Implementation::ReceiveFETimelineMsg, 0);
        mReceiveReplaySetManualTCInputMsg = presBroadcaster.AddHandler(this, &ManualTimeController::Implementation::ReceiveReplaySetManualTCInputMsg, 0);
        mReceiveReplayInMainGUIModeMsg = presBroadcaster.AddHandler(this, &ManualTimeController::Implementation::ReceiveReplayInMainGUIModeMsg, 0);
        mReceiveReplaySetCameraSelectionModeMsg = presBroadcaster.AddHandler(this, &ManualTimeController::Implementation::ReceiveReplaySetCameraSelectionModeMsg, 0);
        mReceiveSetCurrentFrameMsg = SK8App->GetPresThreadBroadcaster().AddHandler(this, &ManualTimeController::Implementation::ReceiveSetCurrentFrameMsg, 0);
        mReceiveSetStartEndFrameMsg = SK8App->GetPresThreadBroadcaster().AddHandler(this, &ManualTimeController::Implementation::ReceiveSetStartEndFrameMsg, 0);
        mReceiveSetStateMsg = SK8App->GetPresThreadBroadcaster().AddHandler(this, &ManualTimeController::Implementation::ReceiveSetStateMsg, 0);
        mReceiveSetUseReplayMsg = presBroadcaster.AddHandler(this, &ManualTimeController::Implementation::ReceiveSetUseReplayCamerasMsg, 0);
        mReceiveStreamerStalledMsg = SK8App->GetPresThreadBroadcaster().AddHandler(this, &ManualTimeController::Implementation::ReceiveStreamerStalledMsg, 0);
    }
}

/**
  \brief Takes over the replay editor's timeline (frames before the start become unused keyframes),
         ends the camera and effect selection, and frees the copy the message carried.
  \param msg  The timeline message; it owns its keyframes.
*/
// 0x82CADF30
void ManualTimeController::Implementation::ReceiveFETimelineMsg(const cMsgFETimeline &msg)
{
    mCameraSelectionModeEnabled = false;
    mEffectSelectionModeEnabled = false;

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

// 0x82CADFB8
void ManualTimeController::Implementation::ReceiveReplaySetManualTCInputMsg(const cMsgReplaySetManualTCInput &msg)
{
    mInputEnabled = msg.GetbTimeControllerEnabled();
}

// 0x82CADFC8
void ManualTimeController::Implementation::ReceiveReplayInMainGUIModeMsg(const cMsgReplayInMainGUIMode &msg)
{
    mReplayStateMainGUI = msg.GetbMainGUIMode();
}

/**
  \brief Turns the camera or effect selection on or off: while on, the selected camera or effect
         replaces the keyframe's.
  \param msg  Which selection (camera or effect), the selected value and whether it is on.
*/
// 0x82CADFD8
void ManualTimeController::Implementation::ReceiveReplaySetCameraSelectionModeMsg(const cMsgReplaySetReplaySelection &msg)
{
    if (msg.GetEffect() == BE::eSk8_REPLAYEFFECT_CAMERA)
    {
        mSelectionCamera = msg.GetValue();
        mCameraSelectionModeEnabled = msg.GetSelectionModeEnabled();
    }
    else if (msg.GetEffect() == BE::eSk8_REPLAYEFFECT_EFFECT)
    {
        mSelectionEffect = msg.GetValue();
        mEffectSelectionModeEnabled = msg.GetSelectionModeEnabled();
    }
}

/**
  \brief Moves the end marker, and the position with it, to a recorded frame after the start
         marker; reports the markers to the front end. Other frames are ignored.
  \param frame  The new end frame.
*/
// 0x82CB5528
void ManualTimeController::Implementation::SetEndFrame(unsigned int frame)
{
    if (frame >= mDataSys.GetOldestFrameNumberWritten() && frame <= mDataSys.GetLastFrameNumberWritten() && frame > mStartFrame)
    {
        mEndFrame = frame;

        cMsgManualTimeStartEndFrames msg(mStartFrame, frame);
        FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);

        SetCurrentFrame(frame);
    }
}

// 0x82CAE028
void ManualTimeController::Implementation::SetUseReplayCameras(bool useReplayCameras)
{
    mUseReplayCameras = useReplayCameras;
}

// 0x82CB5628
void ManualTimeController::Implementation::ReceiveSetCurrentFrameMsg(const cMsgReplaySetCurrentFrame &msg)
{
    SetCurrentFrame(msg.GetCurrentFrameNumber());
}

// 0x82CB5638
void ManualTimeController::Implementation::ReceiveSetStartEndFrameMsg(const cMsgReplaySetStartEndFrame &msg)
{
    SetStartFrame(msg.GetStartFrameNumber());
    SetEndFrame(msg.GetEndFrameNumber());
}

// 0x82CAE038
void ManualTimeController::Implementation::ReceiveStreamerStalledMsg(const cMsgStreamerStalledPresToPres &msg)
{
    mStreamerIsStalled = msg.GetStreamerIsStalled();
}

// 0x82CB7268
void ManualTimeController::Implementation::ReceiveSetStateMsg(const cMsgReplaySetState &msg)
{
    SetState(msg.GetState());
}

// 0x82CAE048
void ManualTimeController::Implementation::ReceiveSetUseReplayCamerasMsg(const cMsgReplayUseReplayCameras &msg)
{
    mUseReplayCameras = msg.GetUseReplayCameras();
}

// 0x82CBB078
ManualTimeController::ManualTimeController(const IDataSysClient &datasys, unsigned int startframe)
{
    mImpl = new ManualTimeController::Implementation(datasys, startframe);
}

/**
  \brief A controller with the start marker on the oldest frame recorded.
  \param datasys  The presentation data system the replay is read from.
*/
// 0x82CBB100
ManualTimeController::ManualTimeController(const IDataSysClient &datasys)
{
    mImpl = new ManualTimeController::Implementation(datasys, datasys.GetOldestFrameNumberWritten());
}

// 0x82CB3448
ManualTimeController::~ManualTimeController()
{
    delete mImpl;
}

// 0x82CBB1A0
void ManualTimeController::ReadInput(float dT, Input::InputSK8 *input1, Input::InputSK8 *input2)
{
    mImpl->ReadInput(dT, input1, input2);
}

// 0x82CAE058
ITimeController::TimeInfo ManualTimeController::GetTickCount() const
{
    return mImpl->GetTickCount();
}

// 0x82CB9C68
void ManualTimeController::Update(float dT)
{
    mImpl->Update(dT);
}

// 0x82CAE0C8
bool ManualTimeController::IsInReplay() const
{
    return true;
}

// 0x82CB7278
void ManualTimeController::SetState(ManualTimeController::eManualTimeControlState state)
{
    mImpl->SetState(state);
}

// 0x82CAE0D8
ManualTimeController::eManualTimeControlState ManualTimeController::GetState()
{
    return mImpl->GetState();
}

// 0x82CAE0E8
void ManualTimeController::SetUseReplayCameras(bool useReplayCameras)
{
    mImpl->SetUseReplayCameras(useReplayCameras);
}

} // namespace Sk8
