// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Blend: image filter that blends a detail image into an image at a position, with one of several
/// blend modes or a custom blend function.

#ifndef RW_GRAPHICS_IMAGEOPERATE_BLEND_H
#define RW_GRAPHICS_IMAGEOPERATE_BLEND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"

namespace rw {
namespace graphics {
namespace imageoperate {

class Rectangle;

/// Image filter that blends mDetail into an image with its top left corner at (mX, mY), in place; it needs a
/// memory pool for the row conversions (GetMemoryPoolDescriptor). Defaults: position (0, 0), no detail image,
/// BLENDMODE_OFF, custom formats A8R8G8B8 and no custom blend function or data (ctor 0x83471200). The filter's
/// About is the anonymous-namespace class BlendAbout (blend.cpp).
class Blend
{
public:
    /// How detail texels are combined with base texels: copied (OFF), copied where opaque (ALPHATEST), copied
    /// without their alpha (IGNOREALPHA), alpha blended, composited, blended as normal maps, burnt, or by the
    /// custom blend function (CUSTOM).
    enum BlendMode
    {
        BLENDMODE_OFF = 0,
        BLENDMODE_ALPHATEST = 1,
        BLENDMODE_IGNOREALPHA = 2,
        BLENDMODE_ALPHA = 3,
        BLENDMODE_COMPOSITE = 4,
        BLENDMODE_NORMALMAP = 5,
        BLENDMODE_BURN = 6,
        BLENDMODE_CUSTOM = 7,
        BLENDMODE_INTERNALNUMMODES = 8,
        BLENDMODE_FORCEENUMSIZEINT = 2147483647,
    };

    /// A blend function: blends numTexels detail texels into base texels (custom data last).
    typedef void BlendTexelsFunction(unsigned char *, const unsigned char *, unsigned int, void *);
private:
    int mX;
    int mY;
    Image mDetail;
    Blend::BlendMode mBlendMode;
    Image::Format mCustomDetailFormat;
    Image::Format mCustomBaseFormat;
    void (*mCustomBlendFunction)(unsigned char *, const unsigned char *, unsigned int, void *);
    void *mCustomBlendData;

public:
    Blend(const Blend &other);

    Blend();

    ~Blend();

    Blend &operator=(const Blend &other);

    int GetMemoryPoolDescriptor(rw::ResourceDescriptor *desc, const Image &image);

    const IFilterAbout &About() const;

    int Apply(Image &image, const rw::Resource &memoryPool);

    int GetX() const;

    int GetY() const;

    const Image &GetDetailImage() const;

    const Blend::BlendMode &GetBlendMode() const;

    Image::Format GetCustomDetailFormat() const;

    Image::Format GetCustomBaseFormat() const;

    Blend::BlendTexelsFunction *GetCustomBlendFunction() const;

    void *GetCustomBlendData() const;

    int SetX(int x);

    int SetY(int y);

    int SetDetailImage(const Image &detailImage);

    int SetBlendMode(const Blend::BlendMode &blendMode);

    void SetCustomBlendFormats(Image::Format detailFormat, Image::Format baseFormat);

    void SetCustomBlendFunction(void (*blendFunction)(unsigned char *, const unsigned char *, unsigned int, void *));

    void SetCustomBlendData(void *customData);
};

// The blend modes on four packed A8R8G8B8 texels (the rows are blended with BlendPackedA8R8G8B8Row, blend.cpp).
__vector4 BlendIgnoreAlphaPackedA8R8G8B8(const __vector4 &detailTexels4, const __vector4 &baseTexels4);

__vector4 BlendAlphaPackedA8R8G8B8(const __vector4 &detailTexels4, const __vector4 &baseTexels4);

__vector4 BlendCompositePackedA8R8G8B8(const __vector4 &detailTexels4, const __vector4 &baseTexels4);

__vector4 BlendNormalMapPackedA8R8G8B8(const __vector4 &detailTexels4, const __vector4 &baseTexels4);

__vector4 BlendBurnPackedA8R8G8B8(const __vector4 &detailTexels4, const __vector4 &baseTexels4);

} // namespace imageoperate
} // namespace graphics
} // namespace rw

// Helpers of blend.cpp (anonymous namespace): the blend functions of each mode for 8888 and 128 bit float
// texels, and the row loops that blend a detail rectangle (converting rows to and from the blend format).
namespace {

void BlendTexelsModeOff(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void *formal);

void BlendTexelsModeAlphaTest(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void *formal);

void BlendTexelsModeOff128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void *formal);

void BlendTexelsModeAlphaTest128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void *formal);

void BlendTexelsModeIgnoreAlpha128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void *formal);

void BlendTexelsModeAlpha128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void *formal);

void BlendTexelsModeComposite128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void *formal);

void BlendTexelsModeNormalMap128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void *formal);

void BlendTexelsModeBurn128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void *formal);

void BlendDetailRows(const rw::graphics::imageoperate::Rectangle &detailRect, unsigned char *baseRowPtr, unsigned int baseRowBytes, const unsigned char *detailRowPtr, unsigned int detailRowBytes, void (*blendFunc)(unsigned char *, const unsigned char *, unsigned int, void *), void *customData);

void BlendDetailRowsConvert(const rw::graphics::imageoperate::Rectangle &detailRect, unsigned char *baseRowPtr, unsigned int baseRowBytes, const unsigned char *detailRowPtr, unsigned int detailRowBytes, int (*convertFromDetail)(void *, const void *, unsigned int), void *detailRowMemPool, int (*convertFromBase)(void *, const void *, unsigned int), int (*convertToBase)(void *, const void *, unsigned int), void *baseRowMemPool, void (*blendFunc)(unsigned char *, const unsigned char *, unsigned int, void *), void *customData);

} // namespace

#endif // RW_GRAPHICS_IMAGEOPERATE_BLEND_H
