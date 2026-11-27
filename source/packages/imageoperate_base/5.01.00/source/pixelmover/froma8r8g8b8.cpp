// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The A8R8G8B8 pixel and image movers: the common 8888 colour (ArgbTemplate<unsigned char,
/// unsigned int, 255>) to every other format, palettized (through ColorReduce and Remap), YV12 and
/// DXT (through DxtCompress) as image movers.

#include "eabase/eabase.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/argb.h"
#include "rw/graphics/imageoperate/colorreduce.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/dxtcompress.h"
#include "rw/graphics/imageoperate/image.h"
#include "rw/graphics/imageoperate/imagelist.h"
#include "rw/graphics/imageoperate/remap.h"
#include "rw/graphics/imageoperate/result.h"
#include "rw/math/fpu/scalar.h"

#include <string.h>
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// An A8R8G8B8 texel: alpha, red, green and blue bytes in memory.
typedef ArgbTemplate<unsigned char, unsigned int, 255> Argb;

/// An A32R32G32B32F texel: blue, green, red and alpha floats in memory.
typedef ArgbTemplate<float, rw::int128_t, 1> ArgbReal;

/// The ImageMover_A8R8G8B8_to_INDEX32_apply result when the output image has no A8R8G8B8 palette to
/// fill.
enum
{
    kResultNoPalette = -2010
};

