// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements rw::core::filesys::Handle: opening a file on its device, or on each location of the
/// search path for a path that names no device.
/// The functions with asserts sit on the lines the binary passes as __LINE__ (#line).

#include "private_rwdevice.h"
#include "private_rwhandle.h"
#include "rw/core/filesys/device.h"
#include "eaassert/eaassert.h"

#include <stdio.h>
#include <string.h>

namespace rw {
namespace core {
namespace filesys {

// 0x833DC910
/**
  \brief Opens a file. Since this is a constructor, it cannot return a failed value: the open
         failed when mDevFileHandle is NULL, and the Handle object should then be deleted.

  On the null device (a path without a device name) the file is searched for at each location
  of the search path, in order; a path that starts with a directory separator is opened from the
  root of each location's device instead. The device of the handle is that of the parent file
  when the driver opened the file inside another one (a virtual device).

  \param filename   The path.
  \param modeflags  AsyncOp::OpenFlags.
  \param device     The device of the path (Device::GetInstance).
*/
Handle::Handle(const char *filename, unsigned int modeflags, Device *device)
    : mpParentFile(NULL),
      mDevFileHandle(NULL),
      mDevice(device),
      mDriver(device->GetDriver()),
      mLength(0),
      mOffset(0)
#line 33
{
    // skip over any .\ or ./ at the start of the path.
    if (*filename == '.' && ((*(filename + 1) == '/') || (*(filename + 1) == '\\')))
    {
        filename += 2;
    }

    Handle *ParentFileHandle = NULL;

    if (device == Manager::GetInstance()->mNullDevice)
    {
        // search for the file on all devices of the search path
        for (unsigned int i = 0; i < Manager::GetInstance()->mMaxSearchLocations; ++i)
        {
            const Manager::SearchPathInfo &info = Manager::GetInstance()->mSearchPathInfo[i];
            const char *sp = info.mPath;
            device = info.mDevice;

            // the rest of the search path is empty
            if (sp == NULL)
                break;

#line 74
            EA_ASSERT_MSG(device != Manager::GetInstance()->mNullDevice, "unknown device in search path");

            // Start the device if it isn't already started. This might be necessary if the user
            // has registered the device but not used it yet.
            if (!device->IsRunning())
                device->Start();

            char fullname[FILESYS_MAX_PATH];

            // drivers are responsible for converting directory separator characters to the
            // correct character
            if ((*filename == '\\') || (*filename == '/'))
            {
                // The file name begins with a directory separator character, so search this
                // device from the root.
                strcpy(fullname, filename);
            }
            else
            {
                // the file path is relative; append the name to this search location
                sprintf(fullname, "%s/%s", sp, filename);
            }

            mDevFileHandle = device->GetDriver()->Open(fullname, modeflags, &ParentFileHandle);

            // this file has been found at this location.
            if (mDevFileHandle != NULL)
                break;
        }
    }
    else
    {
        // The file name has a device specifier on it, so only check that device.
        mDevFileHandle = device->GetDriver()->Open(filename, modeflags, &ParentFileHandle);
    }

    if (mDevFileHandle != NULL)
    {
        // update the device and driver for this file handle
        mDevice = device;
        mDriver = device->GetDriver();
        mLength = mDriver->GetSize(mDevFileHandle);

        mpParentFile = this;

        if (ParentFileHandle != NULL)
        {
            // The driver set the ParentFileHandle: this file is contained in another file. We
            // have to remember the parent handle, so the virtual device knows the physical file
            // to read from, and the device thread is the parent's. The mDriver member stays with
            // the virtual device.
            mpParentFile = ParentFileHandle;
            mDevice = mpParentFile->mDevice;
        }
    }
}

// 0x833D68D0
/**
  \brief Closes the file, if it is open.
*/
Handle::~Handle()
{
    if (mDevFileHandle != NULL)
    {
        mDriver->Close(mDevFileHandle);
    }

    mpParentFile = NULL;
    mDevFileHandle = NULL;
    mDevice = NULL;
    mDriver = NULL;
}

} // namespace filesys
} // namespace core
} // namespace rw
