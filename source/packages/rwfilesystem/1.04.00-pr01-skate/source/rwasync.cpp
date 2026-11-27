// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements rw::core::filesys::AsyncOp: scheduling the asynchronous file operations (open,
/// close, read, write) on the device queues and executing them on the device threads.

#include "private_rwdevice.h"
#include "private_rwhandle.h"
#include "rw/core/filesys/async.h"      // AsyncOp
#include "rw/core/filesys/device.h"     // DeviceDriver
#include "rw/core/filesys/profiler.h"   // FileSysProfiler, ProfilerEvent, ProfilerEventReadStruct
#include "eaassert/eaassert.h"

#include <string.h>

namespace rw {
namespace core {
namespace filesys {

// 0x833D5EE8
/**
  \brief The completion callback of operations scheduled without one: does nothing. Open, Close,
         Read and Write store it when the caller passes NULL, so the device thread always has one.
*/
static void DefaultAsyncOpCallback(AsyncOp *)
{}


// 0x833D5EF0
/** \brief Constructs an operation object with no operation scheduled (status OPSTATUS_NEW). */
AsyncOp::AsyncOp()
    : mStatus(OPSTATUS_NEW), mCancelled(false), mIsRead(false), mPriority(0), mFileHandle(NULL),
      mContext(NULL), mCallbackFunc(DefaultAsyncOpCallback), mValue(0), mAmount(0), mData(NULL),
      mTotalBytes(0), mDevice(NULL), mExecFunc(NULL)
{
}


// 0x833D5F40
/** \brief Destroys the object; the operation must not be pending any more. */
AsyncOp::~AsyncOp()
{
    __lwsync(); // read barrier: force mStatus to be pulled from main memory
    EA_ASSERT_MSG(mStatus != OPSTATUS_PENDING, "This instance has an unfinished operation associated with it.  "
        "Cancel the operation or wait for it to complete before destroying the AsyncOp object.");
    mFileHandle = NULL;
    mContext = NULL;
    mData = NULL;
    mDevice = NULL;
}








// How an operation runs: Open, Close, Read and Write fill in the operation (its status becomes
// OPSTATUS_PENDING, the arguments go to mValue, mAmount and mData, the completion callback to
// mCallbackFunc and the function that executes it to mExecFunc) and insert it into the queue of
// the file's device (Device::InsertOp). The device thread takes the operations from its queue one
// at a time and calls mExecFunc. DoOpen, DoClose and DoWrite finish the operation in one call;
// DoRead reads one chunk and, while more remains, inserts the operation again and returns
// OPSTATUS_PENDING, so other operations can run between the chunks of a long read. For a
// finished operation the device thread stores the returned status in mStatus, calls the
// completion callback and wakes the threads waiting in Device::Wait (GetStatus with a timeout,
// GetResultHandle, GetResultSize).
//
// The fields hold, per operation:
//   mValue       Open: the mode flags; Read, Write: the file offset of the next transfer.
//   mAmount      Read: the bytes still to read; Write: the bytes to write, then the bytes written.
//   mData        Open: the copy of the path; Read: where the next chunk goes; Write: the data.
//   mTotalBytes  Read, Write: the bytes transferred so far (GetResultSize).

// 0x833DD9D8
/**
  \brief Schedules an asynchronous operation to open a file.

  A file path is of the format \<device name\>:/\<dir\>/\<name\>, where \<device name\> is the
  name of a device which has been registered with the file system library, \<dir\> is one or
  more directories, and \<name\> is the name of the file. The \<device name\> and \<dir\> parts
  of the path name are optional.

  We refer to a path that has a device and full directory path to the file as fully-qualified.
  Non-qualified file names, such as "myfile.txt", are treated specially by the file system
  library. The library iterates through each location in the search path (Manager::SetSearchPath,
  Manager::AddSearchLocation), appending the file name to each location. The file will be opened
  on the first device to return a non-zero value. For file paths that begin with a directory
  separator character, such as "/myfile.txt", each device in the search path will be checked, but
  the file path will be appended directly to the root of the device. For example, if you had two
  locations on the D: drive, such as d:\\dir1 and d:\\dir2, the file system will try to open
  d:\\myfile.txt twice.

  When the operation completes, use GetResultHandle to obtain the Handle to the newly opened
  file. The size of the opened file may be obtained by using the GetSize(const Handle *)
  function.

  The devices recognized by the library on the Xbox 360 are D: (the DVD), CACHE:, and NET:.

  Before you can use the CACHE: drive, you must mount it with XMountUtilityDrive. For further
  information, look up that function in the Xbox 360 documentation.

  The NET: device is used with remote file sharing, which allows a program running on an Xbox
  360 devkit to reference a file on a remote PC. For further information on setting this up,
  please refer to Development Environment|Tools|Console|Remote File Sharing in the Xbox 360
  documentation.

  The operation is put on the queue of the path's device, or on the null device's queue when
  that device is virtual (virtual devices have no thread of their own). The device thread
  executes it in DoOpen. While a profiler is set (Manager::SetEventProfiler), it receives a
  ProfilerEventOpen event with the path here and a ProfilerEventOpenComplete event with the
  address of the resulting handle when the open has executed.

  \param FilePath        Path of the file; absolute or relative to the search path. The string
                         is copied, so it need not outlive the call.
  \param modeflags       0 or a combination of OpenFlags flags.
  \param OpDoneCallback  Function to call (on the device thread) when the operation completes;
                         NULL for none.
  \param context         Context pointer for the callback (GetContext).
  \param priority        Priority of the operation on the device queue.
  \see AsyncOp::GetResultHandle
  \see Manager::RegisterDevice
  \see Manager::SetSearchPath
  \see Exists
  \see GetSize(const char *)
  \see GetSize(const Handle *)
*/
void AsyncOp::Open(const char *FilePath, unsigned int modeflags, void (*OpDoneCallback)(AsyncOp *), void *context, int priority)
{
    __lwsync(); // read barrier: force mStatus to be pulled from main memory

    EA_ASSERT_MSG(mStatus != OPSTATUS_PENDING,
        "This instance already has an unfinished operation associated with it.");

    mStatus = OPSTATUS_PENDING;
    __lwsync(); // write barrier: mStatus is set before the operation is queued

    mCancelled = false;
    mIsRead = false;
    mPriority = priority;
    mFileHandle = NULL;
    mContext = context;
    mValue = modeflags; // an open keeps its mode flags in mValue
    mAmount = 0;
    mTotalBytes = 0;
    mDevice = Device::GetInstance(FilePath, NULL);

    unsigned int nameLength = strlen(FilePath) + 1;
    mData = Manager::Allocate(nameLength); // the device thread opens the file later (DoOpen frees the copy)
    memcpy(mData, FilePath, nameLength);
    mCallbackFunc = (OpDoneCallback != NULL) ? OpDoneCallback : DefaultAsyncOpCallback;
    mExecFunc = DoOpen;

    Manager *manager = Manager::GetInstance();
    FileSysProfiler *profiler = manager->GetEventProfiler();

    if (profiler != NULL)
    {
        profiler->Callback(ProfilerEventOpen, mDevice->GetDriver()->GetName(), mData,
                           manager->GetEventProfilerContext());
    }

    if (mDevice->IsVirtual())
    {
        // Virtual devices don't have a running thread, so the open is inserted on the null device's
        // thread instead. Once the file is open, further operations run on the parent file's device.
        Manager::GetInstance()->mNullDevice->InsertOp(this);
    }
    else
    {
        mDevice->InsertOp(this);
    }
}

// 0x833DCD40
/**
  \brief Executes an open on the device thread: creates the Handle, which opens the file.
  \param op  The operation scheduled by Open.
  \return    OPSTATUS_COMPLETE, or OPSTATUS_FAILED when the file could not be opened.
*/
AsyncOp::OpStatus AsyncOp::DoOpen(AsyncOp *op)
{
    OpStatus result;

    // The Handle constructor opens the file through the device driver; it leaves mDevFileHandle
    // NULL when the open fails.
    op->mFileHandle = new Handle(static_cast<const char *>(op->mData), static_cast<unsigned int>(op->mValue), op->mDevice);

    Manager::Free(op->mData); // the copy of the path made by Open

    // See if the open succeeded. If we were permitted to use exception handling, we'd put a
    // try/catch block around the statement above.
    if (op->mFileHandle->mDevFileHandle != NULL)
    {
        result = OPSTATUS_COMPLETE;
    }
    else
    {
        delete op->mFileHandle;
        op->mFileHandle = NULL;
        result = OPSTATUS_FAILED;
    }

    Manager *manager = Manager::GetInstance();
    FileSysProfiler *profiler = manager->GetEventProfiler();

    if (profiler != NULL)
    {
        profiler->Callback(ProfilerEventOpenComplete,
                           op->mDevice->GetDriver()->GetName(),
                           &op->mFileHandle, manager->GetEventProfilerContext());
    }

    return result;
}










// 0x833DCE40
/**
  \brief Schedules an asynchronous operation to close an open file.

  Be sure that there are no other threads currently doing read or write operations on the file.
  The Handle is deleted by the device thread when the operation executes (DoClose), which closes
  the file through the device driver. While a profiler is set, it receives a ProfilerEventClose
  event with the address of the handle pointer here and a ProfilerEventCloseComplete event once
  the file is closed.

  \param FileHandle      Handle of the file to close.
  \param OpDoneCallback  Function to call when the operation has been completed; NULL for none.
  \param context         Context value for the callback.
  \param priority        Operation priority.
  \see AsyncOp::Open
  \see AsyncOp::Read
  \see AsyncOp::Write
*/
void AsyncOp::Close(Handle *FileHandle, void (*OpDoneCallback)(AsyncOp *), void *context, int priority)
{
    __lwsync(); // read barrier: force mStatus to be pulled from main memory

    EA_ASSERT_MSG(mStatus != OPSTATUS_PENDING,
        "This instance already has an unfinished operation associated with it.");

    mStatus = OPSTATUS_PENDING;
    __lwsync(); // write barrier: mStatus is set before the operation is queued

    mCancelled = false;
    mIsRead = false;
    mPriority = priority;
    mFileHandle = FileHandle;
    mContext = context;
    mCallbackFunc = (OpDoneCallback != NULL) ? OpDoneCallback : DefaultAsyncOpCallback;
    mValue = 0;
    mAmount = 0;
    mData = NULL;
    mTotalBytes = 0;
    mDevice = FileHandle->mDevice;
    mExecFunc = DoClose;

    Manager *manager = Manager::GetInstance();
    FileSysProfiler *profiler = manager->GetEventProfiler();

    if (profiler != NULL)
    {
        profiler->Callback(ProfilerEventClose, mDevice->GetDriver()->GetName(), &FileHandle,
                           manager->GetEventProfilerContext());
    }
    mDevice->InsertOp(this);
}

// 0x833D8B10
/**
  \brief Executes a close on the device thread: deletes the Handle, which closes the file.
  \param op  The operation scheduled by Close.
  \return    OPSTATUS_COMPLETE.
*/
AsyncOp::OpStatus AsyncOp::DoClose(AsyncOp *op)
{
    // As with open, it'd be nice to do a try/catch around this and set mStatus to
    // OPSTATUS_FAILED if the driver throws an exception.
    delete op->mFileHandle;
    op->mFileHandle = NULL;

    Manager *manager = Manager::GetInstance();
    FileSysProfiler *profiler = manager->GetEventProfiler();

    if (profiler != NULL)
    {
        profiler->Callback(ProfilerEventCloseComplete,
                           op->mDevice->GetDriver()->GetName(),
                           NULL, manager->GetEventProfilerContext());
    }

    return OPSTATUS_COMPLETE;
}
















// 0x833DDB78
/**
  \brief Schedules an asynchronous operation to read data from an open file into memory.

  If the number of bytes to read is larger than the read quantum size (Manager::SetReadQuantumSize)
  or the device's maximum read size, the read is done in several smaller chunks, each one queued
  again on the device. The callback is only called when the number of bytes requested has been
  read, or the end of the file is reached. When the operation is complete, use GetResultSize to
  determine the number of bytes actually read. While a profiler is set, it receives a
  ProfilerEventRead event here (a ProfilerEventReadStruct with the handle, offset, size and buffer)
  and a ProfilerEventReadComplete event when the read is done.

  \param FileHandle      Handle of the file to read from.
  \param buffer          Memory buffer to place the data in.
  \param offset          Offset at which to begin reading.
  \param bytes           Number of bytes to read (the buffer must be large enough to hold this
                         much data, even if reading that much would read past the end of file).
  \param OpDoneCallback  Function to call when the operation has been completed; NULL for none.
  \param context         Context value for the callback.
  \param priority        Operation priority.
  \see Manager::SetReadQuantumSize
  \see AsyncOp::Open
  \see AsyncOp::Close
  \see AsyncOp::GetResultSize
  \see GetSize(const Handle *)
*/
void AsyncOp::Read(Handle *FileHandle, void *buffer, unsigned __int64 offset, unsigned __int64 bytes, void (*OpDoneCallback)(AsyncOp *), void *context, int priority)
{
    __lwsync(); // read barrier: force mStatus to be pulled from main memory
    EA_ASSERT_MSG(mStatus != OPSTATUS_PENDING,
        "This instance already has an unfinished operation associated with it.");

    mStatus = OPSTATUS_PENDING;
    __lwsync(); // write barrier: mStatus is set before the operation is queued

    mCancelled = false;
    mIsRead = true;
    mDevice = FileHandle->mDevice;
    mPriority = priority;
    mFileHandle = FileHandle;
    mValue = offset;     // file offset of the next chunk
    mData = buffer;      // where the next chunk goes
    mAmount = bytes;     // bytes still to read
    mTotalBytes = 0;     // bytes read so far
    mContext = context;
    mCallbackFunc = (OpDoneCallback != NULL) ? OpDoneCallback : DefaultAsyncOpCallback;
    mExecFunc = DoRead;

    Manager *manager = Manager::GetInstance();
    FileSysProfiler *profiler = manager->GetEventProfiler();

    if (profiler != NULL)
    {
        ProfilerEventReadStruct read_info(reinterpret_cast<int>(mFileHandle), mValue, mAmount, mData);
        profiler->Callback(ProfilerEventRead, mDevice->GetDriver()->GetName(), &read_info,
                           manager->GetEventProfilerContext());
    }

    mDevice->InsertOp(this);
}



// 0x833DCF68
/**
  \brief Executes one chunk of a read on the device thread, and queues the operation again while
         there is more to read.
  \param op  The operation scheduled by Read.
  \return    OPSTATUS_PENDING while chunks remain, OPSTATUS_COMPLETE when the read is done.
*/
AsyncOp::OpStatus AsyncOp::DoRead(AsyncOp *op)
{
    OpStatus result = OPSTATUS_PENDING;

    // Seek to the correct location; the driver only needs to handle seeks from the start of the
    // file, the operation keeps track of the position (mValue). The file position is kept in the
    // parent file's handle (the handle itself unless the file is on a virtual device).
    op->mFileHandle->mpParentFile->mOffset = op->mFileHandle->mDriver->Seek(
        op->mFileHandle->mDevFileHandle, op->mValue, DeviceDriver::FSEEK_BEGIN,
        op->mFileHandle->mpParentFile->mDevice->GetDriver(), op->mFileHandle->mpParentFile->mDevFileHandle);

    // The number of bytes which are requested is the smallest of the device's maximum read block
    // size, the user-settable read quantum size, or the number of bytes remaining in the read.
    unsigned int maxDeviceReadSize = op->mFileHandle->mDriver->GetMaxReadSize();
    unsigned int readQuantum = Manager::GetInstance()->GetReadQuantumSize();

    unsigned int NumBytesToRead = static_cast<unsigned int>((op->mAmount < maxDeviceReadSize) ? op->mAmount : maxDeviceReadSize);
    NumBytesToRead = (NumBytesToRead < readQuantum) ? NumBytesToRead : readQuantum;

    unsigned int nread = op->mFileHandle->mDriver->Read(
        op->mFileHandle->mDevFileHandle, op->mData, NumBytesToRead,
        op->mFileHandle->mpParentFile->mDevice->GetDriver(), op->mFileHandle->mpParentFile->mDevFileHandle);

    op->mAmount -= nread;       // number of bytes left to read
    op->mValue += nread;        // read offset
    op->mTotalBytes += nread;   // total number of bytes read
    op->mData = static_cast<char *>(op->mData) + nread; // location to read to

    // If there is still room in the buffer and we were given the number of bytes we asked for,
    // continue the read. If less was read, we've reached the end of the file: stop the operation.
    if ((op->mAmount > 0) && (nread == NumBytesToRead))
    {
        op->mDevice->InsertOp(op);
    }
    else
    {
        result = OPSTATUS_COMPLETE;

        Manager *manager = Manager::GetInstance();
        FileSysProfiler *profiler = manager->GetEventProfiler();

        if (profiler != NULL)
        {
            profiler->Callback(ProfilerEventReadComplete,
                               op->mDevice->GetDriver()->GetName(),
                               &op->mAmount, manager->GetEventProfilerContext());
        }
    }

    return result;
}




















// 0x833DD0E8
/**
  \brief Schedules an asynchronous operation to write data from memory to an open file.

  When the operation is complete, use GetResultSize to determine the number of bytes actually
  written. Unlike a read, a write is not split into chunks: DoWrite writes all the bytes in one
  driver call and then updates the file length (GetSize). While a profiler is set, it receives a
  ProfilerEventWrite event here (a ProfilerEventReadStruct with the handle, offset, size and
  buffer) and a ProfilerEventWriteComplete event with the address of the number of bytes written.

  \param FileHandle      Handle of the file to write to.
  \param buffer          Memory buffer to write from.
  \param offset          Offset at which to begin writing (past the current end of file, the data
                         between the previous end and this offset is undefined).
  \param bytes           Number of bytes to write.
  \param OpDoneCallback  Function to call when the operation has been completed; NULL for none.
  \param context         Context value for the callback.
  \param priority        Operation priority.
  \see AsyncOp::Read
  \see AsyncOp::Open
  \see AsyncOp::Close
  \see AsyncOp::GetResultSize
*/
void AsyncOp::Write(Handle *FileHandle, const void *buffer, unsigned __int64 offset, unsigned __int64 bytes, void (*OpDoneCallback)(AsyncOp *), void *context, int priority)
{
    __lwsync(); // read barrier: force mStatus to be pulled from main memory

    EA_ASSERT_MSG(mStatus != OPSTATUS_PENDING,
        "This instance already has an unfinished operation associated with it.");

    mStatus = OPSTATUS_PENDING;
    __lwsync(); // write barrier: mStatus is set before the operation is queued

    mCancelled = false;
    mIsRead = false;
    mDevice = FileHandle->mDevice;
    mPriority = priority;
    mFileHandle = FileHandle;
    mValue = offset;                    // file offset to write at
    mData = const_cast<void *>(buffer); // data to write
    mAmount = bytes;                    // bytes to write
    mTotalBytes = 0;                    // bytes written so far
    mContext = context;
    mCallbackFunc = (OpDoneCallback != NULL) ? OpDoneCallback : DefaultAsyncOpCallback;
    mExecFunc = DoWrite;

    Manager *manager = Manager::GetInstance();
    FileSysProfiler *profiler = manager->GetEventProfiler();

    if (profiler != NULL)
    {
        ProfilerEventReadStruct read_info(reinterpret_cast<int>(mFileHandle), mValue, mAmount, mData);
        profiler->Callback(ProfilerEventWrite, mDevice->GetDriver()->GetName(), &read_info,
                           manager->GetEventProfilerContext());
    }

    mDevice->InsertOp(this);
}


// 0x833D8B98
/**
  \brief Executes a write on the device thread, in one driver call.
  \param op  The operation scheduled by Write.
  \return    OPSTATUS_COMPLETE.
*/
AsyncOp::OpStatus AsyncOp::DoWrite(AsyncOp *op)
{
    // Seek to the correct location; the driver only needs to handle seeks from the start of the
    // file, the operation keeps track of the position (mValue).
    op->mFileHandle->mpParentFile->mOffset = op->mFileHandle->mDriver->Seek(
        op->mFileHandle->mDevFileHandle, op->mValue, DeviceDriver::FSEEK_BEGIN,
        op->mFileHandle->mpParentFile->mDevice->GetDriver(), op->mFileHandle->mpParentFile->mDevFileHandle);

    // mAmount becomes the number of bytes actually written.
    op->mAmount = op->mFileHandle->mDriver->Write(
        op->mFileHandle->mDevFileHandle, op->mData, static_cast<unsigned int>(op->mAmount),
        op->mFileHandle->mpParentFile->mDevice->GetDriver(), op->mFileHandle->mpParentFile->mDevFileHandle);
    op->mFileHandle->mpParentFile->mOffset += op->mAmount;

    // The write may have extended the file.
    op->mFileHandle->mLength = op->mFileHandle->mDriver->GetSize(op->mFileHandle->mDevFileHandle);
    op->mTotalBytes += op->mAmount;

    Manager *manager = Manager::GetInstance();
    FileSysProfiler *profiler = manager->GetEventProfiler();

    if (profiler != NULL)
    {
        profiler->Callback(ProfilerEventWriteComplete,
                           op->mDevice->GetDriver()->GetName(),
                           &op->mAmount, manager->GetEventProfilerContext());
    }

    return OPSTATUS_COMPLETE;
}





















// 0x833DD230
/**
  \brief Changes the priority of a scheduled operation.

  This is normally used to boost the priority of an operation that has been pending for a long
  time whose urgency has increased. The device moves the operation in its queue; an operation that
  is no longer queued keeps its place.

  This function is NOT re-entrant. DO NOT CALL FROM MULTIPLE THREADS without synchronization or it
  will deadlock.

  \param priority  New priority for this operation.
  \see AsyncOp::GetPriority
*/
void AsyncOp::SetPriority(int priority)
{
    // Only a scheduled operation is on a device queue.
    EA_ASSERT_MSG(mDevice != NULL,
        "No device is associated with this operation.");

    if (mPriority != priority)
    {
        // If the device is virtual, it will actually be on the NULL
        // devices' queue.  The only time this can happen is if the
        // operation is an open and the file path specified a virtual
        // device name.  Any other operation would be on the parent
        // files' physical device queue
        Device *device = !mDevice->IsVirtual() ?
            mDevice : Manager::GetInstance()->mNullDevice;

        device->ChangeOpPriority(this, priority);
    }
}



// 0x833DA8B8
/**
  \brief Cancels a pending operation. If the operation is already completed or executing, the
         cancel is ignored.
*/
void AsyncOp::Cancel()
{
    EA_ASSERT_MSG(mDevice != NULL,
        "No device is associated with this operation.");

    __lwsync(); // read barrier: force mStatus to be pulled from main memory

    if (mStatus == OPSTATUS_PENDING)
    {
        // If the device is virtual, it will actually be on the NULL
        // devices' queue.  The only time this can happen is if the
        // operation is an open and the file path specified a virtual
        // device name.  Any other operation would be on the parent
        // files' physical device queue
        Device *device = !mDevice->IsVirtual() ?
            mDevice : Manager::GetInstance()->mNullDevice;

        device->RemoveOp(this);
    }
}








// 0x833D8CD0
/**
  \brief Returns the current status of the operation, optionally blocking the calling thread until
         the operation completes.

  A note about using blocking behaviour: try to structure your loads so that the CPU is always
  busy doing something other than waiting for a file request to complete.

  This function is NOT re-entrant. DO NOT CALL FROM MULTIPLE THREADS without synchronization or it
  will deadlock.

  \param timeoutAbsolute  Absolute time until which to wait for completion; kTimeoutImmediate
                          does not wait, kTimeoutNone waits until the operation completes.
  \return                 The status of the operation.
*/
AsyncOp::OpStatus AsyncOp::GetStatus(const EA::Thread::ThreadTime &timeoutAbsolute)
{
    __lwsync(); // read barrier: force mStatus to be pulled from main memory

    // Check that an operation has actually been started.
    EA_ASSERT_MSG(mStatus != OPSTATUS_NEW, "No operation started yet");
    EA_ASSERT_MSG(mDevice != NULL,
        "No device is associated with this operation\n");

    if (timeoutAbsolute != EA::Thread::kTimeoutImmediate)
    {
        // If the device is virtual, it will actually be on the NULL
        // devices' queue.  The only time this can happen is if the
        // operation is an open and the file path specified a virtual
        // device name.  Any other operation would be on the parent
        // files' physical device queue
        Device *device = !mDevice->IsVirtual() ?
            mDevice : Manager::GetInstance()->mNullDevice;

        device->Wait(this, timeoutAbsolute);
    }

    __lwsync(); // read barrier: force mStatus to be pulled from main memory
    return mStatus;
}










// 0x833D8DC0
/**
  \brief Gets the result of an Open, blocking until the operation completes.

  The result remains valid until the next operation is started. Use GetStatus to poll for
  completion instead. This function is NOT re-entrant. DO NOT CALL FROM MULTIPLE THREADS without
  synchronization or it will deadlock.

  \return  The handle of the file, which must be closed with Close when it is no longer needed;
           NULL if the file could not be opened.
*/
Handle *AsyncOp::GetResultHandle() const
{
    // Waiting needs the device the operation was queued on: an operation must have been
    // scheduled.
    EA_ASSERT_MSG(mDevice != NULL, "Internal FileSys Error");

    Device *device = !mDevice->IsVirtual() ?
        mDevice : Manager::GetInstance()->mNullDevice;

    device->Wait(this, EA::Thread::kTimeoutNone);

    return mFileHandle;
}











// 0x833D8E68
/**
  \brief Gets the result of a Read or Write, blocking until the operation completes.

  The result remains valid until the next operation is started. Use GetStatus to poll for
  completion instead. This function is NOT re-entrant. DO NOT CALL FROM MULTIPLE THREADS without
  synchronization or it will deadlock.

  \return  The number of bytes actually read or written. This may be fewer than were asked for,
           if the end of the file was found or if the disk was full.
*/
unsigned __int64 AsyncOp::GetResultSize() const
{
    // If the device is virtual, the operation is on the NULL device's queue (see SetPriority).
    Device *device = !mDevice->IsVirtual() ?
        mDevice : Manager::GetInstance()->mNullDevice;

    device->Wait(this, EA::Thread::kTimeoutNone);

    return mTotalBytes;
}

} // namespace filesys
} // namespace core
} // namespace rw
