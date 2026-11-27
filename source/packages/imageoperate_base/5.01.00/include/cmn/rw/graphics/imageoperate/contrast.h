// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Contrast: image filter that adjusts the contrast and brightness of an image.

#ifndef RW_GRAPHICS_IMAGEOPERATE_CONTRAST_H
#define RW_GRAPHICS_IMAGEOPERATE_CONTRAST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that adjusts the contrast and brightness of an image in place. The levels are clamped to
/// -100..100 by their setters (SetContrastLevel 0x8344DA70); defaults 0 and 0 (ctor 0x8344D9F8). The filter's
/// About is the anonymous-namespace class ContrastAbout (contrast.cpp).
class Contrast
{
    float mContrast;
    float mBrightness;

public:
    Contrast(const Contrast &other);

    Contrast();

    ~Contrast();

    Contrast &operator=(const Contrast &other);

    const IFilterAbout &About() const;

    int Apply(Image &image);

    float GetContrastLevel() const;

    float GetBrightnessLevel() const;

    void SetContrastLevel(float contrastLevel);

    void SetBrightnessLevel(float brightnessLevel);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

// Helpers of contrast.cpp (anonymous namespace): the adjustment of one channel value, and the loops over the
// rows of 8888 and 128 bit float images.
namespace {

float AdjustContrast(float value, float contrast);

float AdjustBrightness(float value, float brightness);

float AdjustBrightnessFour32BitFloat(float value, float brightness);

void ApplyContrastBrightness(unsigned char *srcRow, unsigned int pitch, unsigned int width, unsigned int height, float contrastLevel, float brightnessLevel);

void ApplyContrastBrightnessFour32BitFloat(unsigned char *srcRow, unsigned int pitch, unsigned int width, unsigned int height, float contrastLevel, float brightnessLevel);

} // namespace

#endif // RW_GRAPHICS_IMAGEOPERATE_CONTRAST_H
