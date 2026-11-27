// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PresThreadBroadcaster: the presentation thread's message queue.

#ifndef MAIN_SIMPRES_PRESTHREADBROADCASTER_H
#define MAIN_SIMPRES_PRESTHREADBROADCASTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "event/eventbroadcaster.h"

namespace Sk8 {

/// The presentation thread's broadcaster: a thread-safe single-port broadcaster on the port
/// "PresThreadBroadcaster" of the presentation thread's event queue.
class PresThreadBroadcaster : public Events::Queues::ThreadSafeSinglePortBroadcaster
{
public:
    // 0x82CAF380
    PresThreadBroadcaster()
        : Events::Queues::ThreadSafeSinglePortBroadcaster("PresThreadBroadcaster", Events::Queues::eEQPresentationThread)
    {
    }
};

} // namespace Sk8

#endif // MAIN_SIMPRES_PRESTHREADBROADCASTER_H
