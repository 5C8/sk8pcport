// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE editor input descriptions: the editor's input actions and how each is driven from the joypad.

#ifndef ICE_RUNTIME_USER_PLUGINS_ICEUSERINPUTDESC_H
#define ICE_RUNTIME_USER_PLUGINS_ICEUSERINPUTDESC_H

#if defined _MSC_VER
    #pragma once
#endif

/// The editor's own input actions (indices into ICEInputDescriptions): bubble size, snapping,
/// moving, zooming and shuttle speed of the timeline, and the tangent scale.
enum ICEInputAction
{
    eICE_INPUT_BUBBLE_SIZE = 0,
    eICE_INPUT_SNAP = 1,
    eICE_INPUT_TIMELINE_MOVE = 2,
    eICE_INPUT_TIMELINE_ZOOM = 3,
    eICE_INPUT_TIMELINE_SPEED = 4,
    eICE_INPUT_TANGENT_SCALE = 5,
    eICE_NUM_INPUT_ACTIONS = 6,
};

/// How one input action is driven: its input type (ICEInputType), the buttons that increase and
/// decrease it, and the speed, acceleration and deceleration of the change.
struct ICEInputDescription
{
    int nInputType;
    int nIncButton;
    int nDecButton;
    float fIncDecSpeed;
    float fIncDecAccel;
    float fIncDecDecel;

    // 0x83942338
    int GetInputType()
    {
        return nInputType;
    }

    // 0x83942340
    int GetIncButton()
    {
        return nIncButton;
    }

    // 0x83942348
    int GetDecButton()
    {
        return nDecButton;
    }

    // 0x83942350
    float GetIncDecSpeed()
    {
        return fIncDecSpeed;
    }

    // 0x83942358
    float GetIncDecAccel()
    {
        return fIncDecAccel;
    }

    // 0x83942360
    float GetIncDecDecel()
    {
        return fIncDecDecel;
    }
};

#endif // ICE_RUNTIME_USER_PLUGINS_ICEUSERINPUTDESC_H
