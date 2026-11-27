// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The front end's event broadcaster: a thread-safe single-port broadcaster on the "FrontEnd" port of the
/// front-end event queue.

#ifndef FE_FE_EVENTBROADCASTER_H
#define FE_FE_EVENTBROADCASTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "event/eventbroadcaster.h"

namespace Sk8 {
namespace FE {

/// Broadcasts the front end's events (FrontEndManager::GetBroadcaster) on port "FrontEnd" of eEQFrontEnd.
/// Its virtual destructor is the implicit one (0x83836680, compiler-generated).
class cFrontEndEventBroadcaster : public Sk8::Events::Queues::ThreadSafeSinglePortBroadcaster
{
public:
    // 0x838365F0
    cFrontEndEventBroadcaster() : Sk8::Events::Queues::ThreadSafeSinglePortBroadcaster("FrontEnd", Sk8::Events::Queues::eEQFrontEnd) {}
};

} // namespace FE
} // namespace Sk8

#endif // FE_FE_EVENTBROADCASTER_H
