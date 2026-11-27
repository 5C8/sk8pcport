// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::DxtCompress: the image filter that compresses A8R8G8B8 images to DXTn or DXN.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DXTCOMPRESS_H
#define RW_GRAPHICS_IMAGEOPERATE_DXTCOMPRESS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that compresses an A8R8G8B8 image, every mipmap level and volume slice, into a
/// DXT1-5 or DXN image (plain or byte-swapped), 4x4 texels per block; FORMAT_DXT1 by default.
/// Its About is the anonymous-namespace class DxtCompressAbout in dxtcompress.cpp.
class DxtCompress
{
    Image::Format mDxtFormat;

public:
    DxtCompress(const DxtCompress &other);

    DxtCompress();

    ~DxtCompress();

    DxtCompress &operator=(const DxtCompress &other);

    int GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image) const;

    const IFilterAbout &About() const;

    int Apply(Image &out, const Image &in) const;

    Image::Format GetDxtFormat() const;

    void SetDxtFormat(Image::Format dxtFormat);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DXTCOMPRESS_H
