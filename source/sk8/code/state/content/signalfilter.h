// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Signal filters of the state graph behaviours (ParseFilter, ApplyFilter) and the InAngle test of the conditions.
#ifndef STATE_CONTENT_SIGNALFILTER_H
#define STATE_CONTENT_SIGNALFILTER_H
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "scaffold/util/FastString.h"
#include "rw/math/fpu/scalar.h"
namespace Sk8 {
namespace Behaviours {
static Util::FastString<36> negateName("negate");
static Util::FastString<36> absName("abs");
static Util::FastString<36> oneMinusName("oneMinus");
static Util::FastString<36> clampName("clamp");
static Util::FastString<36> angleFlipName("angleFlip");
static Util::FastString<36> angleRot90Name("angleRot90");
static Util::FastString<36> angleRotN90Name("angleRotN90");

/// Filter that ParseFilter names and ApplyFilter applies to a value: none, negate, absolute value, one minus, clamp,
/// or flip or rotate an angle.
enum eFilter
{
    FILTER_NONE = 0, FILTER_NEGATE = 1, FILTER_ABS = 2, FILTER_ONE_MINUS = 3, FILTER_CLAMP = 4,
    FILTER_ANGLE_FLIP = 5, FILTER_ANGLE_ROT90 = 6, FILTER_ANGLE_ROTN90 = 7,
};
/**
  \brief The filter a name of an attribute names (each 36-character name is compared as its first 30).
  \param filterName  "negate", "abs", "oneMinus", "clamp", "angleFlip", "angleRot90" or "angleRotN90".
  \return            The filter, FILTER_NONE for any other name.
*/
// 0x82FF65C0
inline eFilter ParseFilter(const Util::FastString<30> &filterName)
{
    if (filterName == negateName)
        return FILTER_NEGATE;
    if (filterName == absName)
        return FILTER_ABS;
    if (filterName == oneMinusName)
        return FILTER_ONE_MINUS;
    if (filterName == clampName)
        return FILTER_CLAMP;
    if (filterName == angleFlipName)
        return FILTER_ANGLE_FLIP;
    if (filterName == angleRot90Name)
        return FILTER_ANGLE_ROT90;
    if (filterName == angleRotN90Name)
        return FILTER_ANGLE_ROTN90;
    return FILTER_NONE;
}

/**
  \brief Applies a filter to a value.

  - FILTER_NONE: value unchanged.
  - FILTER_NEGATE: -value.
  - FILTER_ABS: |value|.
  - FILTER_ONE_MINUS: 1 - |value|, with the sign of value.
  - FILTER_CLAMP: value limited to [0, 1].
  - FILTER_ANGLE_FLIP: the angle mirrored about the y axis.
  - FILTER_ANGLE_ROT90: the angle rotated by -90 degrees, wrapped back into [-PI, PI].
  - FILTER_ANGLE_ROTN90: the angle rotated by +90 degrees, wrapped back into [-PI, PI].

  \param value   The value; an angle in radians for the angle filters.
  \param filter  The filter.
  \return        The filtered value.
*/
// 0x82FE8E18
inline float ApplyFilter(float value, eFilter filter)
{
    using rw::math::fpu::PI;
    using rw::math::fpu::HALF_PI;
    using rw::math::fpu::TWO_PI;

    // The sign-dependent filters select with fsel on the sign of value (no branch).
    switch (filter)
    {
    case FILTER_NONE:
        // value is returned as it is.
        break;

    case FILTER_NEGATE:
        // A multiply by -1 (fmuls), not a negation.
        return value * -1.0f;

    case FILTER_ABS:
        return fabsf(value);

    case FILTER_ONE_MINUS:
        // 1 - value for value >= 0, -1 - value below.
        return (float)__fsel(value, 1.0f - value, -1.0f - value);

    case FILTER_CLAMP:
        return rw::math::fpu::Clamp(value, 0.0f, 1.0f);

    case FILTER_ANGLE_FLIP:
        // PI - a for a >= 0, -PI - a below: the result stays in [-PI, PI] and keeps the
        // sign of the angle.
        return (float)__fsel(value, PI - value, -PI - value);

    case FILTER_ANGLE_ROT90:
        {
            // An angle below -PI after the rotation wraps around by a full turn.
            const float unNorm = value - HALF_PI;
            return (unNorm < -PI) ? unNorm + TWO_PI : unNorm;
        }

    case FILTER_ANGLE_ROTN90:
        {
            // An angle above PI after the rotation wraps around by a full turn.
            const float unNorm = value + HALF_PI;
            return (unNorm > PI) ? unNorm - TWO_PI : unNorm;
        }

    default:
        // Not a filter: asserts, then returns the value unchanged
        // like FILTER_NONE.
        XCORE_ASSERT(0);
        break;
    }
    return value;
}
} // namespace Behaviours
namespace Conditions {
/// Whether the direction of (x, y) lies in the arc from startAngle to endAngle (degrees; through 0 when endAngle < startAngle).
// 0x82FE9068
inline bool InAngle(float x, float y, float startAngle, float endAngle)
{
    const float startRadians = startAngle * (rw::math::fpu::PI / 180.0f);
    const float endRadians = endAngle * (rw::math::fpu::PI / 180.0f);

    // ATan2 gives (-PI, PI]; below the x axis it is moved to (PI, 2 PI).
    float angle = rw::math::vpu::ATan2(rw::math::vpu::VecFloat(y), rw::math::vpu::VecFloat(x));
    if (y < 0.0f)
        angle += 6.2831855f;

    if (endRadians >= startRadians)
        return angle >= startRadians && angle <= endRadians;

    // The arc wraps through 0.
    return angle >= startRadians || angle <= endRadians;
}

} // namespace Conditions
} // namespace Sk8

#endif // STATE_CONTENT_SIGNALFILTER_H
