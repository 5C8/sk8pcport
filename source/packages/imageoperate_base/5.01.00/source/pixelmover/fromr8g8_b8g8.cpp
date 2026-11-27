// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The R8G8_B8G8 pixel mover: two pixels per 32 bits (red, green 0, blue, green 1; red and blue
/// shared) to A8R8G8B8.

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
  \brief Converts R8G8_B8G8 texels to A8R8G8B8: each 4 byte block (red, green 0, blue, green 1)
         gives two opaque pixels with the shared red and blue and their own green; an odd last
         pixel uses only the first green.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8346BCA0
template <>
int PixelMover<Image::FORMAT_R8G8_B8G8, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    Argb *dest = static_cast<Argb *>(out);
    const uint8_t *source = static_cast<const uint8_t *>(in);

    for (unsigned int i = 0; i < numPixels; source += 4)
    {
        ++i;
        Argb &pixel0 = *dest++;
        pixel0.SetA(0xFF);
        pixel0.SetR(source[0]);
        pixel0.SetG(source[1]);
        pixel0.SetB(source[2]);

        if (i < numPixels)
        {
            Argb &pixel1 = *dest++;
            ++i;
            pixel1.SetA(0xFF);
            pixel1.SetR(source[0]);
            pixel1.SetG(source[3]);
            pixel1.SetB(source[2]);
        }
    }
    return 0;
}

/// The formats R8G8_B8G8 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84494670
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_R8G8_B8G8>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_R8G8_B8G8, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_R8G8_B8G8>::DestinationMovers.
// 0x84493530
template <>
unsigned int MoverInfo<Image::FORMAT_R8G8_B8G8>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_R8G8_B8G8>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
