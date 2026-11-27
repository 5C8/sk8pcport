// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cSubMenuItem: menu item that opens a sub menu.

#ifndef UTIL_MENU_MENUITEM_SUBMENU_H
#define UTIL_MENU_MENUITEM_SUBMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"

class cMenu;

/// Menu item (28 bytes) with a caption and a sub menu; selecting it pushes the sub menu on the menu system.
class cSubMenuItem : public cMenuItem
{
    const char *Caption;
    cMenu *Sub;

public:
    cSubMenuItem(cMenu *sub, const char *cap);

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);

    void setCaption(const char *);

    void setMenu(cMenu *);

    cMenu *getSubMenu();
};

#endif // UTIL_MENU_MENUITEM_SUBMENU_H
