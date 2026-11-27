// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::util::DebugGraphXY: debug graph of points drawn on the screen with the debug overlay.

#ifndef UTIL_DEBUGGRAPHXY_H
#define UTIL_DEBUGGRAPHXY_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace util {

/// Debug graph drawn on the screen through the debug overlay: a framed box of mSizeX by mSizeY pixels at (mX, mY) with grid
/// lines, and a line through up to mMaxPoints points with a white marker on the newest. AddPoint takes x and y as fractions of
/// the box size, stores the point first and pushes the older ones back (the oldest falls off when the buffer, "XYPoints" in the
/// debug memory category, is full).
class DebugGraphXY
{
public:
    /// A point of the graph, in pixels from the top left corner of the box.
    struct XYPoint
    {
        int X;
        int Y;
    };

protected:
    int mX;
    int mY;
    int mSizeX;
    int mSizeY;
    int mMaxPoints;
    int mNumPoints;
    DebugGraphXY::XYPoint *mPoints;

    DebugGraphXY() {}   // not in the binary: empty, DebugGraphSignal::DebugGraphSignal sets every member itself

public:
    DebugGraphXY(int x, int y, int sizeX, int sizeY, int maxPoints);

    ~DebugGraphXY();

    void AddPoint(float x, float y);

    void Draw();
};

} // namespace util
} // namespace Sk8

#endif // UTIL_DEBUGGRAPHXY_H
