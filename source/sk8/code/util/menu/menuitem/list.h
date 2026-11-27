// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cListMenuItem: a debug menu item that shows a list of menu items inside its menu.

#ifndef UTIL_MENU_MENUITEM_LIST_H
#define UTIL_MENU_MENUITEM_LIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "command.h"
#include "util/menu/menu.h"
#include "xcore/impl/rect.h"

class cListMenuItem;

/// The menu inside a cListMenuItem that holds the list. While the list is empty it holds the
/// PlaceHolder item instead ("List Empty"; IsEmpty set), which addItem replaces.
class cListMenuItemMenu : public cMenu
{
    // The list item works on its menu's items, focus and menu system directly (protected in cMenu).
    friend class cListMenuItem;

public:
    cListMenuItem *Item;
private:
    bool IsEmpty;
    bool InFocus;
    cCommandMenuItem PlaceHolder;

public:
    cListMenuItemMenu();

    virtual cMenuItem *getFocusItem();

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onChange(cMenuItem *item);

    // 0x830A7F08
    virtual void onGainFocus(cMenuSys *parent)
    {
        cMenu::onGainFocus(parent);
        InFocus = true;
    }

    // 0x830A7EC0
    virtual void onLoseFocus()
    {
        cMenu::onLoseFocus();
        InFocus = false;
    }

    // 0x830A16F8
    void SetPlaceholderCaption(const char *caption)
    {
        PlaceHolder.setCaption(caption);
    }

    bool isEmpty();

    void addItem(cMenuItem *p, int pos);

    void remItem(int pos);

    void remAllItems();

    // 0x830A1708: the placeholder does not count.
    int getNumItems()
    {
        if (IsEmpty)
            return 0;
        else
            return NumItems;
    }
};

/// A menu item showing Title and below it a list of up to 90 menu items (ListMenu, drawn in
/// ItemRect): its input goes to the list's focused item, and moving past either end of the list
/// moves the focus on to the next or previous item of the outer menu.
class cListMenuItem : public cMenuItem
{
    const char *Title;
    cListMenuItemMenu ListMenu;
    xcore::tRect ItemRect[90];

public:
    cListMenuItem(int id, const char *title, const char *placeHolder);

    cListMenuItem();

    void addItem(cMenuItem *p, int pos);

    int getNumItems();

    void remAllItems();

    void remItem(int pos);

    cMenuItem *getItem(int);

    cMenuItem *getFocusItem();

    void setFocus(int);

    virtual void zeroValue();

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &irect);

    virtual void gainFocus(tMIGainFocus whence);

    virtual void loseFocus();

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onChange(cMenuItem *item);
};

#endif // UTIL_MENU_MENUITEM_LIST_H
