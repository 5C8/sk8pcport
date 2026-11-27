// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Resize: image filter that resamples an image to a new size, and the filter kernels it convolves
/// with.

#ifndef RW_GRAPHICS_IMAGEOPERATE_RESIZE_H
#define RW_GRAPHICS_IMAGEOPERATE_RESIZE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that resamples an image into an output image of mWidth x mHeight texels. Defaults: size
/// 0 x 0, SAMPLEMODE_POINT, SAMPLEWRAPMODE_CLAMP, BLENDMODE_OFF. The filter's About is the
/// anonymous-namespace class ResizeAbout (resize.cpp).
class Resize
{
public:
    /// Sampling filter: point, bilinear, or convolution with a kernel (box to Lanczos3; GetFilterSupport
    /// gives each kernel's radius).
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
        SAMPLEMODE_FORCEENUMSIZEINT = 2147483647,
    };

    /// How texels outside the input image are sampled: clamped to the edge, wrapped around or mirrored.
    enum SampleWrapMode
    {
        SAMPLEWRAPMODE_CLAMP = 0,
        SAMPLEWRAPMODE_WRAP = 1,
        SAMPLEWRAPMODE_MIRROR = 2,
        SAMPLEWRAPMODE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Whether the resampled texels replace the output's texels (BLENDMODE_OFF) or are blended with them
    /// (BLENDMODE_LINEAR; the sampling functions' blendWithDest).
    enum BlendMode
    {
        BLENDMODE_OFF = 0,
        BLENDMODE_LINEAR = 1,
        BLENDMODE_FORCEENUMSIZEINT = 2147483647,
    };

private:
    int mWidth;
    int mHeight;
    Resize::SampleMode mSampleMode;
    Resize::SampleWrapMode mSampleWrapMode;
    Resize::BlendMode mBlendMode;

public:
    Resize(const Resize &other);

    Resize();

    ~Resize();

    Resize &operator=(const Resize &other);

    int GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image);

    const IFilterAbout &About() const;

    int Apply(Image &out, const Image &in);

    unsigned int GetWidth() const;

    unsigned int GetHeight() const;

    Resize::SampleMode GetSampleMode() const;

    Resize::SampleWrapMode GetSampleWrapMode() const;

    Resize::BlendMode GetBlendMode() const;

    void SetWidth(unsigned int width);

    void SetHeight(unsigned int height);

    void SetSampleMode(Resize::SampleMode mode);

    void SetSampleWrapMode(Resize::SampleWrapMode mode);

    void SetBlendMode(Resize::BlendMode mode);
};

// The radius of the kernel of a convolution sample mode (asserts on the others).
float GetFilterSupport(Resize::SampleMode mode);

// The kernels of the convolution sample modes: the weight of a sample at distance t from the centre
// (the same value in every element).
rw::math::vpu::VecFloat ConvoluteBox(const rw::math::vpu::VecFloat &t);

rw::math::vpu::VecFloat ConvoluteTriangle(const rw::math::vpu::VecFloat &t);

rw::math::vpu::VecFloat ConvoluteCubic(const rw::math::vpu::VecFloat &t);

rw::math::vpu::VecFloat ConvoluteQuadratic(const rw::math::vpu::VecFloat &t);

rw::math::vpu::VecFloat ConvoluteBell(const rw::math::vpu::VecFloat &t);

rw::math::vpu::VecFloat ConvoluteBspline(const rw::math::vpu::VecFloat &t);

rw::math::vpu::VecFloat ConvoluteMitchell(const rw::math::vpu::VecFloat &t);

rw::math::vpu::VecFloat ConvoluteLanczos3(const rw::math::vpu::VecFloat &t);

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_RESIZE_H
