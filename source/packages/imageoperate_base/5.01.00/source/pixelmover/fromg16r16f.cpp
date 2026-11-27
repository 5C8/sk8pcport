// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The G16R16F pixel mover: two 16 bit float channels (green in the high half) to A32R32G32B32F.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"
#include "source/pixelmover/private_real16.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts G16R16F texels (green in the high halfword, red in the low) to A32R32G32B32F
         (blue, green, red, alpha floats): blue and alpha 1.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x83480810
template <>
int PixelMover<Image::FORMAT_G16R16F, Image::FORMAT_A32R32G32B32F>(void *out, const void *in, unsigned int numPixels)
{
    float *dest = static_cast<float *>(out);
    const uint32_t *source = static_cast<const uint32_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        // Green is the first halfword of the big-endian texel, red the low half of the word.
        const unsigned short green16 = *reinterpret_cast<const unsigned short *>(source);
        const unsigned short red16 = static_cast<unsigned short>(*source);
        float green;
        float red;
        RwReal16::Tofloat32_t(&green, reinterpret_cast<const RwReal16 &>(green16));
        RwReal16::Tofloat32_t(&red, reinterpret_cast<const RwReal16 &>(red16));
        *dest++ = 1.0f;
        *dest++ = green;
        *dest++ = red;
        *dest++ = 1.0f;
        ++source;
    }
    return 0;
}

/// The formats G16R16F converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493F50
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_G16R16F>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A32R32G32B32F, PixelMover<Image::FORMAT_G16R16F, Image::FORMAT_A32R32G32B32F>),
};

/// The number of entries of MoverInfo<Image::FORMAT_G16R16F>::DestinationMovers.
// 0x844934F8
template <>
unsigned int MoverInfo<Image::FORMAT_G16R16F>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_G16R16F>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
