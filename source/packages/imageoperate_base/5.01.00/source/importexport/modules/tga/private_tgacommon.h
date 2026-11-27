// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Private TGA common header of imageoperate_base: the Targa file constants the reader and writer share.
///
/// The PDB names it in the file list of BB_runtime.imageoperatebase.obj; it has no code (the constants are
/// unnamed enumerators, so nothing of it is in the binary).

#ifndef IMAGEOPERATE_BASE_TGA_PRIVATE_TGACOMMON_H
#define IMAGEOPERATE_BASE_TGA_PRIVATE_TGACOMMON_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace graphics {
namespace imageoperate {

/// A Targa (TGA) file header as raw bytes, and decoded (TGAModule, with the packing and alpha
/// bit count the reader works out).
struct TGAHeaderStruct
{
    char mIdentSize;
    char mColorMapType;
    char mImageType;
    char mColorMapStart[2];
    char mColorMapLength[2];
    char mColorMapBits;
    char mXStart[2];
    char mYStart[2];
    char mWidth[2];
    char mHeight[2];
    char mBits;
    char mDescriptor;
};

struct TGAModule
{
    unsigned char mIdentSize;
    char mColorMapType;
    char mImageType;
    unsigned short mColorMapStart;
    unsigned short mColorMapLength;
    char mColorMapBits;
    short mXStart;
    short mYStart;
    unsigned short mWidth;
    unsigned short mHeight;
    char mBits;
    char mDescriptor;
    int mPacked;
    int mAlphaBits;
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

namespace rw {
namespace graphics {
namespace imageoperate {
namespace {

/// TGAHeaderStruct::mImageType: the low 3 bits give the kind of image, bit 3 run-length encoding.
enum
{
    TGA_TYPE_NONE = 0,
    TGA_TYPE_COLOURMAPPED = 1,
    TGA_TYPE_TRUECOLOUR = 2,
    TGA_TYPE_GREY = 3,
    TGA_TYPE_RLE = 8
};

/// TGAHeaderStruct::mDescriptor: the attribute (alpha) bits per pixel and the origin corner.
enum
{
    TGA_DESC_ALPHABITS = 0x0F,
    TGA_DESC_RIGHT = 0x10,      ///< Pixels run right to left.
    TGA_DESC_TOP = 0x20         ///< Lines run top to bottom.
};

} // namespace
} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // IMAGEOPERATE_BASE_TGA_PRIVATE_TGACOMMON_H
