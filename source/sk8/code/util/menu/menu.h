// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMenu: a menu of the menu system (util/menu), a list of menu items with a focused item.

#ifndef UTIL_MENU_MENU_H
#define UTIL_MENU_MENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/menu/menuitem/menuitem.h"

namespace Sk8 {
namespace Render {

class cFont;

} // namespace Render
} // namespace Sk8

namespace xcore {

struct tRGBA;
struct tRect;

} // namespace xcore

class cMenuSys;

/// A menu run by cMenuSys: up to 90 items (cMenuItem), the focused item and the first item shown.
/// It passes input to the focused item, answers the items' commands and changes, and draws the items
/// and its boxes with the menu system's font.
class cMenu
{
protected:
    int NumItems;
    int FocusItem;
    int TopItem;
    cMenuItem *Items[90];
    cMenuSys *MenuSys;
    int DrawLayer;

    cMenu(cMenu &);

public:
    cMenu();

    virtual ~cMenu();

    virtual tMIR input(int inputIndex);

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onChange(cMenuItem *item);

    virtual void render();

    void addItem(cMenuItem *p, int pos);

    void remItem(cMenuItem *p);

    void remItem(int pos);

    void remAllItems();

    void sortItems(int (*compare)(const cMenuItem *, const cMenuItem *));

    cMenuItem *getItem(int pos);

    // 0x82BEA100
    int getNumItems()
    {
        return NumItems;
    }

    void setFocus(cMenuItem *p);

    void setFocus(int item);

    int getFocus();

    virtual cMenuItem *getFocusItem();

    // 0x827EC248
    cMenuSys *getMenuSys()
    {
        return MenuSys;
    }

    virtual void onGainFocus(cMenuSys *parent);

    virtual void onLoseFocus();

    Sk8::Render::cFont &getFont();

    // Declared in source order: the vtable holds the last-declared overload first (bool at slot 8).
    virtual void drawBox(const xcore::tRect &rect, const xcore::tRGBA &color);

    virtual void drawBox(const xcore::tRect &rect, bool isSelected);

protected:
    void checkFocus();

    void nextFocus();

    void prevFocus();

    void operator=(cMenu &);

    void preRender();

    void postRender();

    void renderUpArrow(const xcore::tRect &rect);

    void renderDownArrow(const xcore::tRect &rect);
};

// cMenuSys comes after cMenu: menusys.h defines cMenu::getFont, and cMenuItem::getFont below calls
// the inline cMenuSys::getFont.
#include "menusys.h"

/**
  \brief The font of the menu system that runs the item's menu.
  \return  The font (cMenuSys::getFont asserts that one is set).
*/
// 0x830A5E98
inline Sk8::Render::cFont &cMenuItem::getFont()
{
    return Menu->getMenuSys()->getFont();
}

#endif // UTIL_MENU_MENU_H
