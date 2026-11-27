// (c) Electronic Arts. All Rights Reserved.

/// \file
/// File Device class implementation: a debug device that writes its output to a file on the host.

#include "rw/core/debug/filedevice.h"

#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/core/debug/host.h"

#define INVALID_FILE_HANDLE (-1)

namespace rw {
namespace core {
namespace debug {

/**
  \brief Constructor of an unbuffered file device.
  \param fileName the name of the file to open for output.
  \param mode the opening mode (text or binary).
  \param flags Device creation flags
*/
// 0x833CFE48
#line 19
FileDevice::FileDevice(const char *fileName, FileDevice::OpenMode mode, unsigned int flags) :
    Device(0, flags),
    mHandle(0)
{
    Init(fileName, mode);
}

/**
  \brief Constructor that allows the caller to specify the buffer size
  \param fileName the name of the file to open for output.
  \param bufSize size of the file buffer
  \param mode the opening mode (text or binary).
  \param flags Device creation flags
*/
// 0x833CFF88
#line 35
FileDevice::FileDevice(const char *fileName, unsigned int bufSize, FileDevice::OpenMode mode, unsigned int flags) :
    Device(bufSize, flags),
    mHandle(0)
{
    Init(fileName, mode);
}

/**
  \internal initialization routine
  \param fileName the name of the file to open for output
  \param mode the opening mode (text or binary)
*/
// 0x833C1268
#line 49
void FileDevice::Init(const char *fileName, FileDevice::OpenMode mode)
{
    // The file is created, or truncated if it already exists, and only written to.
    unsigned int hostFlags = host::HOST_CREATE|host::HOST_TRUNCATE|host::HOST_WRITEONLY;

    if (mode == OPEN_MODE_BINARY)
    {
        hostFlags |= host::HOST_BINARY;
    }

    mHandle = host::Open(fileName, hostFlags);

    // A file that cannot be opened is not fatal (a warning): the device is disabled instead and
    // its handle stays negative.
    rwWARNING(mHandle >= 0,
        ("cannot open file %s, device disabled", fileName));

    if(mHandle < 0)
    {
        Disable();
    }
}

/**
  \brief Destructor: flushes the buffered output and closes the file.
*/
// 0x833CA388
#line 77
FileDevice::~FileDevice()
{
    FileDevice::Flush();

    this->EnterCritical();

    // the handle is invalid if the file could not be opened when the device was created
    if(mHandle >= 0)
    {
        host::Close(mHandle);
        mHandle = INVALID_FILE_HANDLE;
    }

    this->LeaveCritical();
}

/**
  \brief FileDevice internal output function.

  The output function is the core of a device. The FileDevice::Output
  method writes out the output data to the opened file.

  \param data data to write to the file
  \param dataLen number of bytes to write to the file from the data buffer
*/
// 0x833C1320
#line 103
void FileDevice::Output(const void *data, unsigned int dataLen)
{
    this->EnterCritical();

    // the handle is negative when Init could not open the file
    rwASSERTM(mHandle >= 0, ("illegal file handle"));

    host::Write(mHandle, data, dataLen);

    this->LeaveCritical();
}

/**
  \brief Writes out the data buffer, if the device has one.

  NOTE: FileDevices remain open after calling the flush.
*/
// 0x833C13D8
#line 117
void FileDevice::Flush()
{
    this->EnterCritical();

    Device::Flush();

    this->LeaveCritical();
}

} // namespace debug
} // namespace core
} // namespace rw
