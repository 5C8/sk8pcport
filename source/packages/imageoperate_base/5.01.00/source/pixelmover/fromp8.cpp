// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The P8 pixel mover: 8 bit palette indices widened to INDEX32.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts P8 indices (one byte each) to INDEX32.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83457628
template <>
int PixelMover<Image::FORMAT_P8, Image::FORMAT_INDEX32>(void *out, const void *in, unsigned int numPixels)
{
    const uint8_t *source = static_cast<const uint8_t *>(in);
    uint32_t *dest = static_cast<uint32_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = *source;
        ++dest;
        ++source;
    }

    return 0;
}

/// The formats P8 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84494550
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_P8>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_INDEX32, PixelMover<Image::FORMAT_P8, Image::FORMAT_INDEX32>),
};

/// The number of entries of MoverInfo<Image::FORMAT_P8>::DestinationMovers.
// 0x84493518
template <>
unsigned int MoverInfo<Image::FORMAT_P8>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_P8>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
