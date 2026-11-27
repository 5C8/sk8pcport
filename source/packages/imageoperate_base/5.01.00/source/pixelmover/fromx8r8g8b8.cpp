// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The X8R8G8B8 pixel mover: the unused byte becomes an opaque alpha (A8R8G8B8).

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts X8R8G8B8 texels to A8R8G8B8 with alpha 255.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83457748
template <>
int PixelMover<Image::FORMAT_X8R8G8B8, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = *source | 0xFF000000;
        ++dest;
        ++source;
    }

    return 0;
}

/// The formats X8R8G8B8 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x844946B8
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_X8R8G8B8>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_X8R8G8B8, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_X8R8G8B8>::DestinationMovers.
// 0x8449353C
template <>
unsigned int MoverInfo<Image::FORMAT_X8R8G8B8>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_X8R8G8B8>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
