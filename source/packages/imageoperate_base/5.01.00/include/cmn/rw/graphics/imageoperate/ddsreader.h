// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers of the DDS image reader (ddsreader.cpp): header byte swapping and reading of the palette and
/// of the pixel data into an image.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DDSREADER_H
#define RW_GRAPHICS_IMAGEOPERATE_DDSREADER_H

#if defined _MSC_VER
    #pragma once
#endif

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
class Image;

void SwapHeader(DDS_HEADER &header);

int DDSReadPalette(rw::core::filesys::IFileStream *file, Image &image);

int DDSReadFrameBuffer(rw::core::filesys::IFileStream *file, Image &image, DDS_HEADER &header);

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DDSREADER_H
