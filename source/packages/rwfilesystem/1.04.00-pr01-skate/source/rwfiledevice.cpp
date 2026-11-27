// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements rw::core::filesys::Device (the thread and operation queue of a device driver) and
/// the DeviceDriver constructor.
/// The functions with asserts sit on the lines the binary passes as __LINE__ (#line).

#include "private_rwdevice.h"
#include "private_rwhandle.h"
#include "rw/core/filesys/detail/list_inlines.h"
#include "rw/core/filesys/device.h"
#include "eaassert/eaassert.h"

#include <string.h>

namespace rw {
namespace core {
namespace filesys {

// The size of DeviceDriver::mDeviceName, terminator included (MAX_DEVICE_NAME_LENGTH of
// rwfilesystem's device.h; the asserts name it).
const unsigned int MAX_DEVICE_NAME_LENGTH = 16;

// 0x833D6378
/**
  \brief Constructs a driver for the device with the given name.
  \param name  The device name, with its colon (for example "game:"); at most 15 characters.
*/
#line 19
DeviceDriver::DeviceDriver(const char *name)
{
    EA_ASSERT_MSG(strlen(name) < MAX_DEVICE_NAME_LENGTH, "This device name is too long.  The maximum device name is 14 characters, plus a colon");
    strcpy(mDeviceName, name);
}

// 0x833D90B0
/**
  \brief Constructs a device for a driver. The device is started (Start) when the first
         operation is queued on it.
  \param driver  The driver the device runs.
  \param flags   Manager::DeviceFlags: DEVICEFLAG_TYPE_VIRTUAL for a device without a thread.
*/
Device::Device(DeviceDriver *driver, unsigned int flags)
    : mRunning(false),
      mTerminate(false),
      mIsVirtual((flags & Manager::DEVICEFLAG_TYPE_VIRTUAL) == Manager::DEVICEFLAG_TYPE_VIRTUAL),
      mAsyncOpList(),
      mMutex(),
      mOpAdded(),
      mThread(),
      mOpCompletedMutex(),
      mOpCompleted(),
      mDriver(driver),
      mLastReadLoc(0)
{
}

// 0x833D9148
/**
  \brief Destroys the device: stops its thread, if it runs one, and restores the driver.
*/
Device::~Device()
{
    if (mRunning)
    {
        // Tell the device thread to shut down.
        if (!mIsVirtual)
        {
            mTerminate = true;
            mOpAdded.Signal();

            // Block until the device thread has terminated.
            while (mRunning)
                EA::Thread::ThreadSleep(1);
        }

        mDriver->Restore();
    }

    mDriver = NULL;
}

// 0x833DC520
/**
  \brief Initializes the driver and starts the device: a virtual device is only marked as
         running; otherwise the device thread is started and this waits until it runs.
*/
void Device::Start()
{
    // The driver's result is not checked.
    mDriver->Init();

    if (mIsVirtual)
    {
        // A virtual device has no thread or thread synchronization objects: just mark the
        // device as running.
        mRunning = true;
    }
    else
    {
        mThread.Begin(ThreadEntry, this, &Manager::GetInstance()->GetThreadParameters());

        // The thread sets mRunning when it starts.
        while (!mRunning)
            EA::Thread::ThreadSleep(1);
    }
}

// 0x833DC5D0
/**
  \brief Queues an operation, starting the device if it is not running yet. The queue is sorted
         by priority (highest first); with the READ_SCHEDULE_POLICY_SORTED policy, reads of equal
         priority are also sorted by their location on the device. The device thread is woken.
  \param Op  The operation.
*/
#line 91
void Device::InsertOp(AsyncOp *Op)
{
    // Operations cannot be inserted into the queue of a virtual device (it has no thread).

    EA_ASSERT_MSG(!mIsVirtual, "Illegal virtual device call");

    mMutex.Lock();

    if (!mRunning)
        Start();

    AsyncOp *prev = NULL;
    unsigned __int64 opLocation = 0;
    if (Op->mIsRead)
    {
        // Computed once before the iteration, even though it may not be needed.
        opLocation = mDriver->QueryLocation(Op->mFileHandle->mDevFileHandle) + Op->mValue;
    }

    // Find the operation to insert the new one after.
    detail::ListSingleIterator<AsyncOp> Itr = mAsyncOpList.Begin();
    for (; *Itr != NULL; ++Itr)
    {
        // A higher priority than this operation's: insert before it.
        if (Op->GetPriority() > (*Itr)->GetPriority())
            break;

        // Two reads of equal priority with sorted reads: insert before the one located after the
        // new operation.
        if (Op->GetPriority() == (*Itr)->GetPriority()
            && Manager::GetInstance()->GetReadSchedulePolicy() == Manager::READ_SCHEDULE_POLICY_SORTED
            && Op->mIsRead && (*Itr)->mIsRead
            && opLocation < mDriver->QueryLocation((*Itr)->mFileHandle->mDevFileHandle) + (*Itr)->mValue)
            break;

        prev = *Itr;
    }

    mAsyncOpList.InsertAfter(prev, Op);

    mMutex.Unlock();
    mOpAdded.Signal();
}

// 0x833DC7A0
/**
  \brief Changes the priority of a queued operation and moves it to its new place in the queue.
         An operation no longer queued (being executed or done) is left alone.
  \param op           The operation.
  \param newpriority  Its new priority.
*/
#line 165
void Device::ChangeOpPriority(AsyncOp *op, int newpriority)
{
    // A virtual device has no queue: it is not possible to change any priorities of
    // operations on it.

    EA_ASSERT_MSG(!mIsVirtual, "Illegal virtual device call");
    mMutex.Lock();

    if (mAsyncOpList.Remove(op, NULL))
    {
        op->mPriority = newpriority;
        InsertOp(op);
    }

    mMutex.Unlock();
}

// 0x833D9240
/**
  \brief Removes an operation from the queue: if it was still queued, its status becomes
         OPSTATUS_CANCELLED and its callback is called.
  \param op  The operation.
*/
#line 183
void Device::RemoveOp(AsyncOp *op)
{
    // A virtual device has no queue.

    EA_ASSERT_MSG(!mIsVirtual, "Illegal virtual device call");
    mMutex.Lock();

    if (mAsyncOpList.Remove(op, NULL))
    {
        op->mStatus = AsyncOp::OPSTATUS_CANCELLED;
        __lwsync(); // write barrier: the status is visible before the callback runs
        op->mCallbackFunc(op);
    }

    mMutex.Unlock();
}

// 0x833D6448
/**
  \brief Compares two strings ignoring case (ASCII letters only).
  \return 0 if the strings are equal, 1 if s1 sorts after s2, -1 if before.
*/
// Forced inline: the binary expands it in GetInstance (the compiler does not inline it there by
// itself) and still has this out-of-line copy.
static __forceinline int StringNoCaseCompare(const char *s1, const char *s2)
{
    char c1;
    char c2;

    do
    {
        c1 = *s1++;
        c2 = *s2++;

        // Only a pair of letters of different case is folded (c1 to the case of c2).
        if (c1 >= 'A' && c1 <= 'Z' && c2 >= 'a' && c2 <= 'z')
            c1 += 'a' - 'A';
        else if (c1 >= 'a' && c1 <= 'z' && c2 >= 'A' && c2 <= 'Z')
            c1 -= 'a' - 'A';
    }
    while (c1 != 0 && c2 != 0 && c1 == c2);

    if (c1 > c2)
        return 1;
    else if (c1 < c2)
        return -1;
    return 0;
}

// 0x833DA960
/**
  \brief Returns the device of a path. The returned device may be virtual or physical; for a path
         that names no device, it is the null device, which subsequently causes each device to be
         checked.
  \param FilePath                  The path the caller passed to the library: relative, absolute
                                   or fully-qualified.
  \param fullyQualifiedPathBuffer  An optional buffer that receives the fully-qualified path:
                                   unless FilePath names a device, the Manager's current working
                                   directory (Manager::SetCWD) is prepended. Cannot alias FilePath.
  \return                          The device to execute the operation on.
*/
#line 239
Device *Device::GetInstance(const char *FilePath, char *fullyQualifiedPathBuffer)
{

    EA_ASSERT_MSG(Manager::GetInstance() != 0, "FileSys library must be initalized with rw::core::filesys::Init before any file operations are done.");

    EA_ASSERT(FilePath != fullyQualifiedPathBuffer);

    const char *localPathBuffer = fullyQualifiedPathBuffer;

    if (fullyQualifiedPathBuffer != NULL)
    {
        // The caller supplied a buffer for the fully-qualified name, so we may need to prepend
        // the current directory or its device to FilePath, if it does not name a device already.

        if (strchr(FilePath, ':') == NULL)
        {
            // No device was specified in the path, so prepend the current directory.

            strcpy(fullyQualifiedPathBuffer, Manager::GetInstance()->GetCWD());

            char *path = strchr(fullyQualifiedPathBuffer, ':');

            // Skip over any .\ or ./ at the start of the path.
            if (*FilePath == '.' && (FilePath[1] == '/' || FilePath[1] == '\\'))
            {
                FilePath += 2;
            }

            if (*FilePath != '/' && *FilePath != '\\')
            {
                // FilePath is relative to the current directory, so insert a directory
                // separator character.
                strcat(fullyQualifiedPathBuffer, "/");
            }
            else
            {
                // FilePath starts with a directory separator character, so only use the
                // device of the current directory instead of the full path.
                *(path + 1) = '\0';
            }

            strcat(fullyQualifiedPathBuffer, FilePath);
        }
        else
        {
            // The source path is already fully-qualified, so just copy it to the destination
            // buffer.
            strcpy(fullyQualifiedPathBuffer, FilePath);
        }
    }
    else
    {
        // Just use the FilePath string as it is; do not prepend a device or the current
        // directory to it. This code path is taken from functions such as Open or Exists.

        localPathBuffer = FilePath;
    }

    char devname[MAX_DEVICE_NAME_LENGTH];
    memset(devname, 0, sizeof(devname));

    const char *fn = strchr(localPathBuffer, ':');

    Device *dev = NULL;

    // If the name has a device identifier in it (delimited by a colon), return that device.
    if (fn != 0)
    {
        strncpy(devname, localPathBuffer, static_cast<unsigned int>((fn - localPathBuffer) + 1));
    }

    if (devname[0] != '\0')
    {
        detail::ListSingleIterator<Device> I;
        for (I = Manager::GetInstance()->mDeviceList.Begin(); *I != NULL && (*I)->mDriver != NULL; ++I)
        {
            if (StringNoCaseCompare((*I)->mDriver->GetName(), devname) == 0)
            {
                dev = *I;
                break;
            }
        }

        // The search stops at the first device that has no driver any more.
        //
        // It is an unrecoverable error if we ever get here - it means that the user is trying to
        // open a file on a device which has no driver, which will lead to a crash at some future
        // point.

        EA_ASSERT_FORMATTED(dev != NULL, ("A device with name %s is not registered with the File System Manager.  Install a driver for this device with rw::core::filesys::RegisterDevice.", devname));
    }
    else
    {
        // Otherwise we don't know what device we're going to be on, so use the null pseudo
        // device (all devices will be checked).
        dev = Manager::GetInstance()->mNullDevice;
    }

    return dev;
}

// 0x833D6500
/**
  \brief Blocks until an operation queued on this device has completed (its status is no longer
         OPSTATUS_PENDING) or the timeout has passed. The waiting thread wakes each time any
         operation of the device completes.
  \param op               The operation.
  \param timeoutAbsolute  The absolute time to give up at (EA::Thread::kTimeoutNone: never).
*/
#line 345
void Device::Wait(const AsyncOp *op, const EA::Thread::ThreadTime &timeoutAbsolute)
{
    // It is illegal to try to wait for an operation on a virtual device: it has no thread and
    // no queue.

    EA_ASSERT_MSG(!mIsVirtual, "Illegal virtual device call");

    mOpCompletedMutex.Lock();
    __lwsync(); // read barrier: pull mStatus from main memory

    while (op->mStatus == AsyncOp::OPSTATUS_PENDING && timeoutAbsolute > EA::Thread::GetThreadTime())
    {
        mOpCompleted.Wait(&mOpCompletedMutex, timeoutAbsolute);
        __lwsync(); // read barrier
    }

    mOpCompletedMutex.Unlock();
}

// 0x833DC228
/**
  \brief The entry point of the device thread: executes the queued operations one at a time
         until the device is terminated. An operation whose execution function returns
         OPSTATUS_PENDING (a large read done in pieces) is not complete yet; for the others the
         status is set, the callback is called and the threads waiting in Wait are woken.
  \param Param  The Device.
  \return       0.
*/
#line 364
int Device::ThreadEntry(void *Param)
{
    Device *pDev = static_cast<Device *>(Param);

    // Virtual devices do not have threads.

    EA_ASSERT_MSG(!pDev->IsVirtual(), "Illegal virtual device call");

    pDev->mRunning = true;
    pDev->mMutex.Lock();

    do
    {
        // Get the next job off the pending list.
        AsyncOp *op = pDev->mAsyncOpList.Pop();

        if (op != NULL)
        {
            // See if there is a better operation to execute.
            op = pDev->CheckForOptimalReadOp(op);

            // There is a job to do, so execute it, with the queue unlocked.
            pDev->mMutex.Unlock();

            AsyncOp::OpStatus newstatus = op->mExecFunc(op);

            // Large read operations are done in pieces: see if the execution function actually
            // completed the request.
            if (newstatus != AsyncOp::OPSTATUS_PENDING)
            {
                pDev->mOpCompletedMutex.Lock();

                // The callback is read first: the operation may be destroyed any time after
                // mStatus is changed. It is still safe to call the callback: if the caller waits
                // for it, the operation is still valid when it is called.
                void (*pCallback)(AsyncOp *) = op->mCallbackFunc;
                op->mStatus = newstatus;

                // Flush the new mStatus out to main memory, so that the other threads see the
                // operation as complete.
                __lwsync();

                pCallback(op);

                // Any threads blocking in Device::Wait wake up and see whether the operation they
                // are waiting for has completed.
                pDev->mOpCompleted.Signal(true);
                pDev->mOpCompletedMutex.Unlock();
            }

            pDev->mMutex.Lock();
        }
        else
        {
            // Nothing to do: wait for an operation to be queued.
            if (pDev->mOpAdded.Wait(&pDev->mMutex) != EA::Thread::Condition::kResultOK)
                break;
        }
    }
    while (!pDev->mTerminate);

    pDev->mMutex.Unlock();

    pDev->mRunning = false;
    return 0;
}

// 0x833DACA0
/**
  \brief Picks the read to execute next. The queue is sorted, but reading in physical order may be
         better than taking its head: when op (just taken off the head) is a read located before
         the last read location, the first read of the same priority located after it is taken
         instead, and op goes back to the head of the queue. Called by the device thread with the
         queue locked.
  \param op  The operation taken off the head of the queue.
  \return    The operation to execute.
*/
AsyncOp *Device::CheckForOptimalReadOp(AsyncOp *op)
{
    if (op->mIsRead
        && Manager::GetInstance()->GetReadSchedulePolicy() == Manager::READ_SCHEDULE_POLICY_SORTED)
    {
        unsigned __int64 opLocation = mDriver->QueryLocation(op->mFileHandle->mDevFileHandle) + op->mValue;

        // If op is located after the last read location, just use it.
        if (mLastReadLoc != 0 && opLocation < mLastReadLoc)
        {
            // Search the queue for the first read that is located after the last read location.
            AsyncOp *prev = NULL;
            detail::ListSingleIterator<AsyncOp> Itr;
            unsigned __int64 thisOpLocation = 0;
            bool bFoundABetterOp = false;

            for (Itr = mAsyncOpList.Begin(); *Itr != NULL; ++Itr)
            {
                // Stop at an operation that is not a read or that has a different priority.
                if (!(*Itr)->mIsRead || (*Itr)->mPriority != op->mPriority)
                    break;

                thisOpLocation = mDriver->QueryLocation((*Itr)->mFileHandle->mDevFileHandle) + (*Itr)->mValue;

                if (mLastReadLoc < thisOpLocation)
                {
                    // The queue is sorted in physical order: this is the best operation to
                    // execute.
                    bFoundABetterOp = true;
                    break;
                }

                prev = *Itr;
            }

            if (bFoundABetterOp)
            {
                // Push op back onto the head of the queue, then take the better one out of it.
                mAsyncOpList.Push(op);
                op = *Itr;
                opLocation = thisOpLocation;
                mAsyncOpList.Remove(op, prev);
            }
        }

        // Store the last read location, to choose the right read next time.
        mLastReadLoc = opLocation;
    }

    return op;
}

} // namespace filesys
} // namespace core
} // namespace rw
