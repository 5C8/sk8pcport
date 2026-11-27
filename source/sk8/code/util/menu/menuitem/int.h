// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cIntMenuItem: menu item that edits an int.

#ifndef UTIL_MENU_MENUITEM_INT_H
#define UTIL_MENU_MENUITEM_INT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"

/// Menu item (48 bytes) that edits an int between Min and Max: left and right change it, faster the longer the
/// direction is held (AccelCount, AccelDir, Fraction) and in coarser steps with the shoulder buttons; zeroValue sets
/// it to 0, or to Min when that is above 0.
class cIntMenuItem : public cMenuItem
{
    const char *Caption;
    int *Value;
    int Min;
    int Max;
    int AccelCount;
    int AccelDir;
    float Fraction;

public:
    cIntMenuItem(int id, int *value, int mini, int maxi, const char *cap);

    cIntMenuItem(int id);

    cIntMenuItem();

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);

    void setValue(int *);

    void setMinMax(int amin, int amax);

    void setCaption(const char *);

    virtual void zeroValue();
};

#endif // UTIL_MENU_MENUITEM_INT_H
