// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::filesys::AsyncOp, an asynchronous file operation (open, close, read, write) that a
/// device thread executes, and rw::core::filesys::Exists.

#ifndef RW_CORE_FILESYS_ASYNC_H
#define RW_CORE_FILESYS_ASYNC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread.h"
#include "rw/core/filesys/detail/list.h"

namespace rw {
namespace core {
namespace filesys {

class Device;
class Handle;

/// AsyncOp: one file operation scheduled on the queue of the device that owns the file. Open,
/// Close, Read and Write only queue the operation (one at a time per AsyncOp); the device thread
/// executes it by priority (higher first, then in queue order) and calls the completion callback
/// on that thread. The caller polls GetStatus or blocks in Wait, and keeps the object alive until
/// the operation has completed.
class AsyncOp : public detail::ListNodeS
{
public:
    enum OpStatus
    {
        OPSTATUS_NEW = -3,
        OPSTATUS_FAILED = -2,
        OPSTATUS_CANCELLED = -1,
        OPSTATUS_PENDING = 0,
        OPSTATUS_COMPLETE = 1,
    };

    enum OpenFlags
    {
        FOPEN_READONLY = 0,
        FOPEN_READWRITE = 1,
        FOPEN_CREATE = 2,
        FOPEN_OVERWRITE = 4,
        FOPEN_SEQUENTIAL = 8,
        FOPEN_NOBUFFERING = 16,
        FOPEN_READWHOLEFILE = 32,
    };

private:
    volatile AsyncOp::OpStatus mStatus;
    bool mCancelled;
    bool mIsRead;
    volatile int mPriority;
    Handle *mFileHandle;
    void *mContext;
    void (*mCallbackFunc)(AsyncOp *);
    unsigned __int64 mValue;
    unsigned __int64 mAmount;
    void *mData;
    unsigned __int64 mTotalBytes;
    Device *mDevice;
    AsyncOp::OpStatus (*mExecFunc)(AsyncOp *);

public:
    AsyncOp();

    ~AsyncOp();

    static void *operator new(unsigned int size);

    static void *operator new(unsigned int size, const char *, unsigned int);

    static void operator delete(void *ptr);

    void Open(const char *FilePath, unsigned int modeflags, void (*OpDoneCallback)(AsyncOp *), void *context, int priority);

    void Close(Handle *FileHandle, void (*OpDoneCallback)(AsyncOp *), void *context, int priority);

    void Read(Handle *FileHandle, void *buffer, unsigned __int64 offset, unsigned __int64 bytes, void (*OpDoneCallback)(AsyncOp *), void *context, int priority);

    void Write(Handle *FileHandle, const void *buffer, unsigned __int64 offset, unsigned __int64 bytes, void (*OpDoneCallback)(AsyncOp *), void *context, int priority);

    void SetPriority(int priority);

    // 0x833D5EC0
    int GetPriority() const
    {
        return mPriority;
    }

    void Cancel();

    AsyncOp::OpStatus GetStatus(const EA::Thread::ThreadTime &timeoutAbsolute = EA::Thread::kTimeoutImmediate);

    Handle *GetResultHandle() const;

    unsigned __int64 GetResultSize() const;

    // 0x828807D8
    void *GetContext() const
    {
        return mContext;
    }

    // 0x828807E8
    /**
      \brief Blocks the calling thread until the scheduled operation has completed.
    */
    void Wait()
    {
        // GetStatus gets the address of a copy of kTimeoutNone on the stack, not of the constant.
        GetStatus(EA::Thread::ThreadTime(EA::Thread::kTimeoutNone));
    }

private:
    static AsyncOp::OpStatus DoOpen(AsyncOp *op);

    static AsyncOp::OpStatus DoClose(AsyncOp *op);

    static AsyncOp::OpStatus DoRead(AsyncOp *op);

    static AsyncOp::OpStatus DoWrite(AsyncOp *op);

    // The device queues, executes and completes the operations (as in the rwfilesystem reference).
    friend class Device;
};

/**
  \brief Checks whether a file exists, by opening it (read-only) and closing it again.
  \param FilePath  The file's path.
  \return          True if the file could be opened.
*/
bool Exists(const char *FilePath);

// Defined in rwquery.cpp (the reference declares it here, next to GetSize).
bool GetLocationAndSize(const char *FilePath, unsigned __int64 *location, unsigned __int64 *size);

} // namespace filesys
} // namespace core
} // namespace rw

#endif // RW_CORE_FILESYS_ASYNC_H
