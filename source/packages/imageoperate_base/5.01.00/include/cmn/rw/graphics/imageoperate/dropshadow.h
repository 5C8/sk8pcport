// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DropShadow: image filter that adds a drop shadow to an image.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DROPSHADOW_H
#define RW_GRAPHICS_IMAGEOPERATE_DROPSHADOW_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"
#include "texelblock.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that adds a drop shadow to an image: the shadow is the image's alpha spread by mSpread and blurred over mSize
/// pixels, drawn in mShadowColor (mShadowColorFloat for float images) at mOpacity, offset by mDistance pixels in the direction
/// of mAngle (degrees; x offset -cos(angle) * distance, y offset sin(angle) * distance). The output image is bigger than the
/// input by the reach of the shadow (GetOutputImageDimensions gives the shift of the origin, the size and the shadow offset);
/// the filter needs a memory pool for the shadow buffers (GetMemoryPoolDescriptor). Defaults (ctor 0x83460D38): opaque white,
/// opacity 1, angle, distance and spread 0, size 1. Its About is the anonymous-namespace class DropShadowAbout (dropshadow.cpp).
class DropShadow
{
    ArgbTemplate<unsigned char,unsigned int,255> mShadowColor;
    TexelBlock::A32R32G32B32F mShadowColorFloat;
    float mOpacity;
    float mAngle;
    float mDistance;
    float mSpread;
    int mSize;

public:
    DropShadow(const DropShadow &other);

    DropShadow();

    ~DropShadow();

    DropShadow &operator=(const DropShadow &other);

    int GetMemoryPoolDescriptor(rw::ResourceDescriptor *desc, const Image &image) const;

    int GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image) const;

    const IFilterAbout &About() const;

    int Apply(Image &out, const Image &in, const rw::Resource &memoryPool);

    void GetOutputImageDimensions(int &outLeft, int &outTop, int &outWidth, int &outHeight, int &outDeltaX, int &outDeltaY, const Image::Descriptor &desc) const;

    const ArgbTemplate<unsigned char,unsigned int,255> &GetShadowColor() const;

    const TexelBlock::A32R32G32B32F &GetShadowColorFloat() const;

    float GetOpacity() const;

    float GetAngle() const;

    float GetDistance() const;

    float GetSpread() const;

    int GetSize() const;

    void SetShadowColor(const ArgbTemplate<unsigned char,unsigned int,255> &color);

    void SetShadowColorFloat(const TexelBlock::A32R32G32B32F &color);

    void SetOpacity(float opacity);

    void SetAngle(float angle);

    void SetDistance(float distance);

    void SetSpread(float spread);

    void SetSize(int size);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

// Helper of dropshadow.cpp (anonymous namespace): blurs the width x height float shadow buffer into outputShadow (a different
// buffer) with a cone filter: every texel within radius weighs 1 - distance / radius. DropShadowAbout, the filter's
// IFilterAbout, is defined in dropshadow.cpp.
namespace {

void ShadowBlur(float *outputShadow, float *shadow, int width, int height, int radius);

} // namespace

#endif // RW_GRAPHICS_IMAGEOPERATE_DROPSHADOW_H
