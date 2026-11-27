// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cRGBTitleMenuItem: a debug menu title row that shows a caption and a colour swatch.

#ifndef UTIL_MENU_MENUITEM_RGBTITLE_H
#define UTIL_MENU_MENUITEM_RGBTITLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"

namespace xcore {

struct tRGBA;

} // namespace xcore

/// A menu row showing Caption and a swatch of the colour *Color (the title of a cRGBAMenuItem); it
/// never takes the focus (canHaveFocus returns 0).
class cRGBTitleMenuItem : public cMenuItem
{
    xcore::tRGBA *Color;
    const char *Caption;

public:
    cRGBTitleMenuItem(const char *cap, xcore::tRGBA *c);

    virtual int canHaveFocus();

    virtual xcore::tRect preRender();

    // 0x830A1B78
    virtual void render(const xcore::tRect &rect)
    {
        renderForced(rect, false);
    }

    virtual void renderForced(const xcore::tRect &rect, bool forceSelectedStyle);

    void setCaption(const char *);
};

#endif // UTIL_MENU_MENUITEM_RGBTITLE_H
