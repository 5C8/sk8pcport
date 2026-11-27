// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Global spawn character info header of sk8extern (dev\sk8extern\challenge).
///
/// Recreated (files1): the PDB names it in the file lists of 45 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef SK8EXTERN_CHALLENGE_GLOBALSPAWNCHARACTERINFO_H
#define SK8EXTERN_CHALLENGE_GLOBALSPAWNCHARACTERINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sk8extern/challenge/followtheleaderwarninginfo.h"
#include "attribsys/runtime/attribsys.h"
#include "challenge/challengestatus.h"

namespace Sk8 {
namespace Challenge {

/// GlobalLivingWorldEntity value of attribute class challenges: a living world entity spawned at a
/// location (or the alternate one) when the challenge starts.
struct tGlobalSpawnCharacterInfo
{
    Attrib::RefSpec LivingWorldEntity;
    tLocationID Location;
    eChallengeEntityOnStartType OnStartType;
    tLocationID AlternateLocation;
};

/// GlobalPathedLivingWorldEntity value of attribute class challenges: a living world entity spawned
/// on a waypoint when the challenge starts.
struct tSpawnLivingWorldOnWaypointInfo
{
    Attrib::RefSpec LivingWorldEntity;
    tWaypointInstanceID Waypoint;
    eChallengeEntityOnStartType OnStartType;
};

} // namespace Challenge
} // namespace Sk8

#endif // SK8EXTERN_CHALLENGE_GLOBALSPAWNCHARACTERINFO_H
