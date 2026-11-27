// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cCharMenuItem: menu item that edits a char value.

#ifndef UTIL_MENU_MENUITEM_CHAR_H
#define UTIL_MENU_MENUITEM_CHAR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"
#include "util/menu/menuitem/callback.h"

/// Menu item (44 bytes) that edits a char between Min and Max: shown as a number after the caption, left and right change it,
/// faster the longer the direction is held (AccelCount, AccelDir, Fraction) and in finer steps with the shoulder buttons;
/// zeroValue sets it to 0, or to Min when that is above 0. setValue and setCaption are not in the binary.
class cCharMenuItem : public cMenuItem
{
    const char *Caption;
    char *Value;
    char Min;
    char Max;
    int AccelCount;
    int AccelDir;
    float Fraction;

public:
    cCharMenuItem(int id, char *value, char mini, char maxi, const char *cap);

    cCharMenuItem(int id);

    cCharMenuItem();

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);

    void setValue(char *);

    void setMinMax(int amin, int amax);

    void setCaption(const char *);

    virtual void zeroValue();
};

#endif // UTIL_MENU_MENUITEM_CHAR_H
