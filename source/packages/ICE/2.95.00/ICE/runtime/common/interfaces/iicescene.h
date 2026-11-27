// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE scene interface: the game-side scene (an animated sequence) that ICE cameras play against.

#ifndef ICE_RUNTIME_COMMON_INTERFACES_IICESCENE_H
#define ICE_RUNTIME_COMMON_INTERFACES_IICESCENE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"

namespace ICE {

struct Matrix4;
struct Vector3;

} // namespace ICE

/// Interface ICE uses to follow a game scene: its hash and camera track, playback control and
/// time, and the scene's placement (orientation and position) in the world. Implemented by the
/// game (ICESceneBridge).
class ICEScene
{
public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    // 0x82A69980
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x82A69968
    ICEScene()
    {
    }

    // 0x82A69988
    virtual ~ICEScene()
    {
    }

    virtual unsigned int GetSceneHash() = 0;

    virtual int GetCameraTrackNumber() = 0;

    virtual void HandleCameraFinished() = 0;

    virtual bool IsControllingCamera() = 0;

    virtual bool IsCameraFixingElevation() = 0;

    virtual float GetTimeTotalLength() = 0;

    virtual float GetTimeElapsed() = 0;

    virtual void SetTime(float time) = 0;

    virtual bool Pause() = 0;

    virtual bool UnPause() = 0;

    virtual bool IsPlaying() = 0;

    virtual bool IsPaused() = 0;

    virtual bool IsQueueing() = 0;

    virtual const ICE::Matrix4 &GetOrientation() = 0;

    virtual const ICE::Vector3 &GetPosition() = 0;
};

#endif // ICE_RUNTIME_COMMON_INTERFACES_IICESCENE_H
