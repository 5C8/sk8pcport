// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SimThreadBroadcaster: the simulation thread's message queue.

#ifndef MAIN_SIMPRES_SIMTHREADBROADCASTER_H
#define MAIN_SIMPRES_SIMTHREADBROADCASTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "event/eventbroadcaster.h"

namespace Sk8 {

/// The simulation thread's broadcaster: a thread-safe single-port broadcaster on the port
/// "SimThreadBroadcaster" of the simulation thread's event queue.
class SimThreadBroadcaster : public Events::Queues::ThreadSafeSinglePortBroadcaster
{
public:
    // 0x82CAF730
    SimThreadBroadcaster()
        : Events::Queues::ThreadSafeSinglePortBroadcaster("SimThreadBroadcaster", Events::Queues::eEQSimulationThread)
    {
    }
};

} // namespace Sk8

#endif // MAIN_SIMPRES_SIMTHREADBROADCASTER_H
