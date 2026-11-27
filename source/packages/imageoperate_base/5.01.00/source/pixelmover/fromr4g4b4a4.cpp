// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The R4G4B4A4 pixel mover: 16 bit 4444 colour with alpha in the low nibble, to A8R8G8B8.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts R4G4B4A4 texels (red in bits 12-15, green 8-11, blue 4-7, alpha 0-3) to
         A8R8G8B8, each channel widened to 8 bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B9A0
template <>
int PixelMover<Image::FORMAT_R4G4B4A4, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int texel = *source;
        const unsigned int alpha = rwGrowBits<4, 8>(rwSelectBits<3, 4>(texel));
        const unsigned int red = rwGrowBits<4, 8>(rwSelectBits<15, 4>(texel));
        const unsigned int green = rwGrowBits<4, 8>(rwSelectBits<11, 4>(texel));
        const unsigned int blue = rwGrowBits<4, 8>(rwSelectBits<7, 4>(texel));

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

/// The formats R4G4B4A4 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84494580
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_R4G4B4A4>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_R4G4B4A4, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_R4G4B4A4>::DestinationMovers.
// 0x84493520
template <>
unsigned int MoverInfo<Image::FORMAT_R4G4B4A4>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_R4G4B4A4>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
