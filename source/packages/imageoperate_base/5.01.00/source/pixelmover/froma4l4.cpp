// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The A4L4 pixel mover: 4 bit alpha (high nibble) and 4 bit luminance to A8R8G8B8.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts A4L4 texels to A8R8G8B8: alpha widened to 8 bits, the luminance widened to 24 bits
         (the same 8 bit grey in red, green and blue).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A330
template <>
int PixelMover<Image::FORMAT_A4L4, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint8_t *source = static_cast<const uint8_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int texel = *source;
        const unsigned int alpha = rwGrowBits<4, 8>(rwSelectBits<7, 4>(texel));
        const unsigned int grey = rwGrowBits<4, 24>(rwSelectBits<3, 4>(texel));

        *dest = (alpha << 24) | grey;
        ++dest;
        ++source;
    }

    return 0;
}

/// The formats A4L4 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x844938A8
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_A4L4>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_A4L4, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_A4L4>::DestinationMovers.
// 0x844934B4
template <>
unsigned int MoverInfo<Image::FORMAT_A4L4>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_A4L4>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