/**
  \brief Converts A8R8G8B8 texels to A16B16G16R16 (red, green, blue, alpha halfwords).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A608
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A16B16G16R16>(void *out, const void *in, unsigned int numPixels)



















































{
    uint16_t *dest = static_cast<uint16_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);
    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint16_t alpha = static_cast<uint16_t>(rwGrowBits<8, 16>(rwSelectBits<31, 8>(*source)));
        const uint16_t red = static_cast<uint16_t>(rwGrowBits<8, 16>(rwSelectBits<23, 8>(*source)));
        const uint16_t green = static_cast<uint16_t>(rwGrowBits<8, 16>(rwSelectBits<15, 8>(*source)));
        const uint16_t blue = static_cast<uint16_t>(rwGrowBits<8, 16>(rwSelectBits<7, 8>(*source)));
        *dest++ = red;
        *dest++ = green;
        *dest++ = blue;
        *dest++ = alpha;
        ++source;
    }
    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to A16R16G16B16 (blue, green, red, alpha halfwords).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A698
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A16R16G16B16>(void *out, const void *in, unsigned int numPixels)








{
    uint16_t *dest = static_cast<uint16_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint16_t alpha = static_cast<uint16_t>(rwGrowBits<8, 16>(rwSelectBits<31, 8>(*source)));
        const uint16_t red = static_cast<uint16_t>(rwGrowBits<8, 16>(rwSelectBits<23, 8>(*source)));
        const uint16_t green = static_cast<uint16_t>(rwGrowBits<8, 16>(rwSelectBits<15, 8>(*source)));
        const uint16_t blue = static_cast<uint16_t>(rwGrowBits<8, 16>(rwSelectBits<7, 8>(*source)));
        *dest++ = blue;
        *dest++ = green;
        *dest++ = red;
        *dest++ = alpha;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to A1B5G5R5.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A728
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A1B5G5R5>(void *out, const void *in, unsigned int numPixels)






{
    uint16_t *dest = static_cast<uint16_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t alpha = static_cast<uint8_t>(rwShrinkBits<8, 1>(rwSelectBits<31, 8>(*source)));
        const uint8_t red = static_cast<uint8_t>(rwShrinkBits<8, 5>(rwSelectBits<23, 8>(*source)));
        const uint8_t green = static_cast<uint8_t>(rwShrinkBits<8, 5>(rwSelectBits<15, 8>(*source)));
        const uint8_t blue = static_cast<uint8_t>(rwShrinkBits<8, 5>(rwSelectBits<7, 8>(*source)));

        uint16_t result = alpha;
        result = static_cast<uint16_t>((result << 5) | blue);
        result = static_cast<uint16_t>((result << 5) | green);
        result = static_cast<uint16_t>((result << 5) | red);
        *dest = static_cast<uint16_t>(result);
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to A1R5G5B5.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A798
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A1R5G5B5>(void *out, const void *in, unsigned int numPixels)


{
    uint16_t *dest = static_cast<uint16_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t alpha = static_cast<uint8_t>(rwShrinkBits<8, 1>(rwSelectBits<31, 8>(*source)));
        const uint8_t red = static_cast<uint8_t>(rwShrinkBits<8, 5>(rwSelectBits<23, 8>(*source)));
        const uint8_t green = static_cast<uint8_t>(rwShrinkBits<8, 5>(rwSelectBits<15, 8>(*source)));
        const uint8_t blue = static_cast<uint8_t>(rwShrinkBits<8, 5>(rwSelectBits<7, 8>(*source)));

        uint16_t result = alpha;
        result = static_cast<uint16_t>((result << 5) | red);
        result = static_cast<uint16_t>((result << 5) | green);
        result = static_cast<uint16_t>((result << 5) | blue);
        *dest = static_cast<uint16_t>(result);
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to A2R10G10B10: alpha narrowed to 2 bits, the colour channels
         widened to 10.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A808
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A2R10G10B10>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int alpha = rwShrinkBits<8, 2>(rwSelectBits<31, 8>(*source));
        const unsigned int red = rwGrowBits<8, 10>(rwSelectBits<23, 8>(*source));
        const unsigned int green = rwGrowBits<8, 10>(rwSelectBits<15, 8>(*source));
        const unsigned int blue = rwGrowBits<8, 10>(rwSelectBits<7, 8>(*source));

        unsigned int result = alpha;
        result = (result << 10) | red;
        result = (result << 10) | green;
        result = (result << 10) | blue;
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to A4L4: alpha and luminance (AsL8) narrowed to 4 bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A890
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A4L4>(void *out, const void *in, unsigned int numPixels)

{
    const Argb *source = static_cast<const Argb *>(in);
    uint8_t *dest = static_cast<uint8_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int alpha = rwShrinkBits<8, 4>(source->GetA());
        const unsigned int grey = rwShrinkBits<8, 4>(source->AsL8());
        *dest = static_cast<uint8_t>((alpha << 4) | grey);
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to A4R4G4B4.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A8F8
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A4R4G4B4>(void *out, const void *in, unsigned int numPixels)







{
    uint16_t *dest = static_cast<uint16_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t alpha = static_cast<uint8_t>(rwShrinkBits<8, 4>(rwSelectBits<31, 8>(*source)));
        const uint8_t red = static_cast<uint8_t>(rwShrinkBits<8, 4>(rwSelectBits<23, 8>(*source)));
        const uint8_t green = static_cast<uint8_t>(rwShrinkBits<8, 4>(rwSelectBits<15, 8>(*source)));
        const uint8_t blue = static_cast<uint8_t>(rwShrinkBits<8, 4>(rwSelectBits<7, 8>(*source)));

        uint16_t result = alpha;
        result = static_cast<uint16_t>((result << 4) | red);
        result = static_cast<uint16_t>((result << 4) | green);
        result = static_cast<uint16_t>((result << 4) | blue);
        *dest = static_cast<uint16_t>(result);
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to A8 (the alpha byte).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A968
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A8>(void *out, const void *in, unsigned int numPixels)


{
    const Argb *source = static_cast<const Argb *>(in);
    uint8_t *dest = static_cast<uint8_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = source->GetA();
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to A8B8G8R8 (red and blue swapped).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A9A0
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A8B8G8R8>(void *out, const void *in, unsigned int numPixels)



{
    const Argb *source = static_cast<const Argb *>(in);
    uint32_t *dest = static_cast<uint32_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        unsigned int result = source->GetA();
        result = (result << 8) | source->GetB();
        result = (result << 8) | source->GetG();
        result = (result << 8) | source->GetR();
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to A8L8: alpha and the luminance (AsL8).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346AA00
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A8L8>(void *out, const void *in, unsigned int numPixels)








{
    const Argb *source = static_cast<const Argb *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int alpha = source->GetA();
        *dest = static_cast<uint16_t>((alpha << 8) | source->AsL8());
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to A32R32G32B32F (blue, green, red, alpha floats in [0, 1]).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346AA70
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A32R32G32B32F>(void *out, const void *in, unsigned int numPixels)







{
    const Argb *source = static_cast<const Argb *>(in);
    ArgbReal *dest = static_cast<ArgbReal *>(out);
    for (unsigned int i = 0; i < numPixels; ++i)
    {
        dest->Set(source->GetA() * (1.0f / 255.0f), source->GetR() * (1.0f / 255.0f), source->GetG() * (1.0f / 255.0f), source->GetB() * (1.0f / 255.0f));
        ++dest;
        ++source;
    }
    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to A32B32G32R32F (red, green, blue, alpha floats in [0, 1]).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346AD08
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A32B32G32R32F>(void *out, const void *in, unsigned int numPixels)









{
    const Argb *source = static_cast<const Argb *>(in);
    RwRGBARealTag *dest = static_cast<RwRGBARealTag *>(out);
    for (unsigned int i = 0; i < numPixels; ++i)
    {
        dest->alpha = source->GetA() * (1.0f / 255.0f);
        dest->red = source->GetR() * (1.0f / 255.0f);
        dest->green = source->GetG() * (1.0f / 255.0f);
        dest->blue = source->GetB() * (1.0f / 255.0f);
        ++dest;
        ++source;
    }
    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to B8G8R8 (red, green, blue bytes).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346AFA0
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_B8G8R8>(void *out, const void *in, unsigned int numPixels)







{
    const Argb *source = static_cast<const Argb *>(in);
    uint8_t *dest = static_cast<uint8_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest++ = source->GetR();
        *dest++ = source->GetG();
        *dest++ = source->GetB();
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to B8G8R8A8 (byte order reversed).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346AFF0
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_B8G8R8A8>(void *out, const void *in, unsigned int numPixels)






{
    const Argb *source = static_cast<const Argb *>(in);
    uint32_t *dest = static_cast<uint32_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        unsigned int result = source->GetB();
        result = (result << 8) | source->GetG();
        result = (result << 8) | source->GetR();
        result = (result << 8) | source->GetA();
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Sets up the filters of the A8R8G8B8 to INDEX32 conversion: the palette image over the output
         image's palette, ColorReduce (PQ, as many colours as the output palette has entries) to make
         the palette and Remap (L1 distance, Floyd-Steinberg dithering) to index the pixels with it.
  \param quantize  The ColorReduce filter to set up.
  \param remap     The Remap filter to set up.
  \param palette   The palette image to set up.
  \param out       The output image (INDEX32, with an A8R8G8B8 palette).
*/
// 0x8346B050
void ImageMover_A8R8G8B8_to_INDEX32_setup(ColorReduce &quantize, Remap &remap, Image &palette, const Image &out,
                                          const ImageList &)






