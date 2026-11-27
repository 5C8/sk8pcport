// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Scene::SceneManagerImpl: runs the NIS scenes (cut scenes) and the scene character view.

#ifndef SCENE_SYS_SCENEMANAGERIMPL_H
#define SCENE_SYS_SCENEMANAGERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sceneloader.h"
#include "sk8extern/challenge/camerapaninfo.h"
#include "eventsys/runtime/hermes.h"
#include "xcore/impl/assert.h"
#include "generated/eventsys/messages/cmsgnisenterbasic.h"
#include "generated/eventsys/messages/cmsgnisenterreplay.h"
#include "generated/eventsys/messages/cmsgnisfego.h"
#include "generated/eventsys/messages/cmsgnisfepreloaded.h"
#include "generated/eventsys/messages/cmsgniskill.h"
#include "generated/eventsys/messages/cmsgnisphotoselect.h"
#include "generated/eventsys/messages/cmsgnissetup.h"
#include "generated/eventsys/messages/cmsgnisskip.h"
#include "generated/eventsys/messages/cmsgnistimeselect.h"
#line 18
namespace Sk8 {
namespace Scene {

class CharacterAnimSaver;
class ISceneNotify;
class SceneBinDirectory;
class SceneCamera;
class SceneCharacterManager;
class SceneChooser;
class ScenePlayer;

} // namespace Scene
} // namespace Sk8

class cMsgNISEnterBasic;
class cMsgNISEnterReplay;
class cMsgNISFEGo;
class cMsgNISFEPreloaded;
class cMsgNISKill;
class cMsgNISPhotoSelect;
class cMsgNISSetup;
class cMsgNISSkip;
class cMsgNISTimeSelect;
class cMsgSceneCharacterAssetLoaded;
class cMsgSetSceneCharacterViewAnim;
class cMsgSetSceneCharacterViewMode;

namespace Sk8 {
namespace Scene {

/// The scene manager: owns the scene subsystems (bin directory, chooser, loader, player, camera,
/// character manager, character anim saver) and runs the NIS scenes (load, play, skip or kill,
/// completion messages) and the scene character view mode of the trickbook, driven by the cMsgNIS*
/// and scene character messages it handles.
class SceneManagerImpl
{
    SceneBinDirectory *mSceneDirectory;
    SceneChooser *mSceneChooser;
    SceneLoader *mSceneLoader;
    ScenePlayer *mScenePlayer;
    SceneCamera *mSceneCamera;
    SceneCharacterManager *mSceneCharacterManager;
    CharacterAnimSaver *mCharacterAnimSaver;
    ISceneNotify *mNotify;
    Hermes::SmartHandle mHandleNISEnterBasic;
    Hermes::SmartHandle mHandleNISEnterReplay;
    Hermes::SmartHandle mHandleNISFEPreloaded;
    Hermes::SmartHandle mHandleNISFEGo;
    Hermes::SmartHandle mHandleNISSkip;
    Hermes::SmartHandle mHandleNISKill;
    Hermes::SmartHandle mHandleNISPhotoSelect;
    Hermes::SmartHandle mHandleNISSetup;
    Hermes::SmartHandle mHandleNISTimeSelect;
    Hermes::SmartHandle mHandleSceneCharacterAsset;
    Hermes::SmartHandle mHandleSceneCharacterViewMode;
    Hermes::SmartHandle mHandleSceneCharacterViewAnim;
    int mNISLoadState;
    unsigned int mNISHandle;
    unsigned int mViewSceneHandle;
    bool mIsInOnlineGame;
    bool mNISNeedsLoadingScreen;
    bool mNISNeedsToWaitForStreamer;
    bool mDoKillNIS;
    eNISKillType mKillNISType;
    bool mDoNISCompletionMessages;
    bool mSendCameraPanInfo;
    Sk8::Challenge::tCameraPanInfo mCameraPanInfo;
    bool mTrickbookChracterEnabled;
    char mLastViewAnimPlayName[64];

public:
    SceneManagerImpl();

    virtual ~SceneManagerImpl();

    bool IsInNIS();

    bool IsInOnlineNIS();

    bool IsInFlythroughNIS();

    bool IsInCharacterNIS();

    bool IsInReplayNIS();

    bool IsInNonVisIndicatorNIS();

    bool IsInPhotoChallengeNIS();

    bool IsInTrickbookView();

    bool IsTrickbookCharacterEnabled();

    void Init();

    void Purge();

    void UpdateInput();

    void UpdateFrameBegin(float dt);

