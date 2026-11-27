// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flip: image filter that flips an image in place.

#ifndef RW_GRAPHICS_IMAGEOPERATE_FLIP_H
#define RW_GRAPHICS_IMAGEOPERATE_FLIP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that flips an image in place, horizontally (mFlipHorizontal) and/or vertically (mFlipVertical), both off from the
/// ctor 0x8344EA38; Apply returns -3000 for an invalid image. The DXT formats get an extra pass (LocalFlipHorizontalCompressed,
/// LocalFlipVerticalCompressed). Its About is the anonymous-namespace class FlipAbout (flip.cpp).
class Flip
{
    bool mFlipHorizontal;
    bool mFlipVertical;

public:
    Flip(const Flip &other);

    Flip();

    ~Flip();

    Flip &operator=(const Flip &other);

    const IFilterAbout &About() const;

    int Apply(Image &image);

    bool GetHorizontalFlip() const;

    bool GetVerticalFlip() const;

    void SetHorizontalFlip(bool flipEnable);

    void SetVerticalFlip(bool flipEnable);
};

// FlipAbout, the filter's IFilterAbout (an anonymous-namespace class of this namespace), is defined in flip.cpp.
} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_FLIP_H
