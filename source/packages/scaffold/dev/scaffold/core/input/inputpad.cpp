// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cInputPad: turns a pad's sampled button values into per-button pressed, released, held and
/// auto-repeat states.
///
/// The asserts pass __LINE__ and the binary has those numbers: the #line directive puts them on
/// their lines of the original file.

#include "inputpad.h"

#include "paddefs.h"
#include "rw/core/stdc/string.h"

namespace {

// Update counts.
enum
{
    kDebounceUpdates = 3,   // a button keeps a new state for at least this many updates
    kRepeatDelay = 24,      // updates from a press to the second repeat
    kRepeatInterval = 12    // updates between the repeats after that
};

} // namespace

/**
  \brief Creates a pad with no buttons.
*/
// 0x837362F8
cInputPad::cInputPad()
    : mNumButtons(0)
{
}

// 0x83736310
cInputPad::~cInputPad()
{
}

/**
  \brief Takes a new sample of the pad's button values and updates each button's states: a value
         above 0.5 is down. A change of state is ignored for kDebounceUpdates updates after the
         last one. A held button repeats when it goes down, kRepeatDelay updates later and then
         every kRepeatInterval updates.
  \param values      The button values (numbuttons of them).
  \param numbuttons  The number of buttons; buttons beyond the previous count start cleared.
*/
// 0x83736320
void cInputPad::Update(const float *values, int numbuttons)
{
#line 21
    XCORE_ASSERT(numbuttons <= InputDevices::kMaxButtons);
    XCORE_ASSERT(numbuttons >= 0);
    XCORE_ASSERT(mNumButtons <= InputDevices::kMaxButtons);
    XCORE_ASSERT(mNumButtons >= 0);

    if (mNumButtons < numbuttons)
        rw::core::stdc::MemFill32(&mButtons[mNumButtons], 0, (numbuttons - mNumButtons) * sizeof(tButton));
    mNumButtons = numbuttons;

    for (int i = 0; i < numbuttons; ++i)
    {
        tButton &button = mButtons[i];
        float value = values[i];
        button.Value = value;
        bool isDown = value > 0.5f;

        if (button.DebounceCount < kDebounceUpdates)
        {
            button.IsPressed = false;
            button.IsReleased = false;
            button.DebounceCount++;
        }
        else if (isDown == button.IsHeld)
        {
            button.IsPressed = false;
            button.IsReleased = false;
        }
        else
        {
            button.IsHeld = isDown;
            if (isDown)
            {
                button.IsPressed = true;
                button.IsReleased = false;
            }
            else
            {
                button.IsPressed = false;
                button.IsReleased = true;
            }
            button.DebounceCount = 0;
        }

        if (button.IsHeld)
        {
            if (button.RepeatCount == 0)
            {
                button.IsRepeated = true;
                button.RepeatCount = kRepeatDelay;
            }
            else if (--button.RepeatCount == 0)
            {
                button.IsRepeated = true;
                button.RepeatCount = kRepeatInterval;
            }
            else
            {
                button.IsRepeated = false;
            }
        }
        else
        {
            button.RepeatCount = 0;
            button.IsRepeated = false;
        }
    }
}

/**
  \brief Would draw the pad's buttons; empty in this build.
  \param x             Screen position.
  \param y             Screen position.
  \param buttonvalues  The button values.
  \param numbuttons    The number of buttons.
*/
// 0x837364E8
void cInputPad::Render(float x, float y, const float *buttonvalues, int numbuttons)
{
}
