// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Clear: image filter that fills an image with one colour.

#ifndef RW_GRAPHICS_IMAGEOPERATE_CLEAR_H
#define RW_GRAPHICS_IMAGEOPERATE_CLEAR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"
#include "texelblock.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that fills an image in place with mColor (8 bit formats) or mColorFloat (floating point
/// formats). Defaults: both transparent black (ctor 0x8345FE68). The filter's About is the anonymous-namespace
/// class ClearAbout (clear.cpp).
class Clear
{
    ArgbTemplate<unsigned char,unsigned int,255> mColor;
    TexelBlock::A32R32G32B32F mColorFloat;

public:
    Clear(const Clear &other);

    Clear();

    ~Clear();

    Clear &operator=(const Clear &other);

    const IFilterAbout &About() const;

    int Apply(Image &image);

    void GetColor(ArgbTemplate<unsigned char,unsigned int,255> &outColor) const;

    void SetColor(const ArgbTemplate<unsigned char,unsigned int,255> &color);

    const TexelBlock::A32R32G32B32F &GetColorFloat() const;

    void SetColorFloat(const TexelBlock::A32R32G32B32F &color);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_CLEAR_H
