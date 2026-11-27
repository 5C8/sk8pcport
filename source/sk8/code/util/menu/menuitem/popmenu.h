// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cPopMenuItem: menu item that closes the menu it is in.

#ifndef UTIL_MENU_MENUITEM_POPMENU_H
#define UTIL_MENU_MENUITEM_POPMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"

/// Menu item (24 bytes) that closes its menu: selecting it pops the menu off the menu system (cMenuSys::popMenu); drawn as its
/// Caption. The default constructor and setCaption are not in the binary.
class cPopMenuItem : public cMenuItem
{
    const char *Caption;

public:
    cPopMenuItem(const char *cap);

    cPopMenuItem();

    void setCaption(const char *);

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);
};

#endif // UTIL_MENU_MENUITEM_POPMENU_H
