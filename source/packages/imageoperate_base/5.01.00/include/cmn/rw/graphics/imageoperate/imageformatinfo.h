// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::ImageFormatInfo: static queries about image formats.

#ifndef RW_GRAPHICS_IMAGEOPERATE_IMAGEFORMATINFO_H
#define RW_GRAPHICS_IMAGEOPERATE_IMAGEFORMATINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "image.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Queries about image formats (all static): pitch and buffer sizes, block layout, bit depth,
/// compressed, indexed and alpha support, data type, endian swap mode, and format names.
class ImageFormatInfo
{
public:
    /// Size of one block of a block-compressed format: pixels per block and its size in bits and bytes.
    struct BlockDesc
    {
        unsigned int numHorizontalPixels;
        unsigned int numVerticalPixels;
        unsigned int sizeInBits;
        unsigned int sizeInBytes;
    };

    static const Image::DataType DATATYPE_INT;
    static const Image::DataType DATATYPE_REAL;
    static const Image::DataType DATATYPE_COMPRESSED;
    static const Image::DataType DATATYPE_INDEXED;
    static const Image::EndianSwapMode ENDIANSWAP_NONE;
    static const Image::EndianSwapMode ENDIANSWAP_16;
    static const Image::EndianSwapMode ENDIANSWAP_32;

    static unsigned int GetPitch(Image::Format format, unsigned int width, unsigned int mipLevel);

    static unsigned int GetPixelBufferSize(Image::Format format, unsigned int width, unsigned int height, unsigned int mipLevel);

    static void GetBlockDescription(ImageFormatInfo::BlockDesc *outBlockDesc, Image::Format format);

    static Image::Format StringToFormat(const char *str);

    static const char *FormatToString(Image::Format format);

    static unsigned int GetDepth(Image::Format format);

    static bool IsCompressed(Image::Format format);

    static bool IsIndexed(Image::Format format);

    static unsigned int GetMaxNumPaletteEntries(Image::Format format);

    static bool SupportsAlpha(Image::Format format);

    static Image::DataType GetDataType(Image::Format format);

    static Image::EndianSwapMode GetEndianSwapMode(Image::Format format);

    static unsigned int GetNumAvailableImageFormats();

    static Image::Format GetAvailableImageFormatByIndex(unsigned int index);

private:
    ImageFormatInfo();

    ~ImageFormatInfo();
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_IMAGEFORMATINFO_H
