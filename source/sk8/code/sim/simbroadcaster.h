// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game simulation's event broadcaster: posts the simulation's messages on the GameSim queue.

#ifndef SIM_SIMBROADCASTER_H
#define SIM_SIMBROADCASTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "event/eventbroadcaster.h"

namespace Sk8 {

/// Broadcaster of the game simulation's messages (port "GameSimulationBroadcaster", queue eEQGameSim).
// (The virtual destructor is the implicit one, 0x82FC1FA0: compiler-generated in the PDB.)
class GameSimulationBroadcaster : public Events::Queues::ThreadSafeSinglePortBroadcaster
{
public:
    // 0x82FC4208
    GameSimulationBroadcaster()
        : Events::Queues::ThreadSafeSinglePortBroadcaster("GameSimulationBroadcaster", Events::Queues::eEQGameSim)
    {
    }
};

} // namespace Sk8

#endif // SIM_SIMBROADCASTER_H
