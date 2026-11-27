// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::IScenePlayer: the interface of the scene (cut scene) player.

#ifndef SCENE_ISCENEPLAYER_H
#define SCENE_ISCENEPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"
#include "sceneerror.h"

namespace Sk8 {
namespace Scene {

/// Plays scenes by handle: create, prepare, play/pause/stop, time and location queries, the audio and
/// front-end preload handshake and the replay frame range (implemented by ScenePlayer).
class IScenePlayer
{
public:
    // 0x82F543C8
    IScenePlayer()
    {
    }

    // 0x82F543E0
    virtual ~IScenePlayer()
    {
    }

    virtual bool IsFreezingStreamer() = 0;

    virtual bool IsCharacterClothOn() = 0;

    virtual bool IsCharacterCloneOn() = 0;

    virtual void AudioQueueForStart(unsigned int) = 0;

    virtual bool IsAudioReadyForStart() = 0;

    virtual void FERequestPreload(unsigned int) = 0;

    virtual bool IsFEPreloaded() = 0;

    virtual void SetFEPreloaded() = 0;

    void FEWaitForGo();

    bool IsFEGo();

    void SetFEGo();

    virtual unsigned int Create(unsigned int, int) = 0;

    virtual SceneError Destroy(unsigned int) = 0;

    virtual SceneError Prepare(unsigned int) = 0;

    virtual bool IsPlaying(unsigned int) = 0;

    virtual bool IsPaused(unsigned int) = 0;

    virtual bool IsQueuing(unsigned int) = 0;

    virtual SceneError Play(unsigned int) = 0;

    virtual SceneError Pause(unsigned int) = 0;

    virtual SceneError UnPause(unsigned int) = 0;

    virtual SceneError Stop(unsigned int) = 0;

    virtual SceneError HandleCameraFinished(unsigned int) = 0;

    virtual void SetTimeElapsed(unsigned int, float) = 0;

    virtual float GetTimeElapsed(unsigned int) = 0;

    virtual float GetTimeLength(unsigned int) = 0;

    virtual unsigned int GetActiveSceneHandle(unsigned int) = 0;

    virtual unsigned int GetNumActiveScenes() = 0;

    virtual unsigned int GetSceneHash(unsigned int) = 0;

    virtual int GetSceneCameraTrack(unsigned int) = 0;

    virtual rw::math::vpu::Vector3 GetLocation(unsigned int) = 0;

    virtual rw::math::vpu::Vector3 GetOrientation(unsigned int) = 0;

    virtual void SetReplayStartFrame(unsigned int) = 0;

    virtual void SetReplayEndFrame(unsigned int) = 0;

    virtual unsigned int GetReplayStartFrame() = 0;

    virtual unsigned int GetReplayEndFrame() = 0;

    virtual void SetSceneTimeMult(float) = 0;

    virtual void SetFreezeTimeMult(float) = 0;

    virtual void SetFreezeResetCounter(float) = 0;

    virtual void SetStreamTimeMult(float) = 0;

    virtual float GetDeltaTimeMult() = 0;
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_ISCENEPLAYER_H
