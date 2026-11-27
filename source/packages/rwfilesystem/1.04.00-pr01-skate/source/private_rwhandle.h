// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::filesys::Handle, the internal record behind an open file handle.

#ifndef SOURCE_PRIVATE_RWHANDLE_H
#define SOURCE_PRIVATE_RWHANDLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/filesys/manager.h"

namespace rw {
namespace core {
namespace filesys {

class Device;
class DeviceDriver;

/// Handle: one open file. mDevFileHandle is the device driver's own handle; mDevice/mDriver are the
/// device and driver the file was opened on (paths on the null device are resolved through the
/// Manager's search paths). On virtual devices mpParentFile is the handle of the parent file the
/// file lies in. mLength is the file size, mOffset the current position. Handles are allocated
/// with the Manager's allocator.
class Handle : public detail::ListNodeS
{
public:
    Handle *mpParentFile;
    void *mDevFileHandle;
    Device *mDevice;
    DeviceDriver *mDriver;
    unsigned __int64 mLength;
    unsigned __int64 mOffset;

    Handle(const char *filename, unsigned int modeflags, Device *device);

    ~Handle();

    // 0x833D8A10 (Manager::Allocate inlined)
    static void *operator new(unsigned int size)
    {
        return Manager::Allocate(size);
    }

    // 0x833D8A48 (Manager::Free inlined)
    static void operator delete(void *ptr)
    {
        Manager::Free(ptr);
    }
};

} // namespace filesys
} // namespace core
} // namespace rw

#endif // SOURCE_PRIVATE_RWHANDLE_H
