// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::EncoderTimeController: time controller of replay video encoding.

#ifndef MAIN_SIMPRES_ENCODERTIMECONTROLLER_H
#define MAIN_SIMPRES_ENCODERTIMECONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_replay_defines.h"
#include "eventsys/runtime/hermes.h"
#include "presentation/interfaces/itimecontroller.h"

namespace Sk8 {

class IDataSysClient;
namespace Input {

class InputSK8;

} // namespace Input
} // namespace Sk8

class cMsgAdvanceTime;
class cMsgReceiveEncoderTimeline;

namespace Sk8 {

/// Time controller used while a replay is encoded to video: steps the replay frames from the start
/// to the end frame, a video frame stride at a time, as the encoder's timeline and advance-time
/// messages say; ignores the pads.
class EncoderTimeController : public ITimeController
{
    const IDataSysClient &mDataSys;
    unsigned int mCurrentReplayFrame;
    unsigned int mStartFrame;
    unsigned int mEndFrame;
    float mCurrentReplayFrameDelta;
    bool mStateIsPlay;
    float mfAdvanceFrames;
    Hermes::SmartHandle mReceiveEncoderTimelineMsg;
    Hermes::SmartHandle mReceiveAdvanceTimeMsg;
    BE::tBasicKeyframes mPresentationTimelineInfo;
    BE::tBasicReplayKeyframe mNextKeyframe;
    int mLastSpeed;
    int mVideoFrameStride;

public:
    EncoderTimeController(const IDataSysClient &datasys, unsigned int startframe, unsigned int endframe, int videoFrameStride);

    virtual ~EncoderTimeController();

    // 0x82CB0028
    virtual void ReadInput(float dT, Input::InputSK8 *input1, Input::InputSK8 *input2)
    {
    }

    virtual ITimeController::TimeInfo GetTickCount() const;

    virtual void Update(float dT);

    virtual bool IsInReplay() const;

private:
    void ReceiveEncoderTimelineMsg(const cMsgReceiveEncoderTimeline &msg);

    void ReceiveAdvanceTimeMsg(const cMsgAdvanceTime &msg);

    void SetNearestKeyframe(int frame);
};

} // namespace Sk8

#endif // MAIN_SIMPRES_ENCODERTIMECONTROLLER_H
