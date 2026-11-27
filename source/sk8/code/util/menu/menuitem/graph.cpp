// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cGraphMenuItem: menu item that shows a curve of points in a small graph and edits them.

#include "graph.h"

#include "render/font/font.h"
#include "render/simpledraw.h"
#include "util/menu/menu.h"
#include "util/menu/menusys.h"
#include "rw/math/fpu/scalar.h"
#include "xcore/impl/rect.h"

#include <EASTL/string.h>
#include <stdio.h>

// Defined earlier in the utility_lib unity build (bulk unit utility_lib.obj): drawRect in
// util/menu/menu.cpp, prettyFloat in util/menu/menuitem/float.cpp.
static void drawRect(const xcore::tRect &rect, const xcore::tRect &uv, const xcore::tRGBA &color, float z);
static eastl::basic_string<char, eastl::allocator> prettyFloat(float value);

enum
{
    kGraphWidth = 30,           // graph size while not edited...
    kGraphHeight = 20,
    kGraphEditWidth = 300,      // ...and while edited (with the value labels)
    kGraphEditHeight = 200,
    kGraphBorder = 2,           // vertical border around the graph, in units of 5 pixels
    kGraphEditBorder = 4,
    kGraphGridLines = 4         // the value range is split into 4 bands (3 grid lines between)
};

/**
  \brief Builds the item; the curve's points stay owned by the caller.
  \param numPts  The number of points.
  \param xLock   Bit n set: the x of point n cannot be edited.
  \param yLock   Bit n set: the y of point n cannot be edited.
  \param slope   Above 0: y may not decrease along the curve; below 0: may not increase.
  \param points  The points.
  \param minv    The lowest x and y a point can have.
  \param maxv    The highest x and y a point can have.
*/
// 0x830B7088
#line 8
cGraphMenuItem::cGraphMenuItem(int numPts, unsigned int xLock, unsigned int yLock, int slope, rw::math::vpu::Vector2 *points, const rw::math::vpu::Vector2 &minv, const rw::math::vpu::Vector2 &maxv)
    : cMenuItem(-1)
{
    // Assigned in the body: the binary's store order differs from the declaration order. The
    // asserts sit on their original lines (24, 25: #line above).
    NumPoints = numPts;
    Points = points;
    XLock = xLock;
    YLock = yLock;
    Slope = slope;
    MinPoint = minv;
    MaxPoint = maxv;
    Caption = "Hello there!";
    OnPoint = 0;
    IsEditMode = false;

    XCORE_ASSERT(MinPoint.X() < MaxPoint.X());
    XCORE_ASSERT(MinPoint.Y() < MaxPoint.Y());
}

// 0x830A7CD0
void cGraphMenuItem::gainFocus(tMIGainFocus whence)
{
    IsEditMode = false;
}

