// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The camera shot parameters as an X-macro list: one SHOT_PARAMETER line per ShotParameterID, in id order.
// SHOT_PARAMETER(name, kind, value type, value format, InterpolationStyle, label, units, description); see the end.
#ifdef SHOT_PARAMETER
SHOT_PARAMETER(ShotType,               Discrete,   ShotTypeID,                NULL,    IS_NONE,     "Shot type",               "",    "Type of shot")

SHOT_PARAMETER(TransitionTime,         Float,      float,                     "%0.2f", IS_NONE,     "Transition time",         "s",   "")
SHOT_PARAMETER(ArmLength,              Float,      float,                     "%0.2f", IS_DURATION, "Arm length",              "m",   "The distance of the camera from the subject")
SHOT_PARAMETER(LensLength,             Float,      float,                     "%0.0f", IS_DURATION, "Lens length",             "mm",  "Wide-to-telephoto control (small value = wide angle, large value = zoomed in)")

// Smoothing (0..1), then the influence of each point on the camera reference point
SHOT_PARAMETER(DirectionSmoothing,     Float,      float,                     "%0.2f", IS_DURATION, "Direction smoothing",     "",    "Smoothes the direction of the subject (0..1)")
SHOT_PARAMETER(ElevationSmoothing,     Float,      float,                     "%0.2f", IS_DURATION, "Elevation smoothing",     "",    "Smoothes the camera height changes (0..1)")
SHOT_PARAMETER(PanSmoothing,           Float,      float,                     "%0.2f", IS_DURATION, "Pan smoothing",           "",    "Smoothes camera panning motion (0..1)")
SHOT_PARAMETER(TiltSmoothing,          Float,      float,                     "%0.2f", IS_DURATION, "Tilt smoothing",          "",    "Smoothes camera tilting motion (0..1)")
SHOT_PARAMETER(HeadWeight,             Float,      float,                     "%0.2f", IS_DURATION, "Head",                    "",    "Influence of the position of the skater's head on the camera reference point")
SHOT_PARAMETER(HipsWeight,             Float,      float,                     "%0.2f", IS_DURATION, "Hips",                    "",    "Influence of the position of the skater's hips on the camera reference point")
SHOT_PARAMETER(GrindWeight,            Float,      float,                     "%0.2f", IS_DURATION, "Grind",                   "",    "Influence of the position of the grind point on the camera reference point")
SHOT_PARAMETER(COMWeight,              Float,      float,                     "%0.2f", IS_DURATION, "Center of mass",          "",    "Influence of the position of the skater's centre of mass on the camera reference point")
SHOT_PARAMETER(BoardWeight,            Float,      float,                     "%0.2f", IS_DURATION, "Board",                   "",    "Influence of the position of the skateboard on the camera reference point")
SHOT_PARAMETER(TrajectoryWeight,       Float,      float,                     "%0.2f", IS_DURATION, "Trajectory",              "",    "Influence of the position of the current trajectory point on the camera reference point")
SHOT_PARAMETER(AnchorWeight,           Float,      float,                     "%0.2f", IS_DURATION, "Anchor",                  "",    "Influence of the position of the current anchor point on the camera reference point")

// Rig orientation and framing angles (radians, shown in degrees)
SHOT_PARAMETER(Heading,                Angle,      float,                     NULL,    IS_DURATION, "Heading",                 "deg", "")
SHOT_PARAMETER(Elevation,              Angle,      float,                     NULL,    IS_DURATION, "Elevation",               "deg", "")
SHOT_PARAMETER(FixedDutch,             Angle,      float,                     NULL,    IS_DURATION, "Fixed dutch",             "deg", "")
SHOT_PARAMETER(FramingX,               Angle,      float,                     NULL,    IS_DURATION, "Framing X",               "deg", "")
SHOT_PARAMETER(FramingY,               Angle,      float,                     NULL,    IS_DURATION, "Framing Y",               "deg", "")

