// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::filesys::DirectoryEntry, the iterator over the files of a directory, and the
/// directory and file-size functions of the file system.

#ifndef RW_CORE_FILESYS_DIRECTORY_H
#define RW_CORE_FILESYS_DIRECTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "device.h"

// winbase.h redefines CreateDirectory and RemoveDirectory to
// other values.  So we undefine them here so Core library
// callers use our CreateDirectory function.
#ifdef CreateDirectory
    #undef CreateDirectory
#endif

#ifdef RemoveDirectory
    #undef RemoveDirectory
#endif

namespace rw {
namespace core {
namespace filesys {

/// DirectoryEntry: walks the entries of a directory that match a pattern, through the device
/// driver that owns the path (FindFirst/FindNext); the current entry's name, flags, size and
/// times come from the driver's FindData. IsValid is false once there is no entry left.
class DirectoryEntry
{
public:
    enum DirectoryFlags
    {
        FLAG_READONLY = 1,
        FLAG_DIRECTORY = 2,
    };

private:
    bool mValid;
    DeviceDriver *mDriver;
    void *mFindHandle;
    char mDirectory[256];
    DeviceDriver::FindData mFindData;

public:
    DirectoryEntry(const char *directory, const char *pattern);

    DirectoryEntry();

    ~DirectoryEntry();

    static void *operator new(unsigned int);

    static void operator delete(void *);

    void GetNextFile();

    void OpenDirectory(const char *directory, const char *pattern);

    // 0x827EEA98
    bool IsValid() const
    {
        return mValid;
    }

    unsigned int GetFlags() const;

    const char *GetName() const;

    char *GetPath(char *pathBuffer) const;

    unsigned __int64 GetSize() const;

    unsigned __int64 GetCreationTime() const;

    unsigned __int64 GetAccessTime() const;

    unsigned __int64 GetModificationTime() const;
};

bool CreateDirectory(const char *directory);

bool RemoveDirectory(const char *directory);

unsigned __int64 GetSize(const char *FilePath);

unsigned __int64 GetSize(const Handle *FileHandle);

} // namespace filesys
} // namespace core
} // namespace rw

#endif // RW_CORE_FILESYS_DIRECTORY_H
