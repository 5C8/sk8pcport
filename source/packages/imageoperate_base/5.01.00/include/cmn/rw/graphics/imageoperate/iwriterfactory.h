// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::IWriterFactory: interface of a registry of image writer modules.

#ifndef RW_GRAPHICS_IMAGEOPERATE_IWRITERFACTORY_H
#define RW_GRAPHICS_IMAGEOPERATE_IWRITERFACTORY_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace graphics {
namespace imageoperate {

class IAbout;
struct ImageWriterVTable;

/// Interface of a registry of image writer modules: the number of modules, their ids and, for each id,
/// the about function (IAbout) and the writer vtable.
class IWriterFactory
{
public:
    virtual ~IWriterFactory();

    virtual int GetNumModules() const = 0;

    virtual unsigned int GetModuleIDAt(int index) const = 0;

    virtual const IAbout *(*GetModuleAboutFunction(unsigned int id))() = 0;

    virtual ImageWriterVTable *GetWriterVTable(unsigned int id) = 0;
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_IWRITERFACTORY_H
