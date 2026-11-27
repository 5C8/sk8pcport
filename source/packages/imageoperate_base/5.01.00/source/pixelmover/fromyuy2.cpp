// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The YUY2 pixel mover: packed 4:2:2 YUV (per pixel pair the halfwords U Y0 and V Y1, UYVY with
/// the bytes of each halfword swapped) to A8R8G8B8.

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
  \brief Converts YUY2 texels to A8R8G8B8: each pixel pair shares its U and V (the high bytes)
         and has its own Y (the low bytes), converted with YUVToRGB; opaque. An odd last pixel
         uses only the first Y.
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x8348CDB0
template <>
int PixelMover<Image::FORMAT_YUY2, Image::FORMAT_A8R8G8B8>(void *out, const void *in, unsigned int numPixels)
{
    Argb *dest = static_cast<Argb *>(out);
    const uint16_t *source = static_cast<const uint16_t *>(in);

    for (unsigned int i = 0; i < numPixels; )
    {
        const unsigned int uy = *source++;
        const unsigned int vy = *source++;

        rw::graphics::RwYUV yuv0;
        yuv0.Y = static_cast<unsigned char>(uy);
        yuv0.U = static_cast<unsigned char>(uy >> 8);
        yuv0.V = static_cast<unsigned char>(vy >> 8);

        rw::graphics::RwYUV yuv1;
        yuv1.Y = static_cast<unsigned char>(vy);
        yuv1.U = static_cast<unsigned char>(uy >> 8);
        yuv1.V = static_cast<unsigned char>(vy >> 8);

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

/// The formats YUY2 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x844946D0
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_YUY2>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, PixelMover<Image::FORMAT_YUY2, Image::FORMAT_A8R8G8B8>),
};

/// The number of entries of MoverInfo<Image::FORMAT_YUY2>::DestinationMovers.
// 0x84493540
template <>
unsigned int MoverInfo<Image::FORMAT_YUY2>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_YUY2>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
