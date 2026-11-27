// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cColorMenuItem: menu item that edits one channel of a color.

#ifndef UTIL_MENU_MENUITEM_COLOR_H
#define UTIL_MENU_MENUITEM_COLOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"

namespace xcore {

struct tRGBA;

} // namespace xcore

/// Menu item (36 bytes) that edits one channel of a color (xcore::tRGBA), the one Adjust names: shown as the channel name, its
/// value as a fraction and as 0..255 ("Red  0.500  127") and a bar 80 pixels wide at the right edge; left and right change it,
/// faster the longer the direction is held (AccelCount, AccelDir), limited to 0..1.
class cColorMenuItem : public cMenuItem
{
public:
    /// The channel of the color an item edits.
    enum tCMIColor
    {
        CMI_Alpha = 0,
        CMI_Red = 1,
        CMI_Green = 2,
        CMI_Blue = 3,
    };

private:
    xcore::tRGBA *Color;
    cColorMenuItem::tCMIColor Adjust;
    int AccelCount;
    int AccelDir;

public:
    cColorMenuItem(xcore::tRGBA *color, cColorMenuItem::tCMIColor adjust);

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);
};

#endif // UTIL_MENU_MENUITEM_COLOR_H
