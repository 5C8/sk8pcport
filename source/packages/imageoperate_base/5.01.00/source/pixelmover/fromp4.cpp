// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The P4 pixel mover: 4 bit palette indices, two per byte, widened to INDEX32.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts P4 indices (two per byte, the first pixel in the low nibble) to INDEX32.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83457540
template <>
int PixelMover<Image::FORMAT_P4, Image::FORMAT_INDEX32>(void *out, const void *in, unsigned int numPixels)
{
    unsigned int pixel = 0;
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint8_t *source = static_cast<const uint8_t *>(in);

    for (; pixel < (numPixels & ~1u); pixel += 2)
    {
        const uint8_t low = *source & 0xF;
        const uint8_t high = *source >> 4;
        *dest = low;
        ++dest;
        *dest = high;
        ++dest;
        ++source;
    }

    // An odd count leaves one index in the low nibble of the last byte.
    if (pixel < numPixels)
    {
        *dest = *source & 0xF;
    }

    return 0;
}

/// The formats P4 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84494508
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_P4>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_INDEX32, PixelMover<Image::FORMAT_P4, Image::FORMAT_INDEX32>),
};

/// The number of entries of MoverInfo<Image::FORMAT_P4>::DestinationMovers.
// 0x8449350C
template <>
unsigned int MoverInfo<Image::FORMAT_P4>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_P4>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
