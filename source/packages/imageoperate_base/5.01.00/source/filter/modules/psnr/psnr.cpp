// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Psnr, the image filter that measures the peak signal-to-noise ratio between two images of the
/// same format, and its About (PsnrAbout).

#include <math.h>

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/texelblock_inl.h"
#include "rw/graphics/imageoperate/psnr.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/fpu/scalar.h"

namespace {

/// The formats Psnr compares (PsnrAbout::IsSupported, GetImageType).
const int NUMPSNRSUPPORTEDFORMATS = 3;
static const rw::graphics::imageoperate::Image::Format PSNRSUPPORTEDFORMATS[NUMPSNRSUPPORTEDFORMATS] = {
    rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8, rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F,
    rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F};

/**
  \brief Gets the squared difference of two 8 bit channel values.
  \param da  The value in the first image.
  \param sa  The value in the second image.
  \return    (da - sa) squared.
*/
// 0x8344F3C0
int SqrDiff(int da, int sa)





{
    return (da - sa) * (da - sa);
}

/**
  \brief Gets the squared difference of two float channel values, on the 0..255 scale of the 8
         bit channels; values closer than SMALL_FLOAT count as equal.
  \param da  The value in the first image.
  \param sa  The value in the second image.
  \return    The squared difference, truncated.
*/
// 0x8344F3D0
int SqrDiffFloat(float da, float sa)

{
    float squaredDiff;
    if (rw::math::fpu::IsSimilar(da, sa, rw::math::fpu::SMALL_FLOAT))
        squaredDiff = 0.0f;
    else
        squaredDiff = (da * 255.0f - sa * 255.0f) * (da * 255.0f - sa * 255.0f);
    return static_cast<int>(squaredDiff);
}

/**
  \brief Gets the peak signal-to-noise ratio of a sum of squared differences: 20 log10(255 / RMS
         error) in dB, clamped to 0..128 (the mean squared error is taken as at least the one
         that gives 128 dB, so identical images give 128).
  \return  The ratio in dB for sum squared differences over samplecount channel values.
*/
// 0x83464C98
double CalcPsnr(double sum, double samplecount)
{
    // The mean squared error of a 128 dB ratio: 255 / 10^(128 / 20), squared.
    const double minMeanSquaredError = pow(255.0 / pow(10.0, 6.4), 2.0);
    double meanSquaredError = sum / samplecount;
    if (meanSquaredError < minMeanSquaredError)
    {
        meanSquaredError = minMeanSquaredError;
    }

    // -20 / ln(10): 20 log10(255 / rms) = -20 log10(rms / 255).
    const double psnr = log(sqrt(meanSquaredError) * (1.0 / 255.0)) * -8.685889638065037;
    return rw::math::fpu::Clamp(psnr, 0.0, 128.0);
}





















/// The About of the Psnr filter (gPsnrAbout): an official runtime filter that needs neither a
/// memory pool nor an output image, for A8R8G8B8, A32B32G32R32F and A32R32G32B32F.
class PsnrAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    // 0x83464D68
    virtual bool RequiresMemoryPool() const
    {
        return false;
    }

    // 0x83464D70
    virtual bool RequiresOutputImage() const
    {
        return false;
    }

    // 0x83464D78
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    // 0x83464D80
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        for (int i = 0; i < NUMPSNRSUPPORTEDFORMATS; ++i)
        {
            if (PSNRSUPPORTEDFORMATS[i] == type)
            {
                return true;
            }
        }
        return false;
    }

    // 0x83464DC0
    virtual int GetNumImageTypes() const


    {
        return NUMPSNRSUPPORTEDFORMATS;
    }

    // 0x83464DC8
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {

        rwASSERT((index >= 0) && (index < NUMPSNRSUPPORTEDFORMATS));
        return PSNRSUPPORTEDFORMATS[index];
    }

    // 0x83464D48
    virtual ~PsnrAbout()
    {
    }
};

/// The About that every Psnr returns (0x841FBE68: its dynamic initializer).

PsnrAbout gPsnrAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the filter (it has no settings).
*/
// 0x8344F440
Psnr::Psnr()




{
}

/**
  \brief Copy constructor (nothing to copy).
*/
// 0x8344F448
Psnr::Psnr(const Psnr & /* other */)





{
}

/**
  \brief Destructor (nothing to release).
*/
// 0x8344F450
Psnr::~Psnr()



{
}

/**
  \brief Assignment (nothing to copy).
  \return  This filter.
*/
// 0x8344F458
Psnr &Psnr::operator=(const Psnr & /* other */)


{
    return *this;
}

/**
  \brief Gets the description of the filter.
  \return  gPsnrAbout.
*/
// 0x8344F460
const IFilterAbout &Psnr::About() const


{
    return gPsnrAbout;
}

/**
  \brief Measures the peak signal-to-noise ratio between the top levels of two images of the same
         format, over the rectangle both cover (the first cube face; float channels clamped to
         0..1). Two images sharing their pixels give 128 dB.
  \param imageone  The first image.
  \param imagetwo  The second image.
  \param psnr      Receives the ratio in dB (CalcPsnr).
  \return          0; -3000 when an image has no pixels or the formats differ, -3020 for an
                   unsupported format.
*/
// 0x8349ED90
int Psnr::Apply(const Image &imageone, const Image &imagetwo, double *psnr)













