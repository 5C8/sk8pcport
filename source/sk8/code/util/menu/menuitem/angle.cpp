// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAngleMenuItem: menu item that edits an angle in radians, shown in degrees.

#include "angle.h"

#include "util/menu/menu.h"
#include "util/menu/menusys.h"
#include "rw/math/fpu/scalar.h"
#include "xcore/impl/rect.h"

#include <stdio.h>

// 0x830A6690
cAngleMenuItem::cAngleMenuItem(int id, float *value, float minf, float maxf, const char *cap)
    : cMenuItem(id)
    , Min(minf)
    , Max(maxf)
{
    Caption = cap;
    Value = value;
    AccelDir = 0;
    AccelCount = 0;
}

/**
  \brief Handles the base item's keys, then the left/right input: while one direction is held the
         angle changes faster and faster (the step grows with the square of the frames held), and
         stays within Min..Max.
  \param inputIndex  The pad input.
  \return            What cMenuItem::input returned.
*/
// 0x830B5538
tMIR cAngleMenuItem::input(int inputIndex)
{
    const tMIR result = cMenuItem::input(inputIndex);

    if (!isLocked() && result == MIR_Null)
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
            count = 0;
        }
        AccelCount = count;

        if (dir != 0)
        {
            // Speed factor 1 for the first frames held, then count^2 / 288 once that is larger.
            const float accel = rw::math::Max(1.0f, (float)(count * count) * 0.0034722222f);

            *Value += (accel * 0.00005f) * (Max - Min) * delta;
            if (*Value < Min)
                *Value = Min;
            if (*Value > Max)
                *Value = Max;
            getMenu().onChange(this);
        }
    }

    return result;
}

/**
  \brief Sizes the item for its caption and the widest value text.
  \return  The item's size.
*/
// 0x830BD608
xcore::tRect cAngleMenuItem::preRender()
{
    return textPreRender(Caption, NULL, "-9999999999.999");
}

/**
  \brief Draws the caption and the angle in degrees.
  \param rect  Where to draw the item.
*/
// 0x830C0D70
void cAngleMenuItem::render(const xcore::tRect &rect)
{
    char buf[100];

    sprintf(buf, "%3.2f", *Value * 57.295776f);    // radians to degrees
    textRender(rect, Caption, NULL, buf, false);
}