{
    // The palette image is one row of A8R8G8B8 colours over the output image's palette.
    Image::Descriptor paletteDesc;
    paletteDesc.SetFormat(Image::FORMAT_A8R8G8B8);
    paletteDesc.SetWidth(out.GetNumPaletteEntries());
    paletteDesc.SetHeight(1);
    palette.SetImageDescriptor(paletteDesc);
    palette.SetPixelBuffer(out.GetPalette());
    quantize.SetTechnique(ColorReduce::TECHNIQUE_PQ);
    quantize.SetNumPaletteEntries(out.GetNumPaletteEntries());
    remap.SetPalette(palette);
    remap.SetColorCompareMode(Remap::COLORCOMPAREMODE_ARGB_L1);
    remap.SetTechnique(Remap::TECHNIQUE_FLOYD);
}

/**
  \brief Gets the work memory of the A8R8G8B8 to INDEX32 conversion (its ColorReduce's memory pool).
*/
// 0x8347DAD0
rw::ResourceDescriptor ImageMover_A8R8G8B8_to_INDEX32_size(const Image &out, const Image &in)





{
    ColorReduce quantize;
    Remap remap;
    Image palette;
    ImageList inImageList;
    rw::ResourceDescriptor memoryPoolDesc;

    inImageList.Add(in);
    ImageMover_A8R8G8B8_to_INDEX32_setup(quantize, remap, palette, out, inImageList);
    quantize.GetMemoryPoolDescriptor(&memoryPoolDesc, inImageList);
    return memoryPoolDesc;
}

/**
  \brief Converts an A8R8G8B8 image to INDEX32: ColorReduce makes the palette, Remap indexes the pixels
         with it in place in the output.
  \param out  The output image, with the input's pixels and an A8R8G8B8 palette; it gets FORMAT_INDEX32.
  \param in   The input image (A8R8G8B8).
  \return     0, kResultNoPalette when the output has no A8R8G8B8 palette, or the
              ColorReduce or Remap error.
*/
// 0x8348C598
int ImageMover_A8R8G8B8_to_INDEX32_apply(const rw::Resource &, Image &out, const Image &in)





