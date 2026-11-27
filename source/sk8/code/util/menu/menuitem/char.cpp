// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cCharMenuItem: menu item that edits a char value between a minimum and a maximum.

#include "char.h"

#include "util/menu/menu.h"
#include "util/menu/menusys.h"
#include "rw/math/vpu/scalar.h"
#include "xcore/impl/rect.h"

#include <stdio.h>

// 0x830A6C98
cCharMenuItem::cCharMenuItem()
    : cMenuItem(-1)
    , Caption(NULL)
    , Value(NULL)
    , Min(0)
    , Max(0)
    , Fraction(0.0f)
{
    AccelDir = 0;
    AccelCount = 0;
}

// 0x830A6D10
cCharMenuItem::cCharMenuItem(int id)
    : cMenuItem(id)
    , Caption(NULL)
    , Value(NULL)
    , Min(0)
    , Max(0)
    , Fraction(0.0f)
{
    AccelDir = 0;
    AccelCount = 0;
}

// 0x830A6D70
cCharMenuItem::cCharMenuItem(int id, char *value, char mini, char maxi, const char *cap)
    : cMenuItem(id)
    , Caption(cap)
    , Value(value)
    , Min(mini)
    , Max(maxi)
    , Fraction(0.0f)
{
    AccelDir = 0;
    AccelCount = 0;
}

/**
  \brief Sets the limits and clamps the current value into them.
  \param amin  The new minimum.
  \param amax  The new maximum.
*/
// 0x830A1220
void cCharMenuItem::setMinMax(int amin, int amax)
{
    Max = amax;
    Min = amin;

    if (Value != NULL)
    {
        if (*Value < Min)
            *Value = Min;
        if (*Value > Max)
            *Value = Max;
    }
}

/**
  \brief Sets the value to 0, or to Min when 0 is below it.
*/
// 0x830A1290
void cCharMenuItem::zeroValue()
{
    if (Min <= 0)
        *Value = 0;
    else
        *Value = Min;
}

/**
  \brief Handles the base item's keys, then the left/right input: while one direction is held the
         value changes faster and faster; the shoulder buttons slow it down (both 50 times, left 20,
         right 5). The fractional part of the change is kept in Fraction between frames, and the
         value stays within Min..Max.
  \param inputIndex  The pad input.
  \return            What cMenuItem::input returned.
*/
// 0x830B5D98
tMIR cCharMenuItem::input(int inputIndex)
{
    const tMIR result = cMenuItem::input(inputIndex);

    if (!isLocked() && !isReadOnly() && result == MIR_Null)
    {
        const float delta = getRight(inputIndex) - getLeft(inputIndex);

        // A dead zone of 0.1 around the centre.
        int dir;
        if (delta <= -0.1f || delta >= 0.1f)
            dir = (delta < 0.0f) ? -1 : 1;
        else
            dir = 0;

        int count;
        if (dir == AccelDir)
        {
            count = AccelCount + 1;
        }
        else
        {
            AccelDir = dir;
            Fraction = (float)dir;
            count = 0;
        }
        AccelCount = count;

        if (dir != 0)
        {
            // The speed grows with the square of the frames held.
            const int speed = 50 * (50 * count * count / 60) / 60 / 200;
            const float step = (float)speed * (delta * 0.1f);

            float slowdown = 1.0f;
            if (getLeftShift(inputIndex) && getRightShift(inputIndex))
                slowdown = 50.0f;
            else if (getLeftShift(inputIndex))
                slowdown = 20.0f;
            else if (getRightShift(inputIndex))
                slowdown = 5.0f;

            Fraction += step / slowdown;

            int newval = (int)rw::math::vpu::Floor(rw::math::vpu::VecFloat(*Value + Fraction));
            if (newval < Min)
                newval = Min;
            if (newval > Max)
                newval = Max;

            // Keep what the clamped value did not take up.
            Fraction = (float)(*Value - newval) + Fraction;
            *Value = (char)newval;
            getMenu().onChange(this);
        }
    }

    return result;
}

/**
  \brief Sizes the item for its caption and the widest value text.
  \return  The item's size.
*/
// 0x830BD808
xcore::tRect cCharMenuItem::preRender()
{
    return textPreRender(Caption, NULL, "-99999999");
}

/**
  \brief Draws the caption and the value.
  \param rect  Where to draw the item.
*/
// 0x830C0E98
void cCharMenuItem::render(const xcore::tRect &rect)
{
    char buf[100];

    sprintf(buf, "%d", *Value);
    textRender(rect, Caption, NULL, buf, false);
}
