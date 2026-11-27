// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ThreadEvent on Xenon: a manual-reset Win32 event, pulsed to wake every waiting thread.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (names of
/// locals are reconstructions); the #line directives put the asserts on the binary's lines 20 and 33.

#include "thread_event.h"
#include "eaassert/eaassert.h"

#include <xtl.h>

namespace EA {
namespace Jobs {
namespace Detail {

#line 13
/**
  \brief Creates the event (manual reset, not signaled).
*/
// 0x8311F510
ThreadEvent::ThreadEvent()
{
    mEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    EA_ASSERT(0 != mEvent);
}

/**
  \brief Closes the event.
*/
// 0x8311F5A0
ThreadEvent::~ThreadEvent()
{
    CloseHandle(mEvent);
}

#line 26
/**
  \brief Wakes every thread waiting on the event (pulses it).
*/
// 0x8311F5A8
void ThreadEvent::WakeAll()
{
    BOOL ret = PulseEvent(mEvent);
    EA_ASSERT(ret);
}

/**
  \brief Waits until the event is pulsed or the timeout passes.
  \param timeoutMs  The timeout in milliseconds (INFINITE to wait forever).
*/
// 0x8311F618
void ThreadEvent::Sleep(unsigned int timeoutMs)
{
    WaitForSingleObject(mEvent, timeoutMs);
}

} // namespace Detail
} // namespace Jobs
} // namespace EA
