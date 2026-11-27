// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::filesys::Device, the execution thread and operation queue of one device driver.

#ifndef SOURCE_PRIVATE_RWDEVICE_H
#define SOURCE_PRIVATE_RWDEVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/filesys/manager.h"
#include "rw/core/filesys/async.h"
#include "eathread/eathread_condition.h"

namespace rw {
namespace core {
namespace filesys {

class DeviceDriver;

/// Device: runs one DeviceDriver on its own thread. AsyncOps on files of the driver are queued by
/// priority (InsertOp); the thread executes them one at a time, signals mOpCompleted and calls the
/// completion callbacks. Devices are on the Manager's device list (GetInstance finds the device of a
/// path).
class Device : public detail::ListNodeS
{
    volatile bool mRunning;
    volatile bool mTerminate;
    bool mIsVirtual;
    detail::ListSingle<AsyncOp> mAsyncOpList;
    EA::Thread::Mutex mMutex;
    EA::Thread::Condition mOpAdded;
    EA::Thread::Thread mThread;
    EA::Thread::Mutex mOpCompletedMutex;
    EA::Thread::Condition mOpCompleted;
    DeviceDriver *mDriver;
    unsigned __int64 mLastReadLoc;

public:
    Device(DeviceDriver *driver, unsigned int flags);

    ~Device();

    // 0x833D5EC8
    bool IsRunning() const
    {
        return mRunning;
    }

    // 0x833D5ED0
    DeviceDriver *GetDriver() const
    {
        return mDriver;
    }

    // 0x833D5ED8
    EA::Thread::Thread *GetThread()
    {
        return &mThread;
    }

    // 0x833D5EE0
    bool IsVirtual() const
    {
        return mIsVirtual;
    }

    void Start();

    void InsertOp(AsyncOp *Op);

    void ChangeOpPriority(AsyncOp *op, int newpriority);

    void RemoveOp(AsyncOp *op);

    static Device *GetInstance(const char *FilePath, char *fullyQualifiedPathBuffer);

    void Wait(const AsyncOp *op, const unsigned int &timeoutAbsolute);

    static int ThreadEntry(void *Param);

    // 0x833D89B0 (Manager::Allocate inlined)
    static void *operator new(unsigned int size)
    {
        return Manager::Allocate(size);
    }

    // 0x833D89E8 (Manager::Free inlined)
    static void operator delete(void *ptr)
    {
        Manager::Free(ptr);
    }

private:
    AsyncOp *CheckForOptimalReadOp(AsyncOp *op);
};

} // namespace filesys
} // namespace core
} // namespace rw

#endif // SOURCE_PRIVATE_RWDEVICE_H
