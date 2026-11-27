// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scene notification IDs: what an NIS tells the challenge or the front end while it plays.
///
/// The header has no code in the binary; the PDB lists it in the include set of the 44 modules that include
/// generated/attribsys/classes/challenges.h (the generator had put the enum in scene/sys/sceneloader.h).

#ifndef SK8EXTERN_SCENE_SCENENOTIFICATIONIDS_H
#define SK8EXTERN_SCENE_SCENENOTIFICATIONIDS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sk8extern/reflect/worldpainterreflect.h"
namespace Sk8 {
namespace Scene {

/// Notification an NIS sends: challenge completed, enter the photo viewer, a killable scene is playing.
enum eNISChallengeNotification
{
    NIS_CHALLENGE_NOTIFY_NONE = 0,
    NIS_CHALLENGE_NOTIFY_COMPLETED = 1,
    NIS_FE_NOTIFY_ENTER_PHOTOVIEW = 2,
    NIS_FE_NOTIFY_PLAYING_KILLABLE = 3,
    NIS_CHALLENGE_NOTIFY_COUNT = 4,
};

} // namespace Scene
} // namespace Sk8

#endif // SK8EXTERN_SCENE_SCENENOTIFICATIONIDS_H
