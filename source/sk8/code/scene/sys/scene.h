// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::Scene (a playing scene) and its replay time controller.

#ifndef SCENE_SYS_SCENE_H
#define SCENE_SYS_SCENE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iaddentities.h"
#include "sceneloader.h"
#include "eventsys/runtime/hermes.h"
#include "presentation/interfaces/itimecontroller.h"
#include "sk8extern/scene/scenetypeids.h"
#include "generated/eventsys/messages/cmsgstreamerstalledprestopres.h"
namespace Sk8 {
namespace FE {

class SubTitler;

} // namespace FE

class IDataSysClient;
namespace Scene {

class IEntity;

} // namespace Scene
} // namespace Sk8

class cMsgStreamerStalledPresToPres;

namespace Sk8 {
namespace Scene {

/// A playing scene (cut scene): its hash, camera track, play state and time, location and transform,
/// which game systems it controls while it plays (simulation, front end, replay, streamer, camera,
/// post effects, audio, world render, subtitles) and the entities it animates.
class Scene : public IAddEntities
{
public:
    enum ePlayState
    {
        PLAY_STATE_STOPPED = 0,
        PLAY_STATE_PAUSED = 1,
        PLAY_STATE_PLAYING = 2,
        PLAY_STATE_COUNT = 3,
    };

private:
    unsigned int mInstanceID;
    Scene::ePlayState mPlayState;
    bool mCameraFinished;
    float mTimeElapsed;
    float mTimeLength;
    eSceneType mSceneType;
    unsigned int mSceneHash;
    int mCameraTrack;
    rw::math::vpu::Vector3 mLocation;
    rw::math::vpu::Vector3 mOrientation;
    rw::math::vpu::Matrix44 mTransform;
    bool mIsControllingSimulation;
    bool mIsControllingFrontEnd;
    bool mIsControllingReplay;
    bool mIsControllingStreamer;
    bool mIsControllingCamera;
    bool mIsControllingPostFX;
    bool mIsControllingAudio;
    bool mIsControllingWorldRender;
    bool mIsControllingSubtitler;
    bool mEditorWaitForQueuing;
    eastl::vector<IEntity *,xcore::eastl_alloc<39> > mSceneEntities;
    Sk8::FE::SubTitler *mSubtitler;

public:
    Scene(unsigned int sceneHash, int cameraTrack);

    virtual ~Scene();

    virtual void AddEntity(IEntity *entity);

    bool Init(unsigned int instanceID);

    void Purge();

    unsigned int GetSceneHash()
    {
        return mSceneHash;
    }

    int GetCameraTrack()
    {
        return mCameraTrack;
    }

    void SetCameraTrack(int);

    void SetLocation(rw::math::vpu::Vector3 &);

    // not in the binary (inlined in every caller)
    rw::math::vpu::Vector3 GetLocation()
    {
        return mLocation;
    }

    void SetOrientation(rw::math::vpu::Vector3 &);

    // not in the binary (inlined in every caller)
    rw::math::vpu::Vector3 GetOrientation()
    {
        return mOrientation;
    }

    void Prepare();

    bool IsPlaying();

    bool IsPaused();

    bool IsQueuing();

    void Play();

    void Pause();

    void UnPause();

    void Stop();

    void HandleCameraFinished();

    void SetTimeElapsed(float time);

    float GetTimeElapsed()
    {
        return mTimeElapsed;
    }

    float GetTimeLength()
    {
        return mTimeLength;
    }

    void Update(float deltaTime);

    bool IsControllingSimulation();

    bool IsControllingCamera();

    bool IsControllingReplay();

    void SwapAnimation(unsigned int entityIndex, const char *animDBName, const char *animPlayName);

private:
    void ComputeTransform(rw::math::vpu::Matrix44 &transform, const rw::math::vpu::Vector3 &location, const rw::math::vpu::Vector3 &orientation);

    void ChangePlayState(Scene::ePlayState new_state);

    void ResetTime();

    void AddTime(float deltaTime);

    void QueuingStart();

    void QueuingReady();

    void QueuingCheck();

    void QueuingKill();

    void BindToGame();

    void UnBindToGame();

    void ClearFreezeTimeControl();

    void InitFreezeTimeControl();

    void UpdateFreezeTimeControl(float);
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_SCENE_H
