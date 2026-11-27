// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld names: animation database, rig and playback names of the pedestrians and vehicles.

#ifndef LIVINGWORLD_LIVINGWORLDCONSTANTS_H
#define LIVINGWORLD_LIVINGWORLDCONSTANTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/FastString.h"

namespace Sk8 {
namespace LivingWorld {

/// Names of the pedestrian and vehicle animation databases, rigs and playbacks (const in the binary).
extern const Util::FastString<36> kFullPedestrianDBName;
extern const Util::FastString<36> kPedestrianRigName;
extern const Util::FastString<36> kPedestrianPlaybackName;
extern const Util::FastString<36> kSimLODPedestrianPlaybackName;
extern const Util::FastString<36> kHandPedestrianPlaybackName;
extern const Util::FastString<36> kVehicleRigName;
extern const Util::FastString<36> kVehiclePlaybackName;

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_LIVINGWORLDCONSTANTS_H
