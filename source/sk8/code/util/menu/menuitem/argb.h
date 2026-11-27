// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cRGBAMenuItem: menu item that edits an RGBA colour.

#ifndef UTIL_MENU_MENUITEM_ARGB_H
#define UTIL_MENU_MENUITEM_ARGB_H

#if defined _MSC_VER
    #pragma once
#endif

#include "color.h"
#include "expand.h"
#include "rgbtitle.h"
#include "util/menu/menuitem/angle.h"

namespace xcore {

struct tRGBA;

} // namespace xcore

/// Expandable menu item (2032 bytes) that edits an xcore::tRGBA: collapsed it shows the colour title
/// (cRGBTitleMenuItem), in edit mode also the four cColorMenuItem channels Alpha, Red, Green and Blue.
class cRGBAMenuItem : public cExpandMenuItem
{
    bool m_inEditMode;
    xcore::tRGBA *Color;
    cColorMenuItem Alpha;
    cColorMenuItem Red;
    cColorMenuItem Green;
    cColorMenuItem Blue;
    cRGBTitleMenuItem Title;

public:
    cRGBAMenuItem(int id, const char *caption, xcore::tRGBA *color);

    void setCaption(const char *);

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &irect);

    virtual void gainFocus(tMIGainFocus whence);

    virtual void loseFocus();
};

#endif // UTIL_MENU_MENUITEM_ARGB_H