/**
  \brief Select toggles edit mode; back and cancel leave it. In edit mode the shoulder buttons pick
         the point, up/down move its y and left/right its x (unless locked), by 1/120 of the range
         per unit of stick; the point stays inside MinPoint..MaxPoint, y follows the Slope rule and
         x keeps a gap of 1/max(2 * NumPoints, 50) of the x range to its neighbours. Outside edit
         mode the base item's keys apply.
  \param inputIndex  The pad input.
  \return            MIR_Null in edit mode (and when locked), else what cMenuItem::input returned.
*/
// 0x830B7240
tMIR cGraphMenuItem::input(int inputIndex)
{
    tMIR result = MIR_Null;

    if (!isLocked())
    {
        bool changed = false;

        if (getKey(inputIndex) == kMenuKeySelect)
            IsEditMode = !IsEditMode;

        if (IsEditMode && (getKey(inputIndex) == kMenuKeyBack || getKey(inputIndex) == kMenuKeyCancel))
        {
            IsEditMode = false;
        }
        else if (IsEditMode)
        {
            if (getKey(inputIndex) == kMenuKeyLeftShift)
            {
                if (OnPoint > 0)
                {
                    --OnPoint;
                    changed = true;
                }
            }
            else if (getKey(inputIndex) == kMenuKeyRightShift)
            {
                if (OnPoint < NumPoints - 1)
                {
                    ++OnPoint;
                    changed = true;
                }
            }

            // The smallest x distance between neighbouring points.
            const float minGapX = (1.0f / rw::math::Max(NumPoints * 2.0f, 50.0f)) * (MaxPoint.X() - MinPoint.X());

            const float deltaY = getUp(inputIndex) - getDown(inputIndex);
            if (deltaY != 0.0f && (YLock & (1 << OnPoint)) == 0)
            {
                changed = true;
                Points[OnPoint].Y() += (MaxPoint.Y() - MinPoint.Y()) * deltaY * (1.0f / 120.0f);

                if (Points[OnPoint].Y() > MaxPoint.Y())
                    Points[OnPoint].Y() = MaxPoint.Y();
                if (Points[OnPoint].Y() < MinPoint.Y())
                    Points[OnPoint].Y() = MinPoint.Y();

                // Slope: the curve may not go down (Slope > 0) or up (Slope < 0) between neighbours.
                if (OnPoint < NumPoints - 1)
                {
                    if ((Slope > 0 && Points[OnPoint].Y() > Points[OnPoint + 1].Y())
                        || (Slope < 0 && Points[OnPoint].Y() < Points[OnPoint + 1].Y()))
                    {
                        Points[OnPoint].Y() = Points[OnPoint + 1].Y();
                    }
                }
                if (OnPoint > 0)
                {
                    if ((Slope > 0 && Points[OnPoint].Y() < Points[OnPoint - 1].Y())
                        || (Slope < 0 && Points[OnPoint].Y() > Points[OnPoint - 1].Y()))
                    {
                        Points[OnPoint].Y() = Points[OnPoint - 1].Y();
                    }
                }
            }

            const float deltaX = getRight(inputIndex) - getLeft(inputIndex);
            if (deltaX != 0.0f && (XLock & (1 << OnPoint)) == 0)
            {
                changed = true;
                Points[OnPoint].X() += (MaxPoint.X() - MinPoint.X()) * deltaX * (1.0f / 120.0f);

                if (Points[OnPoint].X() > MaxPoint.X())
                    Points[OnPoint].X() = MaxPoint.X();
                if (Points[OnPoint].X() < MinPoint.X())
                    Points[OnPoint].X() = MinPoint.X();

                // Keep the points in x order, minGapX apart.
                if (OnPoint < NumPoints - 1)
                {
                    if (Points[OnPoint].X() > Points[OnPoint + 1].X() - minGapX)
                        Points[OnPoint].X() = Points[OnPoint + 1].X() - minGapX;
                }
                if (OnPoint > 0)
                {
                    if (Points[OnPoint].X() < Points[OnPoint - 1].X() + minGapX)
                        Points[OnPoint].X() = Points[OnPoint - 1].X() + minGapX;
                }
            }
        }
        else
        {
            result = cMenuItem::input(inputIndex);
        }

        if (changed)
            getMenu().onChange(this);
    }

    return result;
}

// The graph background, the curve (alpha 0, as the binary has it) and the edit cursor.
static xcore::tRGBA kGraphBackColor(1.0f, 0.6f, 0.6f, 0.9f);
static xcore::tRGBA kGraphLineColor(1.0f, 0.0f, 0.0f, 0.0f);
static xcore::tRGBA kGraphCursorColor(1.0f, 0.9f, 0.9f, 0.4f);

/**
  \brief Sizes the item: the caption (at least as wide as a point's value) and the graph, larger
         while the item is edited.
  \return  The item's size.
*/
// 0x830B7BC0
xcore::tRect cGraphMenuItem::preRender()
{
    const bool isEditing = (getMenu().getFocusItem() == this && IsEditMode);
    const float fontHeight = getFont().GetMaxCharHeight();
    const int graphWidth = isEditing ? kGraphEditWidth : kGraphWidth;
    const int graphHeight = isEditing ? kGraphEditHeight : kGraphHeight;

    float textWidth = getFont().TextExtent(Caption);
    const float valueWidth = getFont().TextExtent("9.999,9.999");
    if (textWidth < valueWidth)
        textWidth = valueWidth;
    if (isEditing)
        textWidth += getFont().TextExtent("-9.999");    // the value labels right of the graph

    xcore::tRect size;
    size.X = size.Y = 0.0f;
    if (isEditing)
        size.H = rw::math::Max((float)graphHeight, fontHeight * 2.0f + 5.0f) + 20.0f;
    else
        size.H = getFont().GetMaxCharHeight() + kMenuWidthPad;
    size.W = (float)graphWidth + textWidth + 40.0f;

    return size;
}

