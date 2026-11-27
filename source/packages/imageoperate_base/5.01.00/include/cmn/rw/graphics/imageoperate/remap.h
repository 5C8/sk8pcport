// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Remap: image filter that maps the texels of an image to the closest colours of a palette, with
/// optional error diffusion dithering.

#ifndef RW_GRAPHICS_IMAGEOPERATE_REMAP_H
#define RW_GRAPHICS_IMAGEOPERATE_REMAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that remaps an image in place to the colours of a palette image (SetPalette keeps a
/// reference to the palette's pixels, not a copy). Defaults: no palette, COLORCOMPAREMODE_RGB,
/// TECHNIQUE_CLOSEST. The filter's About is the anonymous-namespace class RemapAbout (remap.cpp).
class Remap
{
public:
    /// How the distance between a texel and a palette colour is measured (QuantizeColor_* in remap.cpp).
    enum ColorCompareMode
    {
        COLORCOMPAREMODE_ARGB = 0,
        COLORCOMPAREMODE_ARGB_PRESERVE_OPAQUE = 1,
        COLORCOMPAREMODE_ARGB_L1 = 2,
        COLORCOMPAREMODE_RGB = 3,
        COLORCOMPAREMODE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Remapping technique: the closest colour only, or the closest colour with the error diffused to
    /// the neighbouring texels by the Floyd-Steinberg, Burkes or Stucki kernel.
    enum Technique
    {
        TECHNIQUE_CLOSEST = 0,
        TECHNIQUE_FLOYD = 1,
        TECHNIQUE_BURKES = 2,
        TECHNIQUE_STUCKI = 3,
        TECHNIQUE_FORCEENUMSIZEINT = 2147483647,
    };

private:
    Image mPalette;
    Remap::ColorCompareMode mColorCompareMode;
    Remap::Technique mTechnique;

public:
    Remap(const Remap &other);

    Remap();

    ~Remap();

    Remap &operator=(const Remap &other);

    const IFilterAbout &About() const;

    int Apply(Image &image);

    const Image &GetPalette() const;

    const Remap::ColorCompareMode &GetColorCompareMode() const;

    const Remap::Technique &GetTechnique() const;

    int SetPalette(const Image &palette);

    int SetColorCompareMode(const Remap::ColorCompareMode &colorCompareMode);

    int SetTechnique(const Remap::Technique &technique);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

namespace rw {
namespace math {
namespace vpu {

class Vector4;

} // namespace vpu
} // namespace math
} // namespace rw

// Helpers of remap.cpp (anonymous namespace): error diffusion and the closest palette colour for
// each ColorCompareMode.
namespace {

struct CrapiDither;

void DiffuseError(unsigned char *pixelRow, rw::math::vpu::Vector4 &error, int xpos, int ypos, int pitch, int width, int height, bool leftToRight, const CrapiDither &dither);

int QuantizeColor_ARGB(unsigned int *out, rw::math::vpu::Vector4 *error, const rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> *palette, const unsigned int paletteSize, const rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> &in, bool isIndex);

int QuantizeColor_ARGB_PRESERVE_OPAQUE(unsigned int *out, rw::math::vpu::Vector4 *error, const rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> *palette, const unsigned int paletteSize, const rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> &in, bool isIndex);

int QuantizeColor_ARGB_L1(unsigned int *out, rw::math::vpu::Vector4 *error, const rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> *palette, const unsigned int paletteSize, const rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> &in, bool isIndex);

int QuantizeColor_RGB(unsigned int *out, rw::math::vpu::Vector4 *error, const rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> *palette, const unsigned int paletteSize, const rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> &in, bool isIndex);

} // namespace

#endif // RW_GRAPHICS_IMAGEOPERATE_REMAP_H
