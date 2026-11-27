// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera manager: game and debug cameras, the game camera controllers and the camera channels.

#ifndef CAMERA_CAMERAMANAGER_H
#define CAMERA_CAMERAMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "cameraframe.h"
#include "camera/controllers/game/globalconditiondata.h"
#include "entity/SkaterManager.h"
#include "EASTL/fixed_vector.h"
#include "generated/attribsys/classes/camera.h"
#include "generated/attribsys/classes/presentationmanager.h"
#include "job_manager/job.h"
#include "xcore/impl/assert.h"
#include "interfaces/icamera.h"
namespace Sk8 {

class Actor;
namespace Camera {

class CameraAttribManager;
class GameCameraController;
class ICamera;

/// Owns the cameras (game and debug), the game camera controllers (one per skater, updated in jobs)
/// and the camera channels: channel 0 follows the game camera, the others pick replay cameras.
/// Watches the skater manager to follow the local skater.
class CameraManager : private Sk8::ISkaterObserver
{
public:
    /// The cameras in mCameraList: the game camera and the debug camera.
    enum eCameraID
    {
        eCameraID_Game = 0,
        eCameraID_Debug = 1,
        eCameraID_Count = 2,
    };

    /// The debug cameras in mDebugCameras: views from five sides.
    enum eDebugCameraID
    {
        eDebugCameraID_DebugForwards = 0,
        eDebugCameraID_DebugBackwards = 1,
        eDebugCameraID_DebugLeft = 2,
        eDebugCameraID_DebugRight = 3,
        eDebugCameraID_DebugTop = 4,
        eDebugCameraID_Count = 5,
    };

    /// One camera output: the frame copied from the game camera controller it shows
    /// (mCameraIndex), how long to keep that camera and whether it just switched (a hard cut).
    struct Channel
    {
        CameraFrame mFrame;
        int mCameraIndex;
        int mMinFramesUntilChange;
        bool mJustChangedCamera;

        // 0x829823C0
        Channel()
        : mFrame()
        , mCameraIndex(0)
        , mMinFramesUntilChange(0)
        , mJustChangedCamera(false)
        {
        }
    };

    /// Replay camera and game camera controller counts.
    enum
    {
        NUM_REPLAY_CAMERAS = 4,
        NUM_GAME_CONTROLLERS = 5,
    };

    typedef eastl::fixed_vector<ICamera *,2,1,eastl::allocator> CameraList;
    typedef eastl::fixed_vector<ICamera *,5,1,eastl::allocator> DebugCameraList;
    typedef eastl::fixed_vector<GameCameraController *,5,1,eastl::allocator> GameCameraControllerList;
private:
    CameraManager::Channel mChannels[5];
    Attrib::Gen::presentationmanager mAttribsPresentationManager;
    GlobalConditionData mGlobalConditionData;
    EA::Jobs::Job mGameCameraJobs[5];
    EA::Jobs::Job mGameCameraRootJob;
    CameraAttribManager *mCameraAttribManager;
    eastl::fixed_vector<ICamera *,2,1,eastl::allocator> mCameraList;
    eastl::fixed_vector<ICamera *,5,1,eastl::allocator> mDebugCameras;
    eastl::fixed_vector<GameCameraController *,5,1,eastl::allocator> mGameCameraControllerList;
    CameraManager::eCameraID mCurrentCameraID;
    float mTimeSinceModeSwitch;
    CameraFrame mFrontEndCameraFrame;
    Attrib::Gen::camera mAttribsDynamics;
    Attrib::Gen::camera mAttribsEditor;
    int mCameraIndexOverride;
    bool mInFrontEnd;
    bool mJobsInProgress;

public:
    CameraManager();

    virtual ~CameraManager();

    void Update(float dT);

    // 0x82972578
    GameCameraController *GetPrimaryGameCameraController() const
    {
        return mGameCameraControllerList.empty() ? NULL : mGameCameraControllerList.front();
    }

    unsigned int GetNumActiveCameras() const;

    const CameraFrame &GetCameraFrame(const int index) const;

    const ICamera *GetCamera(CameraManager::eCameraID) const;

    // The asserts in GetCamera and GetCurrentCamera report lines 80 and 82 of the original header,
    // where both were one-liners (#line).
    // 0x82808350
#line 78
    ICamera *GetCamera(CameraManager::eCameraID id)
    {
        XCORE_ASSERT((size_t)id<mCameraList.size());
        return mCameraList[id];
    }

    // 0x82972610
#line 80
    ICamera *GetCurrentCamera()
    {
        XCORE_ASSERT((size_t)mCurrentCameraID<mCameraList.size());
        return mCameraList[mCurrentCameraID];
    }

    CameraManager::eCameraID GetCurrentCameraID() const;

    const ICamera *GetDebugCamera(CameraManager::eDebugCameraID) const;

    void Init();

    void Purge();

    // 0x82962F30
    void SetCamera(CameraManager::eCameraID id)
    {
        mCurrentCameraID = id;
    }

    static float GetVerticalFOVFromLensSize(float lensSize, float mediumSize, float aspectRatio);

    static float GetLensSizeFromVerticalFOV(float fovY, float mediumSize, float aspectRatio);

    void StartCameraIndexOverride(int index);

    void EndCameraIndexOverride();

    // 0x82E486C0
    int GetCameraIndexOverride() const
    {
        return mCameraIndexOverride;
    }

    void StartFrontEnd();

    void EndFrontEnd();

    void SetFrontEndCameraFrame(const CameraFrame &frame);

    static bool IsGameCameraMultithreaded();

    const Sk8::Actor *GetCameraSkater();

    float GetCameraSkaterOpacity() const;

    // 0x829684B8
    const GlobalConditionData &GetGlobalConditionData() const
    {
        return mGlobalConditionData;
    }

    static float CalculateCameraCollisionSphereRadius(float aspectRatio, float verticalFOVRadians, float nearClippingDist);

    void GameCameraControllerUpdateFinished();

    void WaitForJobs();

private:
    virtual void OnSkaterCreated(const Sk8::Actor *actor);

    virtual void OnSkaterDestroyed(const Sk8::Actor *actor);

    virtual void OnLocalSkaterChanged(const Sk8::Actor *actor);

    void SetLocalSkater(const Sk8::Actor *actor);

    void SwitchCameraMode(CameraManager::eCameraID id);

    void CreateGameCameraControllers();

    void DestroyGameCameraControllers();

    void SkaterObserverDebug(const char *name, const Sk8::Actor *actor);

    void UpdateGameCameraControllers(const float dT);

    const GameCameraController *GetClosestValidGameCameraController(int) const;

    void UpdateChannels();

    void UpdateReplayChannel(CameraManager::Channel &channel, const int channelIndex);

    unsigned int GetReplayCameraCount() const;

    static void GameCameraJobCallback(unsigned int param0, unsigned int param1, unsigned int param2, unsigned int param3);
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CAMERAMANAGER_H
