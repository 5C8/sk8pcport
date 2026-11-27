// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Channel class implementation: named debug outputs that send their messages to devices.
#include "rw/core/debug/channel.h"
#include "rw/core/debug/device.h"
#include "rw/core/resource/resourceallocator.h"
#include <string.h>
namespace rw {
namespace core {
namespace debug {
/** \brief debug Channel new operator: allocates from the debug Manager's allocator.
    \param nsize size of the block to allocate. */
// 0x833C9F28
void *Channel::operator new(unsigned int nsize)
{
    rw::IResourceAllocator *allocator = Manager::GetAllocator();

    // Manager::CreateInstance() gives the debug system its allocator.
    rwASSERTM(allocator != 0,
        ("Set the debug Manager allocator (using Manager::CreateInstance()) before creating "
         "any debug channels"));

    // 4 is the alignment: sizeof(uint32_t), written as a number to avoid 64 bit safety warnings.
    return allocator->Allocate(ResourceDescriptor(nsize, 4),
        RW_RESOURCE_ALLOCATION_DESC("rw::core::debug::Channel")).GetMemoryResource();
}

/** \brief debug Channel delete operator: gives the block back to the debug Manager's allocator.
    \param p pointer to block to free. */
// 0x833C0A00
void Channel::operator delete(void *p)
{
    rw::IResourceAllocator *allocator = Manager::GetAllocator();

    // The channel goes back to the allocator operator new took it from.
    rwASSERTM(allocator != 0,
        ("debug Manager has no allocator."));

    if (p != NULL)
        allocator->Free(p);
}

/**
  \brief debug Channel constructor: registers the channel with the Manager.
  \param name name of the channel.
  \param device default device associated with this channel. This can be NULL in which case
  the channel is effectively disabled until a device is added using \e AddDevice().
  \param flags Device::FLAG_THREADSAFE for a thread-safe channel.
*/
// 0x833C9FD0
Channel::Channel(const char *name, Device *device, unsigned int flags) :
    mDeviceCount(0),
    mIndex(0),
    mEnabled(true),
    mHaveInfo(false),
    mFileName(NULL),
    mLine(0),
    mCriticalSection(),
    mPrintOpts()
{
    strncpy(mName, name, MAXNAMELEN);

    Manager::GetInstance()->RegisterChannel(this);
    mPrintOpts = Manager::GetInstance()->GetDefaultPrintOpts();

    // If the caller asked for a thread-safe channel,
    // create a critical section now.
    if (flags & Device::FLAG_THREADSAFE)
    {
        mCriticalSection.Create();
    }

    for (unsigned int i = 0; i < MAXDEVICES; i++)
        mDeviceList[i] = NULL;

    if (device != NULL)
        AddDevice(device);
}

/**
  \brief debug Channel destructor.

  Unregisters the channel from the Manager, and destroys its critical section if it has
  one.
*/
// 0x833CA0C0
Channel::~Channel()
{
    Manager::GetInstance()->DeleteChannel(this);

    mCriticalSection.Destroy();

    mFileName = NULL;
}

/**
  \brief Channel name accessor.

  The name is the one given to the constructor (MAXNAMELEN characters at most); the
  Manager finds channels by it (Manager::GetChannel, Manager::DisableChannel).
  \return the name of the channel.
*/
// 0x833BB3E8
const char *Channel::GetName() const
{
    return mName;
}


/**
  \brief File name accessor.
  \return the file name set by the caller. (__FILE__)
*/
// 0x833BB3F0
const char *Channel::GetFileName() const
{
    return mFileName;
}

/**
  \brief Line number accessor.
  \return the line number set by the caller. (__LINE__)
*/
// 0x833BB3F8
unsigned int Channel::GetLine() const
{
    return mLine;
}

/**
  \brief set the file name and line number for the current Print operation.

  This function is used by the RWDEBUG_PRINT macro to set the file name and
  line number where the debug print came from. Due to the implementation of
  this macro, it is not possible to pass these directly as parameters to the Print
  function and need to be set separately. Typically, user code will not call
  this function directly unless they are defining their own debug print macros.

  \param fileName name of the file. (__FILE__)
  \param line line number. (__LINE__)
  \sa #rwMESSAGE
*/
// 0x833BB400
void Channel::SetInfo(const char *fileName, unsigned int line)
{
    mFileName = fileName;
    mLine = line;
    mHaveInfo = true;
}

/**
  \brief HaveInfo flag accessor.

  This function is used by the Print function to see if the SetInfo function has
  been called. If so, the file name and line number of the Print are available.
  Typically, user code will not call this function directly unless they are defining
  their own debug print macros.

  \return mHaveInfo member.
  \sa SetInfo
*/
// 0x833BB418
bool Channel::HaveInfo() const
{
    return mHaveInfo;
}

/**
  \brief Get the output options for this channel.
  \return the options.
  \sa PrintOpts
*/
// 0x833BB420
const PrintOpts &Channel::GetPrintOpts() const
{
    return mPrintOpts;
}

/**
  \brief Set the output options for this channel.
  \param opts the options to set.
  \sa PrintOpts
*/
// 0x833C0AB8
void Channel::SetPrintOpts(const PrintOpts &opts)
{
    mCriticalSection.Enter();
    mPrintOpts = opts;
    mCriticalSection.Leave();
}

/**
  \brief Enable debug Channel.
  \sa Disable
*/
// 0x833BB428
void Channel::Enable()
{
    mEnabled = true;
}

/**
  \brief Disable debug Channel: Print, Vprint and OutputData do nothing while the channel
  is disabled.
*/
// 0x833BB438
void Channel::Disable()
{
    mEnabled = false;
}

/**
  \brief Enabled flag accessor.
  \return \e  true: channel enabled, \e  false: channel disabled
  \sa Enable, Disable
*/
// 0x833BB448
bool Channel::IsEnabled() const
{
    return mEnabled;
}

/**
  \brief Add a device to the channel.
  \param device a pointer to the device to add.
  \return \e  true if device successfully added, \e  false if operation failed.
  \sa Device
*/
// 0x833C0B28
bool Channel::AddDevice(Device *device)
{
    mCriticalSection.Enter();

    for (unsigned int i = 0; i < MAXDEVICES; i++)
    {
        if (mDeviceList[i] == 0)
        {
            mDeviceList[i] = device;
            mDeviceCount++;
            mCriticalSection.Leave();

            return true;
        }
    }

    // All MAXDEVICES slots are taken: the device is not added.
    rwCMESSAGE(SYSTEMCHANNEL,
        ("Channel::AddDevice: out of devices, ignored (maximum is %d)", MAXDEVICES));

    mCriticalSection.Leave();

    return false;
}

/**
  \brief Remove device from the channel.
  \param device a pointer to the device to remove
  \return \e  true if device successfully removed, \e  false if operation failed
*/
// 0x833C0C08
bool Channel::RemoveDevice(const Device *device)
{
    mCriticalSection.Enter();

    for (unsigned int i = 0; i < MAXDEVICES; i++)
    {
        if (mDeviceList[i] == device)
        {
            mDeviceList[i] = NULL;
            mDeviceCount--;
            mCriticalSection.Leave();

            return true;
        }
    }

    // The device is not in the list.
    rwCMESSAGE(SYSTEMCHANNEL,
        ("Channel::RemoveDevice: device not found"));

    mCriticalSection.Leave();

    return false;
}

/**
  \brief String output function.
  This function takes \e  printf() style arguments and sends the data to all the
  enabled devices associated with this channel.
  \note avoid calling this function directly, instead use one of the
  #rwMESSAGE, #rwCMESSAGE or #rwABORT macros.
*/
// 0x833CFB50
void Channel::Print(const char *format, ...)
{
    if (!mEnabled || (mDeviceCount == 0))
        return;

    va_list args;
    va_start(args, format);

    Vprint(format, args);

    va_end(args);
    mHaveInfo = false;
}

/**
  \brief Binary data output function.
  This function sends the data to all the enabled devices associated with this
  channel.
  \param data the data to send.
  \param dataLen the size of the data in bytes.
  \note avoid calling this function directly; the channel's critical section is held while
  the devices output the data.
*/
// 0x833C0CE8
void Channel::OutputData(const void *data, unsigned int dataLen)
{
    if (!mEnabled || (mDeviceCount == 0))
        return;

    mCriticalSection.Enter();

    for (unsigned int i = 0; i < MAXDEVICES; i++)
    {
        if ((mDeviceList[i] != NULL) && (mDeviceList[i]->IsEnabled()))
            mDeviceList[i]->OutputData(data, dataLen);
    }

    mCriticalSection.Leave();
}

/**
  \brief Sends a formatted message to all the enabled devices associated with this channel.
  \param format printf style format string
  \param args variable argument list
  \note the channel's critical section is held while the devices print.
*/
// 0x833CA110
void Channel::Vprint(const char *format, va_list args)
{
    if (!mEnabled || (mDeviceCount == 0))
        return;

    mCriticalSection.Enter();

    for (unsigned int i = 0; i < MAXDEVICES; i++)
    {
        if ((mDeviceList[i] != NULL) && (mDeviceList[i]->IsEnabled()))
        {
            mDeviceList[i]->Print(this, format, args);
        }
    }

    mCriticalSection.Leave();
}

/**
  \brief flush all devices associated with this channel.

  Unlike the output functions, it flushes the devices even while the channel is disabled.
*/
// 0x833C0D98
void Channel::Flush()
{
    mCriticalSection.Enter();

    for (unsigned int i = 0; i < MAXDEVICES; i++)
    {
        if ((mDeviceList[i] != NULL) && (mDeviceList[i]->IsEnabled()))
            mDeviceList[i]->Flush();
    }

    mCriticalSection.Leave();
}

/**
  \brief Get the first device in the device list.
  \return a pointer to the device or NULL if no devices found.
  \sa GetNextDevice
  \warning the device iteration mechanism is not thread safe, it uses
  an internal index that is used by GetNextDevice()
  \note the list can have holes (RemoveDevice empties the device's slot); they are skipped.
*/
// 0x833C0E20
Device *Channel::GetFirstDevice()
{
    mIndex = 0;
    return GetNextDevice();
}

/**
  \brief Get the next device in the device list.
  \return a pointer to the device or NULL if no device found.
  \sa GetFirstDevice
  \warning the device iteration mechanism is not thread safe
*/
// 0x833BB450
Device *Channel::GetNextDevice()
{
    for (unsigned int i = mIndex; i < MAXDEVICES; i++)
    {
        if (mDeviceList[i] != NULL)
        {
            mIndex = i + 1;
            return mDeviceList[i];
        }
    }
    return NULL;
}

} // namespace debug
} // namespace core
} // namespace rw
