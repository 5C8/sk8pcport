// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Blur, the image filter that convolves an image with a kernel (blur, sharpen) into an output image,
/// its kernel builders and its About (BlurAbout).

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/blur.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/math/fpu/scalar.h"
#include <math.h>

namespace {

/// The 2D Gaussian with the given variance (the radius squared) at (x, y):
/// exp(-(x^2 + y^2) / (2 variance)) / (2 pi variance).
// 0x8344AA70
static float GaussianKernelValue(float x, float y, float radiusSquared)





{
    return exp((x * x + y * y) / radiusSquared * -0.5f) / (radiusSquared * 6.2831855f);
}

/// Convolves width x height A8R8G8B8 texels of src (rows srcPitch bytes apart) with kernel
/// (kernelHeight rows of kernelWidth weights) into dst, channel by channel; source texels outside the
/// image are clamped to the edge, the sums to 0..255.
// 0x8345F630
static void BlurWithKernel(const unsigned char *src, unsigned char *dst, int width, int height, unsigned int srcPitch,
                    unsigned int dstPitch, const float *kernel, int kernelWidth, int kernelHeight)





{
    // The kernel is centred on the texel (the extra column or row of an even kernel is on the right
    // or bottom).
    const int halfWidth = (kernelWidth - 1) / 2;
    const int halfHeight = (kernelHeight - 1) / 2;

    for (int y = 0; y < height; ++y)
    {
        unsigned char *dstTexel = dst;

        for (int x = 0; x < width; ++x)
        {
            const float *weight = kernel;
            float sum0 = 0.0f;
            float sum1 = 0.0f;
            float sum2 = 0.0f;
            float sum3 = 0.0f;

            for (int ky = 0; ky < kernelHeight; ++ky)
            {
                for (int kx = 0; kx < kernelWidth; ++kx)
                {
                    // The source texel, clamped to the image.
                    int sx = x + kx - halfWidth;
                    if (sx < 0)
                        sx = 0;
                    if (sx >= width)
                        sx = width - 1;
                    int sy = y + ky - halfHeight;
                    if (sy < 0)
                        sy = 0;
                    if (sy >= height)
                        sy = height - 1;
                    const unsigned char *srcTexel = src + sy * srcPitch + sx * 4;

                    sum0 += srcTexel[0] * *weight;
                    sum1 += srcTexel[1] * *weight;
                    sum2 += srcTexel[2] * *weight;
                    sum3 += srcTexel[3] * *weight;
                    ++weight;
                }
            }

            dstTexel[3] = static_cast<unsigned char>(rw::math::fpu::Clamp(sum3, 0.0f, 255.0f));
            dstTexel[2] = static_cast<unsigned char>(rw::math::fpu::Clamp(sum2, 0.0f, 255.0f));
            dstTexel[1] = static_cast<unsigned char>(rw::math::fpu::Clamp(sum1, 0.0f, 255.0f));
            dstTexel[0] = static_cast<unsigned char>(rw::math::fpu::Clamp(sum0, 0.0f, 255.0f));
            dstTexel += 4;
        }

        dst += dstPitch;
    }
}

/// BlurWithKernel for 128 bit float texels (four floats); the sums are not clamped.
// 0x8344AAC8
static void BlurWithKernelFour32BitFloat(const unsigned char *src, unsigned char *dst, int width, int height,
                                  unsigned int srcPitch, unsigned int dstPitch, const float *kernel, int kernelWidth,
                                  int kernelHeight)








{
    const int halfWidth = (kernelWidth - 1) / 2;
    const int halfHeight = (kernelHeight - 1) / 2;

    for (int y = 0; y < height; ++y)
    {
        float *dstTexel = reinterpret_cast<float *>(dst);

        for (int x = 0; x < width; ++x)
        {
            const float *weight = kernel;
            // The channels in the order the game sums them (alpha first).
            float sum3 = 0.0f;
            float sum0 = 0.0f;
            float sum1 = 0.0f;
            float sum2 = 0.0f;

            for (int ky = 0; ky < kernelHeight; ++ky)
            {
                for (int kx = 0; kx < kernelWidth; ++kx)
                {
                    // The source texel, clamped to the image.
                    int sx = x + kx - halfWidth;
                    if (sx < 0)
                        sx = 0;
                    if (sx >= width)
                        sx = width - 1;
                    int sy = y + ky - halfHeight;
                    if (sy < 0)
                        sy = 0;
                    if (sy >= height)
                        sy = height - 1;
                    const float *srcTexel = reinterpret_cast<const float *>(src + sy * srcPitch + sx * 16);

                    sum3 += srcTexel[3] * *weight;
                    sum0 += srcTexel[0] * *weight;
                    sum1 += srcTexel[1] * *weight;
                    sum2 += srcTexel[2] * *weight;
                    ++weight;
                }
            }

            dstTexel[3] = sum3;
            dstTexel[0] = sum0;
            dstTexel[1] = sum1;
            dstTexel[2] = sum2;
            dstTexel += 4;
        }

        dst += dstPitch;
    }
}

/// The About of the Blur filter (gBlurAbout): an official pipeline (tool) filter that needs no memory pool but
/// an output image, for A8R8G8B8 and A32B32G32R32F images.
class BlurAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    // 0x8345FB38
    virtual bool RequiresMemoryPool() const
















