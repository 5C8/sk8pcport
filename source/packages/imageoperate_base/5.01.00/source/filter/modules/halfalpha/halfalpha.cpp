// (c) Electronic Arts. All Rights Reserved.

/// \file
/// HalfAlpha, the image filter that halves the alpha of an image in place (colors kept; for an
/// indexed image the alpha of its palette), and its About (HalfAlphaAbout).

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/halfalpha.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/texelblock.h"
#include "rw/math/fpu/scalar.h"

namespace {

/// Halves the alpha of an A8R8G8B8 texel: (alpha << 7) / 255.
// 0x834633C8
void SetHalfAlpha(rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> *pixels)



{
    pixels->SetA(static_cast<unsigned char>((pixels->GetA() << 7) / 255));
}

/// Halves the alpha of a 128 bit float texel.
// 0x8344ECF8
void SetHalfAlpha(rw::graphics::imageoperate::TexelBlock::A32B32G32R32F *pixels)

{
    pixels->alpha = pixels->alpha * 0.5f;
}

/// Halves the alpha of width x height texels with SetHalfAlpha; pixelRowPadding texels are skipped
/// after each row.
// 0x8345A490: DoHalfAlpha<rw::graphics::imageoperate::TexelBlock::A32B32G32R32F>
// 0x8346D540: DoHalfAlpha<rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> >
template <class T>
void DoHalfAlpha(T *pixels, unsigned int width, unsigned int height, unsigned int pixelRowPadding)





{
    while (height != 0)
    {
        for (unsigned int x = 0; x < width; ++x)
        {
            SetHalfAlpha(pixels);
            ++pixels;
        }

        pixels += pixelRowPadding;
        --height;
    }
}

} // namespace

/// The formats the half alpha filter accepts: the two 8 bit ARGB orders, the indexed formats (their
/// palette is changed) and the two 128 bit float orders.
static const rw::graphics::imageoperate::Image::Format HALFALPHASUPPORTEDFORMATS[11] = {
    rw::graphics::imageoperate::Image::FORMAT_A8B8G8R8,
    rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8,
    rw::graphics::imageoperate::Image::FORMAT_P8,
    rw::graphics::imageoperate::Image::FORMAT_P4,
    rw::graphics::imageoperate::Image::FORMAT_P8H,
    rw::graphics::imageoperate::Image::FORMAT_P4HH,
    rw::graphics::imageoperate::Image::FORMAT_P4HL,
    rw::graphics::imageoperate::Image::FORMAT_INDEX32,
    rw::graphics::imageoperate::Image::FORMAT_INDEX16,
    rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F,
    rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F
};
const int NUMHALFALPHASUPPORTEDFORMATS = sizeof(HALFALPHASUPPORTEDFORMATS) / sizeof(HALFALPHASUPPORTEDFORMATS[0]);

namespace {

/// The About of the HalfAlpha filter (gHalfAlphaAbout): an official runtime filter that works in
/// place without a memory pool, for the HALFALPHASUPPORTEDFORMATS.
class HalfAlphaAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    // 0x83463418
    virtual bool RequiresMemoryPool() const





    {
        return false;
    }

    // 0x83463420
    virtual bool RequiresOutputImage() const
    {
        return false;
    }

    // 0x83463428
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    // 0x83463430
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        for (int i = 0; i < NUMHALFALPHASUPPORTEDFORMATS; ++i)
        {
            if (HALFALPHASUPPORTEDFORMATS[i] == type)
            {
                return true;
            }
        }

        return false;
    }

    // 0x83463470
    virtual int GetNumImageTypes() const

    {
        return NUMHALFALPHASUPPORTEDFORMATS;
    }

    // 0x83463478
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {

        rwASSERT((index >= 0) && (index < NUMHALFALPHASUPPORTEDFORMATS));
        return HALFALPHASUPPORTEDFORMATS[index];
    }

    // 0x834633F8
    virtual ~HalfAlphaAbout()
    {
    }
};

/// The About that every HalfAlpha returns (0x841FBE28: its dynamic initializer).
HalfAlphaAbout gHalfAlphaAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the filter (it has no settings).
*/
// 0x8344ED10
HalfAlpha::HalfAlpha()






{
}

/**
  \brief Copies a filter (it has no settings).
  \param other  The filter to copy.
*/
// 0x8344ED18
HalfAlpha::HalfAlpha(const HalfAlpha &other)






