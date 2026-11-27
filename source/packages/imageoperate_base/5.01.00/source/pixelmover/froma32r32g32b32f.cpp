// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The A32R32G32B32F pixel movers: float colours (ArgbTemplate<float, rw::int128_t, 1>) to every
/// integer, half float and float format. Integer channels are clamped to [0, 1] and rounded, except
/// where the luminance or YUV conversions of ArgbTemplate truncate.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/argb.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"
#include "source/pixelmover/private_real16.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// An A32R32G32B32F texel: blue, green, red and alpha floats in memory.
typedef ArgbTemplate<float, rw::int128_t, 1> ArgbReal;

/**
  \brief Converts A32R32G32B32F texels to A1R5G5B5.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83468410
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A1R5G5B5>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t alpha = rwRealToBits<uint8_t, 1>(source->GetA());
        const uint8_t red = rwRealToBits<uint8_t, 5>(source->GetR());
        const uint8_t green = rwRealToBits<uint8_t, 5>(source->GetG());
        const uint8_t blue = rwRealToBits<uint8_t, 5>(source->GetB());

        uint16_t result = alpha;
        result = static_cast<uint16_t>((result << 5) | red);
        result = static_cast<uint16_t>((result << 5) | green);
        result = static_cast<uint16_t>((result << 5) | blue);
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to A16B16G16R16F (red, green, blue, alpha halves).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8347CF78
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A16B16G16R16F>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    RwReal16 *dest = static_cast<RwReal16 *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        RwReal16::Fromfloat32_t(dest++, source->GetR());
        RwReal16::Fromfloat32_t(dest++, source->GetG());
        RwReal16::Fromfloat32_t(dest++, source->GetB());
        RwReal16::Fromfloat32_t(dest++, source->GetA());
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to A2R10G10B10.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834685C0
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A2R10G10B10>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint32_t *dest = static_cast<uint32_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int alpha = rwRealToBits<unsigned int, 2>(source->GetA());
        const unsigned int red = rwRealToBits<unsigned int, 10>(source->GetR());
        const unsigned int green = rwRealToBits<unsigned int, 10>(source->GetG());
        const unsigned int blue = rwRealToBits<unsigned int, 10>(source->GetB());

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
  \brief Converts A32R32G32B32F texels to A32B32G32R32F (red, green, blue, alpha floats).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83468780
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A32B32G32R32F>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    float *dest = static_cast<float *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest++ = source->GetR();
        *dest++ = source->GetG();
        *dest++ = source->GetB();
        *dest++ = source->GetA();
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to A4L4: alpha in the high nibble, the top 4 bits of the
         8 bit luminance in the low one.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8347D018
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A4L4>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint8_t *dest = static_cast<uint8_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int alpha = rwRealToBits<unsigned int, 4>(source->GetA());
        const uint8_t luminance = static_cast<uint8_t>(rwShrinkBits<8, 4>(source->AsL8()));

        *dest = static_cast<uint8_t>((alpha << 4) | luminance);
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to A4R4G4B4.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834688C8
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A4R4G4B4>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t alpha = rwRealToBits<uint8_t, 4>(source->GetA());
        const uint8_t red = rwRealToBits<uint8_t, 4>(source->GetR());
        const uint8_t green = rwRealToBits<uint8_t, 4>(source->GetG());
        const uint8_t blue = rwRealToBits<uint8_t, 4>(source->GetB());

        uint16_t result = alpha;
        result = static_cast<uint16_t>((result << 4) | red);
        result = static_cast<uint16_t>((result << 4) | green);
        result = static_cast<uint16_t>((result << 4) | blue);
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to A8 (the alpha channel).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83468A78
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A8>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint8_t *dest = static_cast<uint8_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = rwRealToBits<uint8_t, 8>(source->GetA());
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to A8R8G8B8 (bytes alpha, red, green, blue).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83468C68
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint8_t *dest = static_cast<uint8_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t blue = rwRealToBits<uint8_t, 8>(source->GetB());
        const uint8_t green = rwRealToBits<uint8_t, 8>(source->GetG());
        const uint8_t red = rwRealToBits<uint8_t, 8>(source->GetR());
        const uint8_t alpha = rwRealToBits<uint8_t, 8>(source->GetA());

        dest[0] = alpha;
        dest[1] = red;
        dest[2] = green;
        dest[3] = blue;
        dest += 4;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to A8B8G8R8.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83468E08
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A8B8G8R8>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint32_t *dest = static_cast<uint32_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t blue = rwRealToBits<uint8_t, 8>(source->GetB());
        const uint8_t green = rwRealToBits<uint8_t, 8>(source->GetG());
        const uint8_t red = rwRealToBits<uint8_t, 8>(source->GetR());
        const uint8_t alpha = rwRealToBits<uint8_t, 8>(source->GetA());

        unsigned int result = alpha;
        result = (result << 8) | blue;
        result = (result << 8) | green;
        result = (result << 8) | red;
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to B8G8R8 (bytes red, green, blue).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83468FB8
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_B8G8R8>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint8_t *dest = static_cast<uint8_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest++ = rwRealToBits<uint8_t, 8>(source->GetR());
        *dest++ = rwRealToBits<uint8_t, 8>(source->GetG());
        *dest++ = rwRealToBits<uint8_t, 8>(source->GetB());
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to B8G8R8A8.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83469458
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_B8G8R8A8>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint32_t *dest = static_cast<uint32_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t blue = rwRealToBits<uint8_t, 8>(source->GetB());
        const uint8_t green = rwRealToBits<uint8_t, 8>(source->GetG());
        const uint8_t red = rwRealToBits<uint8_t, 8>(source->GetR());
        const uint8_t alpha = rwRealToBits<uint8_t, 8>(source->GetA());

        unsigned int result = blue;
        result = (result << 8) | green;
        result = (result << 8) | red;
        result = (result << 8) | alpha;
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to G16R16F (green half in the high 16 bits).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8347D438
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_G16R16F>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint32_t *dest = static_cast<uint32_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        unsigned short green;
        unsigned short red;
        RwReal16::Fromfloat32_t(reinterpret_cast<RwReal16 *>(&red), source->GetR());
        RwReal16::Fromfloat32_t(reinterpret_cast<RwReal16 *>(&green), source->GetG());

        *dest = (green << 16) | red;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to G32R32F (red, green floats).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83469608
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_G32R32F>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    float *dest = static_cast<float *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        dest[1] = source->GetG();
        dest[0] = source->GetR();
        dest += 2;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to L4: two pixels per byte, the first in the high nibble,
         each the top 4 bits of the 8 bit luminance; an odd last pixel leaves the low nibble 0.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8347D4B0
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_L4>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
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
  \brief Converts A32R32G32B32F texels to L8 (the luminance).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8347D5C8
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_L8>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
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
  \brief Converts A32R32G32B32F texels to R5G6B5 (alpha is dropped).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834696C0
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_R5G6B5>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t red = rwRealToBits<uint8_t, 5>(source->GetR());
        const uint8_t green = rwRealToBits<uint8_t, 6>(source->GetG());
        const uint8_t blue = rwRealToBits<uint8_t, 5>(source->GetB());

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
  \brief Converts A32R32G32B32F texels to R8G8_B8G8: pixel pairs share red and blue (bytes red,
         first green, blue, second green); an odd last pixel leaves the second green unwritten.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83469B68
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_R8G8_B8G8>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint8_t *dest = static_cast<uint8_t *>(out);

    for (unsigned int i = 0; i < numPixels; )
    {
        // Red and blue come from the first pixel of the pair.
        dest[0] = rwRealToBits<uint8_t, 8>(source->GetR());
        dest[1] = rwRealToBits<uint8_t, 8>(source->GetG());
        dest[2] = rwRealToBits<uint8_t, 8>(source->GetB());
        ++source;
        ++i;

        if (i < numPixels)
        {
            dest[3] = rwRealToBits<uint8_t, 8>(source->GetG());
            ++source;
            ++i;
        }

        dest += 4;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to R8G8B8 (bytes blue, green, red).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83469CF0
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint8_t *dest = static_cast<uint8_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest++ = rwRealToBits<uint8_t, 8>(source->GetB());
        *dest++ = rwRealToBits<uint8_t, 8>(source->GetG());
        *dest++ = rwRealToBits<uint8_t, 8>(source->GetR());
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to UYVY: pixel pairs as the 16 bit words
         (Y0 << 8) | U and (Y1 << 8) | V, U and V from the first pixel; an odd last pixel gets
         Y1 = 0.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8347D800
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_UYVY>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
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
  \brief Converts A32R32G32B32F texels to X8R8G8B8 (bytes alpha, red, green, blue: the alpha is
         kept).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A190
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_X8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
    uint8_t *dest = static_cast<uint8_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t blue = rwRealToBits<uint8_t, 8>(source->GetB());
        const uint8_t green = rwRealToBits<uint8_t, 8>(source->GetG());
        const uint8_t red = rwRealToBits<uint8_t, 8>(source->GetR());
        const uint8_t alpha = rwRealToBits<uint8_t, 8>(source->GetA());

        dest[0] = alpha;
        dest[1] = red;
        dest[2] = green;
        dest[3] = blue;
        dest += 4;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A32R32G32B32F texels to YUY2: pixel pairs as the 16 bit words (U << 8) | Y0
         and (V << 8) | Y1, U and V from the first pixel; an odd last pixel gets Y1 = 0.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8347D968
template <>
int PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_YUY2>(void *out, const void *in, unsigned int numPixels)
{
    const ArgbReal *source = static_cast<const ArgbReal *>(in);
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

/// The formats A32R32G32B32F converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x844936B0
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_A32R32G32B32F>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A1R5G5B5, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A1R5G5B5>),
    ImageFormatMoverPair(Image::FORMAT_A16B16G16R16F, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A16B16G16R16F>),
    ImageFormatMoverPair(Image::FORMAT_A2R10G10B10, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A2R10G10B10>),
    ImageFormatMoverPair(Image::FORMAT_A32B32G32R32F, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A32B32G32R32F>),
    ImageFormatMoverPair(Image::FORMAT_A4L4, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A4L4>),
    ImageFormatMoverPair(Image::FORMAT_A4R4G4B4, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A4R4G4B4>),
    ImageFormatMoverPair(Image::FORMAT_A8, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A8>),
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A8R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_A8B8G8R8, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_A8B8G8R8>),
    ImageFormatMoverPair(Image::FORMAT_B8G8R8, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_B8G8R8>),
    ImageFormatMoverPair(Image::FORMAT_B8G8R8A8, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_B8G8R8A8>),
    ImageFormatMoverPair(Image::FORMAT_G16R16F, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_G16R16F>),
    ImageFormatMoverPair(Image::FORMAT_G32R32F, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_G32R32F>),
    ImageFormatMoverPair(Image::FORMAT_L4, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_L4>),
    ImageFormatMoverPair(Image::FORMAT_L8, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_L8>),
    ImageFormatMoverPair(Image::FORMAT_R5G6B5, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_R5G6B5>),
    ImageFormatMoverPair(Image::FORMAT_R8G8_B8G8, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_R8G8_B8G8>),
    ImageFormatMoverPair(Image::FORMAT_R8G8B8, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_UYVY, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_UYVY>),
    ImageFormatMoverPair(Image::FORMAT_X8R8G8B8, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_X8R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_YUY2, PixelMover<Image::FORMAT_A32R32G32B32F, Image::FORMAT_YUY2>),
};

/// The number of entries of MoverInfo<Image::FORMAT_A32R32G32B32F>::DestinationMovers.
// 0x844934B0
template <>
unsigned int MoverInfo<Image::FORMAT_A32R32G32B32F>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_A32R32G32B32F>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
