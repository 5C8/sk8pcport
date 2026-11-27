// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Challenge camera pans: the camera position, direction and field of view of a challenge's intro, outro and replay cameras.
///
/// The header has no code in the binary; the PDB lists it in 45 modules (every module that includes
/// challenge/challengestatus.h, plus codegen, challenges_lib, eventdefs, messagedefs, ghost_lib, score_lib, state_lib
/// and unlockable_lib), so the challenges attribute class and the scene manager see these types without challengestatus.h.

#ifndef SK8EXTERN_CHALLENGE_CAMERAPANINFO_H
#define SK8EXTERN_CHALLENGE_CAMERAPANINFO_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Challenge {

/// A camera vector (position or direction) as the challenges attribute class stores it.
struct tCameraVector
{
    float X;
    float Y;
    float Z;
};

/// A challenge camera pan (the challenges attributes CameraInfo, CameraIntro, CameraOutro, SecurityReplayCameras;
/// the scene cameras' camera at time zero).
struct tCameraPanInfo
{
    tCameraVector Position;
    tCameraVector Direction;
    float FOV;
};

} // namespace Challenge
} // namespace Sk8

#endif // SK8EXTERN_CHALLENGE_CAMERAPANINFO_H