    {
        return false;
    }

    // 0x8345FB40
    virtual bool RequiresOutputImage() const
    {
        return true;
    }

    // 0x8345FB48
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_PIPELINE;
    }

    // 0x8345FB50
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        if ((type == rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8) ||
            (type == rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F))
            return true;
        return false;
    }

    // 0x8345FB80
    virtual int GetNumImageTypes() const

    {
        return 2;
    }

    // 0x8345FB88
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {
        // The two formats IsSupported accepts.
        rwASSERT(index >= 0 && index <= 1);
        if (index == 0)
        {
            return rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8;
        }
        return rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F;
    }

    // 0x8345FB18
    virtual ~BlurAbout()



    {
    }
};

/// The About that every Blur returns (0x841FBB50: its dynamic initializer).
BlurAbout gBlurAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the filter without a kernel (0 x 0).
*/
// 0x8344ADF8
Blur::Blur()
: mKernel(NULL),
  mKernelWidth(0),
  mKernelHeight(0)








{
}

/**
  \brief Copies a filter's settings (the kernel is referred to, not copied).
  \param other  The filter to copy.
*/
// 0x8344AE10
Blur::Blur(const Blur &other)
: mKernel(other.mKernel),
  mKernelWidth(other.mKernelWidth),
  mKernelHeight(other.mKernelHeight)




{
}

/**
  \brief Destroys the filter (the kernel is not owned).
*/
// 0x8344AE30
Blur::~Blur()


{
}

/**
  \brief Assigns another filter's settings (the kernel is referred to, not copied).
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x8344AE38
Blur &Blur::operator=(const Blur &other)




{
    if (this != &other)
    {
        mKernel = other.mKernel;
        mKernelWidth = other.mKernelWidth;
        mKernelHeight = other.mKernelHeight;
    }

    return *this;
}

/**
  \brief Gets the descriptor the output image of Apply must have: the source's size, one mipmap
         level, default pitch, A8R8G8B8 for an A8R8G8B8 source and A32B32G32R32F otherwise.
  \param desc   Receives the descriptor.
  \param image  The source image.
  \return       0; -1 when desc is NULL, kResultUnsupportedFormat when the source format is not
                supported.
*/
// 0x8345FC70
int Blur::GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image)












{
    // The result besides 0 and -1 (the name is this file's; the other filters share the value).
    enum { kResultUnsupportedFormat = -3020 };

    if (desc == NULL)
    {
        return -1;
    }

    if (!About().IsSupported(image.GetFormat()))
    {
        return kResultUnsupportedFormat;
    }

    const Image::Format format = (image.GetFormat() == Image::FORMAT_A8R8G8B8) ? Image::FORMAT_A8R8G8B8
                                                                                 : Image::FORMAT_A32B32G32R32F;

    *desc = image.GetImageDescriptor();
    desc->SetFormat(format);
    desc->SetPitch(0);
    desc->SetNumMipmapLevels(1);

    return 0;
}

/**
  \brief Gets the filter's About.
  \return  gBlurAbout.
*/
// 0x8344AE60
const IFilterAbout &Blur::About() const











{
    return gBlurAbout;
}

/**
  \brief Convolves the top mipmap level (cube face 0, every volume slice) of in with the kernel into
         out.
  \param out  The output image: it must match GetOutputImageDescriptor's descriptor for in.
  \param in   The source image (A8R8G8B8 or A32B32G32R32F).
  \return     The result of the Locks (0 on success); -3000 when in has no pixels, -3010 when out has
              none, -3020 when in's format is not supported, -3030 when out does not match, -3040
              without a kernel or with an empty one.
*/
// 0x83471EB0
int Blur::Apply(Image &out, const Image &in)






