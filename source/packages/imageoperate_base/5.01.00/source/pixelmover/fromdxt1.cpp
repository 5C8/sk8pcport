// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The DXT1 image mover: DXT1 (S3TC: 4x4 texel blocks of two R5G6B5 colours and 2 bit colour indices) to A8R8G8B8,
/// and the table of DXT1's movers.

#include "eabase/eabase.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/image.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/result.h"
#include "rw/math/fpu/scalar.h"
#include "source/filter/modules/dxtcompress/private_dxtcommon.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// An A8R8G8B8 texel: alpha, red, green and blue bytes in memory.
typedef ArgbTemplate<unsigned char, unsigned int, 255> Argb;

/**
  \brief Decompresses a DXT1 image to A8R8G8B8.
  \param out  The output image, with the input's dimensions, mipmap levels and type; it gets
              FORMAT_A8R8G8B8 and no palette.
  \param in   The input image (DXT1).
  \return     0.
*/
// 0x8347DD38
int ImageMover_DXT1_to_A8R8G8B8(const rw::Resource &, Image &out, const Image &in)






{
    // The four colours a block's 2 bit indices choose from.
    enum
    {
        MaxNumDXTColorChoices = 4
    };

    Argb colorChoices[MaxNumDXTColorChoices];
    Image::Locked inLock;
    Image::Locked outLock;
    int result;

    // Every mipmap level and volume slice is decoded block by block: each 8 byte block holds a 4x4
    // texel tile (smaller at the right and bottom edges of an image whose size is not a multiple of
    // 4). The colour block has two colours and 16 indices into the four colours derived from them:
    // each halfword of rowPair holds two rows, the first in its low byte, 2 bits per texel from the
    // left.
    // The resource (the conversion's work memory) is not used.






    rwASSERT(out.GetWidth() == in.GetWidth());
    rwASSERT(out.GetHeight() == in.GetHeight());
    rwASSERT(in.GetFormat() == Image::FORMAT_DXT1);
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
                const DxtBlock::Dxt1 *block = reinterpret_cast<const DxtBlock::Dxt1 *>(inBlockRow);
                Argb *outBlock = outBlockRow;

                for (unsigned int x = 0; x < numBlocksX; ++x)
                {
                    const unsigned int blockX = x * 4;
                    unsigned int blockWidth = width - blockX;
                    if (blockWidth > 4)
                    {
                        blockWidth = 4;
                    }
                    RwColorBlockDxtChoices(colorChoices, block->colorBlock);
                    Argb *outRow = outBlock;
                    for (unsigned int row = 0; row < blockHeight; ++row)
                    {
                        unsigned short indices = block->colorBlock.rowPair[row >> 1];
                        if (row & 1)
                        {
                            indices >>= 8;
                        }
                        for (unsigned int column = 0; column < blockWidth; ++column)
                        {
                            const unsigned int choiceIndex = (indices >> (column * 2)) & 3;

                            rwASSERT(choiceIndex < MaxNumDXTColorChoices);
                            outRow[column] = colorChoices[choiceIndex];
                        }

                        outRow += outLock.pitch / sizeof(Argb);
                    }

                    ++block;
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

/// The formats DXT1 converts to and their movers: DefaultConverterFactory::GetMoverFunction
/// searches this table.
// 0x84493DE8
template <>
ImageFormatMoverPair MoverInfo<Image::FORMAT_DXT1>::DestinationMovers[] =
{
    ImageFormatMoverPair(Image::FORMAT_A8R8G8B8, NULL, ImageMover_DXT1_to_A8R8G8B8, false),
    ImageFormatMoverPair(Image::FORMAT_DXT1_SWAPPED, NULL, ImageMover_DXT_to_DXT_SWAPPED<Image::FORMAT_DXT1_SWAPPED>, true),
};

/// The number of entries of MoverInfo<Image::FORMAT_DXT1>::DestinationMovers.
// 0x844934D8
template <>
unsigned int MoverInfo<Image::FORMAT_DXT1>::NumDestinationMovers =
    sizeof(MoverInfo<Image::FORMAT_DXT1>::DestinationMovers) / sizeof(ImageFormatMoverPair);

} // namespace imageoperate
} // namespace graphics
} // namespace rw
