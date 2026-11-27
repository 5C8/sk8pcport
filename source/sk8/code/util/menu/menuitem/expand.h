// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cExpandMenuItem: a debug menu item that shows a title item and, while it has the focus, the
/// items below it.

#ifndef UTIL_MENU_MENUITEM_EXPAND_H
#define UTIL_MENU_MENUITEM_EXPAND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/menu/menu.h"
#include "xcore/impl/rect.h"

class cExpandMenuItem;

/// The menu inside a cExpandMenuItem that holds its title item (first) and the expanded items; it
/// passes the items' commands and changes on to the expand item (Item).
class cExpandMenuItemMenu : public cMenu
{
    // The expand items work on their menu's items, focus and menu system directly (protected in cMenu).
    friend class cExpandMenuItem;
    friend class cRGBAMenuItem;

public:
    cExpandMenuItem *Item;

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onChange(cMenuItem *item);
};

/// A menu item showing its Title item, and while it has the focus the other items of ExpandMenu
/// below it, indented (ItemRect holds their rectangles): its input goes to the focused item of
/// ExpandMenu, and moving past either end moves the focus on to the next or previous item of the
/// outer menu.
class cExpandMenuItem : public cMenuItem
{
protected:
    cMenuItem *Title;
    cExpandMenuItemMenu ExpandMenu;
    xcore::tRect ItemRect[90];

public:
    cExpandMenuItem(int id, cMenuItem *title);

    cExpandMenuItem();

    void setTitle(cMenuItem *title);

    void addItem(cMenuItem *p, int pos);

    void remAllItems();

    void remItem(int pos);

    virtual void zeroValue();

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &irect);

    virtual void gainFocus(tMIGainFocus whence);

    virtual void loseFocus();

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onChange(cMenuItem *item);
};

#endif // UTIL_MENU_MENUITEM_EXPAND_H
