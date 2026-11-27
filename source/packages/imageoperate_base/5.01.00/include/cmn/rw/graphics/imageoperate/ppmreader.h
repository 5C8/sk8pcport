// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers of the PPM image reader (ppmreader.cpp, anonymous namespace): reading a value in ASCII
/// or binary form, and skipping the whitespace and comments of the header.

#ifndef RW_GRAPHICS_IMAGEOPERATE_PPMREADER_H
#define RW_GRAPHICS_IMAGEOPERATE_PPMREADER_H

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
namespace {

int __PPMreadval(int asciimode, rw::core::filesys::IFileStream *file);

bool IsJunk(char &c);

bool IsNotCommentEnd(char &c);

char ScanToHeader(rw::core::filesys::IFileStream *file);

} // namespace
} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_PPMREADER_H