SHOT_PARAMETER(FollowSubjectInAir,     Toggle,     bool,                      NULL,    IS_INSTANT,  "Follow subject in air",   "",    "Follows the jump height of the skater when in air")
SHOT_PARAMETER(MirrorForStance,        Toggle,     bool,                      NULL,    IS_INSTANT,  "Mirror for stance",       "",    "Mirrors arm heading if skater changes stance")
SHOT_PARAMETER(SnapToReferencePoint,   Toggle,     bool,                      NULL,    IS_INSTANT,  "Snap to reference point", "",    "When set to true, snaps immediately to the new shot's reference point")
SHOT_PARAMETER(UsePreviousShot,        Toggle,     bool,                      NULL,    IS_INSTANT,  "Use previous shot",       "",    "Use the position, framing and lens length from the previous shot")
SHOT_PARAMETER(ShotBlur,               Float,      float,                     "%0.2f", IS_DURATION, "Shot blur",               "",    "Motion blur exaggeration during shot (1 = no exaggeration)")
SHOT_PARAMETER(TransitionBlur,         Float,      float,                     "%0.2f", IS_INSTANT,  "Transition blur",         "",    "Motion blur exaggeration during transition (1 = no exaggeration)")
SHOT_PARAMETER(Opacity,                Float,      float,                     "%0.2f", IS_DURATION, "Opacity",                 "",    "Skater opacity (0..1)")

SHOT_PARAMETER(Collision,              Discrete,   CollisionHint,             NULL,    IS_INSTANT,  "Collision",               "",    "Sets camera collision state")
SHOT_PARAMETER(Subjects,               Discrete,   SubjectList,               NULL,    IS_INSTANT,  "Subjects",                "",    "List of subjects to frame")
SHOT_PARAMETER(Anchor,                 Discrete,   AnchorID,                  NULL,    IS_INSTANT,  "Anchor",                  "",    "Anchor point to attach camera rig to")
SHOT_PARAMETER(CompassNorth,           Discrete,   CompassNorthID,            NULL,    IS_INSTANT,  "Compass north",           "",    "How should the camera calcalate true north, or 0 degrees heading")

// Blended shots (ShotType ST_BLENDED): shots 1-5, each with the blend value at which it applies (BlendPointN);
// the current blend value, read from the BlendType input (BlendValue itself for BT_STATIC) and smoothed by
// BlendSmoothing, picks the two neighbouring shots to blend between.
SHOT_PARAMETER(BlendShot1,             ShotChoice, ShotDefinition *,          NULL,    IS_NONE,     "Shot 1",                  "",    "Blend shot 1")
SHOT_PARAMETER(BlendShot2,             ShotChoice, ShotDefinition *,          NULL,    IS_NONE,     "Shot 2",                  "",    "Blend shot 2")
SHOT_PARAMETER(BlendShot3,             ShotChoice, ShotDefinition *,          NULL,    IS_NONE,     "Shot 3",                  "",    "Blend shot 3")
SHOT_PARAMETER(BlendShot4,             ShotChoice, ShotDefinition *,          NULL,    IS_NONE,     "Shot 4",                  "",    "Blend shot 4")
SHOT_PARAMETER(BlendShot5,             ShotChoice, ShotDefinition *,          NULL,    IS_NONE,     "Shot 5",                  "",    "Blend shot 5")
SHOT_PARAMETER(BlendPoint1,            Float,      float,                     "%0.2f", IS_NONE,     "Value 1",                 "",    "Blend value 1 (0..1)")
SHOT_PARAMETER(BlendPoint2,            Float,      float,                     "%0.2f", IS_NONE,     "Value 2",                 "",    "Blend value 2 (0..1)")
SHOT_PARAMETER(BlendPoint3,            Float,      float,                     "%0.2f", IS_NONE,     "Value 3",                 "",    "Blend value 3 (0..1)")
SHOT_PARAMETER(BlendPoint4,            Float,      float,                     "%0.2f", IS_NONE,     "Value 4",                 "",    "Blend value 4 (0..1)")
SHOT_PARAMETER(BlendPoint5,            Float,      float,                     "%0.2f", IS_NONE,     "Value 5",                 "",    "Blend value 5 (0..1)")
SHOT_PARAMETER(BlendValue,             Float,      float,                     "%0.2f", IS_NONE,     "Blend value",             "",    "Blend value 1 (0..1)")
SHOT_PARAMETER(BlendType,              Discrete,   BlendTypeID,               NULL,    IS_NONE,     "Blend type",              "",    "Type of blend shot")
SHOT_PARAMETER(BlendSmoothing,         Float,      float,                     "%0.2f", IS_NONE,     "Blend smoothing",         "",    "Smoothing of blend value (0..1) 0 for none, 1 for maximum")


