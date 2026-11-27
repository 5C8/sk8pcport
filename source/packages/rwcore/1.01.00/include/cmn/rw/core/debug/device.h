// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Device class definition

#ifndef RW_CORE_DEBUG_DEVICE_H
#define RW_CORE_DEBUG_DEVICE_H
#include "rw/core/base/ostypes.h"

#if defined _MSC_VER
    #pragma once
#endif

#include <stdarg.h>

#include "rw/core/debug/detail/debugcriticalsection.h"

namespace rw {
namespace core {
namespace debug {

// forward declarations
class Channel;
class IFormatter;

/**
  \brief Debug device abstract class.

  This abstract class provides an interface for sending output to
  user-defined devices.  Since this is an abstract class, in order
  to use it, a class must be derived from this class and the Output
  method implemented.  Derived classes can be implemented to capture
  output to files, debuggers, memory buffers, communication devices,
  etc. Two implementations of devices are included with the RwCore
  library: FileDevice and ConsoleDevice.

  Please note: instances of this class are NOT THREADSAFE by default.
  If you need a thread-safe device, pass rw::core::debug::Device::FLAG_THREADSAFE
  to the constructor when the object is created.
*/
class Device
{
public:

    /**
      \brief Device flags
    */
    enum
    {
        FLAG_NONE = 0x0,        ///< output is not threadsafe
        FLAG_THREADSAFE = 0x1   ///< enable threadsafe output
    };

    // An unbuffered device (Device(), Device(flags)), or one whose output buffer holds bufLen
    // bytes. flags is FLAG_NONE or FLAG_THREADSAFE. The message formatting buffer has the length
    // last set with SetBufLen.
    Device();
    explicit Device(unsigned int flags);
    Device(unsigned int bufLen, unsigned int flags);
    virtual ~Device();

    /**
     enable this device.  This flag is ignored by the
     implementation.  Callers should test this flag before
     outputting data to a device.
    */
    void Enable()
    {
        mEnabled = true;
    }

    /**
     disable this device.  This has no effect on the devices'
     functionality.  disabled devices can be used just the
     same as enabled devices.  Callers should test the Enable
     method before outputting data to a device.
    */
    // 0x833BAE70
    void Disable()
    {
        mEnabled = false;
    }

    /**
     \brief Check if device is enabled.
     The device itself ignores the flag (see Enable).
     \return \e  true if device is enabled, \e  false if not.
    */
    // 0x833BAE80
    bool IsEnabled() const
    {
        return mEnabled;
    }

    /**
     call this to send data to the device.  If the device has
     a data buffer, it will be not be output until the buffer is
     full or it is flushed.  It is virtual so derived classes
     can override it if they wish.
    */
    virtual void OutputData(const void *data, unsigned int dataLen);

    /**
     Flush the data buffer.  If the device has no data buffer,
     every time some data is sent to the device with OutputData,
     it is flushed automatically.  It is virtual so derived classes
     can override it if they wish.
    */
    virtual void Flush();

    void SetFormatter(IFormatter *formatter);

    char *GetBuffer() const;

    void Print(Channel *channel, const char *format, va_list args);
    /**
      \brief derived class interface

      These are generally only for derived classes so they can have
      exclusive access to the device Critical Section.
    */
    // 0x833C0638
    void EnterCritical()
    {
        // The binary has DebugCriticalSection::Enter inlined here (link-time code generation).
        mCriticalSection.Enter();
    }

    /**
      \brief derived class interface

      These are generally only for derived classes so they can have
      exclusive access to the device Critical Section.
    */
    // 0x833C0658
    void LeaveCritical()
    {
        // The binary has DebugCriticalSection::Leave inlined here (link-time code generation).
        mCriticalSection.Leave();
    }

    static void *operator new(unsigned int size);
    static void operator delete(void *p);

    static void SetBufLen(unsigned int bufLen);

private:
    void DeviceInit(unsigned int bufLen, unsigned int flags);
    void FlushOutputBuffer();

    /**
      Derived classes need to implement the Output method.
      This method should output the data to the device. Note
      that message strings will not necessarily be NULL-
      terminated, so if your device needs to have strings
      NULL-terminated, that character must be sent separately.
    */
    virtual void Output(const void *data, unsigned int dataLen) = 0;

    // Is the device enabled? This flag is ignored internally, so calling OutputData on a
    // disabled device behaves the same as on an enabled one.
    bool mEnabled;
    IFormatter *mFormatter;     // formatter used by this device
    char *mMsgBuffer;           // message formatting buffer, holds the string Print formats
    unsigned int mMsgBufLen;    // length of mMsgBuffer (sMsgBufLen when the device was created)
    char *mOutBuffer;           // output buffer; NULL if the device is unbuffered (the default)
    char *mOutBufP;             // pointer into the output buffer
    unsigned int mOutBufLen;    // length of the output buffer
    detail::DebugCriticalSection mCriticalSection;  // the device's critical section

    static unsigned int sMsgBufLen; // Length of the message buffer (global user setting).

    // Prevent default generation of these functions by not defining them
    Device(const Device &rhs);              // copy constructor
    Device &operator=(const Device &rhs);   // assignment operator
};

} // namespace debug
} // namespace core
} // namespace rw

#endif // RW_CORE_DEBUG_DEVICE_H
