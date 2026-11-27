// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements rw::core::filesys::Manager: the singleton, the device list, the search path and the
/// current working directory.
/// The functions with asserts sit on the lines the binary passes as __LINE__ (#line).

#include "private_rwdevice.h"
#include "private_rwnulldriver.h"
#include "rw/core/filesys/detail/list_inlines.h"
#include "rw/core/filesys/device.h"
#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "eabase/eabase.h" // UINT32_MAX

#include <malloc.h> // _alloca
#include <string.h>

namespace rw {
namespace core {
namespace filesys {

// The platform's device drivers, registered by Init after the null device. Defined with the
// drivers in xenon/rwxenondriver.cpp (the unity build includes that file after this one).
extern DeviceDriver *libdevice[3];

Manager *Manager::sInstance;
EA::Allocator::ICoreAllocator *Manager::sAllocator;

// 0x833DC3A8
/**
  \brief Creates the file system manager, the singleton that must exist before any other file
         system call. Init registers the null device and the platform's devices, sets the current
         working directory to D: and makes it the search path.
  \param options  The allocator and the size of the search path.
  \return         The new manager.
*/
#line 46
Manager *Manager::CreateInstance(const Options &options)
{
    EA_ASSERT_MSG(sInstance == NULL, "instance already exists.");

    sAllocator = options.mAllocator;
    sInstance = new Manager(options);
    sInstance->Init();

    return sInstance;
}

// 0x833D6688
/**
  \brief Returns the file system manager.
  \return The manager; asserts if CreateInstance has not been called.
*/
#line 89
Manager *Manager::GetInstance()
{
#line 108
    EA_ASSERT_MSG(sInstance != NULL, "instance does not exist, call Manager::CreateInstance() first.");

    return sInstance;
}

// 0x833DC858
/**
  \brief Shuts down the file system and releases the resources of the manager.
*/
#line 118
void Manager::DestroyInstance()
{
    EA_ASSERT_MSG(sInstance != NULL, "instance does not exist, call Manager::CreateInstance() first.");

    delete sInstance;
    sInstance = NULL;
}

// 0x833D6700
/**
  \brief Allocates memory for the file system, with the allocator given to CreateInstance.
  \param size  The size in bytes.
  \return      The memory (pointer-aligned).
*/
void *Manager::Allocate(unsigned int size)
{
    return sAllocator->Alloc(size, "rw::core::filesystem::Manager::Allocate", EA::Allocator::MEM_TEMP, __alignof(void *), 0);
}

// 0x833D6738
/**
  \brief Frees memory allocated by Allocate.
  \param ptr  The memory.
*/
void Manager::Free(void *ptr)
{
    sAllocator->Free(ptr, 0);
}

// 0x833DADE8
/**
  \brief Returns the thread of the device that a path is on.
  \param filePath  The path.
  \return          The device's thread.
*/
EA::Thread::Thread *Manager::GetThread(const char *filePath) const
{
    return Device::GetInstance(filePath, NULL)->GetThread();
}

// 0x833D9300
/**
  \brief Registers a device driver: creates its device and adds it to the device list.
  \param drv    The driver.
  \param flags  DeviceFlags: DEVICEFLAG_TYPE_VIRTUAL for a device without a thread.
  \return       The new device.
*/
Device *Manager::RegisterDevice(DeviceDriver *drv, unsigned int flags) const
{
    Device *dev = new Device(drv, flags);

    // The device list is the singleton's (the function is const).
    GetInstance()->mDeviceList.Append(dev);

    return dev;
}

// 0x833DAE18
/**
  \brief Unregisters a device: removes it from the device list and destroys it (which stops its
         thread).
  \param dev  The device.
  \return     False if the device was not registered.
*/
bool Manager::UnregisterDevice(Device *dev) const
{
    if (!GetInstance()->mDeviceList.Remove(dev, NULL))
        return false;

    delete dev;
    return true;
}

// 0x833DAEA8
/**
  \brief Sets the search path, the locations searched for files whose path names no device: a
         list of locations separated by ';', each starting with a device name. The path is copied
         into mSearchPath, which is split into the locations in place (mSearchPathInfo).
  \param path  The search path.
*/
#line 257
void Manager::SetSearchPath(const char *path)
{
    EA_ASSERT(path != NULL);

    EA_ASSERT_MSG(strlen(path) < (mMaxSearchPathLength-1), "search path is too long for buffer.  Increase buffer size (filesys::Options.mMaxSearchPathLength)");

    memset(mSearchPath, 0, mMaxSearchPathLength);
    memset(mSearchPathInfo, 0, mMaxSearchLocations * sizeof(SearchPathInfo));
    strcpy(mSearchPath, path);

    // Split the copy at each ';' (the locations stay in mSearchPath, each with its own
    // terminator) and record each location with its device.
    char *next = mSearchPath;
    char *location = next;
    unsigned int pathIndex = 0;
    while (next != NULL)
    {
        next = strchr(next, ';');

        if (next != NULL)
        {
            *next = '\0';

            // Remove a trailing directory separator.
            if (next[-1] == '/' || next[-1] == '\\')
                next[-1] = '\0';

            ++next;
        }

        mSearchPathInfo[pathIndex].mPath = location;
        mSearchPathInfo[pathIndex].mDevice = Device::GetInstance(location, NULL);

        // A location that names no device would go to the null device, and the null device
        // checks the search path: each location must start with a device name (the message
        // names only the first one).

        EA_ASSERT_MSG(mSearchPathInfo[pathIndex].mDevice != NULL, "Error - rw::core::filesys::Manager::SetSearchPath - The first location in the search path must use a device name.  It cannot be a relative path.");

        location = next;
        ++pathIndex;
    }

    // Remove a trailing directory separator from the last location too.
    char *lastLocation = mSearchPathInfo[pathIndex - 1].mPath;
    char *lastChar = lastLocation + strlen(lastLocation) - 1;

    if (*lastChar == '/' || *lastChar == '\\')
        *lastChar = '\0';

    // Checked after the fact: extra locations have already been written past the end.
    EA_ASSERT_MSG(pathIndex <= mMaxSearchLocations, "too many search locations.  Increase number of allocated search locatations (filesys::Options.mMaxSearchLocations)");
}

// 0x833DB140
/**
  \brief Adds a location to the search path.
  \param pszLoc  The location, starting with a device name.
  \param flags   SEARCHPATH_ADD_TO_TAIL or SEARCHPATH_ADD_TO_HEAD.
*/
void Manager::AddSearchLocation(const char *pszLoc, unsigned int flags)
{
    // Join the locations SetSearchPath split mSearchPath into with ';' again. The list ends at a
    // terminator followed by another one (the rest of the buffer is cleared).
    char *p = mSearchPath;

    while (p[1] != '\0')
    {
        while (*p != '\0')
        {
            ++p;
        }

        // A second terminator here is a trailing directory separator SetSearchPath removed.
        // As shipped, the '/' is written one character too far, where the ';' below overwrites it,
        // and the terminator before it stays: the locations after this one are cut off.
        if (p[1] == '\0' && p[2] != '\0')
        {
            *++p = '/';
        }

        *p = ';';
    }

    *p = '\0';

    char *newPath = static_cast<char *>(_alloca(mMaxSearchPathLength));
    memset(newPath, 0, mMaxSearchPathLength);

    if (flags == SEARCHPATH_ADD_TO_TAIL)
    {
        strcpy(newPath, mSearchPath);
        strcat(newPath, ";");
        strcat(newPath, pszLoc);
    }
    else
    {
        strcpy(newPath, pszLoc);
        strcat(newPath, ";");
        strcat(newPath, mSearchPath);
    }

    SetSearchPath(newPath);
}

// 0x833DB338
/**
  \brief Removes a location from the search path.
  \param pszLoc  The location, as it was added (without a trailing directory separator).
  \return        False if the location is not in the search path.
*/
#line 388
bool Manager::RemoveSearchLocation(const char *pszLoc)
{
    // SetSearchPath stored the locations without their trailing directory separators, so a
    // location given with one would never be found: the caller must give it as it was
    // added.

    const char *co = pszLoc + strlen(pszLoc) - 1;

    // Ensure that the location does not end with a directory separator
    // character.
    EA_ASSERT_MSG((*co != '/') && (*co != '\\'), "Do not put a trailing dirsep character on the path");

    // Find the location.
    unsigned int i;
    for (i = 0; i < mMaxSearchLocations; ++i)
    {
        // The rest of mSearchPathInfo is cleared.
        if (mSearchPathInfo[i].mPath == NULL)
            return false;

        if (strcmp(mSearchPathInfo[i].mPath, pszLoc) == 0)
            break;
    }

    if (i == mMaxSearchLocations)
        return false;

    // Join the locations with ';' again (as in AddSearchLocation, with the same flaw).
    char *p = mSearchPath;

    while (p[1] != '\0')
    {
        while (*p != '\0')
        {
            ++p;
        }

        if (p[1] == '\0' && p[2] != '\0')
        {
            *++p = '/';
        }

        *p = ';';
    }

    *p = '\0';

    char *location = strstr(mSearchPath, pszLoc);

    if (location != NULL)
    {
        // Build the search path without the location: the locations before it, then the ones
        // after it (past its ';').
        char *newPath = static_cast<char *>(_alloca(mMaxSearchPathLength));
        memset(newPath, 0, mMaxSearchPathLength);

        unsigned int prefixLength = location - mSearchPath;
        strncpy(newPath, mSearchPath, prefixLength);
        newPath[mMaxSearchPathLength - 1] = '\0';

        const char *rest = location + strlen(pszLoc) + 1;

        if (*rest == '\0' && prefixLength >= 1)
        {
            // It was the last location: remove the ';' before it.
            newPath[prefixLength - 1] = '\0';
        }
        else
        {
            strcat(newPath, rest);
        }

        SetSearchPath(newPath);

        return true;
    }

    return false;
}

// 0x833D6760
/**
  \brief Sets the current working directory, which Device::GetInstance prepends to paths that
         name no device. The string is not copied: it must stay valid.
  \param dirpath  The directory; it must start with a device name.
*/
#line 479
void Manager::SetCWD(const char *dirpath)
{
    // Device::GetInstance takes the device of relative paths from it.
    EA_ASSERT_MSG(strchr(dirpath, ':') != NULL, "The path must include a device specifier");

    mCurrDir = dirpath;
}

// 0x833D67F0
/**
  \brief Sets the profiler the file system reports its events to.
  \param pFileSysProfiler  The profiler (NULL: none).
  \param context           Passed to the profiler with each event.
*/
void Manager::SetEventProfiler(FileSysProfiler *pFileSysProfiler, void *context)
{
    mFileSysProfiler = pFileSysProfiler;
    mFileSysProfilerContext = context;
}

// 0x833D9428
/**
  \brief Constructs the manager: no devices or search path yet (Init), FCFS read scheduling and
         device threads at two levels above the default priority.
  \param options  The sizes of the search path.
*/
Manager::Manager(const Options &options)
    : mDeviceList(),
      mThreadParams(),
      mReadQuantumSize(UINT32_MAX),
      mNullDevice(NULL),
      mSearchPath(NULL),
      mCurrDir(NULL),
      mMaxSearchPathLength(options.mMaxSearchPathLength),
      mMaxSearchLocations(options.mMaxSearchLocations),
      mSearchPathInfo(NULL),
      mReadSchedulePolicy(READ_SCHEDULE_POLICY_FCFS),
      mErrorHandler(NULL),
      mFileSysProfiler(NULL),
      mFileSysProfilerContext(NULL)
#line 541
{

    EA_ASSERT_MSG(options.mMaxSearchLocations != 0, "options.mMaxSearchLocations cannot be 0");

    EA_ASSERT_MSG(options.mMaxSearchPathLength != 0, "options.mMaxSearchPathLength cannot be 0");

    // Increase the priority of the threads created by the file system.
    mThreadParams.mnPriority += 2;
}

// 0x833DB5B8
/**
  \brief Destroys the manager: frees the search path and unregisters (destroys) all devices.
*/
Manager::~Manager()
{
    Free(mSearchPathInfo);
    mSearchPathInfo = NULL;
    Free(mSearchPath);
    mSearchPath = NULL;

    Device *dev = mDeviceList.GetHead();
    while (dev != NULL)
    {
        UnregisterDevice(dev);
        dev = mDeviceList.GetHead();
    }

    mNullDevice = NULL;
}

// 0x833D6800
/**
  \brief Allocates the manager with the file system's allocator.
  \param size  sizeof(Manager).
  \return      The memory.
*/
#line 570
void *Manager::operator new(unsigned int size)
{

    EA_ASSERT_MSG(sizeof(Manager) == size, "new called with incorrect size");

    return Allocate(size);
}

// 0x833D68A8
/**
  \brief Frees the manager's memory.
  \param p  The memory.
*/
void Manager::operator delete(void *p)
{
    Free(p);
}

// 0x833DB700
/**
  \brief Allocates the search path buffers, registers the null device and the platform's
         devices, and makes D: the current working directory and the search path.
*/
void Manager::Init()
{
    mSearchPath = static_cast<char *>(Allocate(mMaxSearchPathLength));
    mSearchPathInfo = static_cast<SearchPathInfo *>(Allocate(mMaxSearchLocations * sizeof(SearchPathInfo)));

    // The null device comes first: it stands for the paths that name no device.
    mNullDevice = sInstance->RegisterDevice(&NullFileDriverInst, DEVICEFLAG_TYPE_PHYSICAL);

    for (int i = 0; i < static_cast<int>(sizeof(libdevice) / sizeof(libdevice[0])); ++i)
        RegisterDevice(libdevice[i], DEVICEFLAG_TYPE_PHYSICAL);

    // D: is the game's own directory (the DVD).
    mCurrDir = "D:";
    SetSearchPath(mCurrDir);
}

} // namespace filesys
} // namespace core
} // namespace rw
