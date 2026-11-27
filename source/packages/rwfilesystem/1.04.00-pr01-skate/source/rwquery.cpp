// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements the file queries: Exists, GetSize, GetLocationAndSize and GetLocation.
/// The functions with asserts sit on the lines the binary passes as __LINE__ (#line).

#include "private_rwdevice.h"
#include "private_rwhandle.h"
#include "rw/core/filesys/device.h"      // DeviceDriver
#include "rw/core/filesys/directory.h"   // GetSize
#include "rw/core/filesys/scatterload.h" // GetLocation
#include "eaassert/eaassert.h"

namespace rw {
namespace core {
namespace filesys {

// 0x833DDEE0
/**
  \brief Checks for the existence of a file, by opening it (read-only) and closing it again;
         blocks the calling thread until both operations have completed.
  \param FilePath  Path of the file (see AsyncOp::Open).
  \return          True if the file was found.
*/
#line 28
bool Exists(const char *FilePath)
{
    EA_ASSERT_MSG(FilePath != NULL, "Invalid File Path");

    AsyncOp op;
    op.Open(FilePath, AsyncOp::FOPEN_READONLY, NULL, NULL, 0);

    Handle *FileHandle = op.GetResultHandle();
    if (FileHandle == NULL)
        return false;

    op.Close(FileHandle, NULL, NULL, 0);
    op.Wait();

    return true;
}

// 0x833DCB90
/**
  \brief Returns the size of a file in bytes. Use this version if you don't have a file handle and
         you don't plan on opening one; otherwise use GetSize(const Handle *).
  \param FilePath  Path of the file.
  \return          The size of the file in bytes, 0 if the file was not found.
*/
#line 61
unsigned __int64 GetSize(const char *FilePath)
{
    EA_ASSERT_MSG(FilePath != NULL, "Invalid File Path ");

    Handle FileHandle(FilePath, 0, Device::GetInstance(FilePath, NULL));
    unsigned __int64 retval = 0;

    if (FileHandle.mDevFileHandle != NULL)
    {
        retval = FileHandle.mLength;
    }

    return retval;
}

// 0x833DCC50
/**
  \brief Opens a file and returns its physical location and its size in bytes. Use this function
         when you don't have an open file handle but want both (see GetLocation).
  \param FilePath  Path of the file.
  \param location  Receives the location of the file (may be NULL).
  \param size      Receives the size of the file (may be NULL).
  \return          False if the file was not found.
*/
#line 94
bool GetLocationAndSize(const char *FilePath, unsigned __int64 *location, unsigned __int64 *size)
{
    EA_ASSERT_MSG(FilePath != NULL, "Invalid File Path ");

    Handle FileHandle(FilePath, 0, Device::GetInstance(FilePath, NULL));
    bool retval = false;

    if (FileHandle.mDevFileHandle != NULL)
    {
        if (location != NULL)
        {
            *location = FileHandle.mDriver->QueryLocation(FileHandle.mDevFileHandle);
        }

        if (size != NULL)
        {
            *size = FileHandle.mLength;
        }

        retval = true;
    }

    return retval;
}

// 0x833D6930
/**
  \brief Returns the size of an open file in bytes. Use this function when you already have a
         valid file handle; otherwise use GetSize(const char *).
  \param FileHandle  A valid open file handle.
  \return            The size of the file in bytes.
*/
#line 131
unsigned __int64 GetSize(const Handle *FileHandle)
{
    EA_ASSERT_MSG(FileHandle != NULL, "Invalid File Handle");
    return FileHandle->mLength;
}

// 0x833D69A8
/**
  \brief Returns the physical location of an open file (from its driver).

  On media where the seek time is long compared to the transfer time (the DVD), loading files in
  the order in which they are placed on the disc keeps load times small: an asset loader can
  submit its load requests in that order.

  \param FileHandle  A valid open file handle.
  \return            The physical location of the file.
*/
#line 164
unsigned __int64 GetLocation(const Handle *FileHandle)
{
    EA_ASSERT_MSG(FileHandle != NULL, "Invalid File Handle");
    return FileHandle->mDriver->QueryLocation(FileHandle->mDevFileHandle);
}

} // namespace filesys
} // namespace core
} // namespace rw
