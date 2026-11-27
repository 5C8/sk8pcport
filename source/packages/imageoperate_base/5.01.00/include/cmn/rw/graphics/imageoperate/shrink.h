// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Shrink: image filter that finds the bounds of the content of an image.

#ifndef RW_GRAPHICS_IMAGEOPERATE_SHRINK_H
#define RW_GRAPHICS_IMAGEOPERATE_SHRINK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that finds the smallest rectangle that holds the content of an image, without changing the image: Apply starts
/// from the whole image (mLeft, mTop, mRight, mBottom = 0, 0, width, height) and moves each side inwards while its row or column
/// is empty, that is fully transparent (mRemoveTransparent) and/or all of the color of the upper left pixel
/// (mRemoveUpperLeft). The result is read with GetNewXOrigin, GetNewYOrigin, GetNewWidth and GetNewHeight. Defaults (ctor
/// 0x83450760): transparent pixels removed, upper left color not. Its About is the anonymous-namespace class ShrinkAbout
/// (shrink.cpp).
class Shrink
{
    bool mRemoveTransparent;
    bool mRemoveUpperLeft;
    int mLeft;
    int mTop;
    int mRight;
    int mBottom;

public:
    Shrink(const Shrink &other);

    Shrink();

    ~Shrink();

    Shrink &operator=(const Shrink &other);

    const IFilterAbout &About() const;

    int Apply(const Image &image);

    bool GetRemoveTransparent() const;

    bool GetRemoveUpperLeft() const;

    int GetNewXOrigin() const;

    int GetNewYOrigin() const;

    int GetNewWidth() const;

    int GetNewHeight() const;

    void SetRemoveTransparent(bool removeTransparent);

    void SetRemoveUpperLeft(bool removeUpperLeft);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

// ImageRect (the rectangle Apply shrinks, an anonymous-namespace struct with a constructor taking left, right, top and bottom)
// and ShrinkAbout (the filter's IFilterAbout) are defined in shrink.cpp.

#endif // RW_GRAPHICS_IMAGEOPERATE_SHRINK_H
