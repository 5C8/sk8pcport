// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Crop: image filter that copies a rectangle of an image into a new image, and the index helpers it samples with.

#ifndef RW_GRAPHICS_IMAGEOPERATE_CROP_H
#define RW_GRAPHICS_IMAGEOPERATE_CROP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"
#include "texelblock.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that crops the mWidth x mHeight rectangle at (mX, mY) of the input image into the output image (the output
/// descriptor is the input's with that size and one mipmap level; a size below 1 is an error). Where the rectangle reaches
/// outside the input, mXMode and mYMode say what is read there along each axis: CROPMODE_FILL the fill color (mColor, or
/// mColorFloat for float images), CROPMODE_CLAMP the nearest edge pixel, CROPMODE_WRAP and CROPMODE_MIRROR the image repeated,
/// the second one mirrored on every other repetition. Defaults (ctor 0x834608E8): rectangle 0, 0, 0 x 0, both modes
/// CROPMODE_FILL, mColor opaque black, mColorFloat zero. Its About is the anonymous-namespace class CropAbout (crop.cpp).
class Crop
{
public:
    /// How Crop reads a pixel outside the input along one axis (the helpers SampleFill, SampleClamp, SampleWrap and SampleMirror).
    enum CropMode
    {
        CROPMODE_FILL = 0,
        CROPMODE_CLAMP = 1,
        CROPMODE_WRAP = 2,
        CROPMODE_MIRROR = 3,
        CROPMODE_FORCEENUMSIZEINT = 2147483647,
    };

private:
    int mX;
    int mY;
    int mWidth;
    int mHeight;
    ArgbTemplate<unsigned char,unsigned int,255> mColor;
    TexelBlock::A32B32G32R32F mColorFloat;
    Crop::CropMode mXMode;
    Crop::CropMode mYMode;

public:
    Crop(const Crop &other);

    Crop();

    ~Crop();

    Crop &operator=(const Crop &other);

    int GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image);

    const IFilterAbout &About() const;

    int Apply(Image &out, const Image &in);

    int GetX() const;

    int GetY() const;

    int GetWidth() const;

    int GetHeight() const;

    const ArgbTemplate<unsigned char,unsigned int,255> &GetColor() const;

    const TexelBlock::A32B32G32R32F &GetColorFloat() const;

    const Crop::CropMode &GetXMode() const;

    const Crop::CropMode &GetYMode() const;

    int SetX(int x);

    int SetY(int y);

    int SetWidth(int width);

    int SetHeight(int height);

    int SetColor(const ArgbTemplate<unsigned char,unsigned int,255> &color);

    void SetColorFloat(const TexelBlock::A32B32G32R32F &color);

    int SetXMode(const Crop::CropMode &xMode);

    int SetYMode(const Crop::CropMode &yMode);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

// Helpers of crop.cpp (anonymous namespace), one per CropMode: they map the source index sindex along an axis maxsindex pixels
// long. SampleFill leaves it (the fill color is used for indices outside the image), SampleClamp limits it to the edge pixels,
// SampleWrap and SampleMirror repeat the image. CropAbout, the filter's IFilterAbout, is defined in
// crop.cpp. The PDB has no name for the parameters of SampleFill (unused); they are
// named like those of the other three.
namespace {

void SampleFill(int &sindex, int maxsindex);

void SampleClamp(int &sindex, int maxsindex);

void SampleWrap(int &sindex, int maxsindex);

void SampleMirror(int &sindex, int maxsindex);

} // namespace

#endif // RW_GRAPHICS_IMAGEOPERATE_CROP_H
