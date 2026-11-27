// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The DXT5_SWAPPED image mover: DXT5 with the bytes of every 16 bit word swapped, to A8R8G8B8,
/// and the table of DXT5_SWAPPED's movers.

#include "eabase/eabase.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/image.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/result.h"
#include "rw/math/fpu/scalar.h"

#include <string.h>
#include "source/filter/modules/dxtcompress/private_dxtcommon.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// An A8R8G8B8 texel: alpha, red, green and blue bytes in memory.
typedef ArgbTemplate<unsigned char, unsigned int, 255> Argb;

/**
  \brief Decompresses a DXT5_SWAPPED image to A8R8G8B8.
  \param out  The output image, with the input's dimensions, mipmap levels and type; it gets
              FORMAT_A8R8G8B8 and no palette.
  \param in   The input image (DXT4_SWAPPED or DXT5_SWAPPED).
  \return     0.
*/
// 0x83480030
int ImageMover_DXT5_SWAPPED_to_A8R8G8B8(const rw::Resource &, Image &out, const Image &in)








{
    // The four colours a block's 2 bit indices choose from.
    enum
    {
        MaxNumDXTColorChoices = 4
    };

    Argb colorChoices[MaxNumDXTColorChoices];
    unsigned char alphaChoices[8];
    DxtBlock::Dxt5 tempDxtBlock;
    Image::Locked inLock;
    Image::Locked outLock;
    int result;

    // Every mipmap level and volume slice is decoded block by block: each 16 byte block holds a 4x4
    // texel tile (smaller at the right and bottom edges of an image whose size is not a multiple of
    // 4). The colour block has two colours and 16 indices into the four colours derived from them:
    // each halfword of rowPair holds two rows, the first in its low byte, 2 bits per texel from the
    // left.
    // The alpha block has two alphas and 16 3 bit indices into the eight alphas derived from them,
    // packed from the low bit of its first bitarray halfword on.
    // Each block is copied and its words byte swapped before it is decoded.
    // The resource (the conversion's work memory) is not used.











    rwASSERT(out.GetWidth() == in.GetWidth());
    rwASSERT(out.GetHeight() == in.GetHeight());
    rwASSERT((in.GetFormat() == Image::FORMAT_DXT4_SWAPPED) || (in.GetFormat() == Image::FORMAT_DXT5_SWAPPED));
    rwASSERT(out.GetNumMipmapLevels() == in.GetNumMipmapLevels());
    rwASSERT(out.GetType() == in.GetType());
    rwASSERT(out.GetNumVolumeSlices() == in.GetNumVolumeSlices());
    out.GetImageDescriptor().SetFormat(Image::FORMAT_A8R8G8B8);
    out.GetImageDescriptor().SetPaletteFormat(Image::FORMAT_NA);
    out.SetPalette(NULL);

    for (unsigned int mipLevel = 0; mipLevel < in.GetNumMipmapLevels(); ++mipLevel)
    {
        result = in.Lock(Image::LOCK_READ, inLock, mipLevel, Image::CUBEFACES_FIRST);



        rwASSERT(RW_SUCCEEDED(result));
        result = out.Lock(Image::LOCK_WRITE, outLock, mipLevel, Image::CUBEFACES_FIRST);
        rwASSERT(RW_SUCCEEDED(result));
        const unsigned int width = rw::math::fpu::Max(in.GetWidth(0) >> mipLevel, 1u);
        const unsigned int height = rw::math::fpu::Max(in.GetHeight(0) >> mipLevel, 1u);
        const uint8_t *inSlice = static_cast<const uint8_t *>(inLock.pixels);
        uint8_t *outSlice = static_cast<uint8_t *>(outLock.pixels);

        for (unsigned int volumeSlice = 0; volumeSlice < inLock.volumeDepth; ++volumeSlice)
        {
            const uint8_t *inBlockRow = inSlice;
            Argb *outBlockRow = reinterpret_cast<Argb *>(outSlice);
            const unsigned int numBlocksX = (width + 3) / 4;
            const unsigned int numBlocksY = (height + 3) / 4;

            rwASSERT((outLock.pitch % sizeof(Argb)) == 0);
            for (unsigned int y = 0; y < numBlocksY; ++y)
            {
                const unsigned int blockY = y * 4;
                unsigned int blockHeight = height - blockY;
                if (blockHeight > 4)
                {
                    blockHeight = 4;
                }
                const DxtBlock::Dxt5 *s = reinterpret_cast<const DxtBlock::Dxt5 *>(inBlockRow);
                Argb *outBlock = outBlockRow;
                for (unsigned int x = 0; x < numBlocksX; ++x)
                {
                    const unsigned int blockX = x * 4;
                    unsigned int blockWidth = width - blockX;
                    if (blockWidth > 4)
                    {
                        blockWidth = 4;
                    }
                    RwMemcpy(&tempDxtBlock, s, sizeof(DxtBlock::Dxt5));
                    unsigned short *words = reinterpret_cast<unsigned short *>(&tempDxtBlock);
                    for (unsigned int i = 0; i < sizeof(DxtBlock::Dxt5) / sizeof(unsigned short); ++i)
                    {
                        words[i] = static_cast<unsigned short>((words[i] << 8) | (words[i] >> 8));
                    }
                    RwColorBlockDxtChoices(colorChoices, tempDxtBlock.colorBlock);
                    RwDxt5AlphaBlockDxtChoices(alphaChoices, tempDxtBlock.alphaBlock);
                    const unsigned short *alphaBits = tempDxtBlock.alphaBlock.bitarray;
                    unsigned int alphaBitPos = 0;
                    Argb *outRow = outBlock;
                    for (unsigned int row = 0; row < blockHeight; ++row)
                    {
                        unsigned short indices = tempDxtBlock.colorBlock.rowPair[row >> 1];
                        if (row & 1)
                        {
                            indices >>= 8;
                        }
                        for (unsigned int column = 0; column < blockWidth; ++column)
                        {
                            const unsigned int choiceIndex = (indices >> (column * 2)) & 3;


                            rwASSERT(choiceIndex < MaxNumDXTColorChoices);
                            // The 3 bit alpha index, one bit at a time (indices cross halfwords).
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
                            outRow[column] = colorChoices[choiceIndex];
                            outRow[column].SetA(alphaChoices[alphaIndex]);
                        }

                        outRow += outLock.pitch / sizeof(Argb);
                    }

                    ++s;
                    outBlock += 4;
                }

                inBlockRow += inLock.pitch;
                // outLock.pitch Argbs are four rows of texels: one row of blocks.
                outBlockRow += outLock.pitch;
            }

            inSlice += inLock.sliceOffset;
            outSlice += outLock.sliceOffset;
        }

        in.Unlock(inLock);
        out.Unlock(outLock);
    }

    return 0;
}

/// The formats DXT5_SWAPPED converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493F20
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_DXT5_SWAPPED>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, NULL, ImageMover_DXT5_SWAPPED_to_A8R8G8B8, false),
    ImageFormatMoverPair(Image::FORMAT_DXT5, NULL, ImageMover_DXT_to_DXT_SWAPPED<Image::FORMAT_DXT5>, true),
};

/// The number of entries of MoverInfo<Image::FORMAT_DXT5_SWAPPED>::DestinationMovers.
// 0x844934F4
template <>
unsigned int MoverInfo<Image::FORMAT_DXT5_SWAPPED>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_DXT5_SWAPPED>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
