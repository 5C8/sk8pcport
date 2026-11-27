// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMenuItem: base class of the items of the debug menus (cMenu).

#ifndef UTIL_MENU_MENUITEM_MENUITEM_H
#define UTIL_MENU_MENUITEM_MENUITEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"
#include "xcore/impl/colour.h"
#include "xcore/impl/rect.h"

namespace Sk8 {
namespace Render {

class cFont;

} // namespace Render
} // namespace Sk8

class cMenu;

/// Where a menu item gets the focus from (cMenuItem::gainFocus): from the item above (the menu moves
/// to its next item), from the item below (previous item), or from outside (the menu opens or sets
/// its focus item directly).
enum tMIGainFocus
{
    MIGF_FromAbove = 0,
    MIGF_FromBelow = 1,
    MIGF_FromOutside = 2,
};

/// What a menu item's input() asks its menu to do.
enum tMIR
{
    MIR_Null = 0,
    MIR_PopMenu = 1,
    MIR_ExitMenu = 2,
    MIR_NextItem = 3,
    MIR_PrevItem = 4,
    MIR_ExitMenuNoPop = 5,
};

/// Bits of cMenuItem::Flags.
enum tMenuItemFlags
{
    MIF_ACTIVE = 1,
    MIF_READONLY = 2,
    MIF_SELECTED = 4,
    MIF_LOCKED = 8,
};

/// The menu keys cMenuItem::getKey turns the pad input into.
enum tMenuKeys
{
    kMenuKeyUp = 0,
    kMenuKeyDown = 1,
    kMenuKeyLeft = 2,
    kMenuKeyRight = 3,
    kMenuKeyLeftShift = 4,
    kMenuKeyRightShift = 5,
    kMenuKeySelect = 6,
    kMenuKeyCancel = 7,
    kMenuKeyBack = 8,
    kMenuKeyOpt1 = 9,
    kMenuKeyOpt2 = 10,
    kMenuKeyNull = 11,
};

// #line: the members of cMenuItem below sit on their PDB lines (getMenu's assert on 103).
#line 28
/// An item of a debug menu (cMenu): it sizes itself in preRender, draws itself in render and gets the
/// pad input while it has the focus. Flags holds its tMenuItemFlags (MIF_ACTIVE, MIF_READONLY, ...).
/// The value items (bool, int, float, enum, colour, ...) derive from it.
class cMenuItem
{
    cMenu *Menu;
    int Flags;
    int ID;
    void *Arg;
public:
    static const xcore::tRGBA kBoxSelectedColor;
    static const xcore::tRGBA kBoxUnselectedColor;
    static const xcore::tRGBA kTextSelectedColor;
    static const xcore::tRGBA kTextUnselectedColor;
    static const float kMenuWidthPad;
    static const float kMenuItemGapX;
    static const float kMenuItemGapY;
    static const float kMinMenuWidth;
    friend class cMenu;    // cMenu::addItem sets Menu (the binary stores it directly)
private:
    cMenuItem(cMenuItem &);

public:
    cMenuItem(int id);

    virtual ~cMenuItem();

    virtual tMIR input(int inputIndex);

    virtual int canHaveFocus();

    virtual xcore::tRect preRender() = 0;

    virtual void render(const xcore::tRect &) = 0;

    // Draws the item, in the selected colours without the focus when forceSelectedStyle is set (as
    // cRGBTitleMenuItem does); the base ignores the flag and draws as render does.
    virtual void renderForced(const xcore::tRect &rect, bool forceSelectedStyle) { render(rect); }
    virtual void gainFocus(tMIGainFocus whence);
    virtual void loseFocus();

    virtual void zeroValue() {}

    void setID(int id) { ID = id; }
    int getID() { return ID; }

    void setArg(void *arg) { Arg = arg; }
    void *getArg() { return Arg; }

    int isActive();
    void activate(int active);
    int isLocked();
    void lock(int iLock);
    int isReadOnly();
    void readOnly(int iReadOnly);

protected:
    xcore::tRect textPreRender(const char *left, const char *center, const char *right);
    void textRender(const xcore::tRect &rect, const char *left, const char *center, const char *right, bool forceSelectedStyle);
    void textRender(const xcore::tRect &rect, const char *left, const char *center, const char *right, const xcore::tRGBA &boxClr, const xcore::tRGBA &textClr);

    tMenuKeys getKey(int inputIndex);
    float getLeft(int inputIndex);
    float getRight(int inputIndex);
    float getUp(int inputIndex);
    float getDown(int inputIndex);
    bool getLeftShift(int inputIndex);
    bool getRightShift(int inputIndex);

    int keyState(int);
    int keyStateNoRepeat(int);

    // Defined in menu.h, which has the complete cMenu and cMenuSys.
    Sk8::Render::cFont &getFont();

    cMenu &getMenu() { XCORE_ASSERT(Menu); return *Menu; }

private:
    void operator=(cMenuItem &);
};

#endif // UTIL_MENU_MENUITEM_MENUITEM_H
