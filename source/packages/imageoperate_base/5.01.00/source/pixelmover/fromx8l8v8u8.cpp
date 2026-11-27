// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The X8L8V8U8 pixel mover: 8 bit luminance and signed 8 bit V and U (bump map texels) to
/// A8R8G8B8.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts X8L8V8U8 texels (bytes unused, luminance, signed V, signed U) to A8R8G8B8:
         opaque, the luminance in red, V and U biased by 128 to unsigned in green and blue.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346BD28
template <>
int PixelMover<Image::FORMAT_X8L8V8U8, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint8_t *dest = static_cast<uint8_t *>(out);
    const uint8_t *source = static_cast<const uint8_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        unsigned int v = source[2];
        const uint8_t luminance = source[1];
        unsigned int u = source[3];

        // V and U are two's complement bytes: sign extend them.
        if (v & 0x80)
        {
            v = -((~v & 0xFF) + 1);
        }
        if (u & 0x80)
        {
            u = -((~u & 0xFF) + 1);
        }

        dest[0] = 0xFF;
        dest[1] = luminance;
        dest[2] = static_cast<uint8_t>(v + 128);
        dest[3] = static_cast<uint8_t>(u + 128);
        dest += 4;
        source += 4;
    }

    return 0;
}

/// The formats X8L8V8U8 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x844946A0
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_X8L8V8U8>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_X8L8V8U8, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_X8L8V8U8>::DestinationMovers.
// 0x84493538
template <>
unsigned int MoverInfo<Image::FORMAT_X8L8V8U8>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_X8L8V8U8>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
