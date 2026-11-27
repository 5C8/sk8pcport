// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers of the BMP image reader (bmpreader.cpp, anonymous namespace): header byte swapping, palette
/// and scan line reading, and the choice of the image and palette formats.

#ifndef RW_GRAPHICS_IMAGEOPERATE_BMPREADER_H
#define RW_GRAPHICS_IMAGEOPERATE_BMPREADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "image.h"

namespace rw {
namespace core {
namespace filesys {

class IFileStream;

} // namespace filesys
} // namespace core
} // namespace rw

namespace rw {
namespace graphics {
namespace imageoperate {

struct BMPHeader;
struct BMPHeaderStruct;
struct BMPInfo;

namespace {

void SwapHeader(BMPHeaderStruct &h, BMPHeader &header, int type);

void BMPReadPalette(BMPInfo *info, rw::core::filesys::IFileStream *file, unsigned char *palette);

bool BMPreadline(rw::core::filesys::IFileStream *file, unsigned char *d, unsigned char *linebuf, int bpp, BMPInfo *info);

void IdentifyFormat(Image::Format &format, Image::Format &palformat, int bpp, int colours, unsigned int greenmask);

} // namespace
} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_BMPREADER_H
