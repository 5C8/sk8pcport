// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The A8 pixel movers: 8 bit alpha to A4R4G4B4, A8R8G8B8, B8G8R8A8 (white colour) or to the
/// colour-only formats R5G6B5 and R8G8B8 (all white).

#include <string.h>
#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts A8 texels to A4R4G4B4: alpha narrowed to its top 4 bits, white colour.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83456F20
template <>
int PixelMover<Image::FORMAT_A8, Image::FORMAT_A4R4G4B4>(void *out, const void *in, unsigned int numPixels)
{
    uint16_t *dest = static_cast<uint16_t *>(out);
    const uint8_t *source = static_cast<const uint8_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = static_cast<uint16_t>((rwShrinkBits<8, 4>(*source) << 12) | 0x0FFF);
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8 texels to A8R8G8B8: the alpha with white colour.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83456F68
template <>
int PixelMover<Image::FORMAT_A8, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint8_t *source = static_cast<const uint8_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = (static_cast<unsigned int>(*source) << 24) | 0x00FFFFFF;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8 texels to B8G8R8A8: white colour with the alpha in the low byte.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83456FB0
template <>
int PixelMover<Image::FORMAT_A8, Image::FORMAT_B8G8R8A8>(void *out, const void *in, unsigned int numPixels)
{
    uint32_t *dest = static_cast<uint32_t *>(out);
    const uint8_t *source = static_cast<const uint8_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        *dest = 0xFFFFFF00 | *source;
        ++dest;
        ++source;
    }

    return 0;
}

/**
  \brief Converts A8 texels to R5G6B5: the format has no alpha, so every pixel is white.
  \param out        The destination pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83456FF0
template <>
int PixelMover<Image::FORMAT_A8, Image::FORMAT_R5G6B5>(void *out, const void *, unsigned int numPixels)
{
    memset(out, 0xFF, numPixels * 2);
    return 0;
}

/**
  \brief Converts A8 texels to R8G8B8: the format has no alpha, so every pixel is white.
  \param out        The destination pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83457020
template <>
int PixelMover<Image::FORMAT_A8, Image::FORMAT_R8G8B8>(void *out, const void *, unsigned int numPixels)
{
    memset(out, 0xFF, numPixels * 3);
    return 0;
}

/// The formats A8 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493920
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_A8>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A4R4G4B4, PixelMover<Image::FORMAT_A8, Image::FORMAT_A4R4G4B4>),
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_A8, Image::FORMAT_A8R8G8B8>),
    // Same code as A8 to A8R8G8B8 (alpha in the same byte): the binary has one function for both.
    ImageFormatMoverPair(Image::FORMAT_A8B8G8R8, PixelMover<Image::FORMAT_A8, Image::FORMAT_A8R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_R5G6B5, PixelMover<Image::FORMAT_A8, Image::FORMAT_R5G6B5>),
    ImageFormatMoverPair(Image::FORMAT_R8G8B8, PixelMover<Image::FORMAT_A8, Image::FORMAT_R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_B8G8R8A8, PixelMover<Image::FORMAT_A8, Image::FORMAT_B8G8R8A8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_A8>::DestinationMovers.
// 0x844934BC
template <>
unsigned int MoverInfo<Image::FORMAT_A8>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_A8>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