{
    // Apply's results besides 0 and the Lock results (the names are this file's).
    enum { kResultNoSourceImage = -3000, kResultNoDestinationImage = -3010, kResultUnsupportedFormat = -3020,
           kResultUnsupportedOutputImage = -3030, kResultBadKernel = -3040 };
    Image::Descriptor validOutputDescriptor;


    if (!in.IsValid())
    {


        rwMESSAGE(("Attempt to blur a non existent source image"));
        return kResultNoSourceImage;
    }
    if (!out.IsValid())
    {
        rwMESSAGE(("Attempt to blur into a non existent destination image"));
        return kResultNoDestinationImage;
    }
    if ((in.GetFormat() != Image::FORMAT_A8R8G8B8) && (in.GetFormat() != Image::FORMAT_A32B32G32R32F))
    {

        rwMESSAGE(("Attempt to blur from an unsupported image format"));
        return kResultUnsupportedFormat;
    }
    if ((GetOutputImageDescriptor(&validOutputDescriptor, in) < 0) ||
        (validOutputDescriptor != out.GetImageDescriptor()))
    {


        rwMESSAGE(("Attempt to blur into an unsupported image"));
        return kResultUnsupportedOutputImage;
    }
    if (mKernel == NULL)
    {




        rwMESSAGE(("No kernel to use for blending"));
        return kResultBadKernel;
    }
    if ((mKernelWidth == 0) || (mKernelHeight == 0))
    {
        rwMESSAGE(("Kernel must be at least 1 x 1 entries large"));
        return kResultBadKernel;
    }

    Image::Locked srcLock;
    int result = in.Lock(Image::LOCK_READ, srcLock, 0, Image::CUBEFACES_FIRST);
    if (result >= 0)
    {
        Image::Locked dstLock;

        result = out.Lock(Image::LOCK_WRITE, dstLock, 0, Image::CUBEFACES_FIRST);
        if (result >= 0)
        {
            // GetOutputImageDescriptor gives out the source's number of slices.













            rwASSERT(srcLock.volumeDepth == dstLock.volumeDepth);
            for (unsigned int slice = 0; slice < srcLock.volumeDepth; ++slice)
            {
                const unsigned char *srcPixels = static_cast<const unsigned char *>(srcLock.pixels) +
                                                 slice * srcLock.sliceOffset;
                unsigned char *dstPixels = static_cast<unsigned char *>(dstLock.pixels) + slice * dstLock.sliceOffset;

                if (in.GetFormat() == Image::FORMAT_A8R8G8B8)
                {
                    BlurWithKernel(srcPixels, dstPixels, in.GetWidth(0), in.GetHeight(0), srcLock.pitch,
                                   dstLock.pitch, mKernel, mKernelWidth, mKernelHeight);
                }
                else
                {
                    BlurWithKernelFour32BitFloat(srcPixels, dstPixels, in.GetWidth(0), in.GetHeight(0),
                                                 srcLock.pitch, dstLock.pitch, mKernel, mKernelWidth,
                                                 mKernelHeight);
                }
            }

            out.Unlock(dstLock);
        }

        in.Unlock(srcLock);
    }

    return result;
}

/**
  \brief Gets the width (and height) of the Gaussian kernel MakeGaussianKernel2D builds for radius.
  \param radius  The blur radius (the standard deviation).
  \return        2.5 radius + 3, truncated; 0 for a radius that is not positive.
*/
// 0x8344AE70
unsigned int Blur::GetGaussianKernelWidth2D(float radius)






{
    if (radius <= 0.0f)
    {
        return 0;
    }
    return static_cast<unsigned int>(radius * 2.5f + 3.0f);
}

/**
  \brief Builds a square Gaussian blur kernel of GetGaussianKernelWidth2D(radius) entries per side,
         normalized so that its weights sum to 1.
  \param outKernel  Receives the kernel (GetGaussianKernelWidth2D(radius) squared floats).
  \param radius     The blur radius (the standard deviation); nothing is written when it is not
                    positive.
*/
// 0x8344AEB0
void Blur::MakeGaussianKernel2D(float *outKernel, float radius)

