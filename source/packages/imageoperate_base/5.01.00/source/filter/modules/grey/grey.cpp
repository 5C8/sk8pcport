// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Grey, the image filter that turns an image to greys in place (luminance into red, green and blue,
/// alpha kept), and its About (GreyAbout).

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/grey.h"
#include "rw/graphics/imageoperate/texelblock.h"
#include "rw/math/fpu/scalar.h"

/// Turns an A8R8G8B8 texel grey: (77 R + 151 G + 28 B + 128) / 256 into red, green and blue.
/// lum is only working storage (the callers pass 0).
// 0x83463248
static void GreyPixel(rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> *pixels,
                      unsigned char lum)

{
    lum = static_cast<unsigned char>((77 * pixels->GetR() + 151 * pixels->GetG() + 28 * pixels->GetB() + 128) >> 8);
    pixels->SetR(lum);
    pixels->SetG(lum);
    pixels->SetB(lum);
}

/// Turns a 128 bit float texel grey: 0.3 red + 0.59 green + 0.11 blue into all three.
/// lum is only working storage (the callers pass 0).
// 0x8344EC80
static void GreyPixel(rw::graphics::imageoperate::TexelBlock::A32R32G32B32F *pixels, float lum)
{
    lum = pixels->red * 0.3f + pixels->green * 0.59f + pixels->blue * 0.11f;
    pixels->blue = lum;
    pixels->green = lum;
    pixels->red = lum;
}

/// Turns width x height texels grey with GreyPixel; pixelRowPadding texels are skipped after each
/// row and lum is passed on.
// 0x8345A310: GreyImage<rw::graphics::imageoperate::TexelBlock::A32R32G32B32F,float>
// 0x8346D4A8: GreyImage<rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255>,unsigned char>
template <class T, class L>
static void GreyImage(T *pixels, unsigned int width, unsigned int height, unsigned int pixelRowPadding, L lum)





{
    while (height != 0)
    {
        for (unsigned int x = 0; x < width; ++x)
        {
            GreyPixel(pixels, lum);
            ++pixels;
        }

        pixels += pixelRowPadding;
        --height;
    }
}

/// The formats the grey filter converts.
static const rw::graphics::imageoperate::Image::Format GREYSUPPORTEDFORMATS[2] = {
    rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8,
    rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F
};
const int NUMGREYSUPPORTEDFORMATS = sizeof(GREYSUPPORTEDFORMATS) / sizeof(GREYSUPPORTEDFORMATS[0]);

namespace {

/// The About of the Grey filter (gGreyAbout): an official runtime filter that works in place without a
/// memory pool, for the GREYSUPPORTEDFORMATS.
class GreyAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    // 0x834632A8
    virtual bool RequiresMemoryPool() const






    {
        return false;
    }

    // 0x834632B0
    virtual bool RequiresOutputImage() const
    {
        return false;
    }

    // 0x834632B8
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    // 0x834632C0
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        if ((type == rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8) ||
            (type == rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F))
            return true;
        return false;
    }

    // 0x834632F0
    virtual int GetNumImageTypes() const

    {
        return NUMGREYSUPPORTEDFORMATS;
    }

    // 0x834632F8
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {

        rwASSERT((index >= 0) && (index < NUMGREYSUPPORTEDFORMATS));
        return GREYSUPPORTEDFORMATS[index];
    }

    // 0x83463288
    virtual ~GreyAbout()
    {
    }
};

/// The About that every Grey returns (0x841FBE18: its dynamic initializer).
GreyAbout gGreyAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the filter (it has no settings).
*/
// 0x8344ECC8
Grey::Grey()






{
}

/**
  \brief Copies a filter (it has no settings).
  \param other  The filter to copy.
*/
// 0x8344ECD0
Grey::Grey(const Grey &other)






{
}

/**
  \brief Destroys the filter.
*/
// 0x8344ECD8
Grey::~Grey()



{
}

/**
  \brief Assigns another filter (it has no settings).
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x8344ECE0
Grey &Grey::operator=(const Grey &other)




{
    return *this;
}

/**
  \brief Gets the filter's About.
  \return  gGreyAbout.
*/
// 0x8344ECE8
const IFilterAbout &Grey::About() const







{
    return gGreyAbout;
}

/**
  \brief Turns every mipmap level, cube face 0 and every volume slice of the image grey in place.
  \param image  The image (A8R8G8B8 or A32R32G32B32F).
  \return       The result of the last level's Lock (0 on success); -3000 when the image has no
                pixels, -3020 when its format is not supported.
*/
// 0x83475910
int Grey::Apply(Image &image)







{
    // Apply's results besides 0 and the Lock results (the names are this file's).
    enum { kResultNoSourceImage = -3000, kResultUnsupportedFormat = -3020 };

    int result = 0;

    if (!image.IsValid())
    {


        rwMESSAGE(("Attempt to grey NULL pixel data"));
        return kResultNoSourceImage;
    }
    if (!gGreyAbout.IsSupported(image.GetFormat()))
    {
        rwMESSAGE(("Attempt to grey from an unsupported image format"));
        return kResultUnsupportedFormat;
    }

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
            // Row padding in texels; the game subtracts the wrong way round (unpadded rows only).
            const unsigned int pixelRowPadding = width - (lock.pitch * 8) / image.GetDepth();
            const unsigned int numSlices = lock.volumeDepth;
            const unsigned int sliceOffset = lock.sliceOffset;

            for (unsigned int slice = 0; slice < numSlices; ++slice)
            {
                if (image.GetDepth() > 32)
                {
                    if (image.GetDepth() == 128)
                    {
                        GreyImage(reinterpret_cast<TexelBlock::A32R32G32B32F *>(slicePixels), width, height,
                                  pixelRowPadding, 0.0f);
                    }
                }
                else
                {
                    GreyImage(reinterpret_cast<ArgbTemplate<unsigned char,unsigned int,255> *>(slicePixels), width,
                              height, pixelRowPadding, static_cast<unsigned char>(0));
                }

                slicePixels += sliceOffset;
            }
            image.Unlock(lock);
        }
    }

    return result;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
