// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::IConverterFactory: interface of a registry of pixel movers (format converters).

#ifndef RW_GRAPHICS_IMAGEOPERATE_ICONVERTERFACTORY_H
#define RW_GRAPHICS_IMAGEOPERATE_ICONVERTERFACTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "image.h"

namespace rw {
namespace graphics {
namespace imageoperate {

struct MoverContainer;

/// Interface of a registry of pixel movers (image format converters): maps a source and a destination
/// image format to the mover that converts between them. The default factory has a fixed table and
/// refuses AddMoverPair.
class IConverterFactory
{
public:
    virtual ~IConverterFactory();

    virtual unsigned int GetNumDestinationFormats(Image::Format format) const = 0;

    virtual const MoverContainer *GetMoverFunction(Image::Format srcformat, Image::Format dstformat) = 0;

    virtual void AddMoverPair(Image::Format srcformat, Image::Format dstformat, const MoverContainer *mover) = 0;
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_ICONVERTERFACTORY_H
