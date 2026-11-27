// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::filesys::XenonFileDeviceDriver, the device driver for the Xbox 360 file system.

#ifndef SOURCE_XENON_PRIVATE_RWXENONDRIVER_H
#define SOURCE_XENON_PRIVATE_RWXENONDRIVER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/filesys/device.h"

namespace rw {
namespace core {
namespace filesys {

class Handle;

/// XenonFileDeviceDriver: DeviceDriver for files on the Xbox 360 file system, implemented with the
/// Win32 file API (CreateFile, ReadFile, ...); ReplaceSlash converts a path to backslashes.
class XenonFileDeviceDriver : public DeviceDriver
{
public:
    // 0x833D7A40
    XenonFileDeviceDriver(const char *pName)
        : DeviceDriver(pName)
    {
    }

    // 0x833D7A80
    virtual ~XenonFileDeviceDriver()
    {
    }

private:
    virtual void *Open(const char *name, unsigned int oflags, Handle **pParentFileHandle);

    virtual void Close(void *fh);

    virtual unsigned int Read(void *fh, void *buf, unsigned int bufsize, DeviceDriver *ddParent, void *ddFileHandle);

    virtual unsigned int Write(void *fh, const void *buf, unsigned int bufsize, DeviceDriver *ddParent, void *ddFileHandle);

    virtual unsigned __int64 Seek(void *fh, unsigned __int64 offset, int whence, DeviceDriver *ddParent, void *ddFileHandle);

    virtual unsigned __int64 GetSize(void *fh);

    virtual bool Resize(void *fh, unsigned __int64 newsize);

    virtual bool Delete(const char *filePath);

    virtual bool Move(const char *currentName, const char *newName);

    virtual void *FindBegin(const char *filePattern, DeviceDriver::FindData *findData);

    virtual bool FindNext(void *h, DeviceDriver::FindData *findData);

    virtual bool FindEnd(void *h);

    virtual bool DirectoryCreate(const char *directory);

    virtual bool DirectoryRemove(const char *directory);

    char *ReplaceSlash(char *dst, const char *src);
};

} // namespace filesys
} // namespace core
} // namespace rw

#endif // SOURCE_XENON_PRIVATE_RWXENONDRIVER_H
