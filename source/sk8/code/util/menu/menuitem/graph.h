// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cGraphMenuItem: menu item that edits a curve of points.

#ifndef UTIL_MENU_MENUITEM_GRAPH_H
#define UTIL_MENU_MENUITEM_GRAPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"
#include "rw/math/vpu/vector2.h"

/// Menu item (96 bytes) that edits a curve of NumPoints points (Points) kept inside MinPoint..MaxPoint. Select toggles edit
/// mode (cancel, back and gaining the focus leave it); in edit mode the shoulder buttons pick the point OnPoint and up/down and
/// left/right move its y and x. Bit n of YLock / XLock locks the y / x of point n, x stays between the neighbouring points, and
/// a Slope above (below) 0 keeps y from decreasing (increasing) along the curve. setCaption is not in the binary.
class cGraphMenuItem : public cMenuItem
{
    const char *Caption;
    int NumPoints;
    unsigned int XLock;
    unsigned int YLock;
    int OnPoint;
    rw::math::vpu::Vector2 *Points;
    rw::math::vpu::Vector2 MinPoint;
    rw::math::vpu::Vector2 MaxPoint;
    int Slope;
    bool IsEditMode;

public:
    cGraphMenuItem(int numPts, unsigned int xLock, unsigned int yLock, int slope, rw::math::vpu::Vector2 *points, const rw::math::vpu::Vector2 &minv, const rw::math::vpu::Vector2 &maxv);

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);

    virtual void gainFocus(tMIGainFocus whence);

    void setCaption(const char *);
};

#endif // UTIL_MENU_MENUITEM_GRAPH_H