{

    rwASSERT(outKernel != NULL);

    float sum = 0.0f;

    if (0.0f < radius)
    {
        const int width = GetGaussianKernelWidth2D(radius);
        const int half = (width - 1) / 2;
        const float variance = radius * radius;

        // The sum of the weights, to normalize them.
        for (int row = 0; row < width; ++row)
        {
            for (int column = 0; column < width; ++column)
            {
                sum += GaussianKernelValue(static_cast<float>(column - half), static_cast<float>(row - half), variance);
            }
        }

        for (int row = 0; row < width; ++row)
        {
            for (int column = 0; column < width; ++column)
            {
                *outKernel++ = GaussianKernelValue(static_cast<float>(column - half), static_cast<float>(row - half),
                                                   variance) * (1.0f / sum);
            }
        }
    }
}

/**
  \brief Builds a 1D binomial kernel of length entries (a row of Pascal's triangle divided by its sum
         2^(length - 1)), which approximates a Gaussian; applied across and then down it blurs like a
         2D Gaussian.
  \param outKernel  Receives the kernel (length floats).
  \param length     The number of entries.
*/
// 0x8344B0B0
void Blur::MakeSeparatedGaussianKernel1D(float *outKernel, unsigned int length)












{

    rwASSERT(outKernel != NULL);

    if (length != 0)
    {
        // Row n of Pascal's triangle, built one row at a time in place; it sums to 2^n.
        const unsigned int n = length - 1;

        outKernel[0] = 1.0f;
        for (unsigned int i = 1; i <= n; ++i)
        {
            outKernel[i] = 1.0f;
            for (unsigned int j = i - 1; j > 0; --j)
            {
                outKernel[j] += outKernel[j - 1];
            }
        }

        if (n != 0)
        {
            for (unsigned int i = 0; i < length; ++i)
            {
                outKernel[i] /= static_cast<float>(2 << (n - 1));
            }
        }
    }
}

/**
  \brief Builds the 3 x 3 sharpen kernel (5 in the centre, -1 at the four sides).
  \param outKernel  Receives the kernel (9 floats).
*/
// 0x8344B288
void Blur::MakeSharpenKernel3x3(float *outKernel)







{

    rwASSERT(outKernel != NULL);

    outKernel[0] = 0.0f; outKernel[1] = -1.0f; outKernel[2] = 0.0f;
    outKernel[3] = -1.0f; outKernel[4] = 5.0f; outKernel[5] = -1.0f;
    outKernel[6] = 0.0f; outKernel[7] = -1.0f; outKernel[8] = 0.0f;
}

/**
  \brief Builds the strong 3 x 3 sharpen kernel (13 in the centre, -2 at the sides, -1 at the corners).
  \param outKernel  Receives the kernel (9 floats).
*/
// 0x8344B330
void Blur::MakeSuperSharpenKernel3x3(float *outKernel)




{

    rwASSERT(outKernel != NULL);

    outKernel[0] = -1.0f; outKernel[1] = -2.0f; outKernel[2] = -1.0f;
    outKernel[3] = -2.0f; outKernel[4] = 13.0f; outKernel[5] = -2.0f;
    outKernel[6] = -1.0f; outKernel[7] = -2.0f; outKernel[8] = -1.0f;
}

/**
  \brief Gets the kernel.
  \return  The kernel weights (not owned), or NULL.
*/
// 0x8344B3D8
const float *Blur::GetKernel() const




{
    return mKernel;
}

/**
  \brief Gets the kernel's columns.
  \return  The width.
*/
// 0x8344B3E0
unsigned int Blur::GetKernelWidth() const


{
    return mKernelWidth;
}

/**
  \brief Gets the kernel's rows.
  \return  The height.
*/
// 0x8344B3E8
unsigned int Blur::GetKernelHeight() const


{
    return mKernelHeight;
}

/**
  \brief Sets the kernel, keeping its size.
  \param kernel  The kernel weights (referred to, not copied).
*/
// 0x8344B3F0
void Blur::SetKernel(const float *kernel)


{
    mKernel = kernel;
}

/**
  \brief Sets the kernel and its size.
  \param kernel  The kernel weights, height rows of width (referred to, not copied).
  \param width   The kernel's columns.
  \param height  The kernel's rows.
*/
// 0x8344B3F8
void Blur::SetKernel(const float *kernel, unsigned int width, unsigned int height)



{
    mKernel = kernel;
    mKernelWidth = width;
    mKernelHeight = height;
}

/**
  \brief Sets the kernel's columns.
  \param width  The width.
*/
// 0x8344B408
void Blur::SetKernelWidth(unsigned int width)


{
    mKernelWidth = width;
}

/**
  \brief Sets the kernel's rows.
  \param height  The height.
*/
// 0x8344B410
void Blur::SetKernelHeight(unsigned int height)


{
    mKernelHeight = height;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
