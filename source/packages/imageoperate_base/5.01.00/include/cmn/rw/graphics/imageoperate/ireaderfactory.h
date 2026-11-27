// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::IReaderFactory: interface of a registry of image reader modules.

#ifndef RW_GRAPHICS_IMAGEOPERATE_IREADERFACTORY_H
#define RW_GRAPHICS_IMAGEOPERATE_IREADERFACTORY_H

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

class IAbout;
struct ImageReaderVTable;

/// Interface of a registry of image reader modules: the number of modules, their ids and, for each id,
/// the match function (does a file stream hold this format), the about function (IAbout) and the
/// reader vtable.
class IReaderFactory
{
public:
    virtual ~IReaderFactory();

    virtual int GetNumModules() const = 0;

    virtual unsigned int GetModuleIDAt(int index) const = 0;

    virtual int (*GetModuleMatchFunction(unsigned int id))(rw::core::filesys::IFileStream *) = 0;

    virtual const IAbout *(*GetModuleAboutFunction(unsigned int id))() = 0;

    virtual ImageReaderVTable *GetReaderVTable(unsigned int id) = 0;
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_IREADERFACTORY_H
