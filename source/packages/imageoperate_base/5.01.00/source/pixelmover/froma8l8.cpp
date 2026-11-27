// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The A8L8 pixel mover: 8 bit alpha and luminance (alpha in the high byte) to A8R8G8B8.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts A8L8 texels to A8R8G8B8: alpha kept, the luminance copied into red, green and
         blue.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A5B0
template <>
int PixelMover<Image::FORMAT_A8L8, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int texel = *source;
        const unsigned int alpha = rwSelectBits<15, 8>(texel);
        const unsigned int grey = rwGrowBits<8, 24>(rwSelectBits<7, 8>(texel));

        *dest = (alpha << 24) | grey;
        ++dest;
        ++source;
    }

    return 0;
}

/// The formats A8L8 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x844939C8
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_A8L8>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_A8L8, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_A8L8>::DestinationMovers.
// 0x844934C4
template <>
unsigned int MoverInfo<Image::FORMAT_A8L8>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_A8L8>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
