// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::PhotoReplayController: time controller of the photo challenge's replay.

#include "photoreplaycontroller.h"

#include "generated/eventsys/messages/cmsgfreezeframedetected.h"
#include "generated/eventsys/messages/cmsgphotoreplaycomplete.h"
#include "generated/eventsys/messages/cmsgstreamerstalledprestopres.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "presentation/presentation.h"

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

enum
{
    kReplayFramesPerSecond = 60,    ///< Replay frames per second of freeze delay.
    kCompleteFrameMargin = 5,       ///< The replay is complete this many frames before its end frame.
};

/**
  \brief Prepares the replay from startframe to endframe, freezing on the frames of frameList; the
         replay starts on the static camera and listens for the streamer stalled message.
  \param datasys           The data system the replay reads.
  \param startframe        The first frame of the replay.
  \param endframe          The last frame of the replay.
  \param id                The photo replay ID, sent back in cMsgPhotoReplayComplete.
  \param frameList         The photo frames to freeze on.
  \param freezeFrameDelay  How long to freeze on each photo frame, in seconds.
*/
// 0x829FE8B0
PhotoReplayController::PhotoReplayController(const Sk8::IDataSysClient &datasys, unsigned int startframe, unsigned int endframe, int id, tReplayFrameList frameList, float freezeFrameDelay)
    : mDataSys(datasys)
    , mCurrentReplayFrame(startframe)
    , mStartFrame(startframe)
    , mEndFrame(endframe)
    , mID(id)
    , mSentCompleteMessage(false)
{
    mMaxFrames = frameList.Count;
    for (unsigned int i = 0; i < mMaxFrames; ++i)
        mPhotoFrame[i] = frameList.Frames[i];

    mReplayFrozen = false;
    mFrozenFrameCounter = 0;
    mPhotoIndex = 0;
    mFramesToFreeze = (unsigned int)(freezeFrameDelay * (float)kReplayFramesPerSecond);
    Sk8::Presentation::Get()->GetCameraPresentation().SetCurrentCameraToStatic();
    mStreamerIsStalled = false;

    mReceiveStreamerStalledMsg = Sk8::SK8App->GetPresThreadBroadcaster().AddHandler(this, &PhotoReplayController::ReceiveStreamerStalledMsg, 0);
}

// 0x829E7578
bool PhotoReplayController::IsInReplay() const
{
    return true;
}

/**
  \brief Advances the replay one frame (unless the streamer is stalled): freezes for mFramesToFreeze
         ticks on each photo frame (telling the challenge with cMsgFreezeFrameDetected), and near the
         end frame sends cMsgPhotoReplayComplete once and returns to the game camera.
  \param dT  The frame time in seconds.
*/
// 0x829F6378
void PhotoReplayController::Update(float dT)
{
    if (mStreamerIsStalled)
        return;

    if (mMaxFrames == 0)
        Sk8::Presentation::Get()->GetCameraPresentation().SetCurrentCameraToStatic();

    if (mReplayFrozen)
    {
        if (mFrozenFrameCounter < mFramesToFreeze)
        {
            ++mFrozenFrameCounter;
        }
        else
        {
            // the freeze is over: carry on from the photo frame
            mReplayFrozen = false;
            mFrozenFrameCounter = 0;
            mCurrentReplayFrame = mDataSys.GetNextFrameNumber(mCurrentReplayFrame);
        }
    }
    else if (mCurrentReplayFrame == mPhotoFrame[mPhotoIndex])
    {
        mReplayFrozen = true;

        cMsgFreezeFrameDetected msg;
        SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

        if (mPhotoIndex < mMaxFrames)
            ++mPhotoIndex;
    }
    else if (mCurrentReplayFrame < mEndFrame - kCompleteFrameMargin)
    {
        mCurrentReplayFrame = mDataSys.GetNextFrameNumber(mCurrentReplayFrame);
    }
    else if (!mSentCompleteMessage)
    {
        // the end is reached: tell the challenge, once
        cMsgPhotoReplayComplete msg(mID);
        SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        mSentCompleteMessage = true;

        if (mMaxFrames > 0)
            Sk8::Presentation::Get()->GetCameraPresentation().SetCurrentCameraToGame();
    }
}

/**
  \brief Stops (or resumes) advancing the replay while the streamer is stalled.
  \param msg  The streamer stalled message.
*/
// 0x829E7588
void PhotoReplayController::ReceiveStreamerStalledMsg(const cMsgStreamerStalledPresToPres &msg)
{
    mStreamerIsStalled = msg.GetStreamerIsStalled();
}

} // namespace Challenge
} // namespace Sk8
