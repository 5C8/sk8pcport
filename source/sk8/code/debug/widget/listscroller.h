// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The scroller of the debug menus: turns the vertical stick into up and down steps with auto-repeat.

#ifndef DEBUG_WIDGET_LISTSCROLLER_H
#define DEBUG_WIDGET_LISTSCROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitemwidget.h"
#include "input/inputsk8.h"
#include "rw/math/fpu/scalar.h"
#include "scaffold/core/input/inputmap.h"

#include <math.h>

namespace Sk8 {
namespace Input {

class InputSK8;

} // namespace Input

namespace Debug {

/// Steps through a debug menu with the stick: the action of the current frame (none, up or down) and the
/// auto-repeat state.
class ListScroller
{
public:
    /// The step of the current frame.
    enum ScrollAction
    {
        SA_NOTHING = 0,
        SA_UP = 1,
        SA_DOWN = 2,
    };

private:
    ListScroller::ScrollAction mAction;
    float mScrollValue;
    bool mUpButton;
    bool mDownButton;

public:
    ListScroller()
    : mScrollValue(0.0),
          mAction(SA_NOTHING),
          mUpButton(false),
          mDownButton(false)
    {
    }

    void Reset()
    {
        mScrollValue = 0.0;
    }

    ListScroller::ScrollAction GetAction() const
    {
        return mAction;
    }

    /**
      \brief Reads the vertical stick of the shot editor: a push past the digital dead zone scrolls one step at
             once, a held push repeats (the scroll value reaches 8, or -8, at about 1/8 s per step past the first);
             a step sets the action (SA_DOWN or SA_UP) for this frame only. Without a push the value falls back
             to 0.
      \param dT      Frame time.
      \param pInput  The controller input.
    */
    void Update(const float dT, Sk8::Input::InputSK8 *pInput)
    {
        bool up = false;
        bool down = false;

        // The left stick, or the triggers when they are pushed.
        float scroll = -pInput->getShotEditorTranslateZValue();
        mAction = SA_NOTHING;
        if (pInput->getShotEditorFOVValue() != 0.0f)
            scroll = -pInput->getShotEditorFOVValue();

        const float deadZone = defaultWidgetSettings.mDigitalYDeadZone;
        if (scroll < -deadZone)
            up = true;
        else if (scroll > deadZone)
            down = true;
        if (fabsf(scroll) < deadZone)
            scroll = 0.0f;

        mScrollValue += scroll;

        // A new push steps at once.
        if (up && !mUpButton)
            mScrollValue = -8.0f;
        if (down && !mDownButton)
            mScrollValue = 8.0f;

        if (mScrollValue >= 8.0f)
        {
            mScrollValue = 0.0f;
            mAction = SA_DOWN;
        }

        if (mScrollValue <= -8.0f)
        {
            mScrollValue = 0.0f;
            mAction = SA_UP;
        }

        mScrollValue = rw::math::fpu::Clamp(mScrollValue, -8.0f, 8.0f);

        // The value decays towards 0 at 8 per second.
        if (mScrollValue > 0.0f)
        {
            mScrollValue = mScrollValue - dT * 8.0f;
            if (mScrollValue < 0.0f)
                mScrollValue = 0.0f;
        }
        else
        {
            mScrollValue = dT * 8.0f + mScrollValue;
            if (mScrollValue > 0.0f)
                mScrollValue = 0.0f;
        }

        mUpButton = up;
        mDownButton = down;
    }
};

} // namespace Debug
} // namespace Sk8

#endif // DEBUG_WIDGET_LISTSCROLLER_H
