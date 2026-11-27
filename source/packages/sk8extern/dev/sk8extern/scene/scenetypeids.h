// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scene type IDs: what an NIS scene is played for (the challenge attributes' NIS fields name scenes by type).
///
/// The header has no code in the binary; the PDB lists it in the include set of the 44 modules that include
/// generated/attribsys/classes/challenges.h (the generator had put the enum in scene/sys/sceneloader.h).

#ifndef SK8EXTERN_SCENE_SCENETYPEIDS_H
#define SK8EXTERN_SCENE_SCENETYPEIDS_H

#if defined _MSC_VER
    #pragma once
#endif
#include "sk8extern/scene/scenenotificationids.h"
namespace Sk8 {
namespace Scene {

/// What a scene is played for: challenge intros and outros, fly-throughs, tutorials, view mode.
enum eSceneType
{
    SCENE_TYPE_NONE = 0,
    SCENE_TYPE_FLYTHROUGH = 1,
    SCENE_TYPE_CHALLENGE_WIN = 2,
    SCENE_TYPE_SKATE_INTRO_OFFER = 3,
    SCENE_TYPE_SKATE_INTRO_ACCEPT = 4,
    SCENE_TYPE_SKATE_INTRO_DECLINE = 5,
    SCENE_TYPE_SKATE_OUTRO_WIN = 6,
    SCENE_TYPE_SKATE_OUTRO_LOSE = 7,
    SCENE_TYPE_SPOT_INTRO = 8,
    SCENE_TYPE_SPOT_OUTRO = 9,
    SCENE_TYPE_PRO_INTRO = 10,
    SCENE_TYPE_PRO_CHALLENGE_INTRO = 11,
    SCENE_TYPE_PRO_CHALLENGE_OUTRO = 12,
    SCENE_TYPE_RIGHT_OF_PASSAGE = 13,
    SCENE_TYPE_TUTORIAL_INTRO = 14,
    SCENE_TYPE_TUTORIAL_OUTRO_SUCCESS = 15,
    SCENE_TYPE_TUTORIAL_OUTRO_FAILURE = 16,
    SCENE_TYPE_VIEW_MODE = 17,
    SCENE_TYPE_COUNT = 18,
};

} // namespace Scene
} // namespace Sk8

#endif // SK8EXTERN_SCENE_SCENETYPEIDS_H
