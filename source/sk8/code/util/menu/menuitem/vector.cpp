// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cVectorMenuItem: expandable menu item that edits the x, y and z of a Vector4, with its title row.

#include "vector.h"

#include "util/menu/menu.h"
#include "rw/math/vpu.h"
#include "xcore/impl/rect.h"

#include <stdio.h>

// 0x830A1E20
cVectorTitleMenuItem::cVectorTitleMenuItem(const char *cap, rw::math::vpu::Vector4 *v)
    : cMenuItem(-1)
    , Vector(v)
    , Caption(cap)
{
}

// 0x830A1E78
int cVectorTitleMenuItem::canHaveFocus()
{
    return 0;
}

/**
  \brief Sizes the row: Caption on the left, the vector's x, y and z on the right.
  \return  The row's size.
*/
// 0x830B8DB0
xcore::tRect cVectorTitleMenuItem::preRender()
{
    char tmp[128];
    const float x = Vector->X();
    const float y = Vector->Y();
    const float z = Vector->Z();
    sprintf(tmp, "%.2f, %.2f, %.2f", x, y, z);
    return textPreRender(Caption, NULL, tmp);
}

/**
  \brief Draws Caption on the left and the vector's x, y and z on the right.
  \param rect  Where to draw the row.
*/
// 0x830BE900
void cVectorTitleMenuItem::render(const xcore::tRect &rect)
{
    char tmp[128];
    const float x = Vector->X();
    const float y = Vector->Y();
    const float z = Vector->Z();
    sprintf(tmp, "%.2f, %.2f, %.2f", x, y, z);
    textRender(rect, Caption, NULL, tmp, false);
}

/**
  \brief Builds the title row and the X, Y and Z float items (each limited to min..max), which edit
         copies of v's components.
*/
// 0x830B8E80
cVectorMenuItem::cVectorMenuItem(int id, rw::math::vpu::Vector4 *v, float min, float max, const char *caption)
    : cExpandMenuItem(id, &Title)
    , Vector(v)
    , X(VMI_X, &vecX, min, max, "X")
    , Y(VMI_Y, &vecY, min, max, "Y")
    , Z(VMI_Z, &vecZ, min, max, "Z")
    , Title(caption, v)
{
    vecX = v->X();
    vecY = v->Y();
    vecZ = v->Z();
    ExpandMenu.addItem(&X, -1);
    ExpandMenu.addItem(&Y, -1);
    ExpandMenu.addItem(&Z, -1);
    Normalize = false;
}

/**
  \brief Handles the input like an expandable item, normalizes the edited components when
         Normalize is set, then writes them back to the vector.
  \param inputIndex  The pad input.
  \return            What cExpandMenuItem::input returned.
*/
// 0x830B91F0
tMIR cVectorMenuItem::input(int inputIndex)
{
    const tMIR result = cExpandMenuItem::input(inputIndex);

    if (Normalize)
    {
        // The normalized components are written straight to the edited values (not through
        // ValueScale/ValueOffset).
        const rw::math::vpu::Vector4 tmp(X.getValue(), Y.getValue(), Z.getValue(), 0.0f);
        const float length = rw::math::vpu::Magnitude(tmp);
        X.setValue(tmp.X() / length);
        Y.setValue(tmp.Y() / length);
        Z.setValue(tmp.Z() / length);
    }

    Vector->X() = vecX;
    Vector->Y() = vecY;
    Vector->Z() = vecZ;
    return result;
}
