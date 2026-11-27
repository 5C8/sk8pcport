// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::ImageFormatInfo: the format name table and the queries that decode
/// an Image::Format value (bit depth, flags, endian swap mode, data type, block layout, pitch and
/// buffer sizes).
///
/// An Image::Format value packs the format's properties: bits 0-7 are the bits per pixel, bits
/// 8-13 the Image::FormatFlags, bits 14-15 the Image::EndianSwapMode and bits 16-19 the
/// Image::DataType; the high byte tells formats with the same properties apart.

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"

#include <string.h>

namespace rw {
namespace graphics {
namespace imageoperate {

const Image::DataType ImageFormatInfo::DATATYPE_INT = Image::DATATYPE_INTEGER;
const Image::DataType ImageFormatInfo::DATATYPE_REAL = Image::DATATYPE_REAL;
const Image::DataType ImageFormatInfo::DATATYPE_COMPRESSED = Image::DATATYPE_COMPRESSED;
const Image::DataType ImageFormatInfo::DATATYPE_INDEXED = Image::DATATYPE_INDEXED;
const Image::EndianSwapMode ImageFormatInfo::ENDIANSWAP_NONE = Image::ENDIANSWAP_NONE;
const Image::EndianSwapMode ImageFormatInfo::ENDIANSWAP_16 = Image::ENDIANSWAP_16;
const Image::EndianSwapMode ImageFormatInfo::ENDIANSWAP_32 = Image::ENDIANSWAP_32;

/// Fields packed into an Image::Format value.
enum
{
    kFormatDepthMask = 0xFF,            ///< Bits per pixel.
    kFormatFlagsShift = 8,              ///< Image::FormatFlags.
    kFormatFlagsMask = 0x3F,
    kFormatEndianSwapShift = 14,        ///< Image::EndianSwapMode.
    kFormatEndianSwapMask = 0x3,
    kFormatDataTypeShift = 16,          ///< Image::DataType.
    kFormatDataTypeMask = 0xF
};

/// One entry of the format name table: a format and its name without the "Image::FORMAT_" prefix.
struct ImageFormatInfoInternalData
{
    Image::Format imageFormat;
    const char *name;
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

/// Prefix StringToFormat accepts in front of a format name ("Image::FORMAT_DXT1" as well as "DXT1").
static const char *OptionalStringNamePrefix = "Image::FORMAT_";
/// Every format with its name, the order of GetAvailableImageFormatByIndex.
static rw::graphics::imageoperate::ImageFormatInfoInternalData gFormatInformationEntries[93] = {
    { rw::graphics::imageoperate::Image::FORMAT_A16B16G16R16, "A16B16G16R16" },
    { rw::graphics::imageoperate::Image::FORMAT_A16B16G16R16F, "A16B16G16R16F" },
    { rw::graphics::imageoperate::Image::FORMAT_A16L16, "A16L16" },
    { rw::graphics::imageoperate::Image::FORMAT_A16R16G16B16, "A16R16G16B16" },
    { rw::graphics::imageoperate::Image::FORMAT_A1B5G5R5, "A1B5G5R5" },
    { rw::graphics::imageoperate::Image::FORMAT_A1R5G5B5, "A1R5G5B5" },
    { rw::graphics::imageoperate::Image::FORMAT_A2B10G10R10, "A2B10G10R10" },
    { rw::graphics::imageoperate::Image::FORMAT_A2R10G10B10, "A2R10G10B10" },
    { rw::graphics::imageoperate::Image::FORMAT_A2W10V10U10, "A2W10V10U10" },
    { rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F, "A32B32G32R32F" },
    { rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F, "A32R32G32B32F" },
    { rw::graphics::imageoperate::Image::FORMAT_A4L4, "A4L4" },
    { rw::graphics::imageoperate::Image::FORMAT_A4R4G4B4, "A4R4G4B4" },
    { rw::graphics::imageoperate::Image::FORMAT_A8, "A8" },
    { rw::graphics::imageoperate::Image::FORMAT_A8B8G8R8, "A8B8G8R8" },
    { rw::graphics::imageoperate::Image::FORMAT_A8L8, "A8L8" },
    { rw::graphics::imageoperate::Image::FORMAT_A8P8, "A8P8" },
    { rw::graphics::imageoperate::Image::FORMAT_A8R3G3B2, "A8R3G3B2" },
    { rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8, "A8R8G8B8" },
    { rw::graphics::imageoperate::Image::FORMAT_B8G8R8, "B8G8R8" },
    { rw::graphics::imageoperate::Image::FORMAT_B8G8R8A8, "B8G8R8A8" },
    { rw::graphics::imageoperate::Image::FORMAT_CTX1, "CTX1" },
    { rw::graphics::imageoperate::Image::FORMAT_CxV8U8, "CxV8U8" },
    { rw::graphics::imageoperate::Image::FORMAT_D15S1, "D15S1" },
    { rw::graphics::imageoperate::Image::FORMAT_D16, "D16" },
    { rw::graphics::imageoperate::Image::FORMAT_D24FS8, "D24FS8" },
    { rw::graphics::imageoperate::Image::FORMAT_D24S8, "D24S8" },
    { rw::graphics::imageoperate::Image::FORMAT_D24X4S4, "D24X4S4" },
    { rw::graphics::imageoperate::Image::FORMAT_D24X8, "D24X8" },
    { rw::graphics::imageoperate::Image::FORMAT_D32, "D32" },
    { rw::graphics::imageoperate::Image::FORMAT_DXN, "DXN" },
    { rw::graphics::imageoperate::Image::FORMAT_DXT1, "DXT1" },
    { rw::graphics::imageoperate::Image::FORMAT_DXT1_SWAPPED, "DXT1_SWAPPED" },
    { rw::graphics::imageoperate::Image::FORMAT_DXT2, "DXT2" },
    { rw::graphics::imageoperate::Image::FORMAT_DXT2_SWAPPED, "DXT2_SWAPPED" },
    { rw::graphics::imageoperate::Image::FORMAT_DXT3, "DXT3" },
    { rw::graphics::imageoperate::Image::FORMAT_DXT3_SWAPPED, "DXT3_SWAPPED" },
    { rw::graphics::imageoperate::Image::FORMAT_DXT3A, "DXT3A" },
    { rw::graphics::imageoperate::Image::FORMAT_DXT3A_1111, "DXT3A_1111" },
    { rw::graphics::imageoperate::Image::FORMAT_DXT4, "DXT4" },
    { rw::graphics::imageoperate::Image::FORMAT_DXT4_SWAPPED, "DXT4_SWAPPED" },
    { rw::graphics::imageoperate::Image::FORMAT_DXT5, "DXT5" },
    { rw::graphics::imageoperate::Image::FORMAT_DXT5_SWAPPED, "DXT5_SWAPPED" },
    { rw::graphics::imageoperate::Image::FORMAT_DXT5A, "DXT5A" },
    { rw::graphics::imageoperate::Image::FORMAT_F16, "F16" },
    { rw::graphics::imageoperate::Image::FORMAT_F24S8, "F24S8" },
    { rw::graphics::imageoperate::Image::FORMAT_G16R16, "G16R16" },
    { rw::graphics::imageoperate::Image::FORMAT_G16R16F, "G16R16F" },
    { rw::graphics::imageoperate::Image::FORMAT_G32R32F, "G32R32F" },
    { rw::graphics::imageoperate::Image::FORMAT_G8B8, "G8B8" },
    { rw::graphics::imageoperate::Image::FORMAT_G8R8, "G8R8" },
    { rw::graphics::imageoperate::Image::FORMAT_G8R8_G8B8, "G8R8_G8B8" },
    { rw::graphics::imageoperate::Image::FORMAT_INDEX16, "INDEX16" },
    { rw::graphics::imageoperate::Image::FORMAT_INDEX32, "INDEX32" },
    { rw::graphics::imageoperate::Image::FORMAT_L1, "L1" },
    { rw::graphics::imageoperate::Image::FORMAT_L16, "L16" },
    { rw::graphics::imageoperate::Image::FORMAT_L4, "L4" },
    { rw::graphics::imageoperate::Image::FORMAT_L6V5U5, "L6V5U5" },
    { rw::graphics::imageoperate::Image::FORMAT_L8, "L8" },
    { rw::graphics::imageoperate::Image::FORMAT_MULTI2_ARGB8, "MULTI2_ARGB8" },
    { rw::graphics::imageoperate::Image::FORMAT_P4, "P4" },
    { rw::graphics::imageoperate::Image::FORMAT_P4HH, "P4HH" },
    { rw::graphics::imageoperate::Image::FORMAT_P4HL, "P4HL" },
    { rw::graphics::imageoperate::Image::FORMAT_P8, "P8" },
    { rw::graphics::imageoperate::Image::FORMAT_P8H, "P8H" },
    { rw::graphics::imageoperate::Image::FORMAT_Q16W16V16U16, "Q16W16V16U16" },
    { rw::graphics::imageoperate::Image::FORMAT_Q4W4V4U4, "Q4W4V4U4" },
    { rw::graphics::imageoperate::Image::FORMAT_Q8W8V8U8, "Q8W8V8U8" },
    { rw::graphics::imageoperate::Image::FORMAT_R16F, "R16F" },
    { rw::graphics::imageoperate::Image::FORMAT_R32F, "R32F" },
    { rw::graphics::imageoperate::Image::FORMAT_R3G3B2, "R3G3B2" },
    { rw::graphics::imageoperate::Image::FORMAT_R4G4B4, "R4G4B4" },
    { rw::graphics::imageoperate::Image::FORMAT_R4G4B4A4, "R4G4B4A4" },
    { rw::graphics::imageoperate::Image::FORMAT_R5G5B5A1, "R5G5B5A1" },
    { rw::graphics::imageoperate::Image::FORMAT_R5G6B5, "R5G6B5" },
    { rw::graphics::imageoperate::Image::FORMAT_R6G5B5, "R6G5B5" },
    { rw::graphics::imageoperate::Image::FORMAT_R8B8, "R8B8" },
    { rw::graphics::imageoperate::Image::FORMAT_R8G8_B8G8, "R8G8_B8G8" },
    { rw::graphics::imageoperate::Image::FORMAT_R8G8B8, "R8G8B8" },
    { rw::graphics::imageoperate::Image::FORMAT_R8G8B8A8, "R8G8B8A8" },
    { rw::graphics::imageoperate::Image::FORMAT_UYVY, "UYVY" },
    { rw::graphics::imageoperate::Image::FORMAT_V16U16, "V16U16" },
    { rw::graphics::imageoperate::Image::FORMAT_V8U8, "V8U8" },
    { rw::graphics::imageoperate::Image::FORMAT_X1R5G5B5, "X1R5G5B5" },
    { rw::graphics::imageoperate::Image::FORMAT_X4R4G4B4, "X4R4G4B4" },
    { rw::graphics::imageoperate::Image::FORMAT_X8B8G8R8, "X8B8G8R8" },
    { rw::graphics::imageoperate::Image::FORMAT_X8L8V8U8, "X8L8V8U8" },
    { rw::graphics::imageoperate::Image::FORMAT_X8R8G8B8, "X8R8G8B8" },
    { rw::graphics::imageoperate::Image::FORMAT_YUY2, "YUY2" },
    { rw::graphics::imageoperate::Image::FORMAT_YV12, "YV12" },
    { rw::graphics::imageoperate::Image::FORMAT_Z16, "Z16" },
    { rw::graphics::imageoperate::Image::FORMAT_Z24, "Z24" },
    { rw::graphics::imageoperate::Image::FORMAT_Z32, "Z32" }
};

/// Number of entries in gFormatInformationEntries.
#define NUM_FORMAT_INFORMATION_ENTRIES (sizeof(gFormatInformationEntries) / sizeof(gFormatInformationEntries[0]))

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Tests format flags of a format.
  \param format  The format.
  \param flag    Image::FormatFlags bits to test.
  \return        true when every bit of flag is set in the format.
*/
// 0x83448118
static bool IsImageFormatFlagSet(Image::Format format, unsigned int flag)
{
    const unsigned int formatFlags = (static_cast<unsigned int>(format) >> kFormatFlagsShift) & kFormatFlagsMask;

    return (formatFlags & flag) == flag;
}

/**
  \brief Describes the pixel block a format stores together: the DXT/CTX1/DXN formats store 4x4
         blocks, the packed YUV and 4-bit formats pairs of pixels, all others single pixels.
  \param format     The format.
  \param blockDesc  Receives the block's size in pixels, bits and bytes.
*/
// 0x83448138
static void CalculateBlockDescription(Image::Format format, ImageFormatInfo::BlockDesc &blockDesc)
{
    switch (format)
    {
        case Image::FORMAT_DXT1:
        case Image::FORMAT_DXT1_SWAPPED:
        case Image::FORMAT_DXT3A:
        case Image::FORMAT_DXT3A_1111:
        case Image::FORMAT_DXT5A:
        case Image::FORMAT_CTX1:
            blockDesc.numHorizontalPixels = 4;
            blockDesc.numVerticalPixels = 4;
            blockDesc.sizeInBytes = 8;
            blockDesc.sizeInBits = 64;
            break;

        case Image::FORMAT_DXT2:
        case Image::FORMAT_DXT2_SWAPPED:
        case Image::FORMAT_DXT3:
        case Image::FORMAT_DXT3_SWAPPED:
        case Image::FORMAT_DXT4:
        case Image::FORMAT_DXT4_SWAPPED:
        case Image::FORMAT_DXT5:
        case Image::FORMAT_DXT5_SWAPPED:
        case Image::FORMAT_DXN:
            blockDesc.numHorizontalPixels = 4;
            blockDesc.numVerticalPixels = 4;
            blockDesc.sizeInBytes = 16;
            blockDesc.sizeInBits = 128;
            break;

        case Image::FORMAT_L4:
        case Image::FORMAT_P4:
            // Two 4-bit pixels per byte.
            blockDesc.numHorizontalPixels = 2;
            blockDesc.numVerticalPixels = 1;
            blockDesc.sizeInBytes = 1;
            blockDesc.sizeInBits = 8;
            break;

        case Image::FORMAT_G8R8_G8B8:
        case Image::FORMAT_R8G8_B8G8:
        case Image::FORMAT_UYVY:
        case Image::FORMAT_YUY2:
            // Two pixels share one 32-bit word.
            blockDesc.numHorizontalPixels = 2;
            blockDesc.numVerticalPixels = 1;
            blockDesc.sizeInBytes = 4;
            blockDesc.sizeInBits = 32;
            break;

        default:
            blockDesc.numHorizontalPixels = 1;
            blockDesc.numVerticalPixels = 1;
            blockDesc.sizeInBits = ImageFormatInfo::GetDepth(format);
            blockDesc.sizeInBytes = blockDesc.sizeInBits / 8;
            break;
    }
}

/**
  \brief Gives the size of a mipmap level in blocks (at least 1 in each direction).
  \param outNumHorizonalBlocks  Receives the number of blocks across, or NULL.
  \param outNumVerticalBlocks   Receives the number of blocks down, or NULL.
  \param blockDesc              The format's block description.
  \param width                  Width of the top level in pixels.
  \param height                 Height of the top level in pixels.
  \param mipLevel               The mipmap level.
*/
// 0x83448348
static void GetWidthHeightInBlocks(unsigned int *outNumHorizonalBlocks, unsigned int *outNumVerticalBlocks, const ImageFormatInfo::BlockDesc &blockDesc, unsigned int width, unsigned int height, unsigned int mipLevel)
{
    if (outNumHorizonalBlocks != NULL)
    {
        unsigned int numBlocks = width >> mipLevel;

        if (blockDesc.numHorizontalPixels > 1)
        {
            numBlocks = (numBlocks + blockDesc.numHorizontalPixels - 1) / blockDesc.numHorizontalPixels;
        }

        if (numBlocks == 0)
        {
            numBlocks = 1;
        }

        *outNumHorizonalBlocks = numBlocks;
    }

    if (outNumVerticalBlocks != NULL)
    {
        unsigned int numBlocks = height >> mipLevel;

        if (blockDesc.numVerticalPixels > 1)
        {
            numBlocks = (numBlocks + blockDesc.numVerticalPixels - 1) / blockDesc.numVerticalPixels;
        }

        if (numBlocks == 0)
        {
            numBlocks = 1;
        }

        *outNumVerticalBlocks = numBlocks;
    }
}

/**
  \brief Gives the size of one row of blocks in bytes.
  \param numHorizontalBlocks  Number of blocks in the row.
  \param blockDesc            The format's block description.
  \return                     The row size; formats of less than a byte per block round up.
*/
// 0x834483C0
static unsigned int CalculatePitch(unsigned int numHorizontalBlocks, const ImageFormatInfo::BlockDesc &blockDesc)
{
    if ((blockDesc.sizeInBits & 7) == 0)
    {
        return blockDesc.sizeInBytes * numHorizontalBlocks;
    }

    // Less than a byte per block (L4, P4, the 1-bit L1): round up to whole bytes.
    return (blockDesc.sizeInBits * numHorizontalBlocks + 4) >> 3;
}

/**
  \brief Looks a format up by name.
  \param str  The name, with or without the "Image::FORMAT_" prefix ("DXT1", "Image::FORMAT_DXT1").
  \return     The format, or Image::FORMAT_NA for an unknown name.
*/
// 0x834483F0
Image::Format ImageFormatInfo::StringToFormat(const char *str)
{
    if (strncmp(str, OptionalStringNamePrefix, 14) == 0)
    {
        str += 14;
    }

    const ImageFormatInfoInternalData *entry = gFormatInformationEntries;

    for (unsigned int i = 0; i < NUM_FORMAT_INFORMATION_ENTRIES; ++i, ++entry)
    {
        if (strcmp(str, entry->name) == 0)
        {
            return entry->imageFormat;
        }
    }

    return Image::FORMAT_NA;
}

/**
  \brief Gives the name of a format.
  \param format  The format.
  \return        Its name without the "Image::FORMAT_" prefix, or "NA" for an unknown format.
*/
// 0x83448498
const char *ImageFormatInfo::FormatToString(Image::Format format)
{
    const ImageFormatInfoInternalData *entry = gFormatInformationEntries;

    for (unsigned int i = 0; i < NUM_FORMAT_INFORMATION_ENTRIES; ++i, ++entry)
    {
        if (format == entry->imageFormat)
        {
            return entry->name;
        }
    }

    return "NA";
}

/**
  \brief Gives the number of formats in the name table.
*/
// 0x834484D8
unsigned int ImageFormatInfo::GetNumAvailableImageFormats()
{
    return NUM_FORMAT_INFORMATION_ENTRIES;
}

/**
  \brief Gives a format of the name table by index.
  \param index  Index into the table (0 to GetNumAvailableImageFormats() - 1).
  \return       The format, or Image::FORMAT_NA for an index out of range.
*/
// 0x834484E0
Image::Format ImageFormatInfo::GetAvailableImageFormatByIndex(unsigned int index)
{
    if (index >= NUM_FORMAT_INFORMATION_ENTRIES)
    {
        return Image::FORMAT_NA;
    }

    return gFormatInformationEntries[index].imageFormat;
}

/**
  \brief Gives the size in bytes of one row of blocks of a mipmap level.
  \param format    The format.
  \param width     Width of the top level in pixels.
  \param mipLevel  The mipmap level.
*/
// 0x83448508
unsigned int ImageFormatInfo::GetPitch(Image::Format format, unsigned int width, unsigned int mipLevel)
{
    BlockDesc blockDesc;
    unsigned int numHorizontalBlocks;

    CalculateBlockDescription(format, blockDesc);
    GetWidthHeightInBlocks(&numHorizontalBlocks, NULL, blockDesc, width, 0, mipLevel);

    return CalculatePitch(numHorizontalBlocks, blockDesc);
}

/**
  \brief Gives the size in bytes of the pixels of a mipmap level.
  \param format    The format.
  \param width     Width of the top level in pixels.
  \param height    Height of the top level in pixels.
  \param mipLevel  The mipmap level.
*/
// 0x83448590
unsigned int ImageFormatInfo::GetPixelBufferSize(Image::Format format, unsigned int width, unsigned int height, unsigned int mipLevel)
{
    BlockDesc blockDesc;
    unsigned int numHorizontalBlocks;
    unsigned int numVerticalBlocks;

    CalculateBlockDescription(format, blockDesc);
    GetWidthHeightInBlocks(&numHorizontalBlocks, &numVerticalBlocks, blockDesc, width, height, mipLevel);

    const unsigned int pitch = CalculatePitch(numHorizontalBlocks, blockDesc);

    if (format == Image::FORMAT_YV12)
    {
        // YV12 is planar: a full-size Y plane, then half-width, half-height V and U planes, each
        // plane padded to a multiple of the pitch.
        unsigned int size = numHorizontalBlocks * numVerticalBlocks;

        if (pitch > 1)
        {
            const unsigned int alignMask = pitch - 1;
            size = (size + alignMask) & ~alignMask;
        }

        const unsigned int chromaPlaneSize = (numHorizontalBlocks >> 1) * (numVerticalBlocks >> 1);

        size += chromaPlaneSize;

        if (pitch > 1)
        {
            const unsigned int alignMask = pitch - 1;
            size = (size + alignMask) & ~alignMask;
        }

        size += chromaPlaneSize;

        if (pitch > 1)
        {
            const unsigned int alignMask = pitch - 1;
            size = (size + alignMask) & ~alignMask;
        }

        return size;
    }

    return numVerticalBlocks * pitch;
}

#line 766
/**
  \brief Describes the pixel block a format stores together (see CalculateBlockDescription).
  \param outBlockDesc  Receives the description.
  \param format        The format.
*/
// 0x834486B0
void ImageFormatInfo::GetBlockDescription(ImageFormatInfo::BlockDesc *outBlockDesc, Image::Format format)
{
    rwASSERT(outBlockDesc != NULL);

    CalculateBlockDescription(format, *outBlockDesc);
    rwASSERT((outBlockDesc->numHorizontalPixels * outBlockDesc->numVerticalPixels) > 0);
}

/**
  \brief Gives the bits per pixel of a format.
*/
// 0x83448768
unsigned int ImageFormatInfo::GetDepth(Image::Format format)
{
    return static_cast<unsigned int>(format) & kFormatDepthMask;
}

/**
  \brief Tells whether a format is block compressed (Image::DATATYPE_COMPRESSED).
*/
// 0x83448770
bool ImageFormatInfo::IsCompressed(Image::Format format)
{
    return (static_cast<unsigned int>(format) & (kFormatDataTypeMask << kFormatDataTypeShift)) == (Image::DATATYPE_COMPRESSED << kFormatDataTypeShift);
}

/**
  \brief Tells whether a format is palette indexed (Image::DATATYPE_INDEXED).
*/
// 0x83448788
bool ImageFormatInfo::IsIndexed(Image::Format format)
{
    return (static_cast<unsigned int>(format) & (kFormatDataTypeMask << kFormatDataTypeShift)) == (Image::DATATYPE_INDEXED << kFormatDataTypeShift);
}

/**
  \brief Gives the largest palette an indexed format can address.
  \param format  The format.
  \return        The number of palette entries, 0 for a format that is not indexed.
*/
// 0x834487A0
unsigned int ImageFormatInfo::GetMaxNumPaletteEntries(Image::Format format)
{
    switch (format)
    {
        case Image::FORMAT_P4HH:
        case Image::FORMAT_P4HL:
            // 4-bit indices in the high bits of a wider texel.
            return 16;

        case Image::FORMAT_A8P8:
        case Image::FORMAT_P8H:
            return 256;

        case Image::FORMAT_INDEX32:
            return 0x7FFFFFFF;

        default:
            if (IsIndexed(format))
            {
                return 1u << GetDepth(format);
            }

            return 0;
    }
}

/**
  \brief Tells whether a format has an alpha channel (Image::FORMATFLAGS_HASALPHA).
*/
// 0x83448838
bool ImageFormatInfo::SupportsAlpha(Image::Format format)
{
    return IsImageFormatFlagSet(format, Image::FORMATFLAGS_HASALPHA);
}

/**
  \brief Gives the data type of a format.
*/
// 0x83448840
Image::DataType ImageFormatInfo::GetDataType(Image::Format format)
{
    return static_cast<Image::DataType>((static_cast<unsigned int>(format) >> kFormatDataTypeShift) & kFormatDataTypeMask);
}

/**
  \brief Gives the byte swap a format's texels need.
*/
// 0x83448848
Image::EndianSwapMode ImageFormatInfo::GetEndianSwapMode(Image::Format format)
{
    return static_cast<Image::EndianSwapMode>((static_cast<unsigned int>(format) >> kFormatEndianSwapShift) & kFormatEndianSwapMask);
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
