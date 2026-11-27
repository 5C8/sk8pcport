// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flip, the image filter that mirrors an image in place, and its About (FlipAbout).

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/texelblock_inl.h"
#include "rw/graphics/imageoperate/flip.h"

/// XOR-swaps the bit field of width mask at bit aShift of the 16-bit word a with the one at bit
/// bShift of the word b (a and b may be the same word): b ^= a, a ^= b, b ^= a.
#define FLIP_SWAP_BITS(a, aShift, b, bShift, mask)                                      \
    (b) = (unsigned short)((b) ^ ((((a) >> (aShift)) & (mask)) << (bShift)));            \
    (a) = (unsigned short)((a) ^ ((((b) >> (bShift)) & (mask)) << (aShift)));            \
    (b) = (unsigned short)((b) ^ ((((a) >> (aShift)) & (mask)) << (bShift)))

namespace rw {
namespace graphics {
namespace imageoperate {
namespace {


/**
  \brief Mirrors every row of every surface left to right, swapping whole texels (or whole blocks of
         a block compressed format, whose insides LocalFlipHorizontalCompressed then mirrors).
  \param image  The image.
*/
// 0x83488248
static void LocalFlipHorizontal(Image &image)
{
    TexelBlock::GeneralIterator it(&image, Image::LOCK_READWRITE,
                                   TexelBlock::TRAVERSE_ROW | TexelBlock::TRAVERSE_VOLUMESLICE | TexelBlock::TRAVERSE_CUBEFACE |
                                    TexelBlock::TRAVERSE_MIPMAPLEVEL);
    TexelBlock::GeneralIterator end;

    const int texelSize = it.GetIteratorData().texelSize;

    // The iterator steps a row at a time.
    while (it != end)
    {
        const TexelBlock::IteratorData &data = it.GetIteratorData();
        unsigned char *left = data.pixel;
        unsigned char *right = data.pixel + (data.width - 1) * texelSize;

        for (int x = data.width / 2; x > 0; --x)
        {
            unsigned char *nextLeft = left + texelSize;
            unsigned char *nextRight = right - texelSize;

            for (int i = texelSize; i > 0; --i)
            {
                *left ^= *right;
                *right ^= *left;
                *left ^= *right;
                ++left;
                ++right;
            }

            left = nextLeft;
            right = nextRight;
        }

        ++it;
    }
}





















/**
  \brief Mirrors the texels inside each 4x4 block of a DXT image left to right (after
         LocalFlipHorizontal has mirrored the order of the blocks): the 2 bit colour indices of
         each row, the 4 bit DXT2/DXT3 alphas and the 3 bit DXT4/DXT5 alpha indices. Other formats
         are left alone.
  \param image  The image.
*/
// 0x8349DC68
static void LocalFlipHorizontalCompressed(Image &image)
{
    switch (image.GetFormat())
    {
    case Image::FORMAT_DXT1:
    case Image::FORMAT_DXT1_SWAPPED:
    {
        TexelBlock::Iterator<TexelBlock::DXT1Base, TexelBlock::IteratorBase> it(&image, Image::LOCK_READWRITE,
                                                                                TexelBlock::TRAVERSE_DEFAULT);
        TexelBlock::Iterator<TexelBlock::DXT1Base, TexelBlock::IteratorBase> end;

        while (it != end)
        {
            // Each byte of rowPair is a row of four 2 bit indices: swap the nibbles, then the
            // index pairs within them.
            for (int i = 0; i < 2; ++i)
            {
                unsigned short row = it->colorBlock.rowPair[i];
                row = (unsigned short)(((row << 4) & 0xF0F0) | ((row >> 4) & 0x0F0F));
                row = (unsigned short)(((row << 2) & 0xCCCC) | ((row >> 2) & 0x3333));
                it->colorBlock.rowPair[i] = row;
            }

            ++it;
        }
        break;
    }

    case Image::FORMAT_DXT2:
    case Image::FORMAT_DXT3:
    case Image::FORMAT_DXT2_SWAPPED:
    case Image::FORMAT_DXT3_SWAPPED:
    {
        TexelBlock::Iterator<TexelBlock::DXT3Base, TexelBlock::IteratorBase> it(&image, Image::LOCK_READWRITE,
                                                                                TexelBlock::TRAVERSE_DEFAULT);
        TexelBlock::Iterator<TexelBlock::DXT3Base, TexelBlock::IteratorBase> end;

        while (it != end)
        {
            // Each alpha row is four 4 bit alphas: swap the bytes, then the nibbles within them.
            for (int i = 0; i < 4; ++i)
            {
                unsigned short row = it->alphaBlock.row[i];
                row = (unsigned short)((row << 8) | (row >> 8));
                row = (unsigned short)(((row << 4) & 0xF0F0) | ((row >> 4) & 0x0F0F));
                it->alphaBlock.row[i] = row;
            }

            for (int i = 0; i < 2; ++i)
            {
                unsigned short row = it->colorBlock.rowPair[i];
                row = (unsigned short)(((row << 4) & 0xF0F0) | ((row >> 4) & 0x0F0F));
                row = (unsigned short)(((row << 2) & 0xCCCC) | ((row >> 2) & 0x3333));
                it->colorBlock.rowPair[i] = row;
            }

            ++it;
        }
        break;
    }

    case Image::FORMAT_DXT4:
    case Image::FORMAT_DXT5:
    case Image::FORMAT_DXT4_SWAPPED:
    case Image::FORMAT_DXT5_SWAPPED:
    {
        TexelBlock::Iterator<TexelBlock::DXT5Base, TexelBlock::IteratorBase> it(&image, Image::LOCK_READWRITE,
                                                                                TexelBlock::TRAVERSE_DEFAULT);
        TexelBlock::Iterator<TexelBlock::DXT5Base, TexelBlock::IteratorBase> end;

        while (it != end)
        {
            // The 16 alpha indices of 3 bits are bits 0..47 of the three words, low word first,
            // 12 bits a row; index 5 (bit 15 of word 0, bits 0-1 of word 1) and index 10 (bits
            // 14-15 of word 1, bit 0 of word 2) straddle two words. In each row the first index
            // swaps with the fourth and the second with the third.
            unsigned short *bits = it->alphaBlock.bitarray;
            unsigned short word0 = bits[0];
            unsigned short word1 = bits[1];
            unsigned short word2 = bits[2];

            // Row 0: indices 0..3 at bits 0, 3, 6, 9 of word 0.
            FLIP_SWAP_BITS(word0, 0, word0, 9, 7);
            FLIP_SWAP_BITS(word0, 3, word0, 6, 7);

            // Row 1: index 4 (word 0 bit 12) with index 7 (word 1 bit 5); index 5 with index 6
            // (word 1 bit 2), bit 0 and bits 1-2 apart.
            FLIP_SWAP_BITS(word0, 12, word1, 5, 7);
            FLIP_SWAP_BITS(word0, 15, word1, 2, 1);
            FLIP_SWAP_BITS(word1, 0, word1, 3, 3);
            bits[0] = word0;

            // Row 2: index 8 (word 1 bit 8) with index 11 (word 2 bit 1); index 9 (word 1 bit 11)
            // with index 10, bits 0-1 and bit 2 apart.
            FLIP_SWAP_BITS(word2, 1, word1, 8, 7);
            FLIP_SWAP_BITS(word1, 14, word1, 11, 3);
            FLIP_SWAP_BITS(word1, 13, word2, 0, 1);
            bits[1] = word1;

            // Row 3: indices 12..15 at bits 4, 7, 10, 13 of word 2.
            FLIP_SWAP_BITS(word2, 4, word2, 13, 7);
            FLIP_SWAP_BITS(word2, 7, word2, 10, 7);
            bits[2] = word2;

            for (int i = 0; i < 2; ++i)
            {
                unsigned short row = it->colorBlock.rowPair[i];
                row = (unsigned short)(((row << 4) & 0xF0F0) | ((row >> 4) & 0x0F0F));
                row = (unsigned short)(((row << 2) & 0xCCCC) | ((row >> 2) & 0x3333));
                it->colorBlock.rowPair[i] = row;
            }

            ++it;
        }
        break;
    }

    default:
        break;
    }
}




















































/**
  \brief Mirrors every surface top to bottom, swapping whole rows (of blocks, for a block
         compressed format, whose insides LocalFlipVerticalCompressed then mirrors).
  \param image  The image.
*/
// 0x834883A0
static void LocalFlipVertical(Image &image)
{
    TexelBlock::GeneralIterator it(&image, Image::LOCK_READWRITE,
                                   TexelBlock::TRAVERSE_VOLUMESLICE | TexelBlock::TRAVERSE_CUBEFACE |
                                   TexelBlock::TRAVERSE_MIPMAPLEVEL);
    TexelBlock::GeneralIterator end;

    // The iterator steps a surface at a time.
    while (it != end)
    {
        const TexelBlock::IteratorData &data = it.GetIteratorData();
        const int rowPitch = data.rowPitch;
        const int rowSize = data.texelSize * data.width;
        unsigned char *top = data.pixel;
        unsigned char *bottom = data.pixel + (data.height - 1) * data.rowPitch;

        for (int y = data.height / 2; y > 0; --y)
        {
            unsigned char *nextTop = top + rowPitch;
            unsigned char *nextBottom = bottom - rowPitch;

            for (int i = rowSize; i > 0; --i)
            {
                // XOR swap (t is the first XOR's result).
                unsigned char t = *top ^ *bottom;
                *top = t;
                t ^= *bottom;
                *bottom = t;
                *top ^= t;
                ++top;
                ++bottom;
            }

            top = nextTop;
            bottom = nextBottom;
        }

        ++it;
    }
}










/**
  \brief Mirrors the rows inside each 4x4 block of a DXT image top to bottom (after
         LocalFlipVertical has mirrored the order of the block rows): the colour index rows, the
         DXT2/DXT3 alpha rows and the 12 bit rows of DXT4/DXT5 alpha indices. Other formats are
         left alone.
  \param image  The image.
*/
// 0x8349E1A8
static void LocalFlipVerticalCompressed(Image &image)
{
    switch (image.GetFormat())
    {
    case Image::FORMAT_DXT1:
    case Image::FORMAT_DXT1_SWAPPED:
    {
        TexelBlock::Iterator<TexelBlock::DXT1Base, TexelBlock::IteratorBase> it(&image, Image::LOCK_READWRITE,
                                                                                TexelBlock::TRAVERSE_DEFAULT);
        TexelBlock::Iterator<TexelBlock::DXT1Base, TexelBlock::IteratorBase> end;

        while (it != end)
        {
            // The four index rows are the bytes of rowPair[0] and rowPair[1]: reverse them.
            unsigned short *rowPair = it->colorBlock.rowPair;
            unsigned short pair0 = rowPair[0];
            unsigned short pair1 = rowPair[1];
            FLIP_SWAP_BITS(pair0, 0, pair1, 8, 0xFF);
            FLIP_SWAP_BITS(pair1, 0, pair0, 8, 0xFF);
            rowPair[1] = pair1;
            rowPair[0] = pair0;

            ++it;
        }
        break;
    }

    case Image::FORMAT_DXT2:
    case Image::FORMAT_DXT3:
    case Image::FORMAT_DXT2_SWAPPED:
    case Image::FORMAT_DXT3_SWAPPED:
    {
        TexelBlock::Iterator<TexelBlock::DXT3Base, TexelBlock::IteratorBase> it(&image, Image::LOCK_READWRITE,
                                                                                TexelBlock::TRAVERSE_DEFAULT);
        TexelBlock::Iterator<TexelBlock::DXT3Base, TexelBlock::IteratorBase> end;

        while (it != end)
        {
            // The alpha rows in reverse order.
            unsigned short *rows = it->alphaBlock.row;
            unsigned short row0 = rows[0];
            unsigned short row3 = rows[3];
            row0 ^= row3;
            row3 ^= row0;
            row0 ^= row3;
            rows[3] = row3;
            rows[0] = row0;

            unsigned short row1 = rows[1];
            unsigned short row2 = rows[2];
            row1 ^= row2;
            row2 ^= row1;
            row1 ^= row2;
            rows[2] = row2;
            rows[1] = row1;

            unsigned short *rowPair = it->colorBlock.rowPair;
            unsigned short pair0 = rowPair[0];
            unsigned short pair1 = rowPair[1];
            FLIP_SWAP_BITS(pair0, 0, pair1, 8, 0xFF);
            FLIP_SWAP_BITS(pair1, 0, pair0, 8, 0xFF);
            rowPair[1] = pair1;
            rowPair[0] = pair0;

            ++it;
        }
        break;
    }

    case Image::FORMAT_DXT4:
    case Image::FORMAT_DXT5:
    case Image::FORMAT_DXT4_SWAPPED:
    case Image::FORMAT_DXT5_SWAPPED:
    {
        TexelBlock::Iterator<TexelBlock::DXT5Base, TexelBlock::IteratorBase> it(&image, Image::LOCK_READWRITE,
                                                                                TexelBlock::TRAVERSE_DEFAULT);
        TexelBlock::Iterator<TexelBlock::DXT5Base, TexelBlock::IteratorBase> end;

        while (it != end)
        {
            // The four 12 bit rows of alpha indices: row 0 is bits 0-11 of word 0, row 1 bits
            // 12-15 of word 0 and 0-7 of word 1, row 2 bits 8-15 of word 1 and 0-3 of word 2, row 3
            // bits 4-15 of word 2. Row 0 swaps with row 3 and row 1 with row 2, in 4 bit pieces.
            unsigned short *bits = it->alphaBlock.bitarray;
            unsigned short word0 = bits[0];
            unsigned short word1 = bits[1];
            unsigned short word2 = bits[2];

            FLIP_SWAP_BITS(word0, 0, word2, 4, 0xFFF);
            FLIP_SWAP_BITS(word0, 12, word1, 8, 0xF);
            bits[0] = word0;
            FLIP_SWAP_BITS(word1, 0, word1, 12, 0xF);
            FLIP_SWAP_BITS(word1, 4, word2, 0, 0xF);
            bits[1] = word1;
            bits[2] = word2;

            unsigned short *rowPair = it->colorBlock.rowPair;
            unsigned short pair0 = rowPair[0];
            unsigned short pair1 = rowPair[1];
            FLIP_SWAP_BITS(pair0, 0, pair1, 8, 0xFF);
            FLIP_SWAP_BITS(pair1, 0, pair0, 8, 0xFF);
            rowPair[1] = pair1;
            rowPair[0] = pair0;

            ++it;
        }
        break;
    }

    default:
        break;
    }
}

























































/// The About of the Flip filter (gFlipAbout): an official runtime filter that works in place
/// without a memory pool, for every format but the swapped DXT formats, MULTI2_ARGB8 and the YUV
/// formats.
class FlipAbout : public IFilterAbout
{
public:
    // 0x83462E58
    virtual bool RequiresMemoryPool() const
    {
        return false;
    }

