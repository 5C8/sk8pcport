// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cInputPad: the buttons of a pad as of the last Update, with pressed/released/held/repeat states.
///
/// The button accessors assert with __LINE__ (XCORE_ASSERT_MSG) and the binary has those numbers:
/// the #line directives put each accessor on its lines of the original file.

#ifndef SCAFFOLD_CORE_INPUT_INPUTPAD_H
#define SCAFFOLD_CORE_INPUT_INPUTPAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"

/// A pad's buttons: each button's analog value (down above 0.5) and whether it went down
/// (pressed), came up (released), is down (held) or auto-repeated in the last Update.
class cInputPad
{
public:
    /// The state of one button.
    struct tButton
    {
        float Value;
        bool IsPressed;
        bool IsReleased;
        bool IsHeld;
        bool IsRepeated;
        int RepeatCount;
        int DebounceCount;
    };

private:
    int mNumButtons;
    cInputPad::tButton mButtons[24];

public:
    cInputPad();

    virtual ~cInputPad();

    // 0x827EEA88
    int GetNumButtons() const
    {
        return mNumButtons;
    }

    // 0x82A81168
    float GetButtonValue(int btn) const
#line 34
    {
        if (mNumButtons == 0)
        {
            return 0.0f;
        }
        XCORE_ASSERT_MSG(btn >= 0, "%s(): Button Out of Range! Asking for button %d", "GetButtonValue", btn);
        XCORE_ASSERT_MSG(btn < mNumButtons, "%s(): Button out of Range! Asking for button %d, max=%d", "GetButtonValue", btn, mNumButtons);
        return mButtons[btn].Value;
    }

    // 0x83735CE0
    bool IsButtonHeld(int btn) const
#line 45
    {
        if (mNumButtons == 0)
        {
            return false;
        }
        XCORE_ASSERT_MSG(btn >= 0, "%s(): Button Out of Range! Asking for button %d", "IsButtonHeld", btn);
        XCORE_ASSERT_MSG(btn < mNumButtons, "%s(): Button out of Range! Asking for button %d, max=%d", "IsButtonHeld", btn, mNumButtons);
        return mButtons[btn].IsHeld;
    }

    // 0x83735D90
    bool IsButtonRepeated(int btn) const
#line 56
    {
        if (mNumButtons == 0)
        {
            return false;
        }
        XCORE_ASSERT_MSG(btn >= 0, "%s(): Button Out of Range! Asking for button %d", "IsButtonRepeated", btn);
        XCORE_ASSERT_MSG(btn < mNumButtons, "%s(): Button out of Range! Asking for button %d, max=%d", "IsButtonRepeated", btn, mNumButtons);
        return mButtons[btn].IsRepeated;
    }

    // 0x83735E40
    bool IsButtonPressed(int btn) const
#line 67
    {
        if (mNumButtons == 0)
        {
            return false;
        }
        XCORE_ASSERT_MSG(btn >= 0, "%s(): Button Out of Range! Asking for button %d", "IsButtonPressed", btn);
        XCORE_ASSERT_MSG(btn < mNumButtons, "%s(): Button out of Range! Asking for button %d, max=%d", "IsButtonPressed", btn, mNumButtons);
        return mButtons[btn].IsPressed;
    }

    // 0x83735EF0
    bool IsButtonReleased(int btn) const
#line 78
    {
        if (mNumButtons == 0)
        {
            return false;
        }
        XCORE_ASSERT_MSG(btn >= 0, "%s(): Button Out of Range! Asking for button %d", "IsButtonReleased", btn);
        XCORE_ASSERT_MSG(btn < mNumButtons, "%s(): Button out of Range! Asking for button %d, max=%d", "IsButtonReleased", btn, mNumButtons);
        return mButtons[btn].IsReleased;
    }

    void Update(const float *values, int numbuttons);

    void Render(float x, float y, const float *buttonvalues, int numbuttons);
};

#endif // SCAFFOLD_CORE_INPUT_INPUTPAD_H
