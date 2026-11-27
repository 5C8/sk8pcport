// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cSpaceMenuItem: a blank spacer row between menu items.

#include "space.h"

#include "xcore/impl/rect.h"

// 0x830A1BA8
cSpaceMenuItem::cSpaceMenuItem(int space)
    : cMenuItem(-1)
    , Space(space)
{
}

// 0x830A1BE0
int cSpaceMenuItem::canHaveFocus()
{
    return 0;
}

/**
  \brief Sizes the spacer: no width, Space high.
  \return  The size (X and Y 0).
*/
// 0x830A8828
xcore::tRect cSpaceMenuItem::preRender()
{
    xcore::tRect size;
    size.X = size.Y = size.W = 0.0f;
    size.H = (float)Space;
    return size;
}

// 0x830A1BF0
void cSpaceMenuItem::render(const xcore::tRect &rect)
{
}