{
    ColorReduce quantize;
    Remap remap;
    Image palette;
    ImageList inImageList;

    inImageList.Add(in);
    ImageMover_A8R8G8B8_to_INDEX32_setup(quantize, remap, palette, out, inImageList);

    if (out.GetPaletteFormat() != Image::FORMAT_A8R8G8B8 || out.GetNumPaletteEntries() == 0)
    {
        return kResultNoPalette;
    }

    rw::Resource memoryPool;
    int result = quantize.Apply(palette, inImageList, memoryPool);

    if (RW_SUCCEEDED(result))
    {
        // Remap works in place: the output gets the input's format until the indices are written.
        out.GetImageDescriptor().SetFormat(in.GetFormat());
        result = remap.Apply(out);

        if (RW_SUCCEEDED(result))
        {
            out.GetImageDescriptor().SetFormat(Image::FORMAT_INDEX32);
            return 0;
        }
    }

    return result;
}

/**
  \brief Converts A8R8G8B8 texels to G32R32F (red, green floats in [0, 1]).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B130
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_G32R32F>(void *out, const void *in, unsigned int numPixels)







































{
    /// A G32R32F texel.
    struct RwG32R32F
    {
        float red;
        float green;
    };

    const Argb *source = static_cast<const Argb *>(in);
    RwG32R32F *dest = static_cast<RwG32R32F *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        dest->green = source->GetG() * (1.0f / 255.0f);
        dest->red = source->GetR() * (1.0f / 255.0f);
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to L6V5U5: red narrowed to the 6 bit luminance, green and blue
         (biased by 128) to the signed 5 bit V and U, clamped.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8347DC20
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_L6V5U5>(void *out, const void *in, unsigned int numPixels)
























{
    const Argb *source = static_cast<const Argb *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int luminance = rwShrinkBits<8, 6>(source->GetR());
        const int green = rwShrinkBits<8, 5>(source->GetG());
        const int blue = rwShrinkBits<8, 5>(source->GetB());
        const int v = rw::math::fpu::Clamp(green - 16, -16, 15);
        const int u = rw::math::fpu::Clamp(blue - 16, -16, 15);

        unsigned int result = luminance;
        result = (result << 5) | (v & 0x1F);
        result = (result << 5) | (u & 0x1F);
        *dest = static_cast<uint16_t>(result);
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to L4: two pixels per byte, the first in the high nibble, from the
         luminance (AsL8); an odd last pixel gets 0 as its second.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B2B8
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_L4>(void *out, const void *in, unsigned int numPixels)











{
    const Argb *source = static_cast<const Argb *>(in);
    uint8_t *dest = static_cast<uint8_t *>(out);

    for (unsigned int i = 0; i < numPixels; )
    {
        const uint8_t first = (source++)->AsL8();
        ++i;

        uint8_t second;
        if (i < numPixels)
        {
            second = (source++)->AsL8();
            ++i;
        }
        else
        {
            second = 0;
        }

        *dest = static_cast<uint8_t>((first & 0xF0) | (second >> 4));
        ++dest;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to L8 (the luminance, AsL8).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B368
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_L8>(void *out, const void *in, unsigned int numPixels)





{
    const Argb *source = static_cast<const Argb *>(in);
    uint8_t *dest = static_cast<uint8_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = source->AsL8();
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to R4G4B4A4 (alpha in the low bits).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B3C8
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_R4G4B4A4>(void *out, const void *in, unsigned int numPixels)



{
    uint16_t *dest = static_cast<uint16_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t alpha = static_cast<uint8_t>(rwShrinkBits<8, 4>(rwSelectBits<31, 8>(*source)));
        const uint8_t red = static_cast<uint8_t>(rwShrinkBits<8, 4>(rwSelectBits<23, 8>(*source)));
        const uint8_t green = static_cast<uint8_t>(rwShrinkBits<8, 4>(rwSelectBits<15, 8>(*source)));
        const uint8_t blue = static_cast<uint8_t>(rwShrinkBits<8, 4>(rwSelectBits<7, 8>(*source)));

        uint16_t result = red;
        result = static_cast<uint16_t>((result << 4) | green);
        result = static_cast<uint16_t>((result << 4) | blue);
        result = static_cast<uint16_t>((result << 4) | alpha);
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to R5G6B5 (alpha is dropped).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B430
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_R5G6B5>(void *out, const void *in, unsigned int numPixels)


{
    uint16_t *dest = static_cast<uint16_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t red = static_cast<uint8_t>(rwShrinkBits<8, 5>(rwSelectBits<23, 8>(*source)));
        const uint8_t green = static_cast<uint8_t>(rwShrinkBits<8, 6>(rwSelectBits<15, 8>(*source)));
        const uint8_t blue = static_cast<uint8_t>(rwShrinkBits<8, 5>(rwSelectBits<7, 8>(*source)));

        uint16_t result = red;
        result = static_cast<uint16_t>((result << 6) | green);
        result = static_cast<uint16_t>((result << 5) | blue);
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to R8G8_B8G8: per pair of pixels the red, green and blue of the
         first and the green of the second.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B490
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_R8G8_B8G8>(void *out, const void *in, unsigned int numPixels)
{
    /// An R8G8_B8G8 block: two pixels that share red and blue.
    struct RwR8G8_B8G8
    {
        unsigned char red;
        unsigned char green0;
        unsigned char blue;
        unsigned char green1;
    };

    const Argb *source = static_cast<const Argb *>(in);
    RwR8G8_B8G8 *dest = static_cast<RwR8G8_B8G8 *>(out);

    for (unsigned int i = 0; i < numPixels; )
    {
        // Red and blue come from the first pixel of the pair.
        dest->red = source->GetR();
        dest->green0 = source->GetG();
        dest->blue = source->GetB();
        ++source;
        ++i;

        if (i < numPixels)
        {
            dest->green1 = source->GetG();
            ++source;
            ++i;
        }

        ++dest;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to R8G8B8 (blue, green, red bytes).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B508
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_R8G8B8>(void *out, const void *in, unsigned int numPixels)























{
    const Argb *source = static_cast<const Argb *>(in);
    uint8_t *dest = static_cast<uint8_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest++ = source->GetB();
        *dest++ = source->GetG();
        *dest++ = source->GetR();
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to R8G8B8A8 (alpha moved to the low byte).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B558
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_R8G8B8A8>(void *out, const void *in, unsigned int numPixels)





{
    const Argb *source = static_cast<const Argb *>(in);
    uint32_t *dest = static_cast<uint32_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        unsigned int result = source->GetR();
        result = (result << 8) | source->GetG();
        result = (result << 8) | source->GetB();
        result = (result << 8) | source->GetA();
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to UYVY: per pair of pixels the Y of both and the U and V of the
         first (AsYUV); an odd last pixel gets Y 0 as its second.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B5B8
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_UYVY>(void *out, const void *in, unsigned int numPixels)







{
    const Argb *source = static_cast<const Argb *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; )
    {
        const rw::graphics::RwYUV yuv1 = (source++)->AsYUV();
        ++i;

        rw::graphics::RwYUV yuv2;
        if (i < numPixels)
        {
            yuv2 = (source++)->AsYUV();
            ++i;
        }
        else
        {
            yuv2.Y = 0;
        }

        *dest++ = static_cast<uint16_t>((yuv1.Y << 8) | yuv1.U);
        *dest++ = static_cast<uint16_t>((yuv2.Y << 8) | yuv1.V);
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to X8L8V8U8: red as the luminance, green and blue (biased by 128) as
         the signed V and U, clamped.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8347DCB0
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_X8L8V8U8>(void *out, const void *in, unsigned int numPixels)











{
    const Argb *source = static_cast<const Argb *>(in);
    uint32_t *dest = static_cast<uint32_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int luminance = source->GetR();
        const int green = source->GetG();
        const int blue = source->GetB();
        const int v = rw::math::fpu::Clamp(green - 128, -128, 127);
        const int u = rw::math::fpu::Clamp(blue - 128, -128, 127);

        unsigned int result = luminance;
        result = (result << 8) | (v & 0xFF);
        result = (result << 8) | (u & 0xFF);
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8R8G8B8 texels to X8R8G8B8: the same 32 bits, copied.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83457050
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_X8R8G8B8>(void *out, const void *in, unsigned int numPixels)














{
    // The texels are copied as they are: X8R8G8B8 only ignores the top byte.
    RwMemcpy(out, in, numPixels * sizeof(uint32_t));
    return 0;
}

/// Converts A8R8G8B8 texels to YUY2 (UYVY with the bytes of each halfword swapped); returns 0.
// 0x8346B6B0
template <>
int PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_YUY2>(void *out, const void *in, unsigned int numPixels)


{
    const Argb *source = static_cast<const Argb *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; )
    {
        const rw::graphics::RwYUV yuv1 = (source++)->AsYUV();
        ++i;

        rw::graphics::RwYUV yuv2;
        if (i < numPixels)
        {
            yuv2 = (source++)->AsYUV();
            ++i;
        }
        else
        {
            yuv2.Y = 0;
        }

        *dest++ = static_cast<uint16_t>((yuv1.U << 8) | yuv1.Y);
        *dest++ = static_cast<uint16_t>((yuv1.V << 8) | yuv2.Y);
    }

    return 0;
}

/**
  \brief Converts an A8R8G8B8 image to YV12 (planar Y, V, U; V and U at half resolution).
  \param out  The output image, with the input's dimensions, mipmap levels and type; it gets
              FORMAT_YV12 and no palette.
  \param in   The input image (A8R8G8B8).
  \return     0.
*/
// 0x8348C710
int ImageMover_A8R8G8B8_to_YV12_apply(const rw::Resource &, Image &out, const Image &in)









