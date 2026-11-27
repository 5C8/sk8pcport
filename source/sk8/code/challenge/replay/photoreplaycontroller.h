// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::PhotoReplayController: time controller of the photo challenge replay.

#ifndef CHALLENGE_REPLAY_PHOTOREPLAYCONTROLLER_H
#define CHALLENGE_REPLAY_PHOTOREPLAYCONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "presentation/interfaces/itimecontroller.h"

namespace Sk8 {

class IDataSysClient;

} // namespace Sk8

class cMsgStreamerStalledPresToPres;

namespace Sk8 {
namespace Challenge {

struct tReplayFrameList;

/// Time controller of the photo challenge's replay: plays the recorded frames from a start to an end frame, freezes
/// on the chosen photo frames, and stops advancing while the streamer is stalled.
class PhotoReplayController : public Sk8::IgnoreInputTimeController
{
    const Sk8::IDataSysClient &mDataSys;
    unsigned int mCurrentReplayFrame;
    unsigned int mStartFrame;
    unsigned int mEndFrame;
    int mID;
    bool mSentCompleteMessage;
    unsigned int mPhotoFrame[10];
    bool mReplayFrozen;
    unsigned int mFrozenFrameCounter;
    unsigned int mPhotoIndex;
    unsigned int mMaxFrames;
    unsigned int mFramesToFreeze;
    bool mStreamerIsStalled;
    Hermes::SmartHandle mReceiveStreamerStalledMsg;

public:
    PhotoReplayController(const Sk8::IDataSysClient &datasys, unsigned int startframe, unsigned int endframe, int id, tReplayFrameList frameList, float freezeFrameDelay);

    // 0x829FEAC8
    virtual Sk8::ITimeController::TimeInfo GetTickCount() const
    {
        // Steps one frame per tick, frozen rate, always forward.
        static Sk8::ITimeController::eTimeControllerTimeDirection timedirection = Sk8::ITimeController::kTimeControllerTimeDirection_Advancing;

        return Sk8::ITimeController::TimeInfo(mCurrentReplayFrame, 1.0f, 0.0f, timedirection);
    }

    virtual void Update(float dT);

    virtual bool IsInReplay() const;

private:
    void ReceiveStreamerStalledMsg(const cMsgStreamerStalledPresToPres &msg);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_REPLAY_PHOTOREPLAYCONTROLLER_H
