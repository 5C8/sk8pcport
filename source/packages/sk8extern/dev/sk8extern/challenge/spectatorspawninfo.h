// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Spectator spawn info header of sk8extern (dev\sk8extern\challenge).
///
/// Recreated (files1): the PDB names it in the file lists of 45 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef SK8EXTERN_CHALLENGE_SPECTATORSPAWNINFO_H
#define SK8EXTERN_CHALLENGE_SPECTATORSPAWNINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sk8extern/challenge/roundpaths.h"
#include "attribsys/runtime/attribsys.h"
#include "challenge/challengestatus.h"

namespace Sk8 {
namespace Challenge {

/// BestTrickSpectatorWaypoint value of attribute class challenges: a waypoint where spectators of the
/// category group spawn, with the forced spawn percentage.
struct tSpectatorSpawnInfo
{
    tWaypointInstanceID Waypoint;
    float ForceSpawnPercentage;
    Attrib::RefSpec LivingWorldCategoryGroup;
};

} // namespace Challenge
} // namespace Sk8

#endif // SK8EXTERN_CHALLENGE_SPECTATORSPAWNINFO_H