/**
  \brief Draws the box, the caption and the graph right of it: the background, the curve and,
         while edited, the value of the current point, the value labels, the grid lines and the
         cursor on the current point.
  \param rect  Where to draw the item.
*/
// 0x830C40A8
void cGraphMenuItem::render(const xcore::tRect &rect)
{
    // The binary re-reads IsEditMode for every "isFocus && IsEditMode" test below (no local).
    const bool isFocus = (getMenu().getFocusItem() == this);

    xcore::tRect boxRect = rect;
    boxRect.X -= 2.5f;
    boxRect.H -= 5.0f;
    getMenu().drawBox(boxRect, isFocus);

    const float fontHeight = getFont().GetMaxCharHeight();
    getFont().SetColor(this == getMenu().getFocusItem() ? kTextSelectedColor : kTextUnselectedColor);
    getFont().Text(rect.X + 10.0f, fontHeight * 0.5f + 5.0f + rect.Y, Caption);

    if (IsEditMode && isFocus)
    {
        // The current point's value below the caption.
        char buffer[128];
        const eastl::basic_string<char, eastl::allocator> xpoint = prettyFloat(Points[OnPoint].X());
        const eastl::basic_string<char, eastl::allocator> ypoint = prettyFloat(Points[OnPoint].Y());
        sprintf(buffer, "%s , %s", xpoint.c_str(), ypoint.c_str());
        getFont().Text(rect.X + 10.0f, rect.Y + 10.0f - 1.0f + fontHeight, buffer);
    }

    // The graph at the right edge, centred vertically; while edited the value labels go right of it.
    xcore::tRect graphRect;
    graphRect.H = rect.H - (float)((isFocus && IsEditMode) ? kGraphEditBorder : kGraphBorder) * 5.0f;
    graphRect.Y = (rect.H - graphRect.H) * 0.5f + rect.Y;
    graphRect.W = (float)((isFocus && IsEditMode) ? kGraphEditWidth : kGraphWidth);
    graphRect.X = rect.W + rect.X - 10.0f - graphRect.W;
    if (isFocus && IsEditMode)
        graphRect.X -= getFont().TextExtent("-9.999") + 2.0f;

    // drawRect ignores its uv rectangle; the binary passes an uninitialized one.
    drawRect(graphRect, xcore::tRect(), kGraphBackColor, 0.5f);

    // Screen position = value * scale + offset (y grows downwards, so yScale is negative).
    const float xScale = graphRect.W / (MaxPoint.X() - MinPoint.X());
    const float yScale = graphRect.H / (MinPoint.Y() - MaxPoint.Y());
    const float xOffset = graphRect.X - MinPoint.X() * xScale;
    const float yOffset = graphRect.Y - MaxPoint.Y() * yScale;

    for (int line = 0; line <= kGraphGridLines; ++line)
    {
        const float fraction = line * (1.0f / kGraphGridLines);

        if (isFocus && IsEditMode)
        {
            getFont().Text(graphRect.X + graphRect.W + 1.0f,
                           yOffset + MinPoint.Y() * yScale + (MaxPoint.Y() - MinPoint.Y()) * fraction * yScale,
                           prettyFloat((MaxPoint.Y() - MinPoint.Y()) * fraction + MinPoint.Y()).c_str());
        }

        if (line != 0 && line < kGraphGridLines)
        {
            // The binary computes the line's y once per end point.
            const float startY = yOffset + MinPoint.Y() * yScale + (MaxPoint.Y() - MinPoint.Y()) * fraction * yScale;
            const float endY = yOffset + MinPoint.Y() * yScale + (MaxPoint.Y() - MinPoint.Y()) * fraction * yScale;
            const rw::math::vpu::Vector4 start(graphRect.X, startY, 1.0f, 1.0f);
            const rw::math::vpu::Vector4 end(graphRect.X + graphRect.W, endY, 1.0f, 1.0f);
            Sk8::Render::SimpleDraw::Line drawMe(start, end, kBoxSelectedColor);
            drawMe.Draw();
        }
    }

    for (int pointIndex = 1; pointIndex < NumPoints; ++pointIndex)
    {
        const float startX = Points[pointIndex - 1].X() * xScale + xOffset;
        const float startY = Points[pointIndex - 1].Y() * yScale + yOffset;
        const float endX = Points[pointIndex].X() * xScale + xOffset;
        const float endY = Points[pointIndex].Y() * yScale + yOffset;
        const rw::math::vpu::Vector4 start(startX, startY, 1.0f, 1.0f);
        const rw::math::vpu::Vector4 end(endX, endY, 1.0f, 1.0f);
        Sk8::Render::SimpleDraw::Line drawMe(start, end, kGraphLineColor);
        drawMe.Draw();
    }

    if (IsEditMode)
    {
        // A 5 x 5 cursor centred on the current point.
        const float pointX = Points[OnPoint].X() * xScale + xOffset;
        const float pointY = Points[OnPoint].Y() * yScale + yOffset;
        const xcore::tRect cursor(pointX - 2.0f, pointY - 2.0f, 5.0f, 5.0f);
        drawRect(cursor, xcore::tRect(), kGraphCursorColor, 1.0f);
    }
}
