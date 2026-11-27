// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cSpaceMenuItem: a blank spacer between menu items.

#ifndef UTIL_MENU_MENUITEM_SPACE_H
#define UTIL_MENU_MENUITEM_SPACE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"

/// Menu item that only leaves a gap of Space between two items; it cannot take focus.
class cSpaceMenuItem : public cMenuItem
{
    int Space;

public:
    cSpaceMenuItem(int space);

    virtual int canHaveFocus();

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);
};

#endif // UTIL_MENU_MENUITEM_SPACE_H
