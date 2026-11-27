// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::filesys::NullFileDriver, the driver of the device used for paths without a device.

#ifndef SOURCE_PRIVATE_RWNULLDRIVER_H
#define SOURCE_PRIVATE_RWNULLDRIVER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/filesys/device.h"

namespace rw {
namespace core {
namespace filesys {

class Handle;

/// NullFileDriver: driver of the Manager's null device, used when a file path does not name a device
/// (not fully qualified; such paths are resolved through the search paths). Every operation fails:
/// Open returns NULL, Read reads nothing, Seek and GetSize return 0.
class NullFileDriver : public DeviceDriver
{
public:
    // 0x833D65C8
    NullFileDriver(const char *pName)
        : DeviceDriver(pName)
    {
    }

    // 0x833D6608
    virtual ~NullFileDriver()
    {
    }

    // 0x833D6618
    virtual void *Open(const char * /*name*/, unsigned int /*oflags*/, Handle ** /*pParentFileHandle*/)
    {
        return NULL;
    }

    // 0x833D6620
    virtual void Close(void * /*h*/)
    {
    }

    // 0x833D6628
    virtual unsigned int Read(void * /*h*/, void * /*buf*/, unsigned int /*bufsize*/, DeviceDriver * /*ddParent*/,
                              void * /*ddFileHandle*/)
    {
        return 0;
    }

    // 0x833D6630
    virtual unsigned __int64 Seek(void * /*h*/, unsigned __int64 /*offset*/, int /*whence*/, DeviceDriver * /*ddParent*/,
                                  void * /*ddFileHandle*/)
    {
        return 0;
    }

    // 0x833D6638
    virtual unsigned __int64 GetSize(void * /*h*/)
    {
        return 0;
    }
};

// The null device's driver (rwnulldriver.cpp).
extern NullFileDriver NullFileDriverInst;

} // namespace filesys
} // namespace core
} // namespace rw

#endif // SOURCE_PRIVATE_RWNULLDRIVER_H
