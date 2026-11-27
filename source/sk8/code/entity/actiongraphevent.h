// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ActionGraphEvent: an input event or recognized pattern sent to the action graph.

#ifndef ENTITY_ACTIONGRAPHEVENT_H
#define ENTITY_ACTIONGRAPHEVENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "input/recognizer.h"
#include "input/inputsk8.h"
#include "xcore/impl/assert.h"
#include "entity/iskateboard.h"
namespace Sk8 {

/// An event the action graph reacts to: an input event or a recognized input pattern (its name and
/// speed), or none.
class ActionGraphEvent
{
public:
    /// What the event carries.
    enum EventId
    {
        None = 0,
        Unknown = 1,
        InputEvent = 2,
        InputPattern = 3,
    };

    /// A recognized pattern: its name and the input's normalized speed.
    struct EventPatternData
    {
        const char *mPatternName;
        float mSpeed;
    };

private:
    ActionGraphEvent::EventId mEventId;
    union
    {
        ActionGraphEvent::EventPatternData mPatternData;
        Input::eInputEvent mInputEventData;
    } mEventData;

public:
    ActionGraphEvent(const char *str, const char *param, float speed);

    ActionGraphEvent(const Recognizer::Pattern::Match &match);

    ActionGraphEvent(ActionGraphEvent::EventId id, Input::eInputEvent event);

    ActionGraphEvent();

    bool IsEmpty() const;

    bool operator==(const ActionGraphEvent &other) const;

    bool operator!=(const ActionGraphEvent &) const;

    // (#line: the inline members sit on the lines of the original header, where the asserts report
    // them.)

    // 0x82A39E38
#line 47
    ActionGraphEvent::EventId GetEventId() const { return mEventId; }
    // 0x82A39E48
    void SetEventId(ActionGraphEvent::EventId id) { mEventId = id; }

    // 0x82A39E58
#line 50
    Input::eInputEvent GetInputEvent() const
    {
        XCORE_ASSERT(mEventId == InputEvent);
        return mEventData.mInputEventData;
    }

    // 0x82A39EC8
#line 56
    const char *GetPatternName() const
    {
        XCORE_ASSERT(mEventId == InputPattern);
        return mEventData.mPatternData.mPatternName;
    }

    // 0x82A39F38
#line 62
    float GetPatternSpeed() const
    {
        XCORE_ASSERT(mEventId == InputPattern);
        return mEventData.mPatternData.mSpeed;
    }
};

} // namespace Sk8

#endif // ENTITY_ACTIONGRAPHEVENT_H
