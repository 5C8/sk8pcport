// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The B8G8R8 pixel mover: bytes red, green, blue to A8R8G8B8 with an opaque alpha.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts B8G8R8 texels (bytes red, green, blue) to A8R8G8B8 with alpha 255.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834570D8
template <>
int PixelMover<Image::FORMAT_B8G8R8, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint8_t *source = static_cast<const uint8_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t red = *source++;
        const uint8_t green = *source++;
        const uint8_t blue = *source++;
        *dest = 0xFF000000 | (red << 16) | (green << 8) | blue;
        ++dest;
    }

    return 0;
}

// The formats B8G8R8 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493DA0
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_B8G8R8>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_B8G8R8, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_B8G8R8>::DestinationMovers.
// 0x844934CC
template <>
unsigned int MoverInfo<Image::FORMAT_B8G8R8>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_B8G8R8>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
