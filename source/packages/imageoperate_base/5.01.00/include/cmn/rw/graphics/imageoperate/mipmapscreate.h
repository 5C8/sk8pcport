// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MipmapsCreate: image filter that creates the mipmap chain of an image.

#ifndef RW_GRAPHICS_IMAGEOPERATE_MIPMAPSCREATE_H
#define RW_GRAPHICS_IMAGEOPERATE_MIPMAPSCREATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "image.h"

namespace rw {
namespace graphics {
namespace imageoperate {

class IFilterAbout;

/// Image filter that creates the mipmap chain of an image: the levels mStartMipmapLevel to mNumMipmapLevels - 1 (the image ends
/// up with mNumMipmapLevels levels) are made one from the level before, resampled as mSampleMode says with mSampleWrapMode at
/// the edges (GenerateMipmaps). Apply(image) works in place; Apply(out, in) first copies the levels before mStartMipmapLevel from
/// the input. ChooseNumLevels sets the count: levels are added while the size halved stays at or above minWidth and minHeight
/// (and below maxLevels, 0 for no limit), starting after the existing levels when preserveExisting. Defaults (ctor 0x8344F010):
/// start level 1, 1 level, SAMPLEMODE_HALFSIZE, SAMPLEWRAPMODE_CLAMP.
class MipmapsCreate
{
public:
    /// How a level is resampled from the previous one: point, bilinear and the filter kernels, or the plain half size.
    enum SampleMode
    {
        SAMPLEMODE_POINT = 0,
        SAMPLEMODE_BILINEAR = 1,
        SAMPLEMODE_BOX = 2,
        SAMPLEMODE_TRIANGLE = 3,
        SAMPLEMODE_CUBIC = 4,
        SAMPLEMODE_QUADRATIC = 5,
        SAMPLEMODE_BELL = 6,
        SAMPLEMODE_BSPLINE = 7,
        SAMPLEMODE_MITCHELL = 8,
        SAMPLEMODE_LANCZOS3 = 9,
        SAMPLEMODE_HALFSIZE = 10,
        SAMPLEMODE_FORCEENUMSIZEINT = 2147483647,
    };

    /// What is read beyond the edge of the image when resampling.
    enum SampleWrapMode
    {
        SAMPLEWRAPMODE_CLAMP = 0,
        SAMPLEWRAPMODE_WRAP = 1,
        SAMPLEWRAPMODE_MIRROR = 2,
        SAMPLEWRAPMODE_FORCEENUMSIZEINT = 2147483647,
    };

private:
    MipmapsCreate::SampleMode mSampleMode;
    MipmapsCreate::SampleWrapMode mSampleWrapMode;
    unsigned int mStartMipmapLevel;
    unsigned int mNumMipmapLevels;

public:
    MipmapsCreate(const MipmapsCreate &other);

    MipmapsCreate();

    ~MipmapsCreate();

    MipmapsCreate &operator=(const MipmapsCreate &other);

    int GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image);

    const IFilterAbout &About() const;

    int Apply(Image &image);

    int Apply(Image &out, const Image &in);

    MipmapsCreate::SampleMode GetSampleMode() const;

    MipmapsCreate::SampleWrapMode GetSampleWrapMode() const;

    unsigned int GetStartLevel() const;

    unsigned int GetNumMipLevels() const;

    void SetSampleMode(MipmapsCreate::SampleMode sampleMode);

    void SetSampleWrapMode(MipmapsCreate::SampleWrapMode sampleWrapMode);

    void SetStartLevel(unsigned int startMipmapLevel);

    void SetNumMipLevels(unsigned int numMipmapLevels);

    void ChooseNumLevels(const Image &srcImage, unsigned int maxLevels, unsigned int minWidth, unsigned int minHeight, bool preserveExisting);
};

// Helpers of mipmapscreate.cpp. HalfsizeMipmaps shrinks the input to half size into the output (2 x 2 texels at a time, for the
// pixel depths it supports); ispow2 is true for the powers of two from 2 up (and for 0); GenerateMipmaps fills the levels
// firstLevel to lastLevel of the image from the level sourceMipmapLevel (asserts the levels exist and firstLevel >= 1).
int HalfsizeMipmaps(Image &out, const Image &in, int blendWithDest);

unsigned int ispow2(unsigned int input);

int GenerateMipmaps(Image &image, MipmapsCreate::SampleMode sampleMode, MipmapsCreate::SampleWrapMode sampleWrapMode, unsigned int sourceMipmapLevel, unsigned int firstLevel, unsigned int lastLevel);

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_MIPMAPSCREATE_H
