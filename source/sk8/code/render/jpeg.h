// (c) Electronic Arts. All Rights Reserved.
/// \file
/// JPEG images: the decoded image and encoded buffer types and the JPEG read and write functions.

#ifndef RENDER_JPEG_H
#define RENDER_JPEG_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

namespace EA {
namespace Allocator {
class ICoreAllocator;
} // namespace Allocator
} // namespace EA

namespace JPEG {

/// One 32-bit colour, a byte per channel in alpha, red, green, blue order (entries of the source
/// colour table JPGwriteline converts paletted images with).
struct ARGB
{
    unsigned char a;
    unsigned char r;
    unsigned char g;
    unsigned char b;
};

/// An encoded JPEG file in memory: its bytes and their count (WriteJPEG output, CAC thumbnails).
struct tImageBuffer
{
    void *buffer;
    unsigned int size;

    tImageBuffer()
    : buffer(NULL),
          size(0)
    {
    }
};

/// A decoded image: size in pixels, bytes per row, bits per pixel (ReadJPEG gives 32-bit pixels)
/// and the pixel data.
struct tImageData
{
    int width;
    int height;
    int rowpitch;
    int bpp;
    void *data;

    tImageData()
    : width(0),
          height(0),
          rowpitch(0),
          bpp(0),
          data(NULL)
    {
    }
};

// Defined in jpgread.cpp and jpgwrite.cpp; declared here for their callers (the binary's
// symbols: C++ linkage in namespace JPEG, no default arguments known).
bool ReadJPEG(const char *pathname, tImageData &imageData, EA::Allocator::ICoreAllocator &allocator, bool bAllocate);
bool ReadJPEG(const char *srcImageData, unsigned int srcImageDataSize, tImageData &imageData, EA::Allocator::ICoreAllocator &allocator, bool bAllocate);
bool WriteJPEG(const char *pathname, const tImageData &imageData, EA::Allocator::ICoreAllocator &allocator, int quality);
bool WriteJPEG(const tImageData &imageData, EA::Allocator::ICoreAllocator &allocator, int quality, tImageBuffer &imageBuffer, bool bAllocate);

} // namespace JPEG

#endif // RENDER_JPEG_H
