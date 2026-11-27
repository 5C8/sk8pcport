// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::util::DebugGraphXY: debug graph of up to mMaxPoints points, drawn on the debug overlay.

#include "debuggraphxy.h"

#include "debug/debugoverlay.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace util {

/**
  \brief Creates an empty graph and allocates its point buffer ("XYPoints", debug memory category).
  \param x          Left edge of the box, in pixels.
  \param y          Top edge of the box, in pixels.
  \param sizeX      Width of the box, in pixels.
  \param sizeY      Height of the box, in pixels.
  \param maxPoints  Number of points the graph keeps.
*/
// 0x830A3D08
DebugGraphXY::DebugGraphXY(int x, int y, int sizeX, int sizeY, int maxPoints)
: mX(x),
  mY(y),
  mSizeX(sizeX),
  mSizeY(sizeY),
  mMaxPoints(maxPoints),
  mNumPoints(0)
{
    mPoints = new (kMemCategory_Debug, "XYPoints", 1) XYPoint[maxPoints];
}

/**
  \brief Frees the point buffer.
*/
// 0x830A3DA8
DebugGraphXY::~DebugGraphXY()
{
    delete[] mPoints;
}

/**
  \brief Adds a point as the newest (first) one; the older points move back and the oldest falls off when the buffer is
         full.
  \param x  Horizontal position as a fraction of the box width.
  \param y  Vertical position (downwards) as a fraction of the box height.
*/
// 0x830A3DB8
void DebugGraphXY::AddPoint(float x, float y)
{
    int lastPoint = mNumPoints;
    if (lastPoint >= mMaxPoints)
        lastPoint = mMaxPoints - 1;

    for (int point = lastPoint; point > 0; --point)
        mPoints[point] = mPoints[point - 1];

    mPoints[0].X = (int)((float)mSizeX * x);
    mPoints[0].Y = (int)((float)mSizeY * y);

    if (mNumPoints < mMaxPoints)
        ++mNumPoints;
}

/**
  \brief Draws the graph on the debug overlay: the frame, a grid of centre and quarter lines, a white marker on the newest
         point and lines between the points, from dark red (oldest) to almost white (newest).
*/
// 0x830BBA58
void DebugGraphXY::Draw()
{
    using rw::math::vpu::Vector2;

    // Corners of the frame, one pixel outside the box at the top and left and two at the bottom and right.
    const Vector2 topLeft((float)(mX - 1), (float)(mY - 1));
    const Vector2 topRight((float)(mX + mSizeX + 2), (float)(mY - 1));
    const Vector2 bottomLeft((float)(mX - 1), (float)(mY + mSizeY + 2));
    const Vector2 bottomRight((float)(mX + mSizeX + 2), (float)(mY + mSizeY + 2));

    Debug::DebugOverlay &overlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();

    // Grid: the centre lines, then the quarter lines (the vertical lines start one pixel below the top edge, the
    // horizontal ones one pixel right of the left edge).
    const xcore::tRGBA centreColour(0.3f, 0.3f, 0.3f, 0.4f);
    const xcore::tRGBA quarterColour(0.5f, 0.5f, 0.5f, 0.2f);
    const Vector2 down(0.0f, 1.0f);
    const Vector2 right(1.0f, 0.0f);
    overlay.DrawLine2D((topLeft + topRight) * 0.5f + down, (bottomLeft + bottomRight) * 0.5f, 1, centreColour, 1);
    overlay.DrawLine2D((topLeft + bottomLeft) * 0.5f + right, (topRight + bottomRight) * 0.5f, 1, centreColour, 1);

    overlay.DrawLine2D(topLeft * 0.25f + topRight * 0.75f + down, bottomLeft * 0.25f + bottomRight * 0.75f, 1, quarterColour, 1);
    overlay.DrawLine2D(topLeft * 0.75f + topRight * 0.25f + down, bottomLeft * 0.75f + bottomRight * 0.25f, 1, quarterColour, 1);
    overlay.DrawLine2D(topLeft * 0.25f + bottomLeft * 0.75f + right, topRight * 0.25f + bottomRight * 0.75f, 1, quarterColour, 1);
    overlay.DrawLine2D(topLeft * 0.75f + bottomLeft * 0.25f + right, topRight * 0.75f + bottomRight * 0.25f, 1, quarterColour, 1);

    // Frame.
    overlay.DrawRectangle(topLeft, bottomRight, xcore::tRGBA(0.9f, 0.9f, 0.9f, 0.8f), xcore::tRGBA(0.5f, 0.5f, 0.5f, 0.5f), 1);

    const float colourStep = 1.0f / (float)mNumPoints;

    // Marker on the newest point.
    if (mNumPoints > 0)
    {
        const Vector2 markerTopLeft((float)(mX + mPoints[0].X - 1), (float)(mY + mPoints[0].Y - 1));
        const Vector2 markerBottomRight((float)(mX + mPoints[0].X + 1), (float)(mY + mPoints[0].Y + 1));
        overlay.DrawRectangle(markerTopLeft, markerBottomRight, xcore::tRGBA::kWhite, xcore::tRGBA::kWhite, 1);
    }

    // Lines from the oldest point to the newest; green and blue rise from 0 towards 1 and red from 0.5 towards 1.
    float colourLevel = 0.0f;
    for (int point = mNumPoints - 1; point > 0; --point)
    {
        const xcore::tRGBA colour(colourLevel * 0.5f + 0.5f, colourLevel, colourLevel, 1.0f);
        colourLevel += colourStep;
        overlay.DrawLine2D(Vector2((float)(mX + mPoints[point].X), (float)(mY + mPoints[point].Y)),
                           Vector2((float)(mX + mPoints[point - 1].X), (float)(mY + mPoints[point - 1].Y)),
                           1, colour, 1);
    }
}

} // namespace util
} // namespace Sk8
