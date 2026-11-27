// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Gamma, the image filter that raises each channel of an image to a power in place, and its About
/// (GammaAbout).

#include <math.h>

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/gamma.h"
#include "rw/graphics/imageoperate/texelblock.h"
#include "rw/math/fpu/scalar.h"

namespace {

/**
  \brief Applies the power curves to height rows of width A8R8G8B8 texels: each channel, as a
         fraction of 255, is raised to its power and scaled back to 0..255 (truncated).
  \param srcRow  The first row.
  \param pitch   Bytes from one row to the next.
*/
// 0x83462F78
void GammaAdjust(unsigned char *srcRow, unsigned int pitch, unsigned int width, unsigned int height, float powA, float powR,
                 float powG, float powB)

{
    for (unsigned int y = 0; y < height; ++y)
    {
        unsigned char *pixel = srcRow;
        for (unsigned int x = 0; x < width; ++x)
        {
            const float alpha = pow(pixel[0] * (1.0f / 255.0f), powA) * 255.0f;
            const float red = pow(pixel[1] * (1.0f / 255.0f), powR) * 255.0f;
            const float green = pow(pixel[2] * (1.0f / 255.0f), powG) * 255.0f;
            const float blue = pow(pixel[3] * (1.0f / 255.0f), powB) * 255.0f;
            pixel[0] = static_cast<unsigned char>(alpha);
            pixel[1] = static_cast<unsigned char>(red);
            pixel[2] = static_cast<unsigned char>(green);
            pixel[3] = static_cast<unsigned char>(blue);
            pixel += 4;
        }

        srcRow += pitch;
    }
}

/**
  \brief Applies the power curves to height rows of width 128 bit float texels (red, green, blue,
         alpha in memory order), each channel raised to its power.
  \param srcRow  The first row.
  \param pitch   Bytes from one row to the next.
*/
// 0x8344EAB8
void GammaAdjustFour32BitFloat(unsigned char *srcRow, unsigned int pitch, unsigned int width, unsigned int height,
                               float powA, float powR, float powG, float powB)


{
    for (unsigned int y = 0; y < height; ++y)
    {
        rw::graphics::imageoperate::TexelBlock::A32B32G32R32F *pixel =
            reinterpret_cast<rw::graphics::imageoperate::TexelBlock::A32B32G32R32F *>(srcRow);
        for (unsigned int x = 0; x < width; ++x)
        {
            const float alpha = pow(pixel->alpha, powA);
            const float red = pow(pixel->red, powR);
            const float green = pow(pixel->green, powG);
            const float blue = pow(pixel->blue, powB);
            pixel->red = red;
            pixel->green = green;
            pixel->blue = blue;
            pixel->alpha = alpha;
            ++pixel;
        }

        srcRow += pitch;
    }
}

/// The About of the Gamma filter (gGammaAbout): an official runtime filter that works in place without
/// a memory pool, for A8R8G8B8 and A32B32G32R32F images.
class GammaAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    // 0x83463110
    virtual bool RequiresMemoryPool() const


















    {
        return false;
    }

    // 0x83463118
    virtual bool RequiresOutputImage() const
    {
        return false;
    }

    // 0x83463120
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    // 0x83463128
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        if ((type == rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8) ||
            (type == rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F))
            return true;
        return false;
    }

    // 0x83463158
    virtual int GetNumImageTypes() const

    {
        return 2;
    }

    // 0x83463160
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const

    {

        rwASSERT(index >= 0 && index <= 1);
        if (index == 0)
        {
            return rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8;
        }

        return rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F;
    }

    // 0x834630F0
    virtual ~GammaAbout()


    {
    }
};

/// The About that every Gamma returns (0x841FBE08: its dynamic initializer).
GammaAbout gGammaAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the filter with all four powers 1 (no change).
*/
// 0x8344EB98
Gamma::Gamma()
: mPowA(1.0f),
  mPowR(1.0f),
  mPowG(1.0f),
  mPowB(1.0f)






{
}

/**
  \brief Copies a filter.
  \param other  The filter to copy.
*/
// 0x8344EBB8
Gamma::Gamma(const Gamma &other)
: mPowA(other.mPowA),
  mPowR(other.mPowR),
  mPowG(other.mPowG),
  mPowB(other.mPowB)






{
}

/**
  \brief Destroys the filter.
*/
// 0x8344EBE0
Gamma::~Gamma()



{
}