    void UpdateFrameEnd();

    // 0x82F54840
    SceneBinDirectory *Directory()
#line 79
    {
        XCORE_ASSERT_MSG(mSceneDirectory != NULL, "The SceneDirectory is not initialized");
        return mSceneDirectory;
    }

    // 0x82F548C0
    SceneChooser *Chooser()
#line 84
    {
        XCORE_ASSERT_MSG(mSceneChooser != NULL, "The SceneChooser is not initialized");
        return mSceneChooser;
    }

    // 0x82F54940
    SceneLoader *Loader()
#line 89
    {
        XCORE_ASSERT_MSG(mSceneLoader != NULL, "The SceneLoader is not initialized");
        return mSceneLoader;
    }

    // 0x82F549C0
    ScenePlayer *Player()
#line 94
    {
        XCORE_ASSERT_MSG(mScenePlayer != NULL, "The ScenePlayer is not initialized");
        return mScenePlayer;
    }

    // The binary's message names the ScenePlayer here (copied from Player).
    // 0x82F54A40
    SceneCamera *Camera()
#line 99
    {
        XCORE_ASSERT_MSG(mSceneCamera != NULL, "The ScenePlayer is not initialized");
        return mSceneCamera;
    }

    // 0x82F54AC0
    SceneCharacterManager *CharacterManager()
#line 104
    {
        XCORE_ASSERT_MSG(mSceneCharacterManager != NULL, "The SceneCharacterManager is not initialized");
        return mSceneCharacterManager;
    }

    // The binary's message names the SceneCharacterManager here (copied from CharacterManager).
    // 0x82F54B40
    CharacterAnimSaver *AnimSaver()
#line 109
    {
        XCORE_ASSERT_MSG(mCharacterAnimSaver != NULL, "The SceneCharacterManager is not initialized");
        return mCharacterAnimSaver;
    }

    // 0x82F54BC0
    ISceneNotify *GetNotify()
#line 115
    {
        XCORE_ASSERT_MSG(mNotify != NULL, "The SceneNotifier is not initialized");
        return mNotify;
    }

    // 0x82F54C40
    void SetNotify(ISceneNotify *notify)
    {
        mNotify = notify;
    }

    // 0x82F54C50
    void ClearNotify()
    {
        mNotify = NULL;
    }

    void AddEventHandlers();

    void ReleaseEventHandlers();

    void DisplayNISState();

private:
    void UpdateDeltaFrameBegin(float deltaTime);

    void UpdateDeltaFrameEnd(float deltaTime);

    void StartNIS(unsigned int sceneHash);

    void UpdateLoadState();

    void UpdateNIS();

    bool IsNISSkippable();

    void StopNIS(eNISKillType nisKillType);

    void StopDestroyUnloadNIS(unsigned int sceneInstanceHandle, eNISKillType nisKillType);

    void SendCompletionMessages();

    void StartSceneCharacterViewMode();

    void UpdateSceneCharacterViewMode();

    void StopSceneCharacterViewMode();

    void StopDestroyUnloadViewMode(unsigned int sceneInstanceHandle);

    void RequestSceneCharacterViewAnim(const char *animName);

    void NotifyNISEnd(unsigned int sceneHash, bool wasSkipped);

    void ReceiveNISEnterBasicMsg(const cMsgNISEnterBasic &msg);

    void ReceiveNISEnterReplayMsg(const cMsgNISEnterReplay &msg);

    void ReceiveNISFEPreloadedMsg(const cMsgNISFEPreloaded &msg);

    void ReceiveNISFEGoMsg(const cMsgNISFEGo &msg);

    void ReceiveNISSkipMsg(const cMsgNISSkip &msg);

    void ReceiveNISKillMsg(const cMsgNISKill &msg);

    void ReceiveNISPhotoSelectMsg(const cMsgNISPhotoSelect &msg);

    void ReceiveNISSetupMsg(const cMsgNISSetup &msg);

    void ReceiveNISTimeSelectMsg(const cMsgNISTimeSelect &msg);

    void ReceiveSceneCharacterAssetLoaded(const cMsgSceneCharacterAssetLoaded &msg);

    void ReceiveSetSceneCharacterViewMode(const cMsgSetSceneCharacterViewMode &msg);

    void ReceiveSetSceneCharacterViewAnim(const cMsgSetSceneCharacterViewAnim &msg);
};

void ViewSceneCallbackFromLoad(unsigned int sceneHash);

void NISSceneCallbackFromLoad(unsigned int sceneHash);

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_SCENEMANAGERIMPL_H