{
    Image::Locked inLock;
    Image::Locked outLock;
    int result;

    // The output gets the input's pixels as YV12: an 8 bit Y plane, followed by 8 bit V and U
    // planes at half width and half height. Every level is converted from the input's colours
    // with ArgbTemplate::AsYUV; the U and V of a 2 x 2 block are those of its top left texel.
    // The resource (the conversion's work memory) is not used.








    rwASSERT(out.GetWidth() == in.GetWidth());
    rwASSERT(out.GetHeight() == in.GetHeight());
    rwASSERT(in.GetFormat() == Image::FORMAT_A8R8G8B8);
    rwASSERT(out.GetNumMipmapLevels() == in.GetNumMipmapLevels());
    rwASSERT(out.GetType() == in.GetType());
    rwASSERT(out.GetNumVolumeSlices() == in.GetNumVolumeSlices());
    out.GetImageDescriptor().SetFormat(Image::FORMAT_YV12);
    out.GetImageDescriptor().SetPaletteFormat(Image::FORMAT_NA);
    out.SetPalette(NULL);

    for (unsigned int mipLevel = 0; mipLevel < in.GetNumMipmapLevels(); ++mipLevel)
    {
        // Every level locks mipmap level 0 and is written at its start.


        result = in.Lock(Image::LOCK_READ, inLock, 0, in.GetActiveFace());
        rwASSERT(RW_SUCCEEDED(result));
        result = out.Lock(Image::LOCK_WRITE, outLock, 0, out.GetActiveFace());
        rwASSERT(RW_SUCCEEDED(result));
        const unsigned int width = rw::math::fpu::Max(in.GetWidth(0) >> mipLevel, 1u);
        const unsigned int height = rw::math::fpu::Max(in.GetHeight(0) >> mipLevel, 1u);
        const uint8_t *inSlice = static_cast<const uint8_t *>(inLock.pixels);
        uint8_t *outSlice = static_cast<uint8_t *>(outLock.pixels);
        for (unsigned int volumeSlice = 0; volumeSlice < inLock.volumeDepth; ++volumeSlice)
        {
            // YV12: the Y plane, then the V and U planes at half width and height, each plane
            // starting on a multiple of the output pitch.
            const unsigned int halfWidth = width >> 1;
            const unsigned int halfHeight = height >> 1;
            const uint8_t *inRow = inSlice;
            uint8_t *yRow0 = outSlice;
            uint8_t *yRow1 = outSlice + width;
            const unsigned int vOffset = rw::SizeAlign(width * height, outLock.pitch);
            uint8_t *vPlane = outSlice + vOffset;
            const unsigned int uOffset = rw::SizeAlign(vOffset + halfWidth * halfHeight, outLock.pitch);
            uint8_t *uPlane = outSlice + uOffset;
            for (unsigned int y = 0; y < halfHeight; ++y)
            {
                const Argb *source0 = reinterpret_cast<const Argb *>(inRow);
                const Argb *source1 = reinterpret_cast<const Argb *>(inRow + inLock.pitch);
                for (unsigned int x = 0; x < halfWidth; ++x)
                {
                    const rw::graphics::RwYUV yuv00 = (source0++)->AsYUV();
                    const rw::graphics::RwYUV yuv01 = (source0++)->AsYUV();
                    const rw::graphics::RwYUV yuv10 = (source1++)->AsYUV();
                    const rw::graphics::RwYUV yuv11 = (source1++)->AsYUV();
                    *yRow0++ = yuv00.Y;
                    *yRow0++ = yuv01.Y;
                    *yRow1++ = yuv10.Y;
                    *yRow1++ = yuv11.Y;
                    *uPlane++ = yuv00.U;
                    *vPlane++ = yuv00.V;
                }
                inRow += 2 * inLock.pitch;
                yRow0 += width;
                yRow1 += width;
            }
            // Both images step by the input's slice offset.
            inSlice += inLock.sliceOffset;
            outSlice += inLock.sliceOffset;
        }
        in.Unlock(inLock);
        out.Unlock(outLock);
    }
    return 0;
}





