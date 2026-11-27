// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::IFilterAbout: interface through which an image filter reports what it needs
/// (memory pool, output image), its release status and the image formats it supports.

#ifndef RW_GRAPHICS_IMAGEOPERATE_IFILTERABOUT_H
#define RW_GRAPHICS_IMAGEOPERATE_IFILTERABOUT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "isupportedformats.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Describes an image filter: whether it needs a memory pool or an output image, its release
/// status, and the image formats it supports.
class IFilterAbout : public ISupportedFormats
{
public:
    /// How far a filter is supported: shipped in the runtime or the pipeline, still a prerelease,
    /// deprecated, not supported on the platform, broken, or unknown.
    enum Status
    {
        STATUS_OFFICIAL_RUNTIME = 0,
        STATUS_OFFICIAL_PIPELINE = 1,
        STATUS_PRERELEASE = 2,
        STATUS_DEPRECATED = 3,
        STATUS_NOTSUPPORTED = 4,
        STATUS_BROKEN = 5,
        STATUS_UNKNOWN = 6,
        STATUS_FORCEENUMSIZEINT = 2147483647,
    };

    virtual ~IFilterAbout();

    virtual bool RequiresMemoryPool() const = 0;

    virtual bool RequiresOutputImage() const = 0;

    virtual IFilterAbout::Status GetStatus() const = 0;

    virtual bool IsSupported(const Image::Format &) const = 0;

    virtual int GetNumImageTypes() const = 0;

    virtual Image::Format GetImageType(int) const = 0;
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_IFILTERABOUT_H
