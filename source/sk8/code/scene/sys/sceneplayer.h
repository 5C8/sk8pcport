// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ScenePlayer: plays the NIS scenes and keeps their instances.

#ifndef SCENE_SYS_SCENEPLAYER_H
#define SCENE_SYS_SCENEPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "instancemanager.h"
#include "scene/isceneplayer.h"

namespace Sk8 {
namespace Scene {

class Scene;

/// Plays the NIS (non-interactive sequence) scenes: IScenePlayer on top of an InstanceManager of Scene instances addressed
/// by handle (Create, Prepare, Play, Pause, UnPause, Stop, Destroy, time and location queries). Update ticks the scenes
/// with the scene, freeze and stream time multipliers (freeze times out after a counter), and holds the audio speech
/// and front end (FE) preload/go flags the scenes wait on.
class ScenePlayer : public IScenePlayer, protected InstanceManager<unsigned int,Scene *>
{
    unsigned int mStartFrame;
    unsigned int mEndFrame;
    float mSceneTimeMult;
    float mFreezeTimeMult;
    float mFreezeCount;
    float mStreamTimeMult;
    int mAudioSpeechCharacter;
    int mAudioSpeechID;
    bool mAudioSpeechWait;
    bool mAudioPostWait;
    bool mIsFEWaitForPreload;
    bool mIsFEWaitForGo;

public:
    ScenePlayer();

    virtual ~ScenePlayer();

    virtual bool IsFreezingStreamer();

    virtual bool IsCharacterClothOn();

    virtual bool IsCharacterCloneOn();

    virtual void AudioQueueForStart(unsigned int sceneHash);

    virtual bool IsAudioReadyForStart();

    virtual void FERequestPreload(unsigned int sceneHash);

    virtual bool IsFEPreloaded();

    virtual void SetFEPreloaded();

    void FEWaitForGo();

    bool IsFEGo();

    void SetFEGo();

    virtual unsigned int Create(unsigned int sceneHash, int cameraTrack);

    virtual SceneError Destroy(unsigned int sceneInstanceHandle);

    virtual SceneError Prepare(unsigned int sceneInstanceHandle);

    virtual bool IsPlaying(unsigned int sceneInstanceHandle);

    virtual bool IsPaused(unsigned int sceneInstanceHandle);

    virtual bool IsQueuing(unsigned int sceneInstanceHandle);

    virtual SceneError Play(unsigned int sceneInstanceHandle);

    virtual SceneError Pause(unsigned int sceneInstanceHandle);

    virtual SceneError UnPause(unsigned int sceneInstanceHandle);

    virtual SceneError Stop(unsigned int sceneInstanceHandle);

    virtual SceneError HandleCameraFinished(unsigned int sceneInstanceHandle);

    virtual void SetTimeElapsed(unsigned int sceneInstanceHandle, float time);

    virtual float GetTimeElapsed(unsigned int sceneInstanceHandle);

    virtual float GetTimeLength(unsigned int sceneInstanceHandle);

    virtual unsigned int GetActiveSceneHandle(unsigned int index);

    virtual unsigned int GetNumActiveScenes();

    virtual unsigned int GetSceneHash(unsigned int sceneInstanceHandle);

    virtual int GetSceneCameraTrack(unsigned int sceneInstanceHandle);

    virtual rw::math::vpu::Vector3 GetLocation(unsigned int sceneInstanceHandle);

    virtual rw::math::vpu::Vector3 GetOrientation(unsigned int sceneInstanceHandle);

    virtual void SetReplayStartFrame(unsigned int startFrame);

    virtual void SetReplayEndFrame(unsigned int endFrame);

    virtual unsigned int GetReplayStartFrame();

    virtual unsigned int GetReplayEndFrame();

    virtual void SetSceneTimeMult(float timeMult);

    virtual void SetFreezeTimeMult(float timeMult);

    virtual void SetFreezeResetCounter(float timeout);

    virtual void SetStreamTimeMult(float timeMult);

    virtual float GetDeltaTimeMult();

    void Update(float deltaTime);

    void SwapAnimation(unsigned int sceneInstanceHandle, unsigned int entityIndex, const char *animDBName, const char *animPlayName);

private:
    void UpdateFreezeTimeControl(float deltaTime);
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_SCENEPLAYER_H
