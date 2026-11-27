// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The DXT2 conversion table: DXT2 blocks decode like DXT3 blocks (DXT2 only marks the colors as
/// premultiplied by alpha), so DXT2 converts to A8R8G8B8 with the DXT3 decoder of fromdxt3.cpp, and to
/// DXT2_SWAPPED by byte swapping.

#include "rw/graphics/imageoperate/image.h"
#include "source/filter/modules/dxtcompress/private_dxtcommon.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

// The binary's DXT2 table points at ImageMover_DXT3_to_A8R8G8B8 (fromdxt3.cpp, after this module in the
// unit). The PDB names no function of this module: an own DXT2 decoder, if the original had one,
// was the same code and folded into the DXT3 one by the linker.
int ImageMover_DXT3_to_A8R8G8B8(const rw::Resource &, Image &out, const Image &in);

/// The formats DXT2 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493E30
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_DXT2>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, NULL, ImageMover_DXT3_to_A8R8G8B8, false),
    ImageFormatMoverPair(Image::FORMAT_DXT2_SWAPPED, NULL, ImageMover_DXT_to_DXT_SWAPPED<Image::FORMAT_DXT2_SWAPPED>, true),
};

/// The number of entries of MoverInfo<Image::FORMAT_DXT2>::DestinationMovers.
// 0x844934E0
template <>
unsigned int MoverInfo<Image::FORMAT_DXT2>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_DXT2>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
