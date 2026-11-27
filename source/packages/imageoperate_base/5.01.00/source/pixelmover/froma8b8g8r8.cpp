// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The A8B8G8R8 pixel mover: bytes alpha, blue, green, red reordered to A8R8G8B8.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts A8B8G8R8 texels (bytes alpha, blue, green, red) to A8R8G8B8 (bytes alpha, red,
         green, blue).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A558
template <>
int PixelMover<Image::FORMAT_A8B8G8R8, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint8_t *dest = static_cast<uint8_t *>(out);
    const uint8_t *source = static_cast<const uint8_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        // Red, the low byte of the big-endian texel, is read through the whole word.
        const uint32_t texel = *reinterpret_cast<const uint32_t *>(source);
        const uint8_t alpha = source[0];
        const uint8_t blue = source[1];
        const uint8_t green = source[2];
        dest[1] = static_cast<uint8_t>(texel);
        dest[0] = alpha;
        dest[2] = green;
        dest[3] = blue;
        dest += 4;
        source += 4;
    }

    return 0;
}

/// The formats A8B8G8R8 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x844939B0
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_A8B8G8R8>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_A8B8G8R8, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_A8B8G8R8>::DestinationMovers.
// 0x844934C0
template <>
unsigned int MoverInfo<Image::FORMAT_A8B8G8R8>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_A8B8G8R8>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
