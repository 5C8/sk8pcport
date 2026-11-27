// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The A16B16G16R16 pixel movers: 16 bit channels narrowed to A8R8G8B8 or to L16 luminance.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts A16B16G16R16 texels (red, green, blue, alpha halfwords) to A8R8G8B8, keeping
         the top 8 bits of each channel.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83467D08
template <>
int PixelMover<Image::FORMAT_A16B16G16R16, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int red = rwShrinkBits<16, 8>(*source++);
        const unsigned int green = rwShrinkBits<16, 8>(*source++);
        const unsigned int blue = rwShrinkBits<16, 8>(*source++);
        const unsigned int alpha = rwShrinkBits<16, 8>(*source++);
        *dest = (alpha << 24) | (red << 16) | (green << 8) | blue;
        ++dest;
    }

    return 0;
}

/**
  \brief Converts A16B16G16R16 texels to L16 luminance: 0.3 red + 0.59 green + 0.11 blue in 16.16
         fixed point (the weights sum to 65536), rounded; alpha is dropped.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83467D78
template <>
int PixelMover<Image::FORMAT_A16B16G16R16, Image::FORMAT_L16>(void *out, const void *in, unsigned int numPixels)
{
    uint16_t *dest = static_cast<uint16_t *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const int red = *source++;
        const int green = *source++;
        const int blue = *source++;
        ++source; // alpha
        *dest = static_cast<uint16_t>((red * 19661 + green * 38666 + blue * 7209 + 0x8000) >> 16);
        ++dest;
    }

    return 0;
}

/// The formats A16B16G16R16 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493548
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_A16B16G16R16>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_A16B16G16R16, Image::FORMAT_A8R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_L16, PixelMover<Image::FORMAT_A16B16G16R16, Image::FORMAT_L16>),
};

/// The number of entries of MoverInfo<Image::FORMAT_A16B16G16R16>::DestinationMovers.
// 0x84493494
template <>
unsigned int MoverInfo<Image::FORMAT_A16B16G16R16>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_A16B16G16R16>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
