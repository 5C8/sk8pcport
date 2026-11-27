// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Challenge prereq reflect types header of sk8extern (dev\sk8extern\challengeprereq\types).
///
/// Recreated (files1): the PDB names it in the file lists of 45 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines). The ChallengePrereq enums below are types the
/// PDB has without a source line; the attribute classes use them.

#ifndef SK8EXTERN_TYPES_CHALLENGEPREREQREFLECTTYPES_H
#define SK8EXTERN_TYPES_CHALLENGEPREREQREFLECTTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sk8extern/challenge/waypointinstanceid.h"

namespace ChallengePrereq {

/// Progression tier of a challenge or character: unknown, amateur or pro (attributes HeroLevel and AntiHeroLevel).
enum eChallengeLevel
{
    eChallengeLevel_Unknown = 0,
    eChallengeLevel_Amateur = 1,
    eChallengeLevel_Pro = 2,
    eChallengeLevel_Count = 3,
};

/// Story path of a challenge or character: hero, anti-hero or free of progression (attribute MajorTheme).
enum eChallengePath
{
    eChallengePath_Hero = 0,
    eChallengePath_AntiHero = 1,
    eChallengePath_ProgressionFree = 2,
    eChallengePath_Count = 3,
};

} // namespace ChallengePrereq

#endif // SK8EXTERN_TYPES_CHALLENGEPREREQREFLECTTYPES_H
