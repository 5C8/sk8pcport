// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAngleMenuItem: menu item that edits an angle.

#ifndef UTIL_MENU_MENUITEM_ANGLE_H
#define UTIL_MENU_MENUITEM_ANGLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"
#include "util/menu/menuitem/alphabetenum.h"

/// Menu item that edits an angle stored in radians: shown in degrees, changed with acceleration
/// while a direction is held, limited to min..max.
class cAngleMenuItem : public cMenuItem
{
    const char *Caption;
    float *Value;
    float Min;
    float Max;
    int AccelCount;
    int AccelDir;

public:
    cAngleMenuItem(int id, float *value, float minf, float maxf, const char *cap);

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);

    void setValue(float *);

    void setMinMax(float, float);

    void setCaption(const char *);
};

#endif // UTIL_MENU_MENUITEM_ANGLE_H
