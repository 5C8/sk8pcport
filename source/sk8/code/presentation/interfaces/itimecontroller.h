// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ITimeController: the interface of the presentation's time sources (game time, replays).

#ifndef PRESENTATION_INTERFACES_ITIMECONTROLLER_H
#define PRESENTATION_INTERFACES_ITIMECONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Input {

class InputSK8;

} // namespace Input

/// A source of presentation time: the current tick (frame, delta, rate, playback direction), a per-frame
/// update, reading the pads, and whether it plays back a replay.
class ITimeController
{
public:
    enum eTimeControllerTimeDirection
    {
        kTimeControllerTimeDirection_Rewinding = 0,
        kTimeControllerTimeDirection_Advancing = 1,
    };

    /// One tick of a time controller.
    struct TimeInfo
    {
        unsigned int _frame;
        float _delta;
        float _rate;
        ITimeController::eTimeControllerTimeDirection _TimeDirection;

        // 0x829FEAA8
        TimeInfo(unsigned int frame, float delta, float rate, ITimeController::eTimeControllerTimeDirection TimeControllerTimeDirection)
            : _frame(frame)
            , _delta(delta)
            , _rate(rate)
            , _TimeDirection(TimeControllerTimeDirection)
        {
        }
    };

    // 0x829E7020
    virtual ~ITimeController()
    {
    }

    virtual ITimeController::TimeInfo GetTickCount() const = 0;

    virtual void Update(float) = 0;

    virtual void ReadInput(float, Input::InputSK8 *, Input::InputSK8 *) = 0;

    virtual bool IsInReplay() const = 0;
};

/// A time controller base whose ReadInput ignores the pads.
class IgnoreInputTimeController : public ITimeController
{
public:
    // 0x829EB038
    virtual void ReadInput(float dT, Input::InputSK8 *input1, Input::InputSK8 *input2)
    {
    }
};

} // namespace Sk8

#endif // PRESENTATION_INTERFACES_ITIMECONTROLLER_H
