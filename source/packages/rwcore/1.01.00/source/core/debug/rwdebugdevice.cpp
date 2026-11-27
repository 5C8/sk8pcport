// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Device class implementation: the base of the debug output devices (formatting, buffering).

#include "rw/core/debug/device.h"

#include "rw/core/debug/manager.h"
#include "rw/core/resource/resourceallocator.h"

#include <string.h>

namespace rw {
namespace core {
namespace debug {

// Device::sMsgBufLen is the length of the buffer for an output
// string from Device::Print.  Its size can be changed by calling
// Device::SetBufLen before the new device is created.  Once a
// device has been created, there is no way to change the size
// of its MsgBuffer.
unsigned int Device::sMsgBufLen = 4096;

/**
  \brief Unbuffered device constructor.

  Devices created with this constructor will not buffer their output.
  If you want the device to buffer its output, use Device::Device(unsigned int bufLen, unsigned int flags)

  \sa Device::Device, Device::OutputData
*/
// 0x833CFC10
#line 27
Device::Device() :
mEnabled(true),
mFormatter(NULL),
mMsgBuffer(NULL),
mMsgBufLen(0),
mOutBuffer(NULL),
mOutBufP(NULL),
mOutBufLen(0),
mCriticalSection()
{
    DeviceInit(0, FLAG_NONE);
}

/**
  \brief Unbuffered device constructor.

  Devices created with this constructor will not buffer their output.
  If you want the device to buffer its output, use Device::Device(unsigned int bufLen, unsigned int flags)

  \param flags FLAG_NONE, or FLAG_THREADSAFE for a thread-safe device.
  \sa Device::Device, Device::OutputData
*/
// 0x833CFCB8
#line 50
Device::Device(unsigned int flags) :
mEnabled(true),
mFormatter(NULL),
mMsgBuffer(NULL),
mMsgBufLen(0),
mOutBuffer(NULL),
mOutBufP(NULL),
mOutBufLen(0),
mCriticalSection()
{
    // make sure the correct constructor was called (flags are only
    // the thread safety; a buffer length goes with the flags in the
    // buffered constructor)
    rwASSERT(flags == FLAG_NONE || flags == FLAG_THREADSAFE);
    DeviceInit(0, flags);
}

/**
  \brief Buffered device constructor.
  \param bufLen length of data buffer.
  \param flags FLAG_NONE, or FLAG_THREADSAFE for a thread-safe device.

  If the bufLen parameter is non-zero, the device will buffer its output
  until the buffer is filled or flushed (see Device::Flush).

  \sa Device::Device, Device::OutputData, Device::Flush
*/
// 0x833CFDE0
#line 77
Device::Device(unsigned int bufLen, unsigned int flags) :
mEnabled(true),
mFormatter(NULL),
mMsgBuffer(NULL),
mMsgBufLen(0),
mOutBuffer(NULL),
mOutBufP(NULL),
mOutBufLen(0),
mCriticalSection()
{
    DeviceInit(bufLen, flags);
}

/**
  \brief Shared constructor code: allocates the message buffer (and the data buffer, if bufLen is
  not 0) from the debug Manager's allocator, takes the system formatter and, for FLAG_THREADSAFE,
  creates the critical section.
*/
// 0x833CA208
#line 92
void Device::DeviceInit(unsigned int bufLen, unsigned int flags)
{
    mMsgBufLen = sMsgBufLen;
    mMsgBuffer = static_cast<char *>(Manager::GetAllocator()->Allocate(
        ResourceDescriptor(mMsgBufLen, sizeof(unsigned int)),
        RW_DEFAULT_NAMESTR).GetMemoryResource());
    if(bufLen != 0)
    {
        // Allocate the data buffer, if the user asked for one.
        mOutBufLen = bufLen;
        mOutBuffer = static_cast<char *>(Manager::GetAllocator()->Allocate(
            ResourceDescriptor(mOutBufLen, sizeof(unsigned int)),
            RW_DEFAULT_NAMESTR).GetMemoryResource());
        mOutBufP = mOutBuffer;
    }

    mFormatter = Manager::GetInstance()->GetSystemFormatter();

    if (flags & FLAG_THREADSAFE)
    {
        mCriticalSection.Create();
    }
}

/**
  \brief Destructor.
*/
// 0x833C0F20
#line 125
Device::~Device()
{
    if(mOutBuffer != NULL)
        Manager::GetAllocator()->Free(mOutBuffer);

    Manager::GetAllocator()->Free(mMsgBuffer);
    mMsgBuffer = NULL;
    mFormatter = NULL;

    mCriticalSection.Destroy();
}

/**
  \brief Flush this device.
  This function flushes any data in the data buffer to the devices'
  Output method.  The device must have been created with a data buffer
  (See Device::Device(unsigned int))

  \sa Device::OutputData, Device::Device
*/
// 0x833C0FE0
#line 147
void Device::Flush()
{
    FlushOutputBuffer();
}

/**
  \brief Set the length of the message buffer (not the data buffer)
  for all devices created after this one.

  Existing devices will be unaffected, only devices created after
  calling this function will use the new message buffer size.  Note
  that the message buffer is NOT the same as the output buffer.
  When the devices' print method is called, the maximum length of
  the output string is limited to the message buffer length.

  \sa Device::Print

  \param bufLen buffer length to set.
*/
// 0x833BB540
#line 168
void Device::SetBufLen(unsigned int bufLen)
{
    sMsgBufLen = bufLen;
}

/**
  \brief String output function.

  This function prints a message to an internal message buffer, and
  then calls OutputData with that string.  The maximum length of
  the formatted message is determined by the SetBufLen method when
  the device was created.  The default value for the length of the
  message buffer is 4K.

  \sa Device::SetBufLen

  \param channel Channel where message came from.
  \param format \e  printf style format for message.
  \param args arguments for the format.
*/
// 0x833C1040
#line 190
void Device::Print(Channel *channel, const char *format, va_list args)
{
    mCriticalSection.Enter();
    if(mFormatter != NULL)
    {
        bool result = mFormatter->Format(mMsgBuffer, mMsgBufLen, channel, format, args);

        if(result)
        {
            // Note that the NULL-terminator is NOT sent.  If the device
            // needs to have a NULL-terminator, it should append one.
            OutputData(mMsgBuffer, strlen(mMsgBuffer));
        }
    }

    mCriticalSection.Leave();
}

/**
  \brief data output function.

  This function is called by client code or the print function to
  send data to the device.  If the device is not buffered, the data
  (or message) is immediately output on the device.  If the device
  is buffered, the data (or message) is stored in the buffer until
  the buffer has filled up or is flushed (Device::Flush)

  \sa Device::Flush

  \param data data to output
  \param dataLen length of data to output
*/
// 0x833C1110
#line 225
void Device::OutputData(const void *data, unsigned int dataLen)
{
    if((mOutBuffer != NULL) && (mOutBufP != NULL))
    {
        // see if the current message fits in the buffer
        // sanity check first
        if(dataLen > mOutBufLen)
        {
            // There is more data to be output than will fit into the buffer,
            // so flush any data that already exists in the buffer and then
            // the new data to the device.
            FlushOutputBuffer();
            Output(data, dataLen);
        }
        else
        {
            // The devices' buffer has enough room to store this data, so
            // copy to the data buffer and return without outputting it.
            unsigned int bytesLeft = mOutBufLen - static_cast<unsigned int>(mOutBufP - mOutBuffer);
            if(dataLen > bytesLeft)
            {
                // There is not enough room in the output buffer for the
                // new data, so flush what is already there and put the new
                // data into the start of the buffer.
                FlushOutputBuffer();
            }
            memcpy(mOutBufP, data, dataLen);
            mOutBufP += dataLen;
        }
    }
    else
    {
        // This device does not have a data buffer,
        // so send it to the output immediately.
        Output(data, dataLen);
    }
}

/**
  \brief Sends the data buffer's contents to Output and empties it (Flush; OutputData when the
  buffer is full).
*/
// 0x833BB550
#line 266
void Device::FlushOutputBuffer()
{
    if((mOutBuffer != NULL) && (mOutBufP != NULL))
    {
        Output(mOutBuffer, static_cast<unsigned int>(mOutBufP-mOutBuffer));
        mOutBufP = mOutBuffer;
    }
}

/**
  \brief Set the Formatter used for this device.
  \param formatter Formatter to set.
*/
// 0x833BB5B0
#line 281
void Device::SetFormatter(IFormatter *formatter)
{
    mFormatter = formatter;
}

/**
  \brief Device message buffer accessor.

  Return the buffer used by the device to compose its message strings.
  \return a pointer to the device message buffer.
*/
// 0x833BB5B8
#line 294
char *Device::GetBuffer() const
{
    return mMsgBuffer;
}

/** \brief Device new operator: allocates from the debug Manager's allocator.
    \param size size of the block to allocate. */
// 0x833CA2E0
#line 300
void *Device::operator new(unsigned int size)
{
    rw::IResourceAllocator *allocator = Manager::GetAllocator();

    // Manager::CreateInstance() gives the debug system its allocator.
    rwASSERTM(allocator != 0,
        ("Set the debug Manager allocator (using Manager::CreateInstance()) before creating "
         "any debug devices"));

    return allocator->Allocate(ResourceDescriptor(size, sizeof(unsigned int)),
        RW_RESOURCE_ALLOCATION_DESC("rw::core::debug::Device")).GetMemoryResource();
}

/** \brief Device delete operator: gives the block back to the debug Manager's allocator.
    \param p pointer to the block to free. */
// 0x833C11B0
#line 313
void Device::operator delete(void *p)
{
    rw::IResourceAllocator *allocator = Manager::GetAllocator();

    // The device's memory goes back to the allocator operator new took
    // it from, which must still be set.
    rwASSERTM(allocator != 0,
        ("debug Manager has no allocator."));

    if(p != NULL)
        allocator->Free(p);
}

} // namespace debug
} // namespace core
} // namespace rw
