// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::DefaultConverterFactory: the built-in registry of pixel movers.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DEFAULTCONVERTERFACTORY_H
#define RW_GRAPHICS_IMAGEOPERATE_DEFAULTCONVERTERFACTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iconverterfactory.h"

namespace rw {
namespace graphics {
namespace imageoperate {

struct MoverContainer;

/// The built-in converter factory: a fixed table of pixel movers per source and destination image
/// format. Movers cannot be added to it (AddMoverPair asserts).
class DefaultConverterFactory : public IConverterFactory
{
public:
    DefaultConverterFactory();

    virtual unsigned int GetNumDestinationFormats(Image::Format format) const;

    virtual const MoverContainer *GetMoverFunction(Image::Format srcformat, Image::Format dstformat);

    virtual void AddMoverPair(Image::Format srcformat, Image::Format dstformat, const MoverContainer *mover);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DEFAULTCONVERTERFACTORY_H
