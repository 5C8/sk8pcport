// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The L8 pixel mover: 8 bit luminance to A8R8G8B8.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// An A8R8G8B8 texel: alpha, red, green and blue bytes in memory.
typedef ArgbTemplate<unsigned char, unsigned int, 255> Argb;

/**
  \brief Converts L8 texels to A8R8G8B8: opaque, the luminance copied into red, green and blue.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B948
template <>
int PixelMover<Image::FORMAT_L8, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    Argb *dest = static_cast<Argb *>(out);
    const uint8_t *source = static_cast<const uint8_t *>(in);
    for (unsigned int i = 0; i < numPixels; ++i)
    {
        // The texel is read again for every channel: dest may alias it.
        Argb &pixel = *dest++;
        pixel.SetA(0xFF);
        pixel.SetR(*source);
        pixel.SetG(*source);
        pixel.SetB(*source);
        ++source;
    }
    return 0;
}

/// The formats L8 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84494058
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_L8>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_L8, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_L8>::DestinationMovers.
// 0x84493508
template <>
unsigned int MoverInfo<Image::FORMAT_L8>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_L8>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
