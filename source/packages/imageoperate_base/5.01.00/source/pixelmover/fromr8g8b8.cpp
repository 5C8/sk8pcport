// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The R8G8B8 pixel movers: 24 bit colour (bytes blue, green, red) to A4R4G4B4, A8, A8R8G8B8 and
/// R5G6B5.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include <string.h>
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts R8G8B8 texels to A4R4G4B4: opaque, each colour narrowed to its 4 high bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346BB68
template <>
int PixelMover<Image::FORMAT_R8G8B8, Image::FORMAT_A4R4G4B4>(void *out, const void *in, unsigned int numPixels)
{
    const uint8_t *source = static_cast<const uint8_t *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t blue = static_cast<uint8_t>(rwShrinkBits<8, 4>(*source++));
        const uint8_t green = static_cast<uint8_t>(rwShrinkBits<8, 4>(*source++));
        const uint8_t red = static_cast<uint8_t>(rwShrinkBits<8, 4>(*source++));

        uint16_t result = 0xF;
        result = static_cast<uint16_t>((result << 4) | red);
        result = static_cast<uint16_t>((result << 4) | green);
        result = static_cast<uint16_t>((result << 4) | blue);
        *dest = result;
        ++dest;
    }

    return 0;
}

/**
  \brief Converts R8G8B8 texels to A8: R8G8B8 has no alpha, so every pixel is opaque.
  \param out        The destination pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834576C0
template <>
int PixelMover<Image::FORMAT_R8G8B8, Image::FORMAT_A8>(void *out, const void *, unsigned int numPixels)
{
    memset(out, 0xFF, numPixels);
    return 0;
}

/**
  \brief Converts R8G8B8 texels to A8R8G8B8: the colour bytes, opaque.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834576E8
template <>
int PixelMover<Image::FORMAT_R8G8B8, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    const uint8_t *source = static_cast<const uint8_t *>(in);
    uint32_t *dest = static_cast<uint32_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t blue = *source++;
        const uint8_t green = *source++;
        const uint8_t red = *source++;

        unsigned int result = 0xFF;
        result = (result << 8) | red;
        result = (result << 8) | green;
        result = (result << 8) | blue;
        *dest = result;
        ++dest;
    }

    return 0;
}

/**
  \brief Converts R8G8B8 texels to R5G6B5, each colour narrowed to its high bits.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346BBD8
template <>
int PixelMover<Image::FORMAT_R8G8B8, Image::FORMAT_R5G6B5>(void *out, const void *in, unsigned int numPixels)
{
    const uint8_t *source = static_cast<const uint8_t *>(in);
    uint16_t *dest = static_cast<uint16_t *>(out);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        const uint8_t blue = static_cast<uint8_t>(rwShrinkBits<8, 5>(*source++));
        const uint8_t green = static_cast<uint8_t>(rwShrinkBits<8, 6>(*source++));
        const uint8_t red = static_cast<uint8_t>(rwShrinkBits<8, 5>(*source++));

        uint16_t result = red;
        result = static_cast<uint16_t>((result << 6) | green);
        result = static_cast<uint16_t>((result << 5) | blue);
        *dest = result;
        ++dest;
    }

    return 0;
}

/// The formats R8G8B8 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x844945F8
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_R8G8B8>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A4R4G4B4, PixelMover<Image::FORMAT_R8G8B8, Image::FORMAT_A4R4G4B4>),
    ImageFormatMoverPair(Image::FORMAT_A8, PixelMover<Image::FORMAT_R8G8B8, Image::FORMAT_A8>),
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_R8G8B8, Image::FORMAT_A8R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_R5G6B5, PixelMover<Image::FORMAT_R8G8B8, Image::FORMAT_R5G6B5>),
};

/// The number of entries of MoverInfo<Image::FORMAT_R8G8B8>::DestinationMovers.
// 0x84493528
template <>
unsigned int MoverInfo<Image::FORMAT_R8G8B8>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_R8G8B8>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
