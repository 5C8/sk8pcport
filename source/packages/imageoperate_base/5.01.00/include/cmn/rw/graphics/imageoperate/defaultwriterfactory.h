// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::DefaultWriterFactory: the registry of the built-in image writer modules.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DEFAULTWRITERFACTORY_H
#define RW_GRAPHICS_IMAGEOPERATE_DEFAULTWRITERFACTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iwriterfactory.h"

namespace rw {
namespace graphics {
namespace imageoperate {

class IAbout;
struct ImageWriterVTable;

/// The built-in writer factory: the fixed set of image writer modules (10 module ids) with their
/// about functions and writer vtables.
class DefaultWriterFactory : public IWriterFactory
{
public:
    DefaultWriterFactory();

    virtual int GetNumModules() const;

    virtual unsigned int GetModuleIDAt(int index) const;

    virtual const IAbout *(*GetModuleAboutFunction(unsigned int id))();

    virtual ImageWriterVTable *GetWriterVTable(unsigned int id);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DEFAULTWRITERFACTORY_H
