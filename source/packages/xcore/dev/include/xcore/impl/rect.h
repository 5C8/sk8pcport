// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::tRect: an axis-aligned rectangle (position and size, in floats).

#ifndef XCORE_IMPL_RECT_H
#define XCORE_IMPL_RECT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace xcore {

/// An axis-aligned rectangle: top-left corner (X, Y), width W and height H.
struct tRect
{
    float X;
    float Y;
    float W;
    float H;

    // 0x82A1BAC8
    tRect(float fx, float fy, float fw, float fh)
        : X(fx),
          Y(fy),
          W(fw),
          H(fh)
    {
    }

    /// Leaves the rectangle uninitialized.
    // 0x830A2690
    tRect()
    {
    }

    void set(float, float, float, float);
};

} // namespace xcore

#endif // XCORE_IMPL_RECT_H
