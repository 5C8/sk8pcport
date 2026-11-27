// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The DXT4 conversion table: DXT4 blocks decode like DXT5 blocks (DXT4 only marks the colors as
/// premultiplied by alpha), so DXT4 converts to A8R8G8B8 with the DXT5 decoder of fromdxt5.cpp, and to
/// DXT4_SWAPPED by byte swapping.

#include "rw/graphics/imageoperate/image.h"
#include "source/filter/modules/dxtcompress/private_dxtcommon.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

// The binary's DXT4 table points at ImageMover_DXT5_to_A8R8G8B8 (fromdxt5.cpp, after this module in the
// unit). The PDB names no function of this module: an own DXT4 decoder, if the original had one,
// was the same code and folded into the DXT5 one by the linker.
int ImageMover_DXT5_to_A8R8G8B8(const rw::Resource &, Image &out, const Image &in);

/// The formats DXT4 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493EC0
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_DXT4>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, NULL, ImageMover_DXT5_to_A8R8G8B8, false),
    ImageFormatMoverPair(Image::FORMAT_DXT4_SWAPPED, NULL, ImageMover_DXT_to_DXT_SWAPPED<Image::FORMAT_DXT4_SWAPPED>, true),
};

/// The number of entries of MoverInfo<Image::FORMAT_DXT4>::DestinationMovers.
// 0x844934EC
template <>
unsigned int MoverInfo<Image::FORMAT_DXT4>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_DXT4>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