    // 0x83462E60
    virtual bool RequiresOutputImage() const
    {
        return false;
    }

    // 0x83462E68
    virtual IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    // 0x83462E70
    virtual bool IsSupported(const Image::Format &format) const
    {
        switch (format)
        {
        case Image::FORMAT_DXT1_SWAPPED:
        case Image::FORMAT_DXT2_SWAPPED:
        case Image::FORMAT_DXT3_SWAPPED:
        case Image::FORMAT_DXT4_SWAPPED:
        case Image::FORMAT_DXT5_SWAPPED:
        case Image::FORMAT_MULTI2_ARGB8:
        case Image::FORMAT_R8G8_B8G8:
        case Image::FORMAT_UYVY:
        case Image::FORMAT_YUY2:
        case Image::FORMAT_YV12:
            return false;

        default:
            return true;
        }
    }

    // 0x83462F20
    virtual int GetNumImageTypes() const
    {
        return 0;
    }

    // 0x83462F28
    virtual Image::Format GetImageType(int) const
    {
        return Image::FORMAT_NA;
    }

    // 0x83462E38
    virtual ~FlipAbout()
    {
    }
};

/// The About that every Flip returns (0x841FBDF8: its dynamic initializer).
FlipAbout gFlipAbout;

} // namespace










/**
  \brief Constructs the filter with both flips off.
*/
// 0x8344EA38
Flip::Flip()
: mFlipHorizontal(false),
  mFlipVertical(false)
{
}






/**
  \brief Copies a filter's settings.
  \param other  The filter to copy.
*/
// 0x8344EA48
Flip::Flip(const Flip &other)
: mFlipHorizontal(other.mFlipHorizontal),
  mFlipVertical(other.mFlipVertical)
{
}



/**
  \brief Destroys the filter (nothing to release).
*/
// 0x8344EA60
Flip::~Flip()
{
}




/**
  \brief Assigns another filter's settings.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x8344EA68
Flip &Flip::operator=(const Flip &other)
{
    if (this != &other)
    {
        mFlipHorizontal = other.mFlipHorizontal;
        mFlipVertical = other.mFlipVertical;
    }

    return *this;
}


/**
  \brief Gets the filter's About.
  \return  gFlipAbout.
*/
// 0x8344EA88
const IFilterAbout &Flip::About() const
{
    return gFlipAbout;
}



/**
  \brief Flips the image in place, horizontally and/or vertically as set. The DXT1..DXT5 formats
         (not the swapped ones) get the extra pass that mirrors the insides of their blocks.
  \param image  The image to flip.
  \return       0, or -3000 for an invalid image.
*/
// 0x8349E608
int Flip::Apply(Image &image)
{
    // The result codes of the image filters (blur.cpp and clear.cpp have the same).
    enum { kResultNoSourceImage = -3000 };

    if (!image.IsValid())
    {
        // (The message passes this line of the original source, 666.)


        rwMESSAGE(("Attempt to flip an invalid image"));
        return kResultNoSourceImage;
    }

    bool isCompressed;
    switch (image.GetFormat())
    {
    case Image::FORMAT_DXT1:
    case Image::FORMAT_DXT2:
    case Image::FORMAT_DXT3:
    case Image::FORMAT_DXT4:
    case Image::FORMAT_DXT5:
        isCompressed = true;
        break;

    default:
        isCompressed = false;
        break;
    }

    if (mFlipHorizontal)
    {
        LocalFlipHorizontal(image);
        if (isCompressed)
        {
            LocalFlipHorizontalCompressed(image);
        }
    }

    if (mFlipVertical)
    {
        LocalFlipVertical(image);
        if (isCompressed)
        {
            LocalFlipVerticalCompressed(image);
        }
    }

    return 0;
}







/**
  \brief Gets whether the filter flips left to right.
*/
// 0x8344EA98
bool Flip::GetHorizontalFlip() const
{
    return mFlipHorizontal;
}


/**
  \brief Gets whether the filter flips top to bottom.
*/
// 0x8344EAA0
bool Flip::GetVerticalFlip() const
{
    return mFlipVertical;
}


/**
  \brief Sets whether the filter flips left to right.
*/
// 0x8344EAA8
void Flip::SetHorizontalFlip(bool flipEnable)
{
    mFlipHorizontal = flipEnable;
}



/**
  \brief Sets whether the filter flips top to bottom.
*/
// 0x8344EAB0
void Flip::SetVerticalFlip(bool flipEnable)
{
    mFlipVertical = flipEnable;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
