// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ActionGraphEvent: the input events and recognized patterns the action graph reacts to.

#include "actiongraphevent.h"

#include "input/gameinputman.h"
#include "rw/core/stdc/string.h"

namespace Sk8 {

/**
  \brief An input event.
  \param id     The kind of event (InputEvent).
  \param event  The input event.
*/
// 0x82A3C0D0
#line 16
ActionGraphEvent::ActionGraphEvent(ActionGraphEvent::EventId id, Input::eInputEvent event)
    : mEventId(id)
{
    mEventData.mInputEventData = event;
}

/**
  \brief A recognized input pattern: its name and normalized speed.
  \param match  The recognizer's match.
*/
// 0x82A3C0E0
#line 22
ActionGraphEvent::ActionGraphEvent(const Recognizer::Pattern::Match &match)
    : mEventId(InputPattern)
{
    mEventData.mPatternData.mPatternName = match.pattern->GetName();
    mEventData.mPatternData.mSpeed = match._NormalizedSpeed;
}

/**
  \brief An event from its text form (action graph data): "InputEvent" with the input event's name, or
         "InputPattern" with the pattern's name and speed; any other kind is Unknown, no kind None.
  \param str    The kind of event, or NULL.
  \param param  The input event's or the pattern's name.
  \param speed  The pattern's speed.
*/
// 0x82A3C150
#line 28
ActionGraphEvent::ActionGraphEvent(const char *str, const char *param, float speed)
    : mEventId(None)
{
    if (str != NULL)
    {
        if (rw::core::stdc::StringNoCaseCompare(str, "InputEvent") == 0)
        {
            mEventId = InputEvent;
        }
        else if (rw::core::stdc::StringNoCaseCompare(str, "InputPattern") == 0)
        {
            mEventId = InputPattern;
        }
        else
        {
            mEventId = Unknown;
        }

        switch (mEventId)
        {
        case None:
        case Unknown:
            break;

        case InputEvent:
            mEventData.mInputEventData = Input::EnumTraits<Input::eInputEvent>::FromString(param);
            break;

        case InputPattern:
            mEventData.mPatternData.mPatternName = param;
            mEventData.mPatternData.mSpeed = speed;
            break;

        default:
#line 71
            XCORE_ASSERT(0);
            break;
        }
    }
}

/**
  \brief Compares two events: same kind and same input event, or same pattern name (case-insensitive).
  \param other  The event compared with.
  \return       Whether they are equal.
*/
// 0x82A3C288
#line 77
bool ActionGraphEvent::operator==(const ActionGraphEvent &other) const
{
    if (mEventId == other.mEventId)
    {
        if (mEventId != InputPattern)
        {
            if (mEventData.mInputEventData == other.mEventData.mInputEventData)
            {
                return true;
            }
        }
        else if (rw::core::stdc::StringNoCaseCompare(mEventData.mPatternData.mPatternName,
                                                     other.mEventData.mPatternData.mPatternName) == 0)
        {
            return true;
        }
    }

    return false;
}

} // namespace Sk8
