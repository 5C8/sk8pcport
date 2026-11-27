// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The A4R4G4B4 pixel movers: 4 bit channels (blue in the low bits) to A8, A8R8G8B8, R5G6B5 or
/// R8G8B8.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts A4R4G4B4 texels to A8: alpha widened to 8 bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A3A0
template <>
int PixelMover<Image::FORMAT_A4R4G4B4, Image::FORMAT_A8>(void *out, const void *in, unsigned int numPixels)
{
    uint8_t *dest = static_cast<uint8_t *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = static_cast<uint8_t>(rwGrowBits<4, 8>(rwSelectBits<15, 4>(*source)));
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A4R4G4B4 texels to A8R8G8B8: every channel widened to 8 bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A3E8
template <>
int PixelMover<Image::FORMAT_A4R4G4B4, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int texel = *source;
        const unsigned int alpha = rwGrowBits<4, 8>(rwSelectBits<15, 4>(texel));
        const unsigned int red = rwGrowBits<4, 8>(rwSelectBits<11, 4>(texel));
        const unsigned int green = rwGrowBits<4, 8>(rwSelectBits<7, 4>(texel));
        const unsigned int blue = rwGrowBits<4, 8>(rwSelectBits<3, 4>(texel));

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

/**
  \brief Converts A4R4G4B4 texels to R5G6B5: red and blue widened to 5 bits, green to 6 (alpha is
         dropped).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A468
template <>
int PixelMover<Image::FORMAT_A4R4G4B4, Image::FORMAT_R5G6B5>(void *out, const void *in, unsigned int numPixels)
{
    const uint16_t *source = static_cast<const uint16_t *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const unsigned int texel = *source;
        const uint8_t red = static_cast<uint8_t>(rwGrowBits<4, 5>(rwSelectBits<11, 4>(texel)));
        const uint8_t green = static_cast<uint8_t>(rwGrowBits<4, 6>(rwSelectBits<7, 4>(texel)));
        const uint8_t blue = static_cast<uint8_t>(rwGrowBits<4, 5>(rwSelectBits<3, 4>(texel)));

        uint16_t result = red;
        result = static_cast<uint16_t>((result << 6) | green);
        result = static_cast<uint16_t>((result << 5) | blue);
        *dest = result;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A4R4G4B4 texels to R8G8B8 (bytes blue, green, red; alpha is dropped).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346A4E0
template <>
int PixelMover<Image::FORMAT_A4R4G4B4, Image::FORMAT_R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint8_t *dest = static_cast<uint8_t *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        // The texel is read again for every byte: dest may alias it.
        *dest++ = static_cast<uint8_t>(rwGrowBits<4, 8>(rwSelectBits<3, 4>(*source)));
        *dest++ = static_cast<uint8_t>(rwGrowBits<4, 8>(rwSelectBits<7, 4>(*source)));
        *dest++ = static_cast<uint8_t>(rwGrowBits<4, 8>(rwSelectBits<11, 4>(*source)));
        ++source;
    }

    return 0;
}

/// The formats A4R4G4B4 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x844938C0
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_A4R4G4B4>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8, PixelMover<Image::FORMAT_A4R4G4B4, Image::FORMAT_A8>),
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_A4R4G4B4, Image::FORMAT_A8R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_R5G6B5, PixelMover<Image::FORMAT_A4R4G4B4, Image::FORMAT_R5G6B5>),
    ImageFormatMoverPair(Image::FORMAT_R8G8B8, PixelMover<Image::FORMAT_A4R4G4B4, Image::FORMAT_R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_A4R4G4B4>::DestinationMovers.
// 0x844934B8
template <>
unsigned int MoverInfo<Image::FORMAT_A4R4G4B4>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_A4R4G4B4>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