/**
  \brief Compresses an A8R8G8B8 image to the DXT format DXT_FORMAT with DxtCompress.
  \param out  The output image (the input's size); it gets DXT_FORMAT and no palette.
  \param in   The input image (A8R8G8B8).
  \return     The DxtCompress result.
*/
// 0x83482798: ImageMover_A8R8G8B8_to_DXT<Image::FORMAT_DXN> (0x83482A18 <FORMAT_DXT1>,
//     0x83482C98 <FORMAT_DXT1_SWAPPED>, 0x83482F18 <FORMAT_DXT2>, 0x83483198 <FORMAT_DXT2_SWAPPED>,
//     0x83483418 <FORMAT_DXT3>, 0x83483698 <FORMAT_DXT3_SWAPPED>, 0x83483918 <FORMAT_DXT4>,
//     0x83483B98 <FORMAT_DXT4_SWAPPED>, 0x83483E18 <FORMAT_DXT5>, 0x83484098 <FORMAT_DXT5_SWAPPED>)
template <Image::Format DXT_FORMAT>
int ImageMover_A8R8G8B8_to_DXT(const rw::Resource &, Image &out, const Image &in)
{
    DxtCompress compressor;

    // The resource (the conversion's work memory) is not used: DxtCompress needs none.





    rwASSERT(out.GetWidth() == in.GetWidth());
    rwASSERT(out.GetHeight() == in.GetHeight());
    rwASSERT(in.GetFormat() == Image::FORMAT_A8R8G8B8);
    rwASSERT(out.GetNumMipmapLevels() == in.GetNumMipmapLevels());
    rwASSERT(out.GetType() == in.GetType());
    rwASSERT(out.GetNumVolumeSlices() == in.GetNumVolumeSlices());

    out.GetImageDescriptor().SetFormat(DXT_FORMAT);
    out.GetImageDescriptor().SetPaletteFormat(Image::FORMAT_NA);
    out.SetPalette(NULL);
    compressor.SetDxtFormat(DXT_FORMAT);
    return compressor.Apply(out, in);
}

