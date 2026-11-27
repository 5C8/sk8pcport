// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::filesys::DeviceDriver, the interface between the file system and a device (a physical
/// drive or a virtual one such as an archive): opening, reading, seeking and directory access.

#ifndef RW_CORE_FILESYS_DEVICE_H
#define RW_CORE_FILESYS_DEVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

// winbase.h redefines CreateDirectory and RemoveDirectory to
// other values.  So we undefine them here so core library
// callers our CreateDirectory function.
#ifdef CreateDirectory
    #undef CreateDirectory
#endif

#ifdef RemoveDirectory
    #undef RemoveDirectory
#endif

namespace rw {
namespace core {
namespace filesys {

class Handle;

/// The interface a device implements for the file system: Open/Close/Read/Seek/GetSize must be
/// implemented; the other operations default to "not supported" (false, 0 or NULL).
class DeviceDriver
{
public:
    enum SeekWhence
    {
        FSEEK_BEGIN = 0,
        FSEEK_CURRENT = 1,
        FSEEK_END = 2,
    };

    /// What FindBegin/FindNext report about a directory entry.
    struct FindData
    {
        unsigned int mFlags;
        unsigned __int64 mCreationTime;
        unsigned __int64 mAccessTime;
        unsigned __int64 mModificationTime;
        unsigned __int64 mSize;
        char mName[256];
    };

protected:
    char mDeviceName[16];

public:
    DeviceDriver(const char *name);

    // 0x82CBE050
    virtual ~DeviceDriver()
    {
    }

    // 0x82CBE068
    virtual bool Init()
    {
        return true;
    }

    // 0x82CBE078
    virtual void Restore()
    {
    }

    virtual void *Open(const char *name, unsigned int oflags, Handle **pParentFileHandle) = 0;

    virtual void Close(void *h) = 0;

    virtual unsigned int Read(void *h, void *buf, unsigned int bufsize, DeviceDriver *ddParent, void *ddFileHandle) = 0;

    // 0x82CBE080
    virtual unsigned int Write(void * /*h*/, const void * /*buf*/, unsigned int /*bufsize*/, DeviceDriver * /*dd*/,
                               void * /*dfh*/)
    {
        return 0;
    }

    virtual unsigned __int64 Seek(void *h, unsigned __int64 offset, int whence, DeviceDriver *ddParent,
                                  void *ddFileHandle) = 0;

    virtual unsigned __int64 GetSize(void *h) = 0;

    // 0x82CBE090
    virtual bool Resize(void * /*h*/, unsigned __int64 /*newsize*/)
    {
        return false;
    }

    // 0x82CBE0A0
    virtual unsigned __int64 QueryLocation(void * /*h*/)
    {
        return 0;
    }

    /// The largest read the device does at once (no limit by default).
    // 0x82CBE0B0
    virtual unsigned int GetMaxReadSize()
    {
        return 0xffffffffu;
    }

    // 0x82CBE0C0
    virtual bool Delete(const char * /*name*/)
    {
        return false;
    }

    // 0x82CBE0D0
    virtual bool Move(const char * /*oldName*/, const char * /*newName*/)
    {
        return false;
    }

    // 0x82CBE0E0
    virtual void *FindBegin(const char * /*name*/, DeviceDriver::FindData * /*findData*/)
    {
        return NULL;
    }

    // 0x82CBE0F0
    virtual bool FindNext(void * /*h*/, DeviceDriver::FindData * /*findData*/)
    {
        return false;
    }

    // 0x82CBE100
    virtual bool FindEnd(void * /*h*/)
    {
        return false;
    }

    // 0x82CBE110
    virtual bool DirectoryCreate(const char * /*name*/)
    {
        return false;
    }

    // 0x82CBE120
    virtual bool DirectoryRemove(const char * /*name*/)
    {
        return false;
    }

    // 0x82CBE130
    const char *GetName() const
    {
        return mDeviceName;
    }
};

} // namespace filesys
} // namespace core
} // namespace rw

#endif // RW_CORE_FILESYS_DEVICE_H
