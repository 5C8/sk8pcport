// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The A16B16G16R16F pixel movers: 16 bit float channels to A8R8G8B8 or A32R32G32B32F.

#include "eabase/eabase.h"
#include "rw/math/fpu/scalar.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"
#include "source/pixelmover/private_real16.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts A16B16G16R16F texels (red, green, blue, alpha halves) to A8R8G8B8: each channel
         times 255, clamped to 0..255 and truncated.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8347CD90
template <>
int PixelMover<Image::FORMAT_A16B16G16R16F, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    uint8_t *dest = static_cast<uint8_t *>(out);
    const RwReal16 *source = static_cast<const RwReal16 *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        float channels[4]; // red, green, blue, alpha
        RwReal16::Tofloat32_t(&channels[0], *source++);
        RwReal16::Tofloat32_t(&channels[1], *source++);
        RwReal16::Tofloat32_t(&channels[2], *source++);
        RwReal16::Tofloat32_t(&channels[3], *source++);

        // A8R8G8B8 bytes in memory: alpha, red, green, blue.
        uint8_t *pixel = dest;
        dest += 4;
        pixel[1] = static_cast<uint8_t>(rw::math::fpu::Clamp(channels[0] * 255.0f, 0.0f, 255.0f));
        pixel[2] = static_cast<uint8_t>(rw::math::fpu::Clamp(channels[1] * 255.0f, 0.0f, 255.0f));
        pixel[3] = static_cast<uint8_t>(rw::math::fpu::Clamp(channels[2] * 255.0f, 0.0f, 255.0f));
        pixel[0] = static_cast<uint8_t>(rw::math::fpu::Clamp(channels[3] * 255.0f, 0.0f, 255.0f));
    }

    return 0;
}

/**
  \brief Converts A16B16G16R16F texels (red, green, blue, alpha halves) to A32R32G32B32F (blue,
         green, red, alpha floats).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8347CED0
template <>
int PixelMover<Image::FORMAT_A16B16G16R16F, Image::FORMAT_A32R32G32B32F>(void *out, const void *in, unsigned int numPixels)
{
    float *dest = static_cast<float *>(out);
    const RwReal16 *source = static_cast<const RwReal16 *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        float channels[4]; // red, green, blue, alpha
        RwReal16::Tofloat32_t(&channels[0], *source++);
        RwReal16::Tofloat32_t(&channels[1], *source++);
        RwReal16::Tofloat32_t(&channels[2], *source++);
        RwReal16::Tofloat32_t(&channels[3], *source++);

        *dest++ = channels[2];
        *dest++ = channels[1];
        *dest++ = channels[0];
        *dest++ = channels[3];
    }

    return 0;
}

/// The formats A16B16G16R16F converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493578
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_A16B16G16R16F>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_A16B16G16R16F, Image::FORMAT_A8R8G8B8>),
    ImageFormatMoverPair(Image::FORMAT_A32R32G32B32F, PixelMover<Image::FORMAT_A16B16G16R16F, Image::FORMAT_A32R32G32B32F>),
};

/// The number of entries of MoverInfo<Image::FORMAT_A16B16G16R16F>::DestinationMovers.
// 0x84493498
template <>
unsigned int MoverInfo<Image::FORMAT_A16B16G16R16F>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_A16B16G16R16F>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
