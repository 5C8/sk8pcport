// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cColorMenuItem: menu item that edits one channel of a colour, shown as text and as a colour bar.

#include "color.h"

#include "render/font/font.h"
#include "render/simpledraw.h"
#include "util/menu/menu.h"
#include "util/menu/menusys.h"
#include "xcore/impl/rect.h"

#include <stdio.h>

// The channels of a colour, in tCMIColor order.
enum { kNumChannels = 4 };

static const char *const ColorNames[kNumChannels] = { "Alpha", "Red", "Green", "Blue" };
static const float kColorBarWidth = 80.0f;
static const float kColorBarHeight = 10.0f;

// 0x830A6DD0
cColorMenuItem::cColorMenuItem(xcore::tRGBA *color, cColorMenuItem::tCMIColor adjust)
    : cMenuItem(-1)
    , Color(color)
    , Adjust(adjust)
{
}

/**
  \brief Handles the base item's keys, then the left/right input: while one direction is held the
         channel changes faster and faster (the step grows with the square of the frames held), and
         stays within 0..1.
  \param inputIndex  The pad input.
  \return            What cMenuItem::input returned.
*/
// 0x830B6140
tMIR cColorMenuItem::input(int inputIndex)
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
            // Steps of 1/2560 per frame, (count * 50/60)^2 / 200 of them once that is above 1.
            int speed = count * count * 50 / 60 * 50 / 60 / 200;
            if (speed < 1)
                speed = 1;
            const float step = speed * 0.000390625f;

            // (#line: the binary's assert passes line 34.)
#line 34
            XCORE_ASSERT(Adjust >= 0 && Adjust <= 3);
            float value = (*Color)[Adjust];
            value += step * delta;
            if (value < 0.0f)
                value = 0.0f;
            else if (value > 1.0f)
                value = 1.0f;
            (*Color)[Adjust] = value;

            getMenu().onChange(this);
        }
    }

    return result;
}

/**
  \brief Sizes the item: one text row, as wide as the longest channel name, the value text
         (with room for the 0..255 value) and the colour bar.
  \return  The item's size.
*/
// 0x830B6408
xcore::tRect cColorMenuItem::preRender()
{
    char tmp[64];
    xcore::tRect size;

    sprintf(tmp, "%.3f   999", (float)(*Color)[Adjust]);

    size.X = size.Y = 0.0f;
    size.H = getFont().GetMaxCharHeight() + kMenuWidthPad;

    float nameWidth = 0.0f;
    for (int i = 0; i < kNumChannels; ++i)
    {
        const float width = getFont().TextExtent(ColorNames[i]);
        if (width > nameWidth)
            nameWidth = width;
    }
    size.W = nameWidth;

    // The gaps and the colour bar (kColorBarWidth) right of the text.
    size.W = size.W + getFont().TextExtent(tmp) + 120.0f;
    return size;
}

/**
  \brief Draws the channel name, its value as a fraction and as 0..255, then at the right edge a
         bar fading from the colour with the channel at 0 to the colour with the channel at 1, and
         above it a triangle marking the current value (in the text colour of the focus state).
  \param rect  Where to draw the item.
*/
// 0x830C0F20
void cColorMenuItem::render(const xcore::tRect &rect)
{
    char buf[256];

    const float barLeft = rect.X + rect.W - kMenuWidthPad - kColorBarWidth;
    sprintf(buf, "%s  %.3f  %03d", ColorNames[Adjust], (float)(*Color)[Adjust], (int)((*Color)[Adjust] * 255.99f));
    textRender(rect, buf, NULL, NULL, false);

    // The bar: a quad kColorBarHeight high, centred on the row (the binary loads its 10.0f from
    // cMenuItem::kMenuWidthPad's storage, as every 10.0f of utility_lib).
    xcore::tRGBA channelMin = *Color;
    channelMin[Adjust] = 0.0f;
    xcore::tRGBA channelMax = *Color;
    channelMax[Adjust] = 1.0f;

    const float barTop = rect.H * 0.5f + rect.Y - 5.0f;
    rw::math::vpu::Vector4 v[4] =
    {
        rw::math::vpu::Vector4(barLeft, barTop, 1.0f, 1.0f),
        rw::math::vpu::Vector4(barLeft, barTop + kColorBarHeight, 1.0f, 1.0f),
        rw::math::vpu::Vector4(barLeft + kColorBarWidth, barTop, 1.0f, 1.0f),
        rw::math::vpu::Vector4(barLeft + kColorBarWidth, barTop + kColorBarHeight, 1.0f, 1.0f),
    };
    xcore::tRGBA colour[4];
    colour[0] = channelMin;
    colour[1] = channelMin;
    colour[2] = channelMax;
    colour[3] = channelMax;

    Sk8::Render::SimpleDraw::TriStripC drawMe(4, v, colour);
    drawMe.Draw();

    // The marker: a triangle pointing down at the value, just above the bar.
    const xcore::tRGBA &markerColour = (this == getMenu().getFocusItem()) ? kTextSelectedColor : kTextUnselectedColor;
    const float markerX = barLeft + (*Color)[Adjust] * kColorBarWidth;
    rw::math::vpu::Vector4 triVerts[3] =
    {
        rw::math::vpu::Vector4(markerX - 5.0f, barTop - 7.0f, 1.0f, 1.0f),
        rw::math::vpu::Vector4(markerX, barTop - 2.0f, 1.0f, 1.0f),
        rw::math::vpu::Vector4(markerX + 5.0f, barTop - 7.0f, 1.0f, 1.0f),
    };

    Sk8::Render::SimpleDraw::TriStrip drawMe2(3, triVerts, markerColour);
    drawMe2.Draw();
}
