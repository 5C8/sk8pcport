// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scene types shared with the front end: the overlays a scene shows.
///
/// The header has no code in the binary; the PDB lists it in the include set of fe_lib, messagedefs,
/// presentation_lib and scene_lib, the modules that use SceneOverlayUsage_t (cMsgNISFERequestPreload,
/// the scene camera); the generator had put the struct in scene/sys/sceneloader.h.

#ifndef SK8EXTERN_SCENE_SCENEFETYPES_H
#define SK8EXTERN_SCENE_SCENEFETYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/animtree/addsqt.h"
#include "anim/databasemanager.h"
#include "main/simpres/realtimecontroller.h"
namespace Sk8 {
namespace Scene {

/// The front-end overlays a scene uses: a count and up to 15 overlay IDs.
struct SceneOverlayUsage_t
{
    unsigned char numOverlays;
    unsigned char overlayIDs[15];
};

} // namespace Scene
} // namespace Sk8

#endif // SK8EXTERN_SCENE_SCENEFETYPES_H
