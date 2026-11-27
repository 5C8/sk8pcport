// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::HttpFileDevice: a file system device that reads files over HTTP (the online
/// content downloads), and the switch that aborts every HTTP operation.

#ifndef NET_NETHTTPFILE_H
#define NET_NETHTTPFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmemory.h"
#include "rw/core/filesys/device.h"

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace Sk8 {
namespace Net {

/// A read-only rw::core::filesys device whose files are HTTP URLs; reads go through a buffer of
/// mBufferSize bytes from mAllocator.
class HttpFileDevice : public rw::core::filesys::DeviceDriver
{
    EA::Allocator::ICoreAllocator &mAllocator;
    unsigned int mBufferSize;

public:
    HttpFileDevice(EA::Allocator::ICoreAllocator &allocator, unsigned int bufferSize);

    virtual bool Init();

    virtual void *Open(const char *name, unsigned int oflags, rw::core::filesys::Handle **pParentFileHandle);

    virtual void Close(void *h);

    virtual unsigned int Read(void *h, void *buf, unsigned int bufsize, rw::core::filesys::DeviceDriver *ddParent, void *ddFileHandle);

    virtual unsigned __int64 Seek(void *h, unsigned __int64 offset, int whence, rw::core::filesys::DeviceDriver *ddParent, void *ddFileHandle);

    virtual unsigned __int64 GetSize(void *h);

    static void *operator new(unsigned int size, const char *debugName)
    {
        return OnlineAlloc(size, debugName);
    }

    static void operator delete(void *ptr)
    {
        OnlineFree(ptr);
    }

    static void operator delete(void *, const char *);
};

void SetNetworkFileAbort(bool abort);

extern volatile bool gAbortAllHttpOperations;

} // namespace Net
} // namespace Sk8

#endif // NET_NETHTTPFILE_H
