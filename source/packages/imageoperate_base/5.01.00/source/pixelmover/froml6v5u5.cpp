// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The L6V5U5 pixel mover: 6 bit luminance and signed 5 bit V and U (bump map texels) to
/// A8R8G8B8.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts L6V5U5 texels (luminance in bits 10-15, signed V in bits 5-9, signed U in bits
         0-4) to A8R8G8B8: opaque, the luminance widened into red, V and U biased by 16 to
         unsigned and widened into green and blue.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B898
template <>
int PixelMover<Image::FORMAT_L6V5U5, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint8_t *dest = static_cast<uint8_t *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int texel = *source;
        unsigned int v = rwSelectBits<9, 5>(texel);
        const unsigned int luminance = rwSelectBits<15, 6>(texel);
        unsigned int u = rwSelectBits<4, 5>(texel);

        // V and U are two's complement 5 bit fields: sign extend them.
        if (v & 0x10)
        {
            v = -((~v & 0x1F) + 1);
        }
        if (u & 0x10)
        {
            u = -((~u & 0x1F) + 1);
        }

        const uint8_t blue = static_cast<uint8_t>(rwGrowBits<5, 8>(u + 16));
        const uint8_t green = static_cast<uint8_t>(rwGrowBits<5, 8>(v + 16));
        const uint8_t red = static_cast<uint8_t>(rwGrowBits<6, 8>(luminance));
        dest[0] = 0xFF;
        dest[3] = blue;
        dest[2] = green;
        dest[1] = red;
        dest += 4;
        ++source;
    }

    return 0;
}

/// The formats L6V5U5 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84494040
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_L6V5U5>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_L6V5U5, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_L6V5U5>::DestinationMovers.
// 0x84493504
template <>
unsigned int MoverInfo<Image::FORMAT_L6V5U5>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_L6V5U5>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
