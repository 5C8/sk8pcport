// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The B8G8R8A8 pixel mover: bytes blue, green, red, alpha reordered to A8R8G8B8.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts B8G8R8A8 texels (bytes blue, green, red, alpha) to A8R8G8B8 (bytes alpha, red,
         green, blue).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B7A8
template <>
int PixelMover<Image::FORMAT_B8G8R8A8, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint8_t *dest = static_cast<uint8_t *>(out);
    const uint8_t *source = static_cast<const uint8_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        // Alpha, the low byte of the big-endian texel, is read through the whole word.
        const uint32_t texel = *reinterpret_cast<const uint32_t *>(source);
        const uint8_t blue = source[0];
        const uint8_t green = source[1];
        const uint8_t red = source[2];
        dest[3] = blue;
        dest[0] = static_cast<uint8_t>(texel);
        dest[2] = green;
        dest[1] = red;
        dest += 4;
        source += 4;
    }

    return 0;
}

// The formats B8G8R8A8 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493DB8
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_B8G8R8A8>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_B8G8R8A8, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_B8G8R8A8>::DestinationMovers.
// 0x844934D0
template <>
unsigned int MoverInfo<Image::FORMAT_B8G8R8A8>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_B8G8R8A8>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
