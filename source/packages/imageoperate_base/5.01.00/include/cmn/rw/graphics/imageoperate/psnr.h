// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Psnr: image filter that measures the difference between two images as a peak signal-to-noise ratio.

#ifndef RW_GRAPHICS_IMAGEOPERATE_PSNR_H
#define RW_GRAPHICS_IMAGEOPERATE_PSNR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that measures how much two images of the same format differ: Apply adds up the squared channel differences of
/// all pixels (SqrDiff, SqrDiffFloat for float formats) and stores the peak signal-to-noise ratio in dB (20 log10(255 / RMS
/// error), at most 128) in *psnr. It has no settings and changes neither image; it returns -3000 for a missing image or
/// differing formats and -3020 for an unsupported format. Its About is the anonymous-namespace class PsnrAbout (psnr.cpp).
class Psnr
{
public:
    Psnr(const Psnr &other);

    Psnr();

    ~Psnr();

    Psnr &operator=(const Psnr &other);

    const IFilterAbout &About() const;

    int Apply(const Image &imageone, const Image &imagetwo, double *psnr);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

// Helpers of psnr.cpp (anonymous namespace): SqrDiff is the squared difference of two channel values, SqrDiffFloat the same for
// float channels (scaled to 0..255, 0 when they differ by less than 1/65536), CalcPsnr the ratio in dB from the sum of the
// squared differences and the number of samples. PsnrAbout, the filter's IFilterAbout, is defined in
// psnr.cpp.
namespace {

int SqrDiff(int da, int sa);

int SqrDiffFloat(float da, float sa);

double CalcPsnr(double sum, double samplecount);

} // namespace

#endif // RW_GRAPHICS_IMAGEOPERATE_PSNR_H
