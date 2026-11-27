// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::ISupportedFormats: interface that lists the image formats a module supports.

#ifndef RW_GRAPHICS_IMAGEOPERATE_ISUPPORTEDFORMATS_H
#define RW_GRAPHICS_IMAGEOPERATE_ISUPPORTEDFORMATS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "image.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Base of IAbout and IFilterAbout, the module information interfaces (4 bytes, vtable only): the image formats a
/// module can handle; IsSupported tests one Image::Format, GetNumImageTypes and GetImageType enumerate them.
class ISupportedFormats
{
public:
    virtual ~ISupportedFormats();

    virtual bool IsSupported(const Image::Format &) const = 0;

    virtual int GetNumImageTypes() const = 0;

    virtual Image::Format GetImageType(int) const = 0;
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_ISUPPORTEDFORMATS_H
