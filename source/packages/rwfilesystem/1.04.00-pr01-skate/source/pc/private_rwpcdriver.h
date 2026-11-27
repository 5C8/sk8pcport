// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::filesys::PcFileDeviceDriver, the device driver for the PC file system (the PC twin
/// of xenon/private_rwxenondriver.h).

#ifndef SOURCE_PC_PRIVATE_RWPCDRIVER_H
#define SOURCE_PC_PRIVATE_RWPCDRIVER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/filesys/device.h"

namespace rw {
namespace core {
namespace filesys {

class Handle;

/// PcFileDeviceDriver: DeviceDriver for one of the game's devices (D:, CACHE:, NET:) on the host
/// file system.  The device's paths are mapped to host paths by the platform layer
/// (sk8pc/paths.h: the data root for D:, the cache directory for CACHE:, nothing for NET:), the
/// files are read with the Win32 file API.  Unlike the console driver it logs every failed open
/// (the game retries some missing files forever) and serves an Xbox container name (.rx2, .xsf,
/// ...) under its converted PC name when only that exists.
class PcFileDeviceDriver : public DeviceDriver
{
public:
    PcFileDeviceDriver(const char *pName)
        : DeviceDriver(pName)
    {
    }

    virtual ~PcFileDeviceDriver()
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

    /// The host path of a path on this device (with or without the device name); false when the
    /// device is not mapped.
    bool HostPath(const char *name, char *out, unsigned int outSize) const;
};

} // namespace filesys
} // namespace core
} // namespace rw

#endif // SOURCE_PC_PRIVATE_RWPCDRIVER_H