SHOT_PARAMETER(WorldHeading,           Angle,      float,                     NULL,    IS_DURATION, "WorldHeading",            "deg", "")
SHOT_PARAMETER(WorldArmOrientation,    Quaternion, rw::math::vpu::Quaternion, NULL,    IS_DURATION, "WorldArmOrientation",     "",    "Quaternion")
SHOT_PARAMETER(WorldCameraOrientation, Quaternion, rw::math::vpu::Quaternion, NULL,    IS_DURATION, "WorldCameraOrientation",  "",    "Quaternion")
#else // SHOT_PARAMETER

// The list above is expanded wherever this file is included with SHOT_PARAMETER defined: shotparameter.h
// declares one parameter class per line (<name>ShotParameter); ShotParameterFactory.h builds its offset table,
// CreateShotParameter and the name, units and description lookups from it; ShotDefinitionFile::WriteShot writes
// each parameter of a shot (#name = value). The arguments:
//   name                the ShotParameterID enumerator; the parameter class is <name>ShotParameter.
//   kind                the class the parameter class derives from, <kind>ShotParameter: Float, Angle, Toggle,
//                       Discrete (DiscreteShotParameter<value type>), ShotChoice or Quaternion.
//   value type          the type of the value (the enum of a Discrete parameter).
//   value format        the printf format of a Float value (GetValueString, the shot definition file); NULL for the
//                       other kinds, whose base class formats the value.
//   InterpolationStyle  how the parameter changes during a shot transition; Toggle and ShotChoice parameters keep
//                       their base class's style (IS_INSTANT, IS_NONE), which the list repeats.
//   label, units, description  the texts the shot editor shows.
//
// Included without SHOT_PARAMETER, this file is a header: the parameter classes (shotparameter.h) and the camera
// types below, which other camera headers take from here.

#ifndef CAMERA_CONTROLLERS_GAME_SHOTPARAMETERDEFINITIONS_H
#define CAMERA_CONTROLLERS_GAME_SHOTPARAMETERDEFINITIONS_H

#include "shotparameter.h"

namespace Sk8 {
namespace Camera {

/// Player state the actor writes for the camera rig (Actor::WriteCamPlayerDataTo): whether the skater is wiping out.
struct CamPlayerData
{
    unsigned int mIsWipingOut : 1;
};

/// The four corners of a rectangle, clockwise from the top left.
enum Corner
{
    TOP_LEFT = 0,
    TOP_RIGHT = 1,
    BOTTOM_RIGHT = 2,
    BOTTOM_LEFT = 3,
    NUM_CORNERS = 4,
};

/// The framing techniques of the frame composer (FrameComposer::GetTechnique).
enum FramingTechniqueID
{
    FRAMINGTECHNIQUE_RELATIVE = 0,
    FRAMINGTECHNIQUE_MIXED = 1,
    FRAMINGTECHNIQUE_MAX = 2,
};

/// Output of the path evaluator: the collision time along the evaluated camera path, whether the output is valid and
/// whether the subject was in the air.
struct PathEvaluatorOutput
{
    float mCollisionTime;
    bool mValid;
    bool mWasInAir;
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_SHOTPARAMETERDEFINITIONS_H

#endif // SHOT_PARAMETER
