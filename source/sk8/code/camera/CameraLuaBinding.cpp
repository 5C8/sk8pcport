// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lua binding of the camera shots: the GameCameraShot module the shot file runs to define the shots of the shot
/// database being loaded.

#include "cameraluabinding.h"

#include "camera/controllers/game/shotdatabase.h"
#include "camera/controllers/game/shotdefinition.h"
#include "script/LuaBinding.h"

namespace Lua {
namespace Binding {

/// The shot database whose shot file is running (ShotDatabase::Load sets it): the module functions add to it.
Sk8::Camera::ShotDatabase *gShotDatabase;

/**
  \brief Sets the shot database that the GameCameraShot functions fill.
  \param shotDatabase  The shot database being loaded.
*/
// 0x82963DD0
void SetShotDatabaseLoading(Sk8::Camera::ShotDatabase *shotDatabase)
{
    gShotDatabase = shotDatabase;
}

/**
  \brief Pushes a camera state onto the Lua stack as a light userdata, or nil for none.
  \param lua    The Lua state.
  \param state  The camera state, or NULL.
*/
// 0x82963DE0
void PushCameraState(lua_State *lua, Sk8::Camera::State *state)
{
    if (state != NULL)
        lua_pushlightuserdata(lua, state);
    else
        lua_pushnil(lua);
}

/**
  \brief Pushes a shot onto the Lua stack as a light userdata, or nil for none.
  \param lua   The Lua state.
  \param shot  The shot, or NULL.
*/
// 0x82963DF8
void PushCameraShot(lua_State *lua, Sk8::Camera::ShotDefinition *shot)
{
    if (shot != NULL)
        lua_pushlightuserdata(lua, shot);
    else
        lua_pushnil(lua);
}

/**
  \brief Reads a shot from the Lua stack; asserts that the value is a light userdata.
  \param lua    The Lua state.
  \param index  The stack index.
  \return       The shot.
*/
// 0x82963E10
#line 50
Sk8::Camera::ShotDefinition *GetCameraShot(lua_State *lua, int index)
{
    LUA_BINDING_ASSERT(lua_islightuserdata(lua, index));
    return static_cast<Sk8::Camera::ShotDefinition *>(lua_touserdata(lua, index));
}

/**
  \brief Reads a shot from the Lua stack, or returns defvalue when the value is not a light userdata.
  \param lua       The Lua state.
  \param index     The stack index.
  \param defvalue  The shot returned when there is none.
  \return          The shot, or defvalue.
*/
// 0x82963E90
Sk8::Camera::ShotDefinition *GetCameraShot(lua_State *lua, int index, Sk8::Camera::ShotDefinition *defvalue)
{
    if (lua_islightuserdata(lua, index))
        return GetCameraShot(lua, index);
    else
        return defvalue;
}

} // namespace Binding

namespace ModuleGameCameraShot {

/**
  \brief GameCameraShot.PushGroup(name): opens the shot group name; the next shots are created in it.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x829ACA30
int PushGroup(lua_State *lua)
{
    const char *name = Binding::GetString(lua, 1);
    Binding::gShotDatabase->PushGroup(name);
    return 0;
}

/**
  \brief GameCameraShot.PopGroup(): closes the group the last PushGroup opened.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82986F60
int PopGroup(lua_State *lua)
{
    Binding::gShotDatabase->PopGroup();
    return 0;
}

/**
  \brief GameCameraShot.Create(name): creates a shot in the open group.
  \param lua  The Lua state.
  \return     1: the new shot, or nil when it could not be created.
*/
// 0x829ACA78
int Create(lua_State *lua)
{
    const char *name = Binding::GetString(lua, 1);
    Binding::PushCameraShot(lua, Binding::gShotDatabase->CreateShot(name, NULL));
    return 1;
}

/**
  \brief GameCameraShot.SetHeadingAngle(shot, value): sets the heading angle around the subject.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82986FD8
int SetHeadingAngle(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetAngleParameterValue(Sk8::Camera::Heading, value);
    return 0;
}

/**
  \brief GameCameraShot.SetTransitionTime(shot, value): sets the time of the transition into the shot.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987080
int SetTransitionTime(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::TransitionTime, value);
    return 0;
}

/**
  \brief GameCameraShot.SetHeadingSmoothing(shot, value): sets the heading smoothing (0 to 1).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987128
int SetHeadingSmoothing(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float smoothing = Binding::GetFloat(lua, 2);
#line 152
    XCORE_ASSERT_MSG(!(smoothing < 0.0f || smoothing > 1.0f), "Heading smoothing should be between 0 and 1");
    shot->SetFloatParameterValue(Sk8::Camera::DirectionSmoothing, smoothing);
    return 0;
}

/**
  \brief GameCameraShot.SetElevationSmoothing(shot, value): sets the elevation smoothing (0 to 1).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987218
int SetElevationSmoothing(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float smoothing = Binding::GetFloat(lua, 2);
    // The message says heading smoothing here too (copied from SetHeadingSmoothing in the original).
#line 172
    XCORE_ASSERT_MSG(!(smoothing < 0.0f || smoothing > 1.0f), "Heading smoothing should be between 0 and 1");
    shot->SetFloatParameterValue(Sk8::Camera::ElevationSmoothing, smoothing);
    return 0;
}

/**
  \brief GameCameraShot.SetElevation(shot, value): sets the elevation angle.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987308
int SetElevation(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetAngleParameterValue(Sk8::Camera::Elevation, value);
    return 0;
}

/**
  \brief GameCameraShot.SetArmLength(shot, value): sets the camera arm length.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x829873B0
int SetArmLength(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::ArmLength, value);
    return 0;
}

/**
  \brief GameCameraShot.SetFixedDutchAngle(shot, value): sets the fixed dutch (roll) angle.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987458
int SetFixedDutchAngle(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetAngleParameterValue(Sk8::Camera::FixedDutch, value);
    return 0;
}

/**
  \brief GameCameraShot.SetLensSize(shot, value): sets the lens length.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987500
int SetLensSize(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::LensLength, value);
    return 0;
}

/**
  \brief GameCameraShot.SetFramingX(shot, value): sets the horizontal framing angle.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x829875A8
int SetFramingX(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetAngleParameterValue(Sk8::Camera::FramingX, value);
    return 0;
}

/**
  \brief GameCameraShot.SetFramingY(shot, value): sets the vertical framing angle.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987650
int SetFramingY(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetAngleParameterValue(Sk8::Camera::FramingY, value);
    return 0;
}

/**
  \brief GameCameraShot.SetPanSmoothing(shot, value): sets the pan smoothing.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x829876F8
int SetPanSmoothing(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::PanSmoothing, value);
    return 0;
}

/**
  \brief GameCameraShot.SetTiltSmoothing(shot, value): sets the tilt smoothing.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x829877A0
int SetTiltSmoothing(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::TiltSmoothing, value);
    return 0;
}

/**
  \brief GameCameraShot.SetMirrorForStance(shot, value): sets whether the shot mirrors for the stance.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987848
int SetMirrorForStance(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    bool value = Binding::GetBool(lua, 2);
    shot->SetToggleParameterValue(Sk8::Camera::MirrorForStance, value);
    return 0;
}

/**
  \brief GameCameraShot.SetSnapToReferencePoint(shot, value): sets whether the shot snaps to its reference point.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x829878F8
int SetSnapToReferencePoint(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    bool value = Binding::GetBool(lua, 2);
    shot->SetToggleParameterValue(Sk8::Camera::SnapToReferencePoint, value);
    return 0;
}

/**
  \brief GameCameraShot.SetFollowSubjectInAir(shot, value): sets whether the shot follows the subject in the air.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x829879A8
int SetFollowSubjectInAir(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    bool value = Binding::GetBool(lua, 2);
    shot->SetToggleParameterValue(Sk8::Camera::FollowSubjectInAir, value);
    return 0;
}

/**
  \brief GameCameraShot.SetUsePreviousShot(shot, value): sets whether the shot starts from the previous shot.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987A58
int SetUsePreviousShot(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    bool value = Binding::GetBool(lua, 2);
    shot->SetToggleParameterValue(Sk8::Camera::UsePreviousShot, value);
    return 0;
}

/**
  \brief GameCameraShot.SetSubject(shot, value): sets the subjects the shot frames.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82997DC8
int SetSubject(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    Sk8::Camera::SubjectList value = Binding::GetEnum<Sk8::Camera::SubjectList>(lua, 2);
    shot->SetDiscreteParameterValue(Sk8::Camera::Subjects, value);
    return 0;
}

/**
  \brief GameCameraShot.SetCompassNorth(shot, value): sets what the shot takes as north.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82997E78
int SetCompassNorth(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    Sk8::Camera::CompassNorthID value = Binding::GetEnum<Sk8::Camera::CompassNorthID>(lua, 2);
    shot->SetDiscreteParameterValue(Sk8::Camera::CompassNorth, value);
    return 0;
}

/**
  \brief GameCameraShot.SetAnchor(shot, value): sets the anchor point of the shot.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82997F28
int SetAnchor(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    Sk8::Camera::AnchorID value = Binding::GetEnum<Sk8::Camera::AnchorID>(lua, 2);
    shot->SetDiscreteParameterValue(Sk8::Camera::Anchor, value);
    return 0;
}

/**
  \brief GameCameraShot.SetCollisionHint(shot, value): sets the collision hint.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82997FD8
int SetCollisionHint(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    Sk8::Camera::CollisionHint value = Binding::GetEnum<Sk8::Camera::CollisionHint>(lua, 2);
    shot->SetDiscreteParameterValue(Sk8::Camera::Collision, value);
    return 0;
}

/**
  \brief GameCameraShot.SetHeadWeight(shot, value): sets the weight of the head in the subject position.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987B08
int SetHeadWeight(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::HeadWeight, value);
    return 0;
}

/**
  \brief GameCameraShot.SetHipsWeight(shot, value): sets the weight of the hips in the subject position.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987BB0
int SetHipsWeight(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::HipsWeight, value);
    return 0;
}

/**
  \brief GameCameraShot.SetGrindWeight(shot, value): sets the weight of the grind point in the subject position.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987C58
int SetGrindWeight(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::GrindWeight, value);
    return 0;
}

/**
  \brief GameCameraShot.SetCOMWeight(shot, value): sets the weight of the centre of mass in the subject position.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987D00
int SetCOMWeight(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::COMWeight, value);
    return 0;
}

/**
  \brief GameCameraShot.SetBoardWeight(shot, value): sets the weight of the board in the subject position.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987DA8
int SetBoardWeight(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::BoardWeight, value);
    return 0;
}

/**
  \brief GameCameraShot.SetTrajectoryWeight(shot, value): sets the weight of the trajectory in the subject position.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987E50
int SetTrajectoryWeight(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::TrajectoryWeight, value);
    return 0;
}

/**
  \brief GameCameraShot.SetAnchorWeight(shot, value): sets the weight of the anchor in the subject position.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987EF8
int SetAnchorWeight(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::AnchorWeight, value);
    return 0;
}

/**
  \brief GameCameraShot.SetBlendShot(shot, blend, name): sets the shot of blend slot blend (1 to 5) to the shot name.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82987FA0
int SetBlendShot(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    const char *shotName = Binding::GetString(lua, 3);
    int blend = Binding::GetInt(lua, 2);
    // The slots are numbered from 1 in the script.
    shot->SetShotChoiceParameterValue(static_cast<Sk8::Camera::ShotParameterID>(Sk8::Camera::BlendShot1 - 1 + blend), shotName);
    return 0;
}

/**
  \brief GameCameraShot.SetBlendPoint(shot, blend, point): sets the blend point of blend slot blend (1 to 5).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82988048
int SetBlendPoint(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float point = Binding::GetFloat(lua, 3);
    int blend = Binding::GetInt(lua, 2);
    // The slots are numbered from 1 in the script.
    shot->SetFloatParameterValue(static_cast<Sk8::Camera::ShotParameterID>(Sk8::Camera::BlendPoint1 - 1 + blend), point);
    return 0;
}

/**
  \brief GameCameraShot.SetBlendValue(shot, value): sets the blend value.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82988118
int SetBlendValue(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::BlendValue, value);
    return 0;
}

/**
  \brief GameCameraShot.SetBlendSmoothing(shot, value): sets the blend smoothing.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x829881C0
int SetBlendSmoothing(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::BlendSmoothing, value);
    return 0;
}

/**
  \brief GameCameraShot.SetBlendType(shot, value): sets the blend type.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82998088
int SetBlendType(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    Sk8::Camera::BlendTypeID value = Binding::GetEnum<Sk8::Camera::BlendTypeID>(lua, 2);
    shot->SetDiscreteParameterValue(Sk8::Camera::BlendType, value);
    return 0;
}

/**
  \brief GameCameraShot.SetShotType(shot, value): sets the shot type.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82998138
int SetShotType(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    Sk8::Camera::ShotTypeID value = Binding::GetEnum<Sk8::Camera::ShotTypeID>(lua, 2);
    shot->SetDiscreteParameterValue(Sk8::Camera::ShotType, value);
    return 0;
}

/**
  \brief GameCameraShot.SetShotBlur(shot, value): sets the motion blur of the shot.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82988268
int SetShotBlur(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::ShotBlur, value);
    return 0;
}

/**
  \brief GameCameraShot.SetTransitionBlur(shot, value): sets the motion blur of the transition.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82988310
int SetTransitionBlur(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::TransitionBlur, value);
    return 0;
}

/**
  \brief GameCameraShot.SetOpacity(shot, value): sets the opacity.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x829883B8
int SetOpacity(lua_State *lua)
{
    Sk8::Camera::ShotDefinition *shot = Binding::GetCameraShot(lua, 1);
    float value = Binding::GetFloat(lua, 2);
    shot->SetFloatParameterValue(Sk8::Camera::Opacity, value);
    return 0;
}

} // namespace ModuleGameCameraShot

/**
  \brief Registers the GameCameraShot module's functions in the global table GameCameraShot.
  \param lua  The Lua state.
*/
// 0x829ACAF8
void BindModuleGameCameraShot(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "Create", ModuleGameCameraShot::Create },
        { Binding::BIND::TYPE_FUNC, "PushGroup", ModuleGameCameraShot::PushGroup },
        { Binding::BIND::TYPE_FUNC, "PopGroup", ModuleGameCameraShot::PopGroup },
        { Binding::BIND::TYPE_FUNC, "SetHeadingAngle", ModuleGameCameraShot::SetHeadingAngle },
        { Binding::BIND::TYPE_FUNC, "SetTransitionTime", ModuleGameCameraShot::SetTransitionTime },
        { Binding::BIND::TYPE_FUNC, "SetHeadingSmoothing", ModuleGameCameraShot::SetHeadingSmoothing },
        { Binding::BIND::TYPE_FUNC, "SetElevation", ModuleGameCameraShot::SetElevation },
        { Binding::BIND::TYPE_FUNC, "SetElevationSmoothing", ModuleGameCameraShot::SetElevationSmoothing },
        { Binding::BIND::TYPE_FUNC, "SetArmLength", ModuleGameCameraShot::SetArmLength },
        { Binding::BIND::TYPE_FUNC, "SetFixedDutchAngle", ModuleGameCameraShot::SetFixedDutchAngle },
        { Binding::BIND::TYPE_FUNC, "SetLensSize", ModuleGameCameraShot::SetLensSize },
        { Binding::BIND::TYPE_FUNC, "SetMirrorForStance", ModuleGameCameraShot::SetMirrorForStance },
        { Binding::BIND::TYPE_FUNC, "SetSnapToReferencePoint", ModuleGameCameraShot::SetSnapToReferencePoint },
        { Binding::BIND::TYPE_FUNC, "SetFollowSubjectInAir", ModuleGameCameraShot::SetFollowSubjectInAir },
        { Binding::BIND::TYPE_FUNC, "SetUsePreviousShot", ModuleGameCameraShot::SetUsePreviousShot },
        { Binding::BIND::TYPE_FUNC, "SetSubject", ModuleGameCameraShot::SetSubject },
        { Binding::BIND::TYPE_FUNC, "SetAnchor", ModuleGameCameraShot::SetAnchor },
        { Binding::BIND::TYPE_FUNC, "SetCompassNorth", ModuleGameCameraShot::SetCompassNorth },
        { Binding::BIND::TYPE_FUNC, "SetCollisionHint", ModuleGameCameraShot::SetCollisionHint },
        { Binding::BIND::TYPE_FUNC, "SetFramingX", ModuleGameCameraShot::SetFramingX },
        { Binding::BIND::TYPE_FUNC, "SetFramingY", ModuleGameCameraShot::SetFramingY },
        { Binding::BIND::TYPE_FUNC, "SetPanSmoothing", ModuleGameCameraShot::SetPanSmoothing },
        { Binding::BIND::TYPE_FUNC, "SetTiltSmoothing", ModuleGameCameraShot::SetTiltSmoothing },
        { Binding::BIND::TYPE_FUNC, "SetHeadWeight", ModuleGameCameraShot::SetHeadWeight },
        { Binding::BIND::TYPE_FUNC, "SetHipsWeight", ModuleGameCameraShot::SetHipsWeight },
        { Binding::BIND::TYPE_FUNC, "SetGrindWeight", ModuleGameCameraShot::SetGrindWeight },
        { Binding::BIND::TYPE_FUNC, "SetCOMWeight", ModuleGameCameraShot::SetCOMWeight },
        { Binding::BIND::TYPE_FUNC, "SetBoardWeight", ModuleGameCameraShot::SetBoardWeight },
        { Binding::BIND::TYPE_FUNC, "SetTrajectoryWeight", ModuleGameCameraShot::SetTrajectoryWeight },
        { Binding::BIND::TYPE_FUNC, "SetAnchorWeight", ModuleGameCameraShot::SetAnchorWeight },
        { Binding::BIND::TYPE_FUNC, "SetBlendShot", ModuleGameCameraShot::SetBlendShot },
        { Binding::BIND::TYPE_FUNC, "SetBlendPoint", ModuleGameCameraShot::SetBlendPoint },
        { Binding::BIND::TYPE_FUNC, "SetBlendValue", ModuleGameCameraShot::SetBlendValue },
        { Binding::BIND::TYPE_FUNC, "SetBlendSmoothing", ModuleGameCameraShot::SetBlendSmoothing },
        { Binding::BIND::TYPE_FUNC, "SetBlendType", ModuleGameCameraShot::SetBlendType },
        { Binding::BIND::TYPE_FUNC, "SetShotType", ModuleGameCameraShot::SetShotType },
        { Binding::BIND::TYPE_FUNC, "SetShotBlur", ModuleGameCameraShot::SetShotBlur },
        { Binding::BIND::TYPE_FUNC, "SetTransitionBlur", ModuleGameCameraShot::SetTransitionBlur },
        { Binding::BIND::TYPE_FUNC, "SetOpacity", ModuleGameCameraShot::SetOpacity },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "GameCameraShot", binding);
}

} // namespace Lua
