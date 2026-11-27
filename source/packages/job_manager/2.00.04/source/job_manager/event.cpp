// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Event: an action run when a job begins or ends (a write to memory or a callback).
///
/// The library shipped without debug info, so this file was rebuilt from the binary (names of
/// parameters are reconstructions); the #line directives put the asserts on the binary's lines.

#include "job_manager/event.h"
#include "eaassert/eaassert.h"

#include <xtl.h>

namespace EA {
namespace Jobs {

/**
  \brief Makes an empty event (EVENT_TYPE_NONE: Run does nothing).
*/
// 0x8311E3D8
Event::Event()
    : mType(EVENT_TYPE_NONE)
{
}

#line 7
/**
  \brief Makes an event that writes a value to a memory location.
  \param type                 Must be EVENT_TYPE_WRITE.
  \param writeValue           The value written.
  \param writeLocation        Where it is written.
  \param decrementerLocation  NULL, or a counter decremented on each run (the write happens when it
                              reaches 0).
*/
// 0x8311E3E8
Event::Event(Event::Type type, unsigned int writeValue, unsigned int *writeLocation, unsigned int *decrementerLocation)
{
    mType = type;
    mWriteValue = writeValue;
    mWriteLocation = writeLocation;
    mDecrementerLocation = decrementerLocation;
    EA_ASSERT(type == EVENT_TYPE_WRITE);
}

#line 14
/**
  \brief Makes an event that calls a function.
  \param type                 Must be EVENT_TYPE_CALLBACK.
  \param callback             The function called.
  \param context              Its argument.
  \param decrementerLocation  NULL, or a counter decremented on each run (the call happens when it
                              reaches 0).
*/
// 0x8311E470
Event::Event(Event::Type type, Callback &callback, void *context, unsigned int *decrementerLocation)
{
    mType = type;
    mCallback = &callback;
    mContext = context;
    mDecrementerLocation = decrementerLocation;
    EA_ASSERT(type == EVENT_TYPE_CALLBACK);
}

#line 34
/**
  \brief Runs the event: decrements its counter if it has one and, once that reaches 0 (or without
         one), does the write or the call.
*/
// 0x8311E4F8
void Event::Run()
{
    // The decrement's result is compared unsigned, as an unsigned int count.
    if (mDecrementerLocation == 0 || (unsigned int)InterlockedDecrement((LONG volatile *)mDecrementerLocation) == 0)
    {
        if (mType == EVENT_TYPE_CALLBACK)
        {
            EA_ASSERT(mCallback);
            if (mCallback)
                mCallback(mContext);
        }
        else if (mType == EVENT_TYPE_WRITE)
        {
            *mWriteLocation = mWriteValue;
        }
    }
}

} // namespace Jobs
} // namespace EA
