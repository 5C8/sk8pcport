// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::util::DebugGraphSignal: scrolling debug graph of a signal over time.
#include "debuggraphsignal.h"
#include "xcore/impl/assert.h"
// 0x830A3EA8 (cramped: the assert sits on the line the binary passes, 9)
Sk8::util::DebugGraphSignal::DebugGraphSignal(int x, int y, int sizeX, int sizeY, int scaleX)
    : DebugGraphXY(x, y, (sizeX / scaleX) * scaleX, sizeY, sizeX / scaleX), mScaleX(scaleX) {
    XCORE_ASSERT(scaleX > 0 && scaleX <= sizeX);
}

#include "rw/math/fpu/scalar.h"

namespace Sk8 {
namespace util {

/**
  \brief Frees the points (the DebugGraphXY destructor).
*/
// 0x830A3F98
DebugGraphSignal::~DebugGraphSignal()
{
}

/**
  \brief Scrolls the graph scaleX pixels to the left and adds a new value at the right edge.
  \param value  The new value; 0 is drawn at the bottom of the box and 1 at the top (limited to 0..1).
*/
// 0x830A3FA8
void DebugGraphSignal::Update(float value)
{
    // AddPoint drops the oldest point when the buffer is full, so only the points it keeps move.
    int lastPoint = mNumPoints;
    if (lastPoint >= mMaxPoints)
        lastPoint = mMaxPoints - 1;

    for (int point = lastPoint; point >= 0; --point)
        mPoints[point].X -= mScaleX;

    // y is measured downwards from the top of the box.
    AddPoint(1.0f, rw::math::fpu::Clamp(1.0f - value, 0.0f, 1.0f));
}

/**
  \brief Draws the graph.
*/
// 0x830BC600
void DebugGraphSignal::Draw()
{
    DebugGraphXY::Draw();
}

} // namespace util
} // namespace Sk8
