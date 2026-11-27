// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Blur: image filter that convolves an image with a kernel (Gaussian blur, sharpen), and the helpers that
/// build the kernels.

#ifndef RW_GRAPHICS_IMAGEOPERATE_BLUR_H
#define RW_GRAPHICS_IMAGEOPERATE_BLUR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that convolves an image into an output image with mKernel, mKernelWidth x mKernelHeight
/// floats the filter refers to (not a copy). Defaults: no kernel, 0 x 0 (ctor 0x8344ADF8). The static
/// helpers fill kernels: a 2D Gaussian (GetGaussianKernelWidth2D: 2.5 * radius + 3 texels wide, 0 for no
/// radius), a separated 1D Gaussian and two 3 x 3 sharpen kernels. The filter's About is the
/// anonymous-namespace class BlurAbout (blur.cpp).
class Blur
{
    const float *mKernel;
    unsigned int mKernelWidth;
    unsigned int mKernelHeight;

public:
    Blur(const Blur &other);

    Blur();

    ~Blur();

    Blur &operator=(const Blur &other);

    int GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image);

    const IFilterAbout &About() const;

    int Apply(Image &out, const Image &in);

    static unsigned int GetGaussianKernelWidth2D(float radius);

    static void MakeGaussianKernel2D(float *outKernel, float radius);

    static void MakeSeparatedGaussianKernel1D(float *outKernel, unsigned int length);

    static void MakeSharpenKernel3x3(float *outKernel);

    static void MakeSuperSharpenKernel3x3(float *outKernel);

    const float *GetKernel() const;

    unsigned int GetKernelWidth() const;

    unsigned int GetKernelHeight() const;

    void SetKernel(const float *kernel, unsigned int width, unsigned int height);

    void SetKernel(const float *kernel);

    void SetKernelWidth(unsigned int width);

    void SetKernelHeight(unsigned int height);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_BLUR_H
