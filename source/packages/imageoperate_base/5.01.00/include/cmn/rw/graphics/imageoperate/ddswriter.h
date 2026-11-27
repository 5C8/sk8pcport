// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers of the DDS image writer (ddswriter.cpp): writing the texel data of an image and setting up the DDS header.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DDSWRITER_H
#define RW_GRAPHICS_IMAGEOPERATE_DDSWRITER_H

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

struct DDS_HEADER;

// Helpers of ddswriter.cpp (anonymous namespace): WriteDDSFrameBuffer writes the texel data of every mipmap level (and volume
// slice) of the image to the file, row of blocks by row of blocks; SwapHeader fills the DDS_HEADER from the image descriptor
// (size 124, flags, height, width, pitch, depth, mipmap count, pixel format through DDSHeaderFromImageFormat) with every field
// stored little-endian, as the file format wants.
namespace {

void WriteDDSFrameBuffer(Image &image, rw::core::filesys::IFileStream *file);

void SwapHeader(DDS_HEADER &header, const Image::Descriptor &desc);

} // namespace
} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DDSWRITER_H
