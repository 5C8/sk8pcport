// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::DefaultReaderFactory: the registry of the built-in image reader modules.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DEFAULTREADERFACTORY_H
#define RW_GRAPHICS_IMAGEOPERATE_DEFAULTREADERFACTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ireaderfactory.h"

namespace rw {
namespace graphics {
namespace imageoperate {

class IAbout;
struct ImageReaderVTable;

/// The built-in reader factory: the fixed set of image reader modules (10 module ids) with their
/// match functions, about functions and reader vtables.
class DefaultReaderFactory : public IReaderFactory
{
public:
    DefaultReaderFactory();

    virtual int GetNumModules() const;

    virtual unsigned int GetModuleIDAt(int index) const;

    virtual int (*GetModuleMatchFunction(unsigned int id))(rw::core::filesys::IFileStream *);

    virtual const IAbout *(*GetModuleAboutFunction(unsigned int id))();

    virtual ImageReaderVTable *GetReaderVTable(unsigned int id);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DEFAULTREADERFACTORY_H
