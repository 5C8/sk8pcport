// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Particle constants header of the game's presentation\particle code.
///
/// Recreated (files1): the PDB names it in the file lists of 35 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its other
/// declarations and its includes are unknown (the PDB keeps no type source lines). kMaxWaypointReturns is
/// the Skate 1 PDB constant (const unsigned int, 50) that WaypointManager.cpp asserts against as
/// Sk8::Particle::kMaxWaypointReturns (game294).

#ifndef SK8_PARTICLE_PARTICLECONSTANTS_H
#define SK8_PARTICLE_PARTICLECONSTANTS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Particle {

/// Most waypoints a cWaypointManager query returns (the size of its proxy buffer).
const unsigned int kMaxWaypointReturns = 50;

} // namespace Particle
} // namespace Sk8

#endif // SK8_PARTICLE_PARTICLECONSTANTS_H
