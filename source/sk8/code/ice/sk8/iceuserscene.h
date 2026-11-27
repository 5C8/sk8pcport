// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game's ICE scene manager (User_ICESceneManager) and the ICE scene bridge to the game's scene player.

#ifndef ICE_SK8_ICEUSERSCENE_H
#define ICE_SK8_ICEUSERSCENE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icemath.h"
#include "ICE/runtime/common/interfaces/iicescene.h"
#include "ICE/runtime/common/interfaces/iicescenemanager.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector4.h"
#include "scene/iscenenotify.h"
#include "ice/sk8/iceuserrender.h"
/// The ICE scene of the game: a bridge to one scene instance of the game's scene player (gICESceneBridge); ICE plays
/// it while active, reading its time, location and orientation (converted to ICE axes).
class ICESceneBridge : public ICEScene
{
    bool mIsICESceneActive;
    unsigned int mSceneHandle;
    ICE::Matrix4 mSceneOrientation;
    ICE::Vector3 mScenePosition;

public:
    ICESceneBridge();

    virtual ~ICESceneBridge();

    virtual unsigned int GetSceneHash();

    virtual int GetCameraTrackNumber();

    virtual void HandleCameraFinished();

    virtual bool IsControllingCamera();

    virtual bool IsCameraFixingElevation();

    virtual void SetTime(float time);

    virtual bool Pause();

    virtual bool UnPause();

    virtual bool IsPlaying();

    virtual bool IsPaused();

    virtual bool IsQueueing();

    virtual float GetTimeTotalLength();

    virtual float GetTimeElapsed();

    virtual const ICE::Matrix4 &GetOrientation();

    virtual const ICE::Vector3 &GetPosition();

    void SetActive(bool bActive);

    void ConnectScene(unsigned int sceneInstanceHandle);

    void DisconnectScene(unsigned int sceneInstanceHandle);

    bool IsICESceneActive();

    bool ActivateICEScene(unsigned int sceneHash);

    void DeactivateICEScene();

    void PrintMathVector3(const rw::math::vpu::Vector3 &);

    void PrintMathVector4(const rw::math::vpu::Vector4 &);

    void ICEMatrixFromSkatePointAndNormal(const rw::math::vpu::Vector3 &point, const rw::math::vpu::Vector3 &normal, ICE::Matrix4 &mat);
};

/// The game's ICE scene manager: scenes come from the scene manager's directory and loader, the scene ICE plays is
/// gICESceneBridge; as a scene notify it connects the bridge to scene instances taking the camera or the streamer.
class User_ICESceneManager : public ICESceneManager, public Sk8::Scene::ISceneNotify
{
    bool mWaitForStreamer;

public:
    User_ICESceneManager()
    : mWaitForStreamer(false)
    {
    }

    virtual ~User_ICESceneManager()
    {
    }

    void Update();

    virtual bool LoadScene(unsigned int scene_hash, int markerIndex);

    bool LoadScene(unsigned int);

    virtual int GetMaxSceneNameLength()
    {
        return 64;
    }

    virtual int GetAvatarCount();

    virtual const char *GetAvatarName(int index);

    virtual ICE::Matrix4 *GetAvatarOrientation(int index, bool lockToRenderCar);

    virtual ICE::Vector3 *GetAvatarPosition(int index, bool lockToRenderCar);

    virtual int GetSceneMarkerSlot(unsigned int sceneHash);

    virtual const char *GetNameOfMarker(int slot);

    virtual int GetMarkerSlotCount(int slot);

    virtual unsigned int GetSceneCount();

    virtual unsigned int GetSceneHash(unsigned int slot);

    virtual void GetNameOfSceneHash(unsigned int hash, char *name);

    virtual ICEScene *GetActiveScene();

    bool HasSceneSkipped();

    virtual void ReleaseScene();

    void SetupScene();

    virtual int GetSceneContext(unsigned int scene_hash);

    bool IsSceneLoadable(unsigned int scene_hash, int markerIndex);

    void SetSceneLocation(unsigned int scene_hash, int markerIndex);

    virtual void PeekCameraAnchorMatrix(ICE::Matrix4 *mAnchorToWorld, unsigned int scene_hash, int index)
    {
    }

    virtual void CameraControlConnect(unsigned int sceneInstanceHandle);

    virtual void CameraControlDisconnect(unsigned int sceneInstanceHandle);

    virtual void StreamerControlConnect(unsigned int sceneInstanceHandle);

    virtual void StreamerControlDisconnect(unsigned int sceneInstanceHandle);
};

void CallbackFromLoad(unsigned int sceneHash);

extern ICESceneBridge gICESceneBridge;

#endif // ICE_SK8_ICEUSERSCENE_H
