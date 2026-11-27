// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::util::DebugGraphSignal: scrolling debug graph of a signal over time.

#ifndef UTIL_DEBUGGRAPHSIGNAL_H
#define UTIL_DEBUGGRAPHSIGNAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "debuggraphxy.h"

namespace Sk8 {
namespace util {

/// Debug graph of a value over time, built on DebugGraphXY: Update moves the points already in the graph scaleX pixels to the
/// left and adds the new value (limited to 0..1, drawn upwards) at the right edge, so the graph shows the last sizeX / scaleX
/// values. The box width is sizeX rounded down to a multiple of scaleX (asserts 0 < scaleX <= sizeX).
class DebugGraphSignal : private DebugGraphXY
{
    int mScaleX;
    int mNumSamples;

public:
    DebugGraphSignal(int x, int y, int sizeX, int sizeY, int scaleX);

    ~DebugGraphSignal();

    void Update(float value);

    void Draw();

private:
    DebugGraphSignal(const DebugGraphSignal &);

    DebugGraphSignal &operator=(const DebugGraphSignal &);
};

} // namespace util
} // namespace Sk8

#endif // UTIL_DEBUGGRAPHSIGNAL_H
