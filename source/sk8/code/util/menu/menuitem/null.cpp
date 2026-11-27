// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cNullMenuItem: a label in a debug menu, its caption drawn centred; it never takes the focus.

#include "null.h"

#include "xcore/impl/rect.h"

// 0x830A1AB8
cNullMenuItem::cNullMenuItem(const char *cap)
    : cMenuItem(-1)
    , Caption(cap)
{
}

// 0x830A1AF0
int cNullMenuItem::canHaveFocus()
{
    return 0;
}

// 0x830B8800
xcore::tRect cNullMenuItem::preRender()
{
    return textPreRender(NULL, Caption, NULL);
}

// 0x830BE8A0
void cNullMenuItem::render(const xcore::tRect &rect)
{
    textRender(rect, NULL, Caption, NULL, false);
}