{
    // The iterators step a row at a time (each row is read through a pointer).
    enum { kTraverseRows = TexelBlock::TRAVERSE_ROW | TexelBlock::TRAVERSE_CUBEFACE };

    unsigned int sum = 0;
    unsigned int numChannels = 0;

    if (!imageone.IsValid())
    {



        rwMESSAGE(("Attempt to compare a non-existent image one"));
        return -3000;
    }
    if (!imagetwo.IsValid())
    {
        rwMESSAGE(("Attempt to compare a non-existent image two"));
        return -3000;
    }

    if (imageone.GetFormat() != imagetwo.GetFormat())
    {
        rwMESSAGE(("Attempt to compare two images with differing image formats"));
        return -3000;
    }

    // An image compared with itself.
    if (imageone.GetPixelBuffer() == imagetwo.GetPixelBuffer())
    {
        *psnr = 128.0;
        return 0;
    }

    // The second test always holds here (the formats were compared above); it is the binary's.
    if (!About().IsSupported(imageone.GetFormat()) && (imageone.GetFormat() == imagetwo.GetFormat()))
    {




        rwMESSAGE(("Attempt to perform PSNR on an unsupported image format"));
        return -3020;
    }

    const int width = rw::math::fpu::Min(imageone.GetWidth(), imagetwo.GetWidth());
    const int height = rw::math::fpu::Min(imageone.GetHeight(), imagetwo.GetHeight());

    if ((imageone.GetFormat() == Image::FORMAT_A32B32G32R32F) || (imageone.GetFormat() == Image::FORMAT_A32R32G32B32F))
    {
        // Both float formats are read as A32R32G32B32F: the sum does not depend on the channel
        // order.
        numChannels = 4;
        TexelBlock::Iterator<TexelBlock::A32R32G32B32F, TexelBlock::IteratorBase> imgOneIt(
            const_cast<Image *>(&imageone), Image::LOCK_READ, kTraverseRows);
        TexelBlock::Iterator<TexelBlock::A32R32G32B32F, TexelBlock::IteratorBase> imgTwoIt(
            const_cast<Image *>(&imagetwo), Image::LOCK_READ, kTraverseRows);

        for (int y = 0; y < height; ++y)
        {
            const TexelBlock::A32R32G32B32F *pixelOne = &*imgOneIt;
            const TexelBlock::A32R32G32B32F *pixelTwo = &*imgTwoIt;
            for (int x = 0; x < width; ++x)
            {
                const float alphaOne = rw::math::fpu::Clamp(pixelOne[x].alpha, 0.0f, 1.0f);
                const float redOne = rw::math::fpu::Clamp(pixelOne[x].red, 0.0f, 1.0f);
                const float greenOne = rw::math::fpu::Clamp(pixelOne[x].green, 0.0f, 1.0f);
                const float blueOne = rw::math::fpu::Clamp(pixelOne[x].blue, 0.0f, 1.0f);
                const float alphaTwo = rw::math::fpu::Clamp(pixelTwo[x].alpha, 0.0f, 1.0f);
                const float redTwo = rw::math::fpu::Clamp(pixelTwo[x].red, 0.0f, 1.0f);
                const float greenTwo = rw::math::fpu::Clamp(pixelTwo[x].green, 0.0f, 1.0f);
                const float blueTwo = rw::math::fpu::Clamp(pixelTwo[x].blue, 0.0f, 1.0f);
                // The binary calls SqrDiffFloat for green, red, alpha, blue in that order.
                sum += SqrDiffFloat(greenOne, greenTwo) + SqrDiffFloat(redOne, redTwo) +
                       SqrDiffFloat(alphaOne, alphaTwo) + SqrDiffFloat(blueOne, blueTwo);
            }

            ++imgOneIt;
            ++imgTwoIt;
        }
    }
    else if (imageone.GetFormat() == Image::FORMAT_A8R8G8B8)
    {
        numChannels = 4;
        TexelBlock::Iterator<TexelBlock::A8R8G8B8, TexelBlock::IteratorBase> imgOneIt(
            const_cast<Image *>(&imageone), Image::LOCK_READ, kTraverseRows);
        TexelBlock::Iterator<TexelBlock::A8R8G8B8, TexelBlock::IteratorBase> imgTwoIt(
            const_cast<Image *>(&imagetwo), Image::LOCK_READ, kTraverseRows);

        for (int y = 0; y < height; ++y)
        {
            const TexelBlock::A8R8G8B8 *pixelOne = &*imgOneIt;
            const TexelBlock::A8R8G8B8 *pixelTwo = &*imgTwoIt;
            for (int x = 0; x < width; ++x)
            {
                sum += SqrDiff(pixelOne[x].alpha, pixelTwo[x].alpha) + SqrDiff(pixelOne[x].red, pixelTwo[x].red) +
                       SqrDiff(pixelOne[x].green, pixelTwo[x].green) + SqrDiff(pixelOne[x].blue, pixelTwo[x].blue);
            }

            ++imgOneIt;
            ++imgTwoIt;
        }
    }

    *psnr = CalcPsnr(static_cast<double>(sum), static_cast<double>(width * height * numChannels));
    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
