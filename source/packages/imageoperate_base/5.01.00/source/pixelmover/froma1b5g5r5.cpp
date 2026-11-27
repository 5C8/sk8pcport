// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The A1B5G5R5 pixel movers: 1 bit alpha and 5 bit channels (red in the low bits) to A4R4G4B4
/// or A8R8G8B8.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts A1B5G5R5 texels to A4R4G4B4: alpha widened to 4 bits, the color channels
         narrowed to their top 4 bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83467ED0
template <>
int PixelMover<Image::FORMAT_A1B5G5R5, Image::FORMAT_A4R4G4B4>(void *out, const void *in, unsigned int numPixels)
{
    const uint16_t *source = static_cast<const uint16_t *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint16_t texel = *source;
        const uint8_t alpha = static_cast<uint8_t>(rwGrowBits<1, 4>(rwSelectBits<15, 1>(texel)));
        const uint8_t blue = static_cast<uint8_t>(rwShrinkBits<5, 4>(rwSelectBits<14, 5>(texel)));
        const uint8_t green = static_cast<uint8_t>(rwShrinkBits<5, 4>(rwSelectBits<9, 5>(texel)));
        const uint8_t red = static_cast<uint8_t>(rwShrinkBits<5, 4>(rwSelectBits<4, 5>(texel)));

        uint16_t result = alpha;
        result = static_cast<uint16_t>((result << 4) | red);
        result = static_cast<uint16_t>((result << 4) | green);
        result = static_cast<uint16_t>((result << 4) | blue);
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A1B5G5R5 texels to A8R8G8B8: every channel widened to 8 bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83467F60
template <>
int PixelMover<Image::FORMAT_A1B5G5R5, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    const uint16_t *source = static_cast<const uint16_t *>(in);
    uint32_t *dest = static_cast<uint32_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int texel = *source;
        const unsigned int alpha = rwGrowBits<1, 8>(rwSelectBits<15, 1>(texel));
        const unsigned int red = rwGrowBits<5, 8>(rwSelectBits<4, 5>(texel));
        const unsigned int green = rwGrowBits<5, 8>(rwSelectBits<9, 5>(texel));
        const unsigned int blue = rwGrowBits<5, 8>(rwSelectBits<14, 5>(texel));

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

/// The formats A1B5G5R5 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x844935D8
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_A1B5G5R5>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A4R4G4B4, PixelMover<Image::FORMAT_A1B5G5R5, Image::FORMAT_A4R4G4B4>),
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_A1B5G5R5, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_A1B5G5R5>::DestinationMovers.
// 0x844934A0
template <>
unsigned int MoverInfo<Image::FORMAT_A1B5G5R5>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_A1B5G5R5>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
