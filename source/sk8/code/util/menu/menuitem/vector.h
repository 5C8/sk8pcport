// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cVectorMenuItem and cVectorTitleMenuItem: menu item that edits a Vector4 through X, Y and Z float items.

#ifndef UTIL_MENU_MENUITEM_VECTOR_H
#define UTIL_MENU_MENUITEM_VECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "expand.h"
#include "float.h"

namespace rw {
namespace math {
namespace vpu {

class Vector4;

} // namespace vpu
} // namespace math
} // namespace rw

/// Title line of a vector menu item: draws the caption and the x, y, z and w of the vector it shows.
class cVectorTitleMenuItem : public cMenuItem
{
    rw::math::vpu::Vector4 *Vector;
    const char *Caption;

public:
    cVectorTitleMenuItem(const char *cap, rw::math::vpu::Vector4 *v);

    virtual int canHaveFocus();

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);

    void setCaption(const char *);
};

/// Menu item that edits a Vector4: it expands into X, Y and Z float items (limited to min..max)
/// under a title line, and can keep the vector normalized.
class cVectorMenuItem : public cExpandMenuItem
{
public:
    /// The vector components the item edits.
    enum tVMIColor
    {
        VMI_X = 0,
        VMI_Y = 1,
        VMI_Z = 2,
    };

private:
    rw::math::vpu::Vector4 *Vector;
    float vecX;
    float vecY;
    float vecZ;
    float Min;
    float Max;
    cFloatMenuItem X;
    cFloatMenuItem Y;
    cFloatMenuItem Z;
    cVectorTitleMenuItem Title;
    bool Normalize;

public:
    cVectorMenuItem(int id, rw::math::vpu::Vector4 *v, float min, float max, const char *caption);

    void setCaption(const char *);

    virtual tMIR input(int inputIndex);
};

#endif // UTIL_MENU_MENUITEM_VECTOR_H
