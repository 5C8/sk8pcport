// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Outline: image filter that draws an outline around the shapes of an image.

#ifndef RW_GRAPHICS_IMAGEOPERATE_OUTLINE_H
#define RW_GRAPHICS_IMAGEOPERATE_OUTLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"
#include "texelblock.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that draws an outline around the shapes of an image into a new image mThickness pixels bigger on every side:
/// the alpha of the source is stamped in mOutlineColor (mOutlineColorFloat for float images) at every offset within
/// mThickness pixels (a disc), then the source is drawn over it. Defaults (ctor 0x83464AB8): opaque white, thickness 1. Its
/// About is the anonymous-namespace class OutlineAbout (outline.cpp).
class Outline
{
    ArgbTemplate<unsigned char,unsigned int,255> mOutlineColor;
    TexelBlock::A32R32G32B32F mOutlineColorFloat;
    int mThickness;

public:
    Outline(const Outline &other);

    Outline();

    ~Outline();

    Outline &operator=(const Outline &other);

    int GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image) const;

    const IFilterAbout &About() const;

    int Apply(Image &out, const Image &in);

    const ArgbTemplate<unsigned char,unsigned int,255> &GetOutlineColor() const;

    int GetThickness() const;

    const TexelBlock::A32R32G32B32F &GetColorFloat() const;

    void SetOutlineColor(const ArgbTemplate<unsigned char,unsigned int,255> &color);

    void SetThickness(int thickness);

    void SetColorFloat(const TexelBlock::A32R32G32B32F &color);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

// OutlineAbout, the filter's IFilterAbout (an anonymous-namespace class), is defined in outline.cpp.

#endif // RW_GRAPHICS_IMAGEOPERATE_OUTLINE_H
