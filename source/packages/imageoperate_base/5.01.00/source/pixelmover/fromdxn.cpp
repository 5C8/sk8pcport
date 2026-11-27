// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The DXN image mover: DXN (4x4 texel blocks of two DXT5 style alpha blocks, one per channel) to
/// A8R8G8B8, and the table of DXN's movers.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/texelblock_inl.h"
#include "rw/graphics/imageoperate/image.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/texelblock.h"
#include "source/filter/modules/dxtcompress/private_dxtcommon.h"

#include <string.h>
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Decodes one DXN channel block (laid out as a DXT5 alpha block) into one byte of every
         texel of a 4x4 block of A8R8G8B8 texels.
  \param destBlock      The 16 texels, row by row (4 bytes each).
  \param channelOffset  The byte of each texel to write (0 alpha, 1 red, 2 green, 3 blue).
  \param alphaBlock     The channel block: two end values and 16 3 bit indices into the eight
                        values derived from them, packed from the low bit of bitarray[0] on.
*/
// 0x83457138
static void DecodeDxnAlphaBlock(unsigned char *destBlock, int channelOffset, const TexelBlock::DxtBlock::Dxt5AlphaBlock &alphaBlock)




{
    unsigned char alphaChoices[8];

    // TexelBlock::DxtBlock::Dxt5AlphaBlock has the layout of DxtBlock::Dxt5AlphaBlock.
    RwDxt5AlphaBlockDxtChoices(alphaChoices, reinterpret_cast<const DxtBlock::Dxt5AlphaBlock &>(alphaBlock));

    const unsigned short *alphaBits = alphaBlock.bitarray;
    unsigned int alphaBitPos = 0;
    unsigned char *dest = destBlock + channelOffset;

    for (unsigned int row = 0; row < 4; ++row)
    {
        for (unsigned int column = 0; column < 4; ++column)
        {
            // The 3 bit index, one bit at a time (indices cross halfwords).
            unsigned int alphaIndex = 0;
            alphaIndex |= ((*alphaBits >> alphaBitPos) & 1) << 0;
            if (++alphaBitPos >= 16)
            {
                ++alphaBits;
                alphaBitPos = 0;
            }
            alphaIndex |= ((*alphaBits >> alphaBitPos) & 1) << 1;
            if (++alphaBitPos >= 16)
            {
                ++alphaBits;
                alphaBitPos = 0;
            }
            alphaIndex |= ((*alphaBits >> alphaBitPos) & 1) << 2;
            if (++alphaBitPos >= 16)
            {
                ++alphaBits;
                alphaBitPos = 0;
            }
            dest[column * 4] = alphaChoices[alphaIndex];
        }

        dest += 16;
    }
}

/**
  \brief Decompresses a DXN image to A8R8G8B8: the first channel block of each DXN block gives red
         and blue, the second alpha and green.
  \param out  The output image, with the input's dimensions, mipmap levels and type; it gets
              FORMAT_A8R8G8B8 and no palette.
  \param in   The input image (DXN).
  \return     0.
*/
// 0x834A0CD0
int ImageMover_DXN_to_A8R8G8B8(const rw::Resource &, Image &out, const Image &in)












{
    // One decoded 4x4 tile of A8R8G8B8 texels, row by row.
    unsigned char texels[4 * 4 * 4];

    // The input is read block by block and the output written tile by tile, both in the
    // iterators' order (every mipmap level, cube face and volume slice). The resource (the
    // conversion's work memory) is not used.











    rwASSERT(out.GetWidth() == in.GetWidth());
    rwASSERT(out.GetHeight() == in.GetHeight());
    rwASSERT(in.GetFormat() == Image::FORMAT_DXN);
    rwASSERT(out.GetNumMipmapLevels() == in.GetNumMipmapLevels());
    rwASSERT(out.GetType() == in.GetType());
    rwASSERT(out.GetNumVolumeSlices() == in.GetNumVolumeSlices());
    out.GetImageDescriptor().SetFormat(Image::FORMAT_A8R8G8B8);
    out.GetImageDescriptor().SetPaletteFormat(Image::FORMAT_NA);
    out.SetPalette(NULL);
    memset(texels, 0xFF, sizeof(texels));

    TexelBlock::Iterator<TexelBlock::DXN, TexelBlock::IteratorBase> sit(const_cast<Image *>(&in), Image::LOCK_READ,
                                                                        TexelBlock::TRAVERSE_DEFAULT);
    TexelBlock::Iterator<TexelBlock::DXN, TexelBlock::IteratorBase> sEnd;
    TexelBlock::Iterator<TexelBlock::A8R8G8B8, TexelBlock::TiledIterator<4, 4> > dit(&out, Image::LOCK_WRITE,
                                                                                    TexelBlock::TRAVERSE_DEFAULT);
    TexelBlock::Iterator<TexelBlock::A8R8G8B8, TexelBlock::TiledIterator<4, 4> > dEnd;

    while (sit != sEnd)
    {












        rwASSERT(dit != dEnd);
        const TexelBlock::DXN &block = *sit;
        DecodeDxnAlphaBlock(texels, 1, block.channel1);
        DecodeDxnAlphaBlock(texels, 3, block.channel1);
        DecodeDxnAlphaBlock(texels, 0, block.channel2);
        DecodeDxnAlphaBlock(texels, 2, block.channel2);
        dit.Fill(texels);
        ++sit;
        ++dit;
    }







    rwASSERT(dit == dEnd);
    return 0;
}

/// The formats DXN converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493DD0
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_DXN>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, NULL, ImageMover_DXN_to_A8R8G8B8, false),
};

/// The number of entries of MoverInfo<Image::FORMAT_DXN>::DestinationMovers.
// 0x844934D4
template <>
unsigned int MoverInfo<Image::FORMAT_DXN>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_DXN>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
