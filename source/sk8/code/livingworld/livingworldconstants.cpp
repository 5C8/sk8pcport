// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld names: definitions of the animation database, rig and playback names.
#include "livingworldconstants.h"

namespace Sk8 {
namespace LivingWorld {
const Util::FastString<36> kFullPedestrianDBName("FullPedestrian");

// Pedestrian rig and the playback of fully simulated pedestrians.
const Util::FastString<36> kPedestrianRigName("Pedestrian_rig_Tpose");
const Util::FastString<36> kPedestrianPlaybackName("pedestrian");

// Playback of pedestrians simulated at a low LOD (trajectory only).
const Util::FastString<36> kSimLODPedestrianPlaybackName("pedestriantrajonly");

// Playback of the pedestrian's hand.
const Util::FastString<36> kHandPedestrianPlaybackName("pedestrianhand");

// Vehicle rig and playback.
const Util::FastString<36> kVehicleRigName("VehicleRig");
const Util::FastString<36> kVehiclePlaybackName("vehicle");

} // namespace LivingWorld
} // namespace Sk8
