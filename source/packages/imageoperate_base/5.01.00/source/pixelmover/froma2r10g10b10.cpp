// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The A2R10G10B10 pixel mover: 2 bit alpha and 10 bit channels to A8R8G8B8.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts A2R10G10B10 texels to A8R8G8B8: alpha widened to 8 bits, the color channels
         narrowed to their top 8 bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83468250
template <>
int PixelMover<Image::FORMAT_A2R10G10B10, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    const uint32_t *source = static_cast<const uint32_t *>(in);
    uint32_t *dest = static_cast<uint32_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int texel = *source;
        const unsigned int alpha = rwGrowBits<2, 8>(rwSelectBits<31, 2>(texel));
        const unsigned int red = rwShrinkBits<10, 8>(rwSelectBits<29, 10>(texel));
        const unsigned int green = rwShrinkBits<10, 8>(rwSelectBits<19, 10>(texel));
        const unsigned int blue = rwShrinkBits<10, 8>(rwSelectBits<9, 10>(texel));

        unsigned int result = alpha;
        result = (result << 8) | red;
        result = (result << 8) | green;
        result = (result << 8) | blue;
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/// The formats A2R10G10B10 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493680
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_A2R10G10B10>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_A2R10G10B10, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_A2R10G10B10>::DestinationMovers.
// 0x844934A8
template <>
unsigned int MoverInfo<Image::FORMAT_A2R10G10B10>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_A2R10G10B10>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
