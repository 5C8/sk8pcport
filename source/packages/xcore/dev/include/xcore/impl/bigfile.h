// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::BigFile: a .big archive mounted into the RenderWare file system.

#ifndef XCORE_IMPL_BIGFILE_H
#define XCORE_IMPL_BIGFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace rw {
namespace core {

class BigHandler;

namespace filesys {

class Device;

} // namespace filesys
} // namespace core
} // namespace rw

namespace xcore {

/// A mounted .big archive: Mount adds the file to the shared rw::core::BigHandler, UnMount and the
/// destructor remove it. Create makes that handler and registers it with the file system
/// manager as a device and search location; Destroy undoes that.
class BigFile
{
    static rw::core::BigHandler *msHandler;
    static rw::core::filesys::Device *msDevice;
    static EA::Allocator::ICoreAllocator *msAllocator;
    void *mHandle;

public:
    BigFile(const char *filename, bool bUseBigHeader);

    // 0x82BE9330
    BigFile()
        : mHandle(NULL)
    {
    }

    ~BigFile();

    void Mount(const char *filename, bool bUseBigHeader);

    void UnMount();

    // 0x82BE9340
    bool IsMounted() const
    {
        return mHandle != 0;
    }

    static void Create(EA::Allocator::ICoreAllocator *coreallocator);

    static void Destroy();
};

} // namespace xcore

#endif // XCORE_IMPL_BIGFILE_H
