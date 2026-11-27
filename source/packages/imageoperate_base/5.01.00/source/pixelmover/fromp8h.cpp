// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The P8H pixel mover: an 8 bit palette index in the high byte of a 32 bit texel, widened to INDEX32.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts P8H texels (the index in the first byte of each 32 bit texel) to INDEX32.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83457660
template <>
int PixelMover<Image::FORMAT_P8H, Image::FORMAT_INDEX32>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = *reinterpret_cast<const uint8_t *>(source);
        ++dest;
        ++source;
    }

    return 0;
}

/// The formats P8H converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84494568
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_P8H>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_INDEX32, PixelMover<Image::FORMAT_P8H, Image::FORMAT_INDEX32>),
};

/// The number of entries of MoverInfo<Image::FORMAT_P8H>::DestinationMovers.
// 0x8449351C
template <>
unsigned int MoverInfo<Image::FORMAT_P8H>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_P8H>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
