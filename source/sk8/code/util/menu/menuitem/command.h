// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cCommandMenuItem: a debug menu item that sends a command to its menu when selected.

#ifndef UTIL_MENU_MENUITEM_COMMAND_H
#define UTIL_MENU_MENUITEM_COMMAND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"

/// A menu item showing Caption centred, or Caption on the left and State (a status text) on the right
/// when State is set: selecting it (kMenuKeySelect, unless the item is locked) calls its menu's
/// onCommand with the item and Arg.
class cCommandMenuItem : public cMenuItem
{
    const char *Caption;
    const char *State;
    int Arg;
    void *Data;

public:
    cCommandMenuItem(int id, const char *cap, int arg);

    cCommandMenuItem(int id);

    cCommandMenuItem();

    void init(const char *cap, int arg);

    // 0x82BEA150
    void setStateText(const char *s)
    {
        State = s;
    }

    // 0x830A12D0
    void setCaption(const char *cap)
    {
        Caption = cap;
    }

    const char *getCaption() const;

    void setData(void *);

    void *getData();

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);
};

#endif // UTIL_MENU_MENUITEM_COMMAND_H
