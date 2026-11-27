// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cFloatMenuItem: menu item editing a float between Min and Max with the stick, with acceleration.

#include "float.h"

#include "util/menu/menu.h"
#include "util/menu/menusys.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/vpu/scalar.h"
#include "xcore/impl/rect.h"

#include <math.h>

// #line: input's assert sits on its PDB line (it passes __LINE__ 39).

// 0x830A7B88
cFloatMenuItem::cFloatMenuItem()
    : cMenuItem(-1)
    , Caption(NULL)
    , Value(NULL)
    , Min(0.0f)
    , Max(0.0f)
{
    ValueScale = 1.0f;
    ValueOffset = 0.0f;
}

// 0x830A7C38
cFloatMenuItem::cFloatMenuItem(int id, float *value, float minf, float maxf, const char *cap)
    : cMenuItem(id)
    , Caption(cap)
    , Value(value)
    , Min(minf)
    , Max(maxf)
{
    ValueScale = 1.0f;
    ValueOffset = 0.0f;
}

/**
  \brief Handles the base item's keys, then moves the shown value (*Value * ValueScale + ValueOffset)
         with the stick, faster the longer it is held, slower with the shoulder buttons.
  \param inputIndex  The pad input (0..kMaxAccelInputs-1 have their own acceleration state).
  \return            What cMenuItem::input returned.
*/
// 0x830B6D70
tMIR cFloatMenuItem::input(int inputIndex)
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

        tAccelInfo *info = &DefaultAccelInfo;
        if (inputIndex >= 0 && inputIndex < kMaxAccelInputs)
            info = &AccelInfos[inputIndex];
#line 39
        XCORE_ASSERT(info != 0);

        int count;
        if (dir == info->AccelDir)
        {
            count = info->AccelCount + 1;
        }
        else
        {
            count = 0;
            info->AccelDir = dir;
        }
        info->AccelCount = count;

        if (dir != 0)
        {
            // Both shoulder buttons: 50 times slower, left: 20, right: 5.
            float slowdown = 1.0f;
            if (getLeftShift(inputIndex) && getRightShift(inputIndex))
                slowdown = 50.0f;
            else if (getLeftShift(inputIndex))
                slowdown = 20.0f;
            else if (getRightShift(inputIndex))
                slowdown = 5.0f;

            const float invSlowdown = 1.0f / slowdown;

            // Speed factor 1 for the first frames held, then count^2 / (288 * slowdown) once larger.
            const float accel = rw::math::Max(1.0f, (float)(count * count) * invSlowdown * 50.0f * 0.000069444446f);

            float value = getValue() + accel * 0.00005f * invSlowdown * (Max - Min) * delta;
            if (value < Min)
                value = Min;
            if (value > Max)
                value = Max;

            *Value = (value - ValueOffset) / ValueScale;
            getMenu().onChange(this);
        }
    }

    return result;
}

/**
  \brief Sets the value to 0, or to Min when 0 is below the range.
*/
// 0x830A1638
void cFloatMenuItem::zeroValue()
{
    if (Min <= 0.0f)
        *Value = 0.0f;
    else
        *Value = Min;
}

/**
  \brief Sizes the item for its caption and the widest value text.
  \return  The item's size.
*/
// 0x830BDAC0
xcore::tRect cFloatMenuItem::preRender()
{
    return textPreRender(Caption, NULL, "-9999999999.999");
}

/**
  \brief Formats a value with fewer decimals the larger it is (4 below 1, none from 1000 on, %.3g
         from 10^7 on).
  \param value  The value.
  \return       The text.
*/
// 0x830C3DA8
static eastl::basic_string<char, eastl::allocator> prettyFloat(float value)
{
    // Decimal exponent of the value (a small bias keeps exact powers of ten from rounding down). The
    // binary loads the 10 from cMenuItem::kMenuWidthPad's storage (same value; every 10.0f of the
    // utility_lib unit does).
    const int log10 = (int)rw::math::vpu::Floor(
        rw::math::vpu::Log(rw::math::vpu::VecFloat(fabsf(value))) / rw::math::vpu::Log(rw::math::vpu::VecFloat(10.0f))
        + 0.000043431621f);

    const char *format;
    if (log10 <= -1)
        format = "%.4f";
    else if (log10 <= 0)
        format = "%.3f";
    else if (log10 <= 1)
        format = "%.2f";
    else if (log10 <= 2)
        format = "%.1f";
    else if (log10 <= 6)
        format = "%.0f";
    else
        format = "%.3g";

    return eastl::basic_string<char, eastl::allocator>(eastl::basic_string<char, eastl::allocator>::CtorSprintf(), format, value);
}

/**
  \brief Draws the caption and the shown value.
  \param rect  Where to draw the item.
*/
// 0x830C3FF8
void cFloatMenuItem::render(const xcore::tRect &rect)
{
    const eastl::basic_string<char, eastl::allocator> pretty = prettyFloat(getValue());

    textRender(rect, Caption, NULL, pretty.c_str(), false);
}
