// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render image filters built on the imageoperate library.

#ifndef RENDER_IMAGEOPERATEFILTERS_H
#define RENDER_IMAGEOPERATEFILTERS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/graphics/imageoperate/image.h"

namespace Sk8 {
namespace Render {

/// Stub profiling timer of the image filters (12 bytes: start, stop and accumulated tick counts): the constructor clears
/// them, while Start, Stop and Write do nothing in the binary (Reset is not in the binary).
class Timer
{
    unsigned int start;
    unsigned int stop;
    unsigned int accumulated;

public:
    Timer();

    void Start();

    void Stop();

    void Reset();

    void Write(const char *string);
};

// Image filters of the imageoperate library. ConvertImageFormat converts an image to another format. Each Apply...
// function combines numSrcImages source images (asserted: at least 1, and at least 2 for ApplyDropShadowFilter and
// ApplyBlendFilter_ConvertBaseDetail) into outImage: crops (quarter size, mirror, wrap, clamp, fill), grey, blends
// (composite, convert detail, base, base and detail), drop shadow, outline, resizes (bilinear, point), blurs (Gauss
// 1-5-5-1, sharpen, super sharpen), gamma, contrast, clear, flip, shrink, rotate by 30 and mipmap creation.
bool ConvertImageFormat(rw::graphics::imageoperate::Image *image, rw::graphics::imageoperate::Image &outImage, rw::graphics::imageoperate::Image::Format format);

void ApplyCropFilter_25(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyCropFilter_Mirror(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyCropFilter_Wrap(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyCropFilter_Clamp(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyCropFilter_Fill(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyGreyFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyBlendFilter_Composite(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyDropShadowFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyOutlineFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyBlendFilter_ConvertDetail(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyBlendFilter_ConvertBase(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyBlendFilter_ConvertBaseDetail(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage, unsigned int iX, unsigned int iY);

void ApplyResizeFilter_Bilinear(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyResizeFilter_Point(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyBlurFilter_Gauss1x5x5x1(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyBlurFilter_Sharpen(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyBlurFilter_SuperSharpen(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyGammaFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyContrastFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyClearFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyFlipFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyShrinkFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyRotateFilter_30(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

void ApplyMipmapsCreate(rw::graphics::imageoperate::Image *srcImages, int numSrcImages, rw::graphics::imageoperate::Image &outImage);

} // namespace Render
} // namespace Sk8

#endif // RENDER_IMAGEOPERATEFILTERS_H
