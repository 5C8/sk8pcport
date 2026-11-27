// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::filesys::IFileStream, the synchronous FILE-like stream interface, and its subclass DefaultFileStream
/// (as in the rwfilesystem reference).

#ifndef RW_CORE_FILESYS_IFILESTREAM_H
#define RW_CORE_FILESYS_IFILESTREAM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/filesys/async.h"

namespace rw {
namespace core {
namespace filesys {

/// IFileStream: interface for synchronous fopen-style reads and writes on memory, files or any
/// other device (DefaultFileStream implements it on top of AsyncOp).
class IFileStream
{
public:
    /// Origin of a Seek.
    enum SeekOrigin
    {
        SEEKORIGIN_CURRENT = 0,
        SEEKORIGIN_BEGINNING = 1,
        SEEKORIGIN_END = 2,
        SEEKORIGIN_FORCEENUMSIZEINT = -1,
    };

    // 0x833D5FD0
    virtual ~IFileStream()
    {
    }

    virtual unsigned __int64 Read(void *buffer, unsigned int count) = 0;

    virtual unsigned __int64 Write(const void *buffer, unsigned int count) = 0;

    virtual unsigned __int64 Tell() = 0;

    virtual int Seek(__int64 offset, IFileStream::SeekOrigin origin) = 0;

    virtual unsigned __int64 Size() = 0;
};

class Handle;

/// DefaultFileStream: IFileStream on a file opened through the file system; every call issues an
/// AsyncOp (mFileOp) on mFileHandle and waits for it. mPos is the stream position. Meant for tools,
/// since game code should read asynchronously.
class DefaultFileStream : public IFileStream
{
    AsyncOp mFileOp;
    Handle *mFileHandle;
    unsigned __int64 mPos;

public:
    DefaultFileStream();

    int Open(const char *filename, unsigned int modeflags);

    void Close();

    virtual ~DefaultFileStream();

    virtual unsigned __int64 Read(void *buffer, unsigned int count);

    virtual unsigned __int64 Write(const void *buffer, unsigned int count);

    virtual unsigned __int64 Tell();

    virtual int Seek(__int64 offset, IFileStream::SeekOrigin origin);

    virtual unsigned __int64 Size();
};

} // namespace filesys
} // namespace core
} // namespace rw

#endif // RW_CORE_FILESYS_IFILESTREAM_H
