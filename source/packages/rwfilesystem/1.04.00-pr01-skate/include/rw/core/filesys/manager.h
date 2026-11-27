// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::filesys::Manager, the file system's singleton controller (devices, search path, current
/// directory, read scheduling, error handler), and the Options it is created with.

#ifndef RW_CORE_FILESYS_MANAGER_H
#define RW_CORE_FILESYS_MANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/filesys/detail/list.h"
#include "eathread/eathread_thread.h" // EA::Thread::Thread, ThreadParameters

namespace EA {
namespace Allocator {
class ICoreAllocator;
}
}

namespace rw {
namespace core {
namespace debug {
class Channel;
}

namespace filesys {

class Device;
class DeviceDriver;
class FileSysProfiler;
struct Options;

/// The longest path the file system handles, terminator included (the reference declares it in
/// rw/core/filesys/constants.h, which manager.h includes).
const int FILESYS_MAX_PATH = 256;

/// The file system's singleton controller (CreateInstance/GetInstance): registers the devices,
/// resolves paths through the search path and the current directory, and holds the parameters of
/// the device threads, the read scheduling policy, the error handler and the event profiler.
class Manager
{
    typedef bool (*ErrorHandler)(int, int, const char *, const char *);
public:
    enum DeviceFlags
    {
        DEVICEFLAG_TYPE_PHYSICAL = 0,
        DEVICEFLAG_TYPE_VIRTUAL = 1,
    };

    enum SearchPathFlags
    {
        SEARCHPATH_ADD_TO_TAIL = 0,
        SEARCHPATH_ADD_TO_HEAD = 1,
    };

    enum ReadSchedulePolicy
    {
        READ_SCHEDULE_POLICY_FCFS = 0,
        READ_SCHEDULE_POLICY_SORTED = 1,
    };

    /// One location of the search path: the path and the device it is on.
    struct SearchPathInfo
    {
        char *mPath;
        Device *mDevice;
    };

private:
    static Manager *sInstance;
    static EA::Allocator::ICoreAllocator *sAllocator;
    detail::ListSingle<Device> mDeviceList;
    EA::Thread::ThreadParameters mThreadParams;
    unsigned int mReadQuantumSize;
    Device *mNullDevice;
    char *mSearchPath;
    const char *mCurrDir;
    unsigned int mMaxSearchPathLength;
    unsigned int mMaxSearchLocations;
    Manager::SearchPathInfo *mSearchPathInfo;
    Manager::ReadSchedulePolicy mReadSchedulePolicy;
    bool (*mErrorHandler)(int, int, const char *, const char *);
    FileSysProfiler *mFileSysProfiler;
    void *mFileSysProfilerContext;

public:
    static Manager *CreateInstance(const Options &options);

    static Manager *GetInstance();

    static void DestroyInstance();

    static bool IsInitialized();

    static void *Allocate(unsigned int size);

    static void Free(void *ptr);

    /// Sets the parameters the device threads are started with.
    // 0x83732990
    void SetThreadParameters(const EA::Thread::ThreadParameters &tp)
    {
        mThreadParams = tp;
    }

    // 0x833D5E88
    const EA::Thread::ThreadParameters &GetThreadParameters() const
    {
        return mThreadParams;
    }

    EA::Thread::Thread *GetThread(const char *filePath) const;

    // 0x833D5E90
    bool (*GetErrorHandler())(int, int, const char *, const char *)
    {
        return mErrorHandler;
    }

    void SetErrorHandler(bool (*)(int, int, const char *, const char *));

    Device *RegisterDevice(DeviceDriver *drv, unsigned int flags) const;

    bool UnregisterDevice(Device *dev) const;

    void SetSearchPath(const char *path);

    void AddSearchLocation(const char *pszLoc, unsigned int flags);

    bool RemoveSearchLocation(const char *pszLoc);

    void SetCWD(const char *dirpath);

    // 0x833D5E98
    const char *GetCWD() const
    {
        return mCurrDir;
    }

    void SetReadSchedulePolicy(Manager::ReadSchedulePolicy);

    // 0x833D5EA0
    Manager::ReadSchedulePolicy GetReadSchedulePolicy() const
    {
        return mReadSchedulePolicy;
    }

    void SetEventProfiler(FileSysProfiler *pFileSysProfiler, void *context);

    // 0x833D5EA8
    FileSysProfiler *GetEventProfiler() const
    {
        return mFileSysProfiler;
    }

    // 0x833D5EB0
    void *GetEventProfilerContext() const
    {
        return mFileSysProfilerContext;
    }

    void SetReadQuantumSize(unsigned int);

    // 0x833D5EB8
    unsigned int GetReadQuantumSize() const
    {
        return mReadQuantumSize;
    }

    // 0x833B7E38
    static EA::Allocator::ICoreAllocator *GetAllocator()
    {
        return Manager::sAllocator;
    }

private:
    Manager(const Options &options);

    ~Manager();

    static void *operator new(unsigned int size);

    static void operator delete(void *p);

    void Init();

    // These read the device list, the null device and the search path directly (this version has
    // no accessors).
    friend class AsyncOp;
    friend class Device;
    friend class Handle;
    friend class DirectoryEntry;
};

/// How Manager::CreateInstance sets up the file system: the size of the search path and the
/// allocator the file system uses.
struct Options
{
    unsigned int mMaxSearchLocations;
    unsigned int mMaxSearchPathLength;
    EA::Allocator::ICoreAllocator *mAllocator;

    Options(rw::core::debug::Channel *, EA::Allocator::ICoreAllocator *, unsigned int, unsigned int);

    Options(rw::core::debug::Channel *, EA::Allocator::ICoreAllocator *);

    /// Default sizes: 2 search locations, a 1024-character search path.
    // 0x83732978
    Options(EA::Allocator::ICoreAllocator *allocator)
    : mMaxSearchLocations(2),
      mMaxSearchPathLength(1024),
      mAllocator(allocator)
    {
    }
};

} // namespace filesys
} // namespace core
} // namespace rw

#endif // RW_CORE_FILESYS_MANAGER_H
