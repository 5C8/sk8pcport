// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The A32B32G32R32F pixel mover: 32 bit float channels reordered to A32R32G32B32F.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/image.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts A32B32G32R32F texels (red, green, blue, alpha floats) to A32R32G32B32F (blue,
         green, red, alpha floats).
  \param out        The destination pixels.
  \param in         The source pixels.
  \param numPixels  The number of pixels.
  \return           0.
*/
// 0x834682C8
template <>
int PixelMover<Image::FORMAT_A32B32G32R32F, Image::FORMAT_A32R32G32B32F>(void *out, const void *in, unsigned int numPixels)
{
    float *dest = static_cast<float *>(out);
    const float *source = static_cast<const float *>(in);

    for (unsigned int i = 0; i < numPixels; ++i)
    {
        dest[2] = *source++;
        dest[1] = *source++;
        dest[0] = *source++;
        dest[3] = *source++;
        dest += 4;
    }

    return 0;
}

/// The formats A32B32G32R32F converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493698
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_A32B32G32R32F>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A32R32G32B32F, PixelMover<Image::FORMAT_A32B32G32R32F, Image::FORMAT_A32R32G32B32F>),
};

/// The number of entries of MoverInfo<Image::FORMAT_A32B32G32R32F>::DestinationMovers.
// 0x844934AC
template <>
unsigned int MoverInfo<Image::FORMAT_A32B32G32R32F>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_A32B32G32R32F>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
