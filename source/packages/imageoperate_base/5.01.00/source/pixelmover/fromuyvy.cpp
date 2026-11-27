// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The UYVY pixel mover: packed 4:2:2 YUV (per pixel pair the halfwords Y0 U and Y1 V) to
/// A8R8G8B8.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/argb.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// An A8R8G8B8 texel: alpha, red, green and blue bytes in memory.
typedef ArgbTemplate<unsigned char, unsigned int, 255> Argb;

/**
  \brief Converts UYVY texels to A8R8G8B8: each pixel pair shares its U and V (the high bytes)
         and has its own Y (the low bytes), converted with YUVToRGB; opaque. An odd last pixel
         uses only the first Y.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8348CCD0
template <>
int PixelMover<Image::FORMAT_UYVY, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    Argb *dest = static_cast<Argb *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; )
    {
        const unsigned int yu = *source++;
        const unsigned int yv = *source++;

        rw::graphics::RwYUV yuv0;
        yuv0.Y = static_cast<unsigned char>(yu >> 8);
        yuv0.U = static_cast<unsigned char>(yu);
        yuv0.V = static_cast<unsigned char>(yv);

        rw::graphics::RwYUV yuv1;
        yuv1.Y = static_cast<unsigned char>(yv >> 8);
        yuv1.U = static_cast<unsigned char>(yu);
        yuv1.V = static_cast<unsigned char>(yv);

        Argb &pixel1 = *dest++;
        pixel1.SetA(0xFF);
        pixel1.FromYUV(yuv0);
        ++i;

        if (i < numPixels)
        {
            Argb &pixel2 = *dest++;
            pixel2.SetA(0xFF);
            pixel2.FromYUV(yuv1);
            ++i;
        }
    }

    return 0;
}

/// The formats UYVY converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84494688
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_UYVY>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_UYVY, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_UYVY>::DestinationMovers.
// 0x84493534
template <>
unsigned int MoverInfo<Image::FORMAT_UYVY>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_UYVY>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