/// The formats A8R8G8B8 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x844939E0
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_A8R8G8B8>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A16B16G16R16, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A16B16G16R16>),
    ImageFormatMoverPair(Image::FORMAT_A16R16G16B16, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A16R16G16B16>),
    ImageFormatMoverPair(Image::FORMAT_A1B5G5R5, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A1B5G5R5>),
    ImageFormatMoverPair(Image::FORMAT_A1R5G5B5, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A1R5G5B5>),
    ImageFormatMoverPair(Image::FORMAT_A2R10G10B10, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A2R10G10B10>),
    ImageFormatMoverPair(Image::FORMAT_A4L4, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A4L4>),
    ImageFormatMoverPair(Image::FORMAT_A4R4G4B4, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A4R4G4B4>),
    ImageFormatMoverPair(Image::FORMAT_A8, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A8>),
    ImageFormatMoverPair(Image::FORMAT_A8B8G8R8, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A8B8G8R8>),
    ImageFormatMoverPair(Image::FORMAT_A8L8, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A8L8>),
    ImageFormatMoverPair(Image::FORMAT_A32R32G32B32F, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A32R32G32B32F>),
    ImageFormatMoverPair(Image::FORMAT_A32B32G32R32F, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_A32B32G32R32F>),
    ImageFormatMoverPair(Image::FORMAT_B8G8R8, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_B8G8R8>),
    ImageFormatMoverPair(Image::FORMAT_B8G8R8A8, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_B8G8R8A8>),
    ImageFormatMoverPair(Image::FORMAT_DXN, NULL, ImageMover_A8R8G8B8_to_DXT<Image::FORMAT_DXN>, false),
    ImageFormatMoverPair(Image::FORMAT_DXT1, NULL, ImageMover_A8R8G8B8_to_DXT<Image::FORMAT_DXT1>, false),
    ImageFormatMoverPair(Image::FORMAT_DXT1_SWAPPED, NULL, ImageMover_A8R8G8B8_to_DXT<Image::FORMAT_DXT1_SWAPPED>, false),
    ImageFormatMoverPair(Image::FORMAT_DXT2, NULL, ImageMover_A8R8G8B8_to_DXT<Image::FORMAT_DXT2>, false),
    ImageFormatMoverPair(Image::FORMAT_DXT2_SWAPPED, NULL, ImageMover_A8R8G8B8_to_DXT<Image::FORMAT_DXT2_SWAPPED>, false),
    ImageFormatMoverPair(Image::FORMAT_DXT3, NULL, ImageMover_A8R8G8B8_to_DXT<Image::FORMAT_DXT3>, false),
    ImageFormatMoverPair(Image::FORMAT_DXT3_SWAPPED, NULL, ImageMover_A8R8G8B8_to_DXT<Image::FORMAT_DXT3_SWAPPED>, false),
    ImageFormatMoverPair(Image::FORMAT_DXT4, NULL, ImageMover_A8R8G8B8_to_DXT<Image::FORMAT_DXT4>, false),
    ImageFormatMoverPair(Image::FORMAT_DXT4_SWAPPED, NULL, ImageMover_A8R8G8B8_to_DXT<Image::FORMAT_DXT4_SWAPPED>, false),
    ImageFormatMoverPair(Image::FORMAT_DXT5, NULL, ImageMover_A8R8G8B8_to_DXT<Image::FORMAT_DXT5>, false),
    ImageFormatMoverPair(Image::FORMAT_DXT5_SWAPPED, NULL, ImageMover_A8R8G8B8_to_DXT<Image::FORMAT_DXT5_SWAPPED>, false),
    ImageFormatMoverPair(Image::FORMAT_INDEX32, ImageMover_A8R8G8B8_to_INDEX32_size, ImageMover_A8R8G8B8_to_INDEX32_apply, true),
    ImageFormatMoverPair(Image::FORMAT_G32R32F, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_G32R32F>),
    ImageFormatMoverPair(Image::FORMAT_L6V5U5, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_L6V5U5>),
    ImageFormatMoverPair(Image::FORMAT_L4, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_L4>),
    ImageFormatMoverPair(Image::FORMAT_L8, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_L8>),
    ImageFormatMoverPair(Image::FORMAT_R4G4B4A4, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_R4G4B4A4>),
    ImageFormatMoverPair(Image::FORMAT_R5G6B5, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_R5G6B5>),
    ImageFormatMoverPair(Image::FORMAT_R8G8_B8G8, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_R8G8_B8G8>),
    ImageFormatMoverPair(Image::FORMAT_R8G8B8, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_R8G8B8A8, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_R8G8B8A8>),
    ImageFormatMoverPair(Image::FORMAT_UYVY, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_UYVY>),
    ImageFormatMoverPair(Image::FORMAT_X8L8V8U8, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_X8L8V8U8>),
    ImageFormatMoverPair(Image::FORMAT_X8R8G8B8, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_X8R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_YUY2, PixelMover<Image::FORMAT_A8R8G8B8, Image::FORMAT_YUY2>),
    ImageFormatMoverPair(Image::FORMAT_YV12, NULL, ImageMover_A8R8G8B8_to_YV12_apply, false),
};

/// The number of entries of MoverInfo<Image::FORMAT_A8R8G8B8>::DestinationMovers.
// 0x844934C8
template <>
unsigned int MoverInfo<Image::FORMAT_A8R8G8B8>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_A8R8G8B8>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
