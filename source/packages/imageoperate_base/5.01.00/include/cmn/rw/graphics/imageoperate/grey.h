// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Grey: image filter that turns an image into grey scale.

#ifndef RW_GRAPHICS_IMAGEOPERATE_GREY_H
#define RW_GRAPHICS_IMAGEOPERATE_GREY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that turns an image into grey scale in place: red, green and blue all become the luminance of the pixel
/// ((77 R + 151 G + 28 B + 128) >> 8 for A8R8G8B8, 0.3 R + 0.59 G + 0.11 B for A32R32G32B32F), alpha is kept. It has no settings.
/// Its About is the anonymous-namespace class GreyAbout (grey.cpp).
class Grey
{
public:
    Grey(const Grey &other);

    Grey();

    ~Grey();

    Grey &operator=(const Grey &other);

    const IFilterAbout &About() const;

    int Apply(Image &image);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

// GreyAbout, the filter's IFilterAbout (an anonymous-namespace class), is defined in grey.cpp.

#endif // RW_GRAPHICS_IMAGEOPERATE_GREY_H
