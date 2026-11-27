// (c) Electronic Arts. All Rights Reserved.

/// \file
/// HalfAlpha: image filter that halves the alpha of an image.

#ifndef RW_GRAPHICS_IMAGEOPERATE_HALFALPHA_H
#define RW_GRAPHICS_IMAGEOPERATE_HALFALPHA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that halves the alpha channel of an image in place ((alpha << 7) / 255 for A8R8G8B8, alpha * 0.5 for float
/// images), the colors are kept. It has no settings. Its About is the anonymous-namespace class HalfAlphaAbout (halfalpha.cpp).
class HalfAlpha
{
public:
    HalfAlpha(const HalfAlpha &other);

    HalfAlpha();

    ~HalfAlpha();

    HalfAlpha &operator=(const HalfAlpha &other);

    const IFilterAbout &About() const;

    int Apply(Image &inImage);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

// HalfAlphaAbout, the filter's IFilterAbout (an anonymous-namespace class), is defined in halfalpha.cpp.

#endif // RW_GRAPHICS_IMAGEOPERATE_HALFALPHA_H
