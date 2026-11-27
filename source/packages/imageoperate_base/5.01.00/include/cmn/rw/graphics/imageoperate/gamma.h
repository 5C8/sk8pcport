// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Gamma: image filter that applies a power curve to the channels of an image, and the row helpers it uses.

#ifndef RW_GRAPHICS_IMAGEOPERATE_GAMMA_H
#define RW_GRAPHICS_IMAGEOPERATE_GAMMA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that applies a power curve to each channel of an image in place: a channel value c (as a fraction of 1) becomes
/// pow(c, power), with mPowA, mPowR, mPowG and mPowB for alpha, red, green and blue (A8R8G8B8 and A32B32G32R32F images). All four are 1
/// (no change) from the ctor 0x8344EB98. Its About is the anonymous-namespace class GammaAbout (gamma.cpp).
class Gamma
{
    float mPowA;
    float mPowR;
    float mPowG;
    float mPowB;

public:
    Gamma(const Gamma &other);

    Gamma();

    ~Gamma();

    Gamma &operator=(const Gamma &other);

    const IFilterAbout &About() const;

    int Apply(Image &image);

    float GetPowerA() const;

    float GetPowerR() const;

    float GetPowerG() const;

    float GetPowerB() const;

    void SetPowerARGB(float powA, float powR, float powG, float powB);

    void SetPowerA(float powA);

    void SetPowerR(float powR);

    void SetPowerG(float powG);

    void SetPowerB(float powB);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

// Helpers of gamma.cpp (anonymous namespace): apply the power curves to height rows of width pixels, pitch bytes apart,
// starting at srcRow; GammaAdjust works on A8R8G8B8 pixels (the byte over 255, raised to the power, times 255),
// GammaAdjustFour32BitFloat on four 32 bit float channels. The PDB has no parameter names (optimized out); they are named
// like those of InvertAdjust. GammaAbout, the filter's IFilterAbout, is defined in gamma.cpp.
namespace {

void GammaAdjust(unsigned char *srcRow, unsigned int pitch, unsigned int width, unsigned int height, float powA, float powR, float powG, float powB);

void GammaAdjustFour32BitFloat(unsigned char *srcRow, unsigned int pitch, unsigned int width, unsigned int height, float powA, float powR, float powG, float powB);

} // namespace

#endif // RW_GRAPHICS_IMAGEOPERATE_GAMMA_H
