// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Invert, the image filter that inverts selected channels of an A8R8G8B8 image in place, and its
/// About (InvertAbout).

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/invert.h"
#include "rw/math/fpu/scalar.h"

namespace {

/**
  \brief Inverts the flagged channels (255 - value) of height rows of width A8R8G8B8 texels.
  \param srcRow  The first row.
  \param pitch   Bytes from one row to the next.
*/
// 0x83463548
void InvertAdjust(unsigned char *srcRow, unsigned int pitch, unsigned int width, unsigned int height, unsigned int mInvA,
                  unsigned int mInvR, unsigned int mInvG, unsigned int mInvB)


{
    for (unsigned int y = 0; y < height; ++y)
    {
        unsigned char *pixel = srcRow;
        for (unsigned int x = 0; x < width; ++x)
        {
            // The channels in memory order: alpha, red, green, blue.
            const unsigned char alpha = static_cast<unsigned char>(mInvA ? 255 - pixel[0] : pixel[0]);
            const unsigned char red = static_cast<unsigned char>(mInvR ? 255 - pixel[1] : pixel[1]);
            const unsigned char green = static_cast<unsigned char>(mInvG ? 255 - pixel[2] : pixel[2]);
            const unsigned char blue = static_cast<unsigned char>(mInvB ? 255 - pixel[3] : pixel[3]);
            pixel[0] = alpha;
            pixel[1] = red;
            pixel[2] = green;
            pixel[3] = blue;
            pixel += 4;
        }

        srcRow += pitch;
    }
}

/// The About of the Invert filter (gInvertAbout): an official runtime filter that works in place
/// without a memory pool, for A8R8G8B8 images.
class InvertAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    // 0x83463620
    virtual bool RequiresMemoryPool() const











    {
        return false;
    }

    // 0x83463628
    virtual bool RequiresOutputImage() const
    {
        return false;
    }

    // 0x83463630
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    // 0x83463638
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        return type == rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8;
    }

    // 0x83463658
    virtual int GetNumImageTypes() const




    {
        return 1;
    }

    // 0x83463660
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {

        rwASSERT(index == 0);
        return rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8;
    }

    // 0x83463600
    virtual ~InvertAbout()
    {
    }
};

/// The About that every Invert returns (0x841FBE38: its dynamic initializer).
InvertAbout gInvertAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the filter: red, green and blue inverted, alpha kept.
*/
// 0x8344ED40
Invert::Invert()
: mInvA(0),
  mInvR(1),
  mInvG(1),
  mInvB(1)

{
}

/**
  \brief Copies a filter.
  \param other  The filter to copy.
*/
// 0x8344ED60
Invert::Invert(const Invert &other)
: mInvA(other.mInvA),
  mInvR(other.mInvR),
  mInvG(other.mInvG),
  mInvB(other.mInvB)


{
}

/**
  \brief Destroys the filter.
*/
// 0x8344ED88
Invert::~Invert()







{
}

/**
  \brief Assigns another filter's channel flags.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x8344ED90
Invert &Invert::operator=(const Invert &other)




{
    if (this != &other)
    {
        mInvA = other.mInvA;
        mInvR = other.mInvR;
        mInvG = other.mInvG;
        mInvB = other.mInvB;
    }

    return *this;
}

/**
  \brief Gets the filter's About.
  \return  gInvertAbout.
*/
// 0x8344EDC0
const IFilterAbout &Invert::About() const

{
    return gInvertAbout;
}

/**
  \brief Inverts the flagged channels of every mipmap level, cube face 0 and every volume slice of
         the image in place.
  \param image  The image (A8R8G8B8).
  \return       The result of the last level's Lock (0 on success); -3000 when the image has no
                pixels, -3020 when its format is not supported.
*/
// 0x83475F38
int Invert::Apply(Image &image)







{
    // Apply's results besides 0 and the Lock results (the names are this file's).
    enum { kResultNoSourceImage = -3000, kResultUnsupportedFormat = -3020 };

    if (!image.IsValid())
    {


        rwMESSAGE(("Attempt to invert correct NULL pixel data"));
        return kResultNoSourceImage;
    }
    if (!About().IsSupported(image.GetFormat()))
    {
        rwMESSAGE(("Attempt to invert correct an unsupported image format"));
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
            const unsigned int numSlices = lock.volumeDepth;
            const unsigned int sliceOffset = lock.sliceOffset;

            for (unsigned int slice = 0; slice < numSlices; ++slice)
            {
                InvertAdjust(slicePixels, lock.pitch, width, height, mInvA, mInvR, mInvG, mInvB);
                slicePixels += sliceOffset;
            }
            image.Unlock(lock);
        }
    }

    return result;
}

/// Gets whether the alpha channel is inverted (not 0).
// 0x8344EDD0
unsigned int Invert::GetInvertAlpha() const
{
    return mInvA;
}

/// Gets whether the red channel is inverted (not 0).
// 0x8344EDD8
unsigned int Invert::GetInvertRed() const
{
    return mInvR;
}

/// Gets whether the green channel is inverted (not 0).
// 0x8344EDE0
unsigned int Invert::GetInvertGreen() const
{
    return mInvG;
}

/// Gets whether the blue channel is inverted (not 0).
// 0x8344EDE8
unsigned int Invert::GetInvertBlue() const
{
    return mInvB;
}

/// Sets whether the alpha channel is inverted (not 0).
// 0x8344EDF0
void Invert::SetInvertAlpha(unsigned int invA)
{
    mInvA = invA;
}

/// Sets whether the red channel is inverted (not 0).
// 0x8344EDF8
void Invert::SetInvertRed(unsigned int invR)

{
    mInvR = invR;
}

/// Sets whether the green channel is inverted (not 0).
// 0x8344EE00
void Invert::SetInvertGreen(unsigned int invG)

{
    mInvG = invG;
}

/// Sets whether the blue channel is inverted (not 0).
// 0x8344EE08
void Invert::SetInvertBlue(unsigned int invB)

{
    mInvB = invB;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
