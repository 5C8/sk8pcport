// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The R5G6B5 pixel movers: 16 bit 565 colour (red in the high bits) to A4R4G4B4, A8, A8R8G8B8
/// and R8G8B8.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include <string.h>
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts R5G6B5 texels (red in bits 11-15, green 5-10, blue 0-4) to A4R4G4B4: opaque,
         each colour narrowed to its 4 high bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346BA20
template <>
int PixelMover<Image::FORMAT_R5G6B5, Image::FORMAT_A4R4G4B4>(void *out, const void *in, unsigned int numPixels)
{
    const uint16_t *source = static_cast<const uint16_t *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint16_t texel = *source;
        const uint8_t red = static_cast<uint8_t>(rwShrinkBits<5, 4>(rwSelectBits<15, 5>(texel)));
        const uint8_t green = static_cast<uint8_t>(rwShrinkBits<6, 4>(rwSelectBits<10, 6>(texel)));
        const uint8_t blue = static_cast<uint8_t>(rwShrinkBits<5, 4>(rwSelectBits<4, 5>(texel)));

        uint16_t result = 0xF;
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
  \brief Converts R5G6B5 texels to A8: R5G6B5 has no alpha, so every pixel is opaque.
  \param out        The destination pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83457698
template <>
int PixelMover<Image::FORMAT_R5G6B5, Image::FORMAT_A8>(void *out, const void *, unsigned int numPixels)
{
    memset(out, 0xFF, numPixels);
    return 0;
}

/**
  \brief Converts R5G6B5 texels to A8R8G8B8: opaque, each colour widened to 8 bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346BA70
template <>
int PixelMover<Image::FORMAT_R5G6B5, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int texel = *source;
        const unsigned int red = rwGrowBits<5, 8>(rwSelectBits<15, 5>(texel));
        const unsigned int green = rwGrowBits<6, 8>(rwSelectBits<10, 6>(texel));
        const unsigned int blue = rwGrowBits<5, 8>(rwSelectBits<4, 5>(texel));

        unsigned int result = 0xFF;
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
  \brief Converts R5G6B5 texels to R8G8B8 (bytes blue, green, red), each colour widened to 8
         bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346BAF0
template <>
int PixelMover<Image::FORMAT_R5G6B5, Image::FORMAT_R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint8_t *dest = static_cast<uint8_t *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        // The texel is read again for every byte: dest may alias it.
        *dest++ = static_cast<uint8_t>(rwGrowBits<5, 8>(rwSelectBits<4, 5>(*source)));
        *dest++ = static_cast<uint8_t>(rwGrowBits<6, 8>(rwSelectBits<10, 6>(*source)));
        *dest++ = static_cast<uint8_t>(rwGrowBits<5, 8>(rwSelectBits<15, 5>(*source)));
        ++source;
    }

    return 0;
}

/// The formats R5G6B5 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84494598
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_R5G6B5>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A4R4G4B4, PixelMover<Image::FORMAT_R5G6B5, Image::FORMAT_A4R4G4B4>),
    ImageFormatMoverPair(Image::FORMAT_A8, PixelMover<Image::FORMAT_R5G6B5, Image::FORMAT_A8>),
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_R5G6B5, Image::FORMAT_A8R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_R8G8B8, PixelMover<Image::FORMAT_R5G6B5, Image::FORMAT_R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_R5G6B5>::DestinationMovers.
// 0x84493524
template <>
unsigned int MoverInfo<Image::FORMAT_R5G6B5>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_R5G6B5>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
