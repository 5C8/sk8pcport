// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The A1R5G5B5 pixel movers: 1 bit alpha and 5 bit channels (blue in the low bits) to A4R4G4B4,
/// A8, A8R8G8B8, R8G8B8 or R5G6B5.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts A1R5G5B5 texels to A4R4G4B4: alpha widened to 4 bits, the color channels
         narrowed to their top 4 bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83467FF8
template <>
int PixelMover<Image::FORMAT_A1R5G5B5, Image::FORMAT_A4R4G4B4>(void *out, const void *in, unsigned int numPixels)
{
    const uint16_t *source = static_cast<const uint16_t *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint16_t texel = *source;
        const uint8_t alpha = static_cast<uint8_t>(rwGrowBits<1, 4>(rwSelectBits<15, 1>(texel)));
        const uint8_t red = static_cast<uint8_t>(rwShrinkBits<5, 4>(rwSelectBits<14, 5>(texel)));
        const uint8_t green = static_cast<uint8_t>(rwShrinkBits<5, 4>(rwSelectBits<9, 5>(texel)));
        const uint8_t blue = static_cast<uint8_t>(rwShrinkBits<5, 4>(rwSelectBits<4, 5>(texel)));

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
  \brief Converts A1R5G5B5 texels to A8: the alpha bit widened to 0 or 255.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83468088
template <>
int PixelMover<Image::FORMAT_A1R5G5B5, Image::FORMAT_A8>(void *out, const void *in, unsigned int numPixels)
{
    uint8_t *dest = static_cast<uint8_t *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = static_cast<uint8_t>(rwGrowBits<1, 8>(rwSelectBits<15, 1>(*source)));
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A1R5G5B5 texels to A8R8G8B8: every channel widened to 8 bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834680E0
template <>
int PixelMover<Image::FORMAT_A1R5G5B5, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    const uint16_t *source = static_cast<const uint16_t *>(in);
    uint32_t *dest = static_cast<uint32_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int texel = *source;
        const unsigned int alpha = rwGrowBits<1, 8>(rwSelectBits<15, 1>(texel));
        const unsigned int red = rwGrowBits<5, 8>(rwSelectBits<14, 5>(texel));
        const unsigned int green = rwGrowBits<5, 8>(rwSelectBits<9, 5>(texel));
        const unsigned int blue = rwGrowBits<5, 8>(rwSelectBits<4, 5>(texel));

        unsigned int result = alpha;
        result = (result << 8) | red;
        result = (result << 8) | green;
        result = (result << 8) | blue;
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A1R5G5B5 texels to R8G8B8 (bytes blue, green, red): the color channels widened
         to 8 bits, alpha dropped.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83468178
template <>
int PixelMover<Image::FORMAT_A1R5G5B5, Image::FORMAT_R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint8_t *dest = static_cast<uint8_t *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        // The texel is read again for every byte: dest may alias it.
        *dest++ = static_cast<uint8_t>(rwGrowBits<5, 8>(rwSelectBits<4, 5>(*source)));
        *dest++ = static_cast<uint8_t>(rwGrowBits<5, 8>(rwSelectBits<9, 5>(*source)));
        *dest++ = static_cast<uint8_t>(rwGrowBits<5, 8>(rwSelectBits<14, 5>(*source)));
        ++source;
    }

    return 0;
}

/**
  \brief Converts A1R5G5B5 texels to R5G6B5: green widened to 6 bits, alpha dropped.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834681F0
template <>
int PixelMover<Image::FORMAT_A1R5G5B5, Image::FORMAT_R5G6B5>(void *out, const void *in, unsigned int numPixels)
{
    const uint16_t *source = static_cast<const uint16_t *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int texel = *source;
        const unsigned int red = rwSelectBits<14, 5>(texel);
        const unsigned int green = rwGrowBits<5, 6>(rwSelectBits<9, 5>(texel));
        const unsigned int blue = rwSelectBits<4, 5>(texel);

        unsigned int result = red;
        result = (result << 6) | green;
        result = (result << 5) | blue;
        *dest = static_cast<uint16_t>(result);
        ++dest;
        ++source;
    }

    return 0;
}

/// The formats A1R5G5B5 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493608
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_A1R5G5B5>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A4R4G4B4, PixelMover<Image::FORMAT_A1R5G5B5, Image::FORMAT_A4R4G4B4>),
    ImageFormatMoverPair(Image::FORMAT_A8, PixelMover<Image::FORMAT_A1R5G5B5, Image::FORMAT_A8>),
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_A1R5G5B5, Image::FORMAT_A8R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_R8G8B8, PixelMover<Image::FORMAT_A1R5G5B5, Image::FORMAT_R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_R5G6B5, PixelMover<Image::FORMAT_A1R5G5B5, Image::FORMAT_R5G6B5>),
};

/// The number of entries of MoverInfo<Image::FORMAT_A1R5G5B5>::DestinationMovers.
// 0x844934A4
template <>
unsigned int MoverInfo<Image::FORMAT_A1R5G5B5>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_A1R5G5B5>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
