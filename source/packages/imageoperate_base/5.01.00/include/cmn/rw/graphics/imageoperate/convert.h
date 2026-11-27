// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::Convert: converts an image to another pixel format and byte order.

#ifndef RW_GRAPHICS_IMAGEOPERATE_CONVERT_H
#define RW_GRAPHICS_IMAGEOPERATE_CONVERT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "image.h"

namespace rw {
namespace graphics {
namespace imageoperate {

class ISupportedFormats;

/// Converts an image to another pixel format and byte order: a chain of pixel movers over cache banks,
/// created by Initialize into a resource, run by Apply and freed by Release.
class Convert
{
    typedef Image::Endianness Endian;
public:
    static const Image::Endianness ENDIAN_HOST;
    static const Image::Endianness ENDIAN_HOST_GPU;
    static const Image::Endianness ENDIAN_TARGET;
    static const Image::Endianness ENDIAN_TARGET_GPU;
    static const Image::Endianness ENDIAN_LITTLE;
    static const Image::Endianness ENDIAN_BIG;
    static const Image::Endianness ENDIAN_FORCE;
    static const Image::Format IntermediateFormatINT;
    static const Image::Format IntermediateFormatREAL;
    static const Image::Format IntermediateFormatCOMPRESSED;
    static const Image::Format IntermediateFormatINDEXED;
    static const Image::Format IntermediatePaletteFormat;
    static const Image::Format DefaultImageFormat;
    static const Image::Format DefaultPaletteFormat;
private:
    Image mSourceImage;
    Image mDestImage;
    unsigned int mNumConverterChainElements;
    void *mConverterChainStart;
    unsigned int mCache0Size;
    unsigned int mCache1Size;
    void *mCacheStart;
    Convert *mSrcPalConverter;
    Convert *mDstPalConverter;

public:
    static bool EndianSwapRequired(const Image &image, Image::Endianness endianness);

    static int EndianSwapPixelBuffer(Image &image, Image::Endianness endianness);

    static bool PixelMoverExists(Image::Format srcFormat, Image::Format dstFormat);

    static int (*FindPixelMover(Image::Format srcFormat, Image::Format dstFormat))(void *, const void *, unsigned int);

    static bool ConverterChainExists(Image::Format srcFormat, Image::Format dstFormat);

    static int AutoChooseFormat(Image::Format *outFormat, Image::Format srcFormat, const ISupportedFormats &supportedFormats);

    static rw::ResourceDescriptor GetResourceDescriptor(Image &image, Image::Format dstFormat);

    static rw::ResourceDescriptor GetResourceDescriptor(Image &dst, const Image &src);

    static Convert *Initialize(rw::Resource &resource, Image &image, Image::Format dstFormat);

    static Convert *Initialize(rw::Resource &resource, Image &dst, const Image &src);

    int Apply();

    void Release();

private:
    Convert();

    ~Convert();
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_CONVERT_H