{
}

/**
  \brief Destroys the filter.
*/
// 0x8344ED20
HalfAlpha::~HalfAlpha()



{
}

/**
  \brief Assigns another filter (it has no settings).
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x8344ED28
HalfAlpha &HalfAlpha::operator=(const HalfAlpha &other)




{
    return *this;
}

/**
  \brief Gets the filter's About.
  \return  gHalfAlphaAbout.
*/
// 0x8344ED30
const IFilterAbout &HalfAlpha::About() const







{
    return gHalfAlphaAbout;
}

/**
  \brief Halves the alpha of every mipmap level, cube face 0 and every volume slice of the image in
         place; of an indexed image, the alpha of its palette.
  \param inImage  The image (a supported format; an indexed one with an A8B8G8R8 or A8R8G8B8 palette).
  \return         The result of the last level's Lock (0 on success); -3000 when the image has no
                  pixels, -3020 when its format or palette format is not supported.
*/
// 0x83475B98
int HalfAlpha::Apply(Image &inImage)







{
    // Apply's results besides 0 and the Lock results (the names are this file's).
    enum { kResultNoSourceImage = -3000, kResultUnsupportedFormat = -3020 };

    // The image changed: inImage itself, or for an indexed image palImage, its palette seen as a
    // GetNumPaletteEntries() x 1 image of the palette format.
    Image *image = &inImage;
    Image palImage;

    if (!inImage.IsValid())
    {
        rwMESSAGE(("Attempt to half alpha NULL pixel data"));
        return kResultNoSourceImage;
    }
    if (!About().IsSupported(inImage.GetFormat()))
    {
        rwMESSAGE(("Attempt to half alpha an unsupported image format"));
        return kResultUnsupportedFormat;
    }
    if (ImageFormatInfo::GetDataType(inImage.GetFormat()) == Image::DATATYPE_INDEXED)
    {
        const Image::Format paletteFormat = inImage.GetPaletteFormat();
        if ((paletteFormat != Image::FORMAT_A8B8G8R8) && (paletteFormat != Image::FORMAT_A8R8G8B8))
        {
            rwMESSAGE(("Indexed images must have a palette format of A8B8G8R8 or A8R8G8B8"));
            return kResultUnsupportedFormat;
        }

        Image::Descriptor &palDescriptor = palImage.GetImageDescriptor();
        palDescriptor.SetFormat(paletteFormat);
        palDescriptor.SetWidth(inImage.GetNumPaletteEntries());
        palDescriptor.SetHeight(1);
        palImage.SetPixelBuffer(inImage.GetPalette());
        image = &palImage;
    }

    int result = 0;
    for (unsigned int level = 0; level < image->GetNumMipmapLevels(); ++level)
    {
        // The level's size, at least 1.
        const unsigned int width = rw::math::fpu::Max(image->GetWidth(0) >> level, 1u);
        const unsigned int height = rw::math::fpu::Max(image->GetHeight(0) >> level, 1u);

        Image::Locked lock;
        result = image->Lock(Image::LOCK_READWRITE, lock, level, Image::CUBEFACES_FIRST);
        if (result >= 0)
        {
            unsigned char *slicePixels = static_cast<unsigned char *>(lock.pixels);
            // Row padding in texels; the game subtracts the wrong way round (unpadded rows only).
            const unsigned int pixelRowPadding = width - (lock.pitch * 8) / image->GetDepth();
            const unsigned int numSlices = lock.volumeDepth;
            const unsigned int sliceOffset = lock.sliceOffset;

            for (unsigned int slice = 0; slice < numSlices; ++slice)
            {
                // The texel size is taken from inImage, not from the image being changed: for an
                // indexed image (at most 32 bits per index) that is the 8 bit path its palette needs.
                if (inImage.GetDepth() <= 32)
                {
                    DoHalfAlpha(reinterpret_cast<ArgbTemplate<unsigned char,unsigned int,255> *>(slicePixels), width,
                                height, pixelRowPadding);
                }
                else if (inImage.GetDepth() == 128)
                {
                    DoHalfAlpha(reinterpret_cast<TexelBlock::A32B32G32R32F *>(slicePixels), width, height,
                                pixelRowPadding);
                }

                slicePixels += sliceOffset;
            }
            image->Unlock(lock);
        }
    }

    return result;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
