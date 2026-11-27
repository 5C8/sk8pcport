// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Camera::ShotParameterID: ids of the parameters of a camera shot definition.

#ifndef CAMERA_CONTROLLERS_GAME_SHOTPARAMETERID_H
#define CAMERA_CONTROLLERS_GAME_SHOTPARAMETERID_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Camera {

/// Ids of the parameters of a camera shot definition (shot type, transition time, arm and lens length,
/// smoothing, subject weights, heading and elevation, framing, blending, ...); PARAMETERID_COUNT is the number
/// of parameters.
enum ShotParameterID
{
    ShotType = 0,
    TransitionTime = 1,
    ArmLength = 2,
    LensLength = 3,
    DirectionSmoothing = 4,
    ElevationSmoothing = 5,
    PanSmoothing = 6,
    TiltSmoothing = 7,
    HeadWeight = 8,
    HipsWeight = 9,
    GrindWeight = 10,
    COMWeight = 11,
    BoardWeight = 12,
    TrajectoryWeight = 13,
    AnchorWeight = 14,
    Heading = 15,
    Elevation = 16,
    FixedDutch = 17,
    FramingX = 18,
    FramingY = 19,
    FollowSubjectInAir = 20,
    MirrorForStance = 21,
    SnapToReferencePoint = 22,
    UsePreviousShot = 23,
    ShotBlur = 24,
    TransitionBlur = 25,
    Opacity = 26,
    Collision = 27,
    Subjects = 28,
    Anchor = 29,
    CompassNorth = 30,
    BlendShot1 = 31,
    BlendShot2 = 32,
    BlendShot3 = 33,
    BlendShot4 = 34,
    BlendShot5 = 35,
    BlendPoint1 = 36,
    BlendPoint2 = 37,
    BlendPoint3 = 38,
    BlendPoint4 = 39,
    BlendPoint5 = 40,
    BlendValue = 41,
    BlendType = 42,
    BlendSmoothing = 43,
    WorldHeading = 44,
    WorldArmOrientation = 45,
    WorldCameraOrientation = 46,
    PARAMETERID_COUNT = 47,
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_SHOTPARAMETERID_H
