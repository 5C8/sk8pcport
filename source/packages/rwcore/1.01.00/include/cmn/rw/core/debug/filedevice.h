// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::debug::FileDevice, the debug output device that writes to a file on the host.

#ifndef RW_CORE_DEBUG_FILEDEVICE_H
#define RW_CORE_DEBUG_FILEDEVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "device.h"

namespace rw {
namespace core {
namespace debug {

/// Debug output device that writes to a file on the host system (text or binary mode, optionally
/// through a buffer of its own).
class FileDevice : public Device
{
public:
    /// How the file is opened.
    enum OpenMode
    {
        OPEN_MODE_TEXT = 0,
        OPEN_MODE_BINARY = 1,
    };

private:
    int mHandle;

public:
    FileDevice(const char *fileName, FileDevice::OpenMode mode, unsigned int flags);

    FileDevice(const char *fileName, unsigned int bufSize, FileDevice::OpenMode mode, unsigned int flags);

    virtual ~FileDevice();

    virtual void Flush();

private:
    void Init(const char *fileName, FileDevice::OpenMode mode);

    virtual void Output(const void *data, unsigned int dataLen);

    // Not defined: a file device cannot be copied (the PDB declares both, private).
    FileDevice(const FileDevice &rhs);

    FileDevice &operator=(const FileDevice &rhs);
};

} // namespace debug
} // namespace core
} // namespace rw

#endif // RW_CORE_DEBUG_FILEDEVICE_H
