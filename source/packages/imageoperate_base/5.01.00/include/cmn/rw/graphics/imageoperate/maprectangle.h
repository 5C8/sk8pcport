// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MapRectangle: image filter that draws a transformed rectangle of one image into another, and the pixel helpers it uses.

#ifndef RW_GRAPHICS_IMAGEOPERATE_MAPRECTANGLE_H
#define RW_GRAPHICS_IMAGEOPERATE_MAPRECTANGLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/math/vpu/matrix33.h"

namespace rw {
namespace graphics {
namespace imageoperate {

class Rectangle;

/// Image filter that draws the rectangle (mLeft, mTop)-(mRight, mBottom) of the image mSource into an A8R8G8B8 destination
/// image, transformed by the 3x3 matrix mTransform: it takes the bounds of the transformed corners (createBound), clips them
/// to the destination and, for each pixel inside, samples the source through the inverse transform (mSampleMode), multiplies
/// the color by mShadeColor and writes it as mBlendMode says. Defaults (ctor 0x834761E8): identity transform, empty source and
/// rectangle, white shade, BLENDMODE_OFF, SAMPLEMODE_BILINEAR. Its About is the anonymous-namespace class MapRectangleAbout
/// (maprectangle.cpp).
class MapRectangle
{
public:
    /// How a sampled pixel is written to the destination (gCopyPixelFunctions): BLENDMODE_OFF replaces the pixel,
    /// BLENDMODE_COMPOSITE composites it over the pixel there.
    enum BlendMode
    {
        BLENDMODE_OFF = 0,
        BLENDMODE_COMPOSITE = 1,
        BLENDMODE_INTERNALNUMMODES = 2,
        BLENDMODE_FORCEENUMSIZEINT = 2147483647,
    };

    /// How the source is read at a position: the nearest pixel or a bilinear mix of the four around it.
    enum SampleMode
    {
        SAMPLEMODE_POINT = 0,
        SAMPLEMODE_BILINEAR = 1,
        SAMPLEMODE_INTERNALNUMMODES = 2,
        SAMPLEMODE_FORCEENUMSIZEINT = 2147483647,
    };

private:
    rw::math::vpu::Matrix33 mTransform;
    Image mSource;
    int mLeft;
    int mTop;
    int mRight;
    int mBottom;
    ArgbTemplate<unsigned char,unsigned int,255> mShadeColor;
    MapRectangle::BlendMode mBlendMode;
    MapRectangle::SampleMode mSampleMode;

public:
    MapRectangle(const MapRectangle &other);

    MapRectangle();

    ~MapRectangle();

    MapRectangle &operator=(const MapRectangle &other);

    int Apply(Image &dest);

    const IFilterAbout &About() const;

    int SetSourceImage(const Image &source);

    int SetSourceRectCoords(int left, int top, int right, int bottom);

    int SetTransform(const rw::math::vpu::Matrix33 &transform);

    int SetShadeColor(const ArgbTemplate<unsigned char,unsigned int,255> &shadeColor);

    int SetBlendMode(const MapRectangle::BlendMode &blendMode);

    int SetSampleMode(const MapRectangle::SampleMode &sampleMode);

    const Image &GetSourceImage() const;

    void GetSourceRectCoords(int &left, int &top, int &right, int &bottom) const;

    const rw::math::vpu::Matrix33 &GetTransform() const;

    ArgbTemplate<unsigned char,unsigned int,255> GetShadeColor() const;

    MapRectangle::BlendMode GetBlendMode() const;

    MapRectangle::SampleMode GetSampleMode() const;
};

// Helpers of maprectangle.cpp. MultARGB stores the product of two colors (each channel as a fraction of 255) in outColor; createBound
// sets bound to the integer bounding rectangle of the four corners; PointInRect tests a point against a rectangle (asserts the
// rectangle is ordered), ClipPointToRect moves a point into it and ClipRectToRect clips a rectangle to another one (false when
// they do not overlap); the two CopyPixelBlendMode functions write a detail pixel over a base pixel for BlendMode; SampleTextureInt32
// reads the pixel (x, y) of a locked image (through pixelMoverFromBase when it is not A8R8G8B8) and SampleTextureReal32
// samples it at the float position (sampleX, sampleY), the nearest pixel or a bilinear mix as sampleMode says. All of them are
// inline functions of maprectangle.cpp (the map flags them inline); the PDB names of the last two functions'
// parameters were missing or shifted, named from the code.
void MultARGB(ArgbTemplate<unsigned char,unsigned int,255> *outColor, ArgbTemplate<unsigned char,unsigned int,255> *color1, ArgbTemplate<unsigned char,unsigned int,255> *color2);

void createBound(const rw::math::vpu::Vector3 &tl, const rw::math::vpu::Vector3 &bl, const rw::math::vpu::Vector3 &tr, const rw::math::vpu::Vector3 &br, Rectangle &bound);

bool PointInRect(const int x, const int y, const Rectangle &refRect);

void ClipPointToRect(int &x, int &y, const Rectangle &refRect);

bool ClipRectToRect(Rectangle &rect, const Rectangle &refRect);

void CopyPixelBlendModeOff(ArgbTemplate<unsigned char,unsigned int,255> *base, const ArgbTemplate<unsigned char,unsigned int,255> *detail);

void CopyPixelBlendModeComposite(ArgbTemplate<unsigned char,unsigned int,255> *base, const ArgbTemplate<unsigned char,unsigned int,255> *detail);

void SampleTextureInt32(ArgbTemplate<unsigned char,unsigned int,255> *outColor, Image::Locked &lock, int width, int height, int x, int y, signed char srcDepth, int (*pixelMoverFromBase)(void *, const void *, unsigned int));

void SampleTextureReal32(int (*pixelMoverFromBase)(void *, const void *, unsigned int), ArgbTemplate<unsigned char,unsigned int,255> *outColor, Image::Locked &lock, int width, int height, float sampleX, float sampleY, signed char srcDepth, const MapRectangle::SampleMode &sampleMode);

// MapRectangleAbout, the filter's IFilterAbout (an anonymous-namespace class of this namespace), is defined in
// maprectangle.cpp.
} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_MAPRECTANGLE_H
