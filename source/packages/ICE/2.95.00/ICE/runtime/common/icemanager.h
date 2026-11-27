// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE manager: the runtime's top-level object (camera set loading, take playback, editor switch,
/// registration of the game's camera mover, timer, renderer, input and scene interfaces).

#ifndef ICE_RUNTIME_COMMON_ICEMANAGER_H
#define ICE_RUNTIME_COMMON_ICEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace ICE {

struct Vector3;

} // namespace ICE

class ICECameraMover;
class ICEChannelManager;
struct ICEChunk;    // a struct (ICEChunk.h): the key is part of the decorated name of LoadICECameras
class ICEController;
class ICEElementManager;
class ICEGenericManager;
class ICEGroup;
class ICEInputHandler;
class ICERenderer;
class ICESceneManager;
class ICETake;
class ICETimer;
class ICEWorldManager;

/// Top-level object of the ICE camera runtime (TheICEManager): loads and unloads camera sets, picks and
/// plays camera takes (generic, NIS and replay cameras), switches the editor on and off, and holds the
/// interfaces the game registers (camera mover, world/scene/generic managers, input, timer, renderer).
class ICEManager
{
    ICETake *mPlaybackTake;
    bool mPlaybackDataSet;
    float mSceneElevation;
    unsigned int nPlayGenericGroupHash;
    int nPlayGenericTakeIndex;
    int nPlayGenericContextID;
    bool bSmoothExit;
    ICECameraMover *mCameraMover;
    ICEController *mICEController;
    ICEChannelManager *mChannelManager;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEManager();

    ~ICEManager();

    void EditorOn();

    void EditorOff();

    bool IsEditorOn();

    bool IsEditorOff();

    bool IsInterfaceVisible();

    void SetContextIndex(int contextID);

    float GetPlaybackCameraLength();

    int GetNumberOfAvailableCameras(int contextID, unsigned int scene_hash);

    float GetCameraLength(int contextID, unsigned int scene_hash, int index);

    void Init();

    void Purge();

    void Update();

    void Resolve();

    void Render();

    void Render2D();

    void Render3D();

    void LoadCameraSet(ICEChunk *set_chunk);

    void UnloadCameraSet(ICEChunk *set_chunk);

    void LoadICECameras(ICEChunk *ice_chunk);

    void UnloadICECameras(ICEChunk *ice_chunk);

    bool GetCameraEyeAtTimeZero(int contextID, unsigned int scene_hash, int index, ICE::Vector3 *v_eye, int *eye_space);

    void ReleaseCameraTake();

    ICETake *GetCameraTake();

    void SetGenericCameraToPlay(const char *group_name, int index, int contextID);

    bool IsGenericCameraPlaying();

    bool IsNisCameraViolatingTopology(unsigned int scene_hash, int index);

    void ChooseReplayCamera();

    bool ChooseCameraPlaybackTrack();

    void SetSmoothExit(bool smoothExit);

    bool IsSmoothExit();

    const ICECameraMover *GetCameraMover() const;

    ICECameraMover *GetCameraMover()
    {
        return mCameraMover;
    }

    ICEChannelManager *GetChannelManager()
    {
        return mChannelManager;
    }

    void UpdateInput();

    void Register(ICECameraMover *c);

    void Register(ICEWorldManager *w);

    void Register(ICEGenericManager *sm);

    void Register(ICESceneManager *sm);

    void Register(ICEInputHandler *i);

    void Register(ICETimer *t);

    void Register(ICERenderer *r);

    void SetupAnimElevation();

    float GetAnimElevationFixup(const ICE::Vector3 *position);

    void FixAnimElevation(ICE::Vector3 *position);

private:
    bool SetPlaybackCamera(ICEGroup *group, int index);
};

extern ICESceneManager *TheICESceneManager;
extern ICETimer *TheICETimer;
extern ICEWorldManager *TheICEWorldManager;
extern ICEGenericManager *TheICEGenericManager;
extern ICEElementManager TheICEElementManager;
extern ICEManager TheICEManager;

#endif // ICE_RUNTIME_COMMON_ICEMANAGER_H
