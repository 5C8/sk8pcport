// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Flow state messages: NULL_MSG and the location lookup of StateMessage_TeleportToLocation.

#include "flowmessages.h"

#include "challenge/locationmanager.h"
#include "sim/sim.h"

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

namespace Sk8 {
namespace Flow {

const Sk8::Net::Ptr<StateMessage> NULL_MSG;

/**
  \brief Transform of the location the message names, from the simulation's location manager.
  \return The transform of the streamer location mLocation.
*/
// 0x82C3DD08
const rw::math::vpu::Matrix44Affine &StateMessage_TeleportToLocation::GetTransform() const
{
    return SimulationSingleton::Get().GetLocationManager().GetStreamerLocation(mLocation);
}

} // namespace Flow
} // namespace Sk8