/**
  \brief Assigns another filter's powers.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x8344EBE8
Gamma &Gamma::operator=(const Gamma &other)





{
    if (this != &other)
    {
        mPowA = other.mPowA;
        mPowR = other.mPowR;
        mPowG = other.mPowG;
        mPowB = other.mPowB;
    }

    return *this;
}

/**
  \brief Gets the filter's About.
  \return  gGammaAbout.
*/
// 0x8344EC18
const IFilterAbout &Gamma::About() const


{
    return gGammaAbout;
}

/**
  \brief Raises the channels of every mipmap level, cube face 0 and every volume slice of the image
         to the filter's powers in place.
  \param image  The image (A8R8G8B8 or A32B32G32R32F).
  \return       The result of the last level's Lock (0 on success); -3000 when the image has no
                pixels, -3020 when its format is not supported.
*/
// 0x83475720
int Gamma::Apply(Image &image)








{
    // Apply's results besides 0 and the Lock results (the names are this file's).
    enum { kResultNoSourceImage = -3000, kResultUnsupportedFormat = -3020 };

    if (!image.IsValid())
    {


        rwMESSAGE(("Attempt to gamma correct NULL pixel data"));
        return kResultNoSourceImage;
    }
    if (!About().IsSupported(image.GetFormat()))
    {
        rwMESSAGE(("Attempt to gamma correct an unsupported image format"));
        return kResultUnsupportedFormat;
    }

    int result = 0;
    for (unsigned int level = 0; level < image.GetNumMipmapLevels(); ++level)
    {
        // The level's size, at least 1.
        const unsigned int width = rw::math::fpu::Max(image.GetWidth(0) >> level, 1u);
        const unsigned int height = rw::math::fpu::Max(image.GetHeight(0) >> level, 1u);

        Image::Locked lock;
        result = image.Lock(Image::LOCK_READWRITE, lock, level, Image::CUBEFACES_FIRST);
        if (result >= 0)
        {
            unsigned char *slicePixels = static_cast<unsigned char *>(lock.pixels);
            const unsigned int pitch = lock.pitch;
            const unsigned int numSlices = lock.volumeDepth;
            const unsigned int sliceOffset = lock.sliceOffset;

            for (unsigned int slice = 0; slice < numSlices; ++slice)
            {
                if (image.GetFormat() == Image::FORMAT_A8R8G8B8)
                {
                    GammaAdjust(slicePixels, pitch, width, height, mPowA, mPowR, mPowG, mPowB);
                }
                else
                {
                    GammaAdjustFour32BitFloat(slicePixels, pitch, width, height, mPowA, mPowR, mPowG, mPowB);
                }

                slicePixels += sliceOffset;
            }
            image.Unlock(lock);
        }
    }

    return result;
}

/**
  \brief Gets the power of the alpha channel.
  \return  The power.
*/
// 0x8344EC28
float Gamma::GetPowerA() const



{
    return mPowA;
}

/**
  \brief Gets the power of the red channel.
  \return  The power.
*/
// 0x8344EC30
float Gamma::GetPowerR() const

{
    return mPowR;
}

/**
  \brief Gets the power of the green channel.
  \return  The power.
*/
// 0x8344EC38
float Gamma::GetPowerG() const

{
    return mPowG;
}

/**
  \brief Gets the power of the blue channel.
  \return  The power.
*/
// 0x8344EC40
float Gamma::GetPowerB() const

{
    return mPowB;
}

/**
  \brief Sets the powers of all four channels.
  \param powA  The alpha power.
  \param powR  The red power.
  \param powG  The green power.
  \param powB  The blue power.
*/
// 0x8344EC48
void Gamma::SetPowerARGB(float powA, float powR, float powG, float powB)

{
    mPowA = powA;
    mPowR = powR;
    mPowG = powG;
    mPowB = powB;
}

/**
  \brief Sets the power of the alpha channel.
  \param powA  The power (1 leaves the channel unchanged).
*/
// 0x8344EC60
void Gamma::SetPowerA(float powA)

{
    mPowA = powA;
}

/**
  \brief Sets the power of the red channel.
  \param powR  The power (1 leaves the channel unchanged).
*/
// 0x8344EC68
void Gamma::SetPowerR(float powR)

{
    mPowR = powR;
}

/**
  \brief Sets the power of the green channel.
  \param powG  The power (1 leaves the channel unchanged).
*/
// 0x8344EC70
void Gamma::SetPowerG(float powG)

{
    mPowG = powG;
}

/**
  \brief Sets the power of the blue channel.
  \param powB  The power (1 leaves the channel unchanged).
*/
// 0x8344EC78
void Gamma::SetPowerB(float powB)

{
    mPowB = powB;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
