// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The P4HL pixel mover: a 4 bit palette index in the low nibble of the high byte of a 32 bit texel, widened to INDEX32.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts P4HL texels (the index in the low nibble of the first byte of each 32 bit texel) to INDEX32.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834575F0
template <>
int PixelMover<Image::FORMAT_P4HL, Image::FORMAT_INDEX32>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = *reinterpret_cast<const uint8_t *>(source) & 0xF;
        ++dest;
        ++source;
    }

    return 0;
}

/// The formats P4HL converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84494538
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_P4HL>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_INDEX32, PixelMover<Image::FORMAT_P4HL, Image::FORMAT_INDEX32>),
};

/// The number of entries of MoverInfo<Image::FORMAT_P4HL>::DestinationMovers.
// 0x84493514
template <>
unsigned int MoverInfo<Image::FORMAT_P4HL>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_P4HL>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
