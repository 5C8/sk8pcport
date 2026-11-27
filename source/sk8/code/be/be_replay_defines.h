// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE replay editor keyframe types.

#ifndef BE_BE_REPLAY_DEFINES_H
#define BE_BE_REPLAY_DEFINES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_online.h"

namespace Sk8 {
namespace BE {

/// One replay editor keyframe: frame, camera, effect and playback speed (percent).
struct tBasicReplayKeyframe
{
    int mFrame;
    eSk8_REPLAYMODIFIER_CAMERA mCamera;
    int mEffect;
    int mSpeed;

    // 0x82CAF468
    tBasicReplayKeyframe()
    : mCamera(eSk8_REPLAYMODIFIER_CAMERA_1),
          mFrame(-1),
          mEffect(0),
          mSpeed(100)
    {
    }

    // 0x82CAD270
    void Default()
    {
        mCamera = eSk8_REPLAYMODIFIER_CAMERA_1;
        mFrame = -1;
        mEffect = 0;
        mSpeed = 100;
    }
};

/// A replay keyframe with the name of the Apt instance that shows it.
struct tReplayKeyframe
{
    tBasicReplayKeyframe keyframe;
    char AptInstanceName[16];

    // 0x838E7780
    tReplayKeyframe()
    {
        Default();
    }

    // 0x838E77B8
    void Default()
    {
        keyframe.Default();
        AptInstanceName[0] = 0;
    }
};

} // namespace BE
} // namespace Sk8

namespace Sk8 {
namespace BE {

/// Keyframes in a timeline (tBasicKeyframes). Neither PDB names this constant (no S_CONSTANT of
/// value 20 in simpres_lib.obj or any Skate 2 module, no such enumerator in either type stream),
/// so the original probably wrote 20; one shared name here, since manualtimecontroller.cpp and
/// encodertimecontroller.cpp compile as one unit (simpres_lib.cpp) and both loop over a timeline.
enum { kNumTimelineKeyframes = 20 };

/// A replay timeline of 20 basic keyframes (320 bytes), passed by pointer in the cMsgFETimeline and
/// cMsgReceiveEncoderTimeline messages.
struct tBasicKeyframes
{
    tBasicReplayKeyframe keyframes[kNumTimelineKeyframes];
};

} // namespace BE
} // namespace Sk8

#endif // BE_BE_REPLAY_DEFINES_H
