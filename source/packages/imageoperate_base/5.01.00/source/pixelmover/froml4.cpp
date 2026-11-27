// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The L4 pixel mover: 4 bit luminance, two pixels per byte (high nibble first), to A8R8G8B8.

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
  \brief Converts L4 texels to A8R8G8B8: opaque, the luminance widened to 8 bits and copied into
         red, green and blue. Each source byte holds two pixels, the first in its high nibble; an
         odd last pixel uses only the high nibble of the last byte.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346B800
template <>
int PixelMover<Image::FORMAT_L4, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    Argb *dest = static_cast<Argb *>(out);
    const uint8_t *source = static_cast<const uint8_t *>(in);

    for (unsigned int i = 0; i < numPixels; ++source)
    {
        const uint8_t grey0 = static_cast<uint8_t>(rwGrowBits<4, 8>(rwSelectBits<7, 4>(*source)));
        ++i;
        Argb &pixel0 = *dest++;
        pixel0.SetA(0xFF);
        pixel0.SetR(grey0);
        pixel0.SetG(grey0);
        pixel0.SetB(grey0);

        if (i < numPixels)
        {
            const uint8_t grey1 = static_cast<uint8_t>(rwGrowBits<4, 8>(rwSelectBits<3, 4>(*source)));
            Argb &pixel1 = *dest++;
            ++i;
            pixel1.SetA(0xFF);
            pixel1.SetR(grey1);
            pixel1.SetG(grey1);
            pixel1.SetB(grey1);
        }
    }
    return 0;
}

/// The formats L4 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84494028
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_L4>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_L4, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_L4>::DestinationMovers.
// 0x84493500
template <>
unsigned int MoverInfo<Image::FORMAT_L4>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_L4>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
