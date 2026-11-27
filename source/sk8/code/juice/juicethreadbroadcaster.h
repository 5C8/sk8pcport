// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::JuiceThreadBroadcaster: the event broadcaster of the Juice thread.

#ifndef JUICE_JUICETHREADBROADCASTER_H
#define JUICE_JUICETHREADBROADCASTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "event/eventbroadcaster.h"
#include "singletons/theskatejuicemessaging.h"
namespace Sk8 {

/// The thread-safe broadcaster of the "JuiceThreadBroadcaster" port on the Juice thread's event
/// queue (eEQJuiceThread): SkateJuiceMessaging sends its requests to the game threads through it.
class JuiceThreadBroadcaster : public Events::Queues::ThreadSafeSinglePortBroadcaster
{
public:
    // 0x82A9B0A8
    JuiceThreadBroadcaster()
        : Events::Queues::ThreadSafeSinglePortBroadcaster("JuiceThreadBroadcaster", Events::Queues::eEQJuiceThread)
    {
    }
};

} // namespace Sk8

#endif // JUICE_JUICETHREADBROADCASTER_H
