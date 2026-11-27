// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements rw::core::filesys::DefaultFileStream, the IFileStream that performs every call as an
/// AsyncOp on the open file and waits for it to complete.
/// The functions with asserts sit on the lines the binary passes as __LINE__ (#line).

#include "rw/core/filesys/ifilestream.h"

#include "private_rwdevice.h"
#include "private_rwhandle.h"
#include "rw/core/filesys/directory.h"  // GetSize
#include "eaassert/eaassert.h"

// The value of mFileHandle while no file is open (the asserts name it).
#define NULL_HANDLE NULL

namespace rw {
namespace core {
namespace filesys {

// 0x833D8EC0
/**
  \brief Constructs a stream with no file open.
*/
DefaultFileStream::DefaultFileStream()
    : mFileHandle(NULL_HANDLE), mPos(0)
{}

// 0x833DDD40
/**
  \brief Opens a file and waits for the open to complete. No file may be open on the stream.
  \param filename   Path of the file (see AsyncOp::Open).
  \param modeflags  0 or a combination of AsyncOp::OpenFlags.
  \return           0 when the file is open, -1 when it could not be opened.
*/
#line 31
int DefaultFileStream::Open(const char *filename, unsigned int modeflags)
{
    // Ensure file stream is closed
    EA_ASSERT(mFileHandle == NULL_HANDLE);

    mPos = 0;

    mFileOp.Open(filename, modeflags, NULL, NULL, 0);
    AsyncOp::OpStatus status = mFileOp.GetStatus(EA::Thread::kTimeoutNone);
    mFileHandle = mFileOp.GetResultHandle();

    int rc = (mFileHandle != NULL_HANDLE && status == AsyncOp::OPSTATUS_COMPLETE) ? 0 : -1;

    return rc;
}

// 0x833DD2E0
/**
  \brief Closes the open file, if any, and waits for the close to complete.
*/
void DefaultFileStream::Close()
{
    if (mFileHandle != NULL_HANDLE)
    {
        mFileOp.Close(mFileHandle, NULL, NULL, 0);
        mFileOp.GetStatus(EA::Thread::kTimeoutNone);
        mPos = 0;
        mFileHandle = NULL_HANDLE;
    }
}

// 0x833DD350
/**
  \brief Destroys the stream, closing the file if one is still open.
*/
DefaultFileStream::~DefaultFileStream()
{
    if (mFileHandle != NULL_HANDLE)
        Close();
}

// 0x833DDE10
/**
  \brief Reads from the current position and waits for the read to complete.
  \param buffer  Where the data goes.
  \param count   Number of bytes to read.
  \return        The number of bytes read (fewer than count at the end of the file).
*/
#line 99
unsigned __int64 DefaultFileStream::Read(void *buffer, unsigned int count)
{
    EA_ASSERT(mFileHandle != NULL_HANDLE);

    mFileOp.Read(mFileHandle, buffer, mPos, count, NULL, NULL, 0);
    // update file pointer with read bytes
    unsigned __int64 sizeRead = mFileOp.GetResultSize();

    mPos += sizeRead;
    return sizeRead;
}

// 0x833DD3A8
/**
  \brief Writes at the current position and waits for the write to complete.
  \param buffer  The data to write.
  \param count   Number of bytes to write.
  \return        The number of bytes written.
*/
#line 120
unsigned __int64 DefaultFileStream::Write(const void *buffer, unsigned int count)
{
    EA_ASSERT(mFileHandle != NULL_HANDLE);

    mFileOp.Write(mFileHandle, buffer, mPos, count, NULL, NULL, 0);
    mFileOp.GetStatus(EA::Thread::kTimeoutNone);

    // update file pointer with bytes written
    unsigned __int64 sizeWritten = mFileOp.GetResultSize();

    mPos += sizeWritten;
    return sizeWritten;
}

// 0x833D6038
/**
  \brief Returns the current position in the file.
*/
#line 143
unsigned __int64 DefaultFileStream::Tell()
{
    EA_ASSERT(mFileHandle != NULL_HANDLE);
    return mPos;
}

// 0x833D8F20
/**
  \brief Moves the current position; only the position changes, the next Read or Write uses it.
  \param offset  Offset in bytes, relative to origin.
  \param origin  Where offset is counted from: the current position, the beginning or the end of
                 the file.
  \return        0, or -1 for an unknown origin.
*/
#line 156
int DefaultFileStream::Seek(__int64 offset, IFileStream::SeekOrigin origin)
{
    EA_ASSERT(mFileHandle != NULL_HANDLE);

    switch (origin)
    {
    case IFileStream::SEEKORIGIN_CURRENT:
        mPos += offset;
        break;

    case IFileStream::SEEKORIGIN_BEGINNING:
#line 196
        EA_ASSERT_MSG(offset >= 0, "Cannot seek to a negative position from the beginning");
        mPos = static_cast<unsigned __int64>(offset);
        break;

    case IFileStream::SEEKORIGIN_END:
        mPos = GetSize(mFileHandle) + offset;
        break;

    default:
        return -1;
    }

    return 0;
}

// 0x833D9030
/**
  \brief Returns the size of the open file.
*/
#line 213
unsigned __int64 DefaultFileStream::Size()
{
    EA_ASSERT(mFileHandle != NULL_HANDLE);
    return GetSize(mFileHandle);
}

} // namespace filesys
} // namespace core
} // namespace rw
