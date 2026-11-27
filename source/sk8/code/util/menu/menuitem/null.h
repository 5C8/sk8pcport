// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cNullMenuItem: a debug menu item that only shows a caption.

#ifndef UTIL_MENU_MENUITEM_NULL_H
#define UTIL_MENU_MENUITEM_NULL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"

/// A label in a debug menu: shows Caption centred and never takes the focus (canHaveFocus returns 0).
class cNullMenuItem : public cMenuItem
{
    const char *Caption;
    const char *State;

public:
    cNullMenuItem(const char *cap);

    // 0x827EC268
    void setCaption(const char *cap)
    {
        Caption = cap;
    }

    void setStateText(const char *);

    virtual int canHaveFocus();

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);
};

#endif // UTIL_MENU_MENUITEM_NULL_H
