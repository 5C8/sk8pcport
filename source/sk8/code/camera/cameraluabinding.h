// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lua binding of the camera shots: the GameCameraShot module that defines shots when the shot database is loaded.

#ifndef CAMERA_CAMERALUABINDING_H
#define CAMERA_CAMERALUABINDING_H

#if defined _MSC_VER
    #pragma once
#endif

struct lua_State;

namespace Sk8 {
namespace Camera {

class ShotDatabase;
class ShotDefinition;
class State;

} // namespace Camera
} // namespace Sk8

namespace Lua {
namespace Binding {

void SetShotDatabaseLoading(Sk8::Camera::ShotDatabase *shotDatabase);

void PushCameraState(lua_State *lua, Sk8::Camera::State *state);

void PushCameraShot(lua_State *lua, Sk8::Camera::ShotDefinition *shot);

Sk8::Camera::ShotDefinition *GetCameraShot(lua_State *lua, int index);

Sk8::Camera::ShotDefinition *GetCameraShot(lua_State *lua, int index, Sk8::Camera::ShotDefinition *defvalue);

} // namespace Binding

// The Lua module "GameCameraShot" (BindModuleGameCameraShot registers it): PushGroup and PopGroup open and close a group
// of the shot database being loaded (gShotDatabase), Create(name) makes a shot there and returns it (nil when it fails),
// and each Set function takes the shot as its first Lua argument and the new value as the second.
namespace ModuleGameCameraShot {

int PushGroup(lua_State *lua);

int PopGroup(lua_State *lua);

int Create(lua_State *lua);

int SetHeadingAngle(lua_State *lua);

int SetTransitionTime(lua_State *lua);

int SetHeadingSmoothing(lua_State *lua);

int SetElevationSmoothing(lua_State *lua);

int SetElevation(lua_State *lua);

int SetArmLength(lua_State *lua);

int SetFixedDutchAngle(lua_State *lua);

int SetLensSize(lua_State *lua);

int SetFramingX(lua_State *lua);

int SetFramingY(lua_State *lua);

int SetPanSmoothing(lua_State *lua);

int SetTiltSmoothing(lua_State *lua);

int SetMirrorForStance(lua_State *lua);

int SetSnapToReferencePoint(lua_State *lua);

int SetFollowSubjectInAir(lua_State *lua);

int SetUsePreviousShot(lua_State *lua);

int SetSubject(lua_State *lua);

int SetCompassNorth(lua_State *lua);

int SetAnchor(lua_State *lua);

int SetCollisionHint(lua_State *lua);

int SetHeadWeight(lua_State *lua);

int SetHipsWeight(lua_State *lua);

int SetGrindWeight(lua_State *lua);

int SetCOMWeight(lua_State *lua);

int SetBoardWeight(lua_State *lua);

int SetTrajectoryWeight(lua_State *lua);

int SetAnchorWeight(lua_State *lua);

int SetBlendShot(lua_State *lua);

int SetBlendPoint(lua_State *lua);

int SetBlendValue(lua_State *lua);

int SetBlendSmoothing(lua_State *lua);

int SetBlendType(lua_State *lua);

int SetShotType(lua_State *lua);

int SetShotBlur(lua_State *lua);

int SetTransitionBlur(lua_State *lua);

int SetOpacity(lua_State *lua);

} // namespace ModuleGameCameraShot

void BindModuleGameCameraShot(lua_State *lua);

namespace Binding {

extern Sk8::Camera::ShotDatabase *gShotDatabase;

} // namespace Binding
} // namespace Lua

#endif // CAMERA_CAMERALUABINDING_H
