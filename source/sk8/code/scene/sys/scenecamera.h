// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::SceneCamera (the ICE scene camera), the ICE editor time controller and the game's ICE hooks.

#ifndef SCENE_SYS_SCENECAMERA_H
#define SCENE_SYS_SCENECAMERA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presentation/interfaces/itimecontroller.h"
#include "scene/iscenecamera.h"

class ICETakeData;
namespace Sk8 {
namespace Challenge {

struct tCameraPanInfo;

} // namespace Challenge

namespace Scene {

struct SceneOverlayUsage_t;

/// The time controller the ICE editor plays scenes with: replay time from a start frame, never rewinding,
/// ignoring input.
class ICEEditorDummyTimeController : public Sk8::IgnoreInputTimeController
{
    unsigned int mCurrentReplayFrame;

public:
    // 0x82F5C860
    ICEEditorDummyTimeController(unsigned int startframe)
    : mCurrentReplayFrame(startframe)
    {
    }

    // 0x82F5C8D0
    virtual ~ICEEditorDummyTimeController()
    {
    }

    /**
      \brief The current replay frame, advancing at normal speed.
    */
    // 0x82F5C880
    virtual Sk8::ITimeController::TimeInfo GetTickCount() const
    {
        static Sk8::ITimeController::eTimeControllerTimeDirection timedirection = Sk8::ITimeController::kTimeControllerTimeDirection_Advancing;
        return Sk8::ITimeController::TimeInfo(mCurrentReplayFrame, 1.0f, 1.0f, timedirection);
    }

    // 0x82F5C8B8
    virtual bool IsInReplay() const
    {
        return true;
    }

    // 0x82F5C8C8
    virtual void Update(float dT)
    {
    }

    void SetCurrentFrame(unsigned int);

    void SetStartFrame(unsigned int);

    void SetEndFrame(unsigned int);
};

/// The scene camera: the ICE take cameras of a scene (eye, look-at, field of view at time zero, photo
/// shot times, overlays), initialised with the ICE editor channels.
class SceneCamera : public ISceneCamera
{
    bool mSceneCameraInitialized;

public:
    SceneCamera();

    virtual ~SceneCamera();

    virtual void Init();

    virtual void Purge();

    virtual bool GetCameraComponentsAtTimeZero(unsigned int sceneHash, rw::math::vpu::Vector3 &camEyepos, rw::math::vpu::Vector3 &camLookpos, rw::math::vpu::Vector3 &camLookdir, float &camFOV);

    virtual void GetCameraAtTimeZero(unsigned int sceneHash, Sk8::Challenge::tCameraPanInfo *pCameraPanInfo);

    virtual float GetTimeAtPhotoShot(unsigned int sceneHash, unsigned int index);

    virtual bool GetListOfOverlays(unsigned int sceneHash, SceneOverlayUsage_t &sceneOverlayUsage);

    void UpdateInput();

    void UpdateFrameBegin(float dt);

    void UpdateFrameEnd(float dt);

private:
    bool GetOverlaysFromTake(ICETakeData *takeData, SceneOverlayUsage_t &sceneOverlayUsage);
};

} // namespace Scene

void *UserICEAlloc(unsigned int size, const char *debug_name);

void UserICEFree(void *ptr);

// The Sk8::ICE functions (EditorOn, EditorOff, Load, Unload, RegisterChannels, Init, Purge) are
// declared only in scenecamera.cpp: a Sk8::ICE namespace visible here would hide the global ICE
// namespace from headers that name ICE:: types inside namespace Sk8.
} // namespace Sk8

#endif // SCENE_SYS_SCENECAMERA_H
