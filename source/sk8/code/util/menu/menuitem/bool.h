// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cBoolMenuItem: menu item that toggles a bool.

#ifndef UTIL_MENU_MENUITEM_BOOL_H
#define UTIL_MENU_MENUITEM_BOOL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"
#include "util/menu/menuitem/argb.h"

/// Menu item (36 bytes) that toggles a bool flag; drawn as the caption followed by the on or off text when both
/// texts are given.
class cBoolMenuItem : public cMenuItem
{
    const char *Caption;
    const char *OnText;
    const char *OffText;
    bool *Flag;

public:
    cBoolMenuItem(int id, bool *flag, const char *cap, const char *on, const char *off);

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);

    void setValue(bool *);

    void setCaption(const char *);
};

#endif // UTIL_MENU_MENUITEM_BOOL_H
