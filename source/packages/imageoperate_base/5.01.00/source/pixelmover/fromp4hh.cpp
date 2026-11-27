// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The P4HH pixel mover: a 4 bit palette index in the high nibble of a 32 bit texel, widened to INDEX32.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts P4HH texels (the index in the top 4 bits of each 32 bit texel) to INDEX32.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834575B8
template <>
int PixelMover<Image::FORMAT_P4HH, Image::FORMAT_INDEX32>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = *source >> 28;
        ++dest;
        ++source;
    }

    return 0;
}

/// The formats P4HH converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84494520
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_P4HH>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_INDEX32, PixelMover<Image::FORMAT_P4HH, Image::FORMAT_INDEX32>),
};

/// The number of entries of MoverInfo<Image::FORMAT_P4HH>::DestinationMovers.
// 0x84493510
template <>
unsigned int MoverInfo<Image::FORMAT_P4HH>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_P4HH>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
