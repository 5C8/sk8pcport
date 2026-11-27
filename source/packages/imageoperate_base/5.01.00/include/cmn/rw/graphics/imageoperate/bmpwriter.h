// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers of the BMP image writer (bmpwriter.cpp): the formats a BMP file can store and the header set up
/// from an image.

#ifndef RW_GRAPHICS_IMAGEOPERATE_BMPWRITER_H
#define RW_GRAPHICS_IMAGEOPERATE_BMPWRITER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "image.h"

namespace rw {
namespace graphics {
namespace imageoperate {

struct BMPHeaderStruct;

// Helpers of bmpwriter.cpp (anonymous namespace): whether a format can be written as BMP (P8, A1R5G5B5,
// A8R8G8B8, R5G6B5 and two more), and the header and compression for an image.
namespace {

bool CheckFormatForBMP(Image::Format format);

void SetupHeaderFromType(BMPHeaderStruct &bmpheader, Image &image, int &biCompression);

} // namespace

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_BMPWRITER_H
