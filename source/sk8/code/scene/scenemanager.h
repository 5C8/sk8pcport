// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scene manager: the game's interface to the NIS (in-game cinematic) scene system.

#ifndef SCENE_SCENEMANAGER_H
#define SCENE_SCENEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif
#include "scene/sceneerror.h"
namespace Sk8 {
namespace Scene {

class ICharacterAnimSaver;
class ISceneCamera;
class ISceneChooser;
class ISceneDirectory;
class ISceneLoader;
class ISceneNotify;
class IScenePlayer;
class SceneManagerImpl;

/// The game's scene manager: owns the SceneManagerImpl and hands out its parts (scene directory, chooser,
/// loader, player, camera, character animation saver); answers which kind of NIS is playing and
/// registers scene notification listeners.
class SceneManager
{
    SceneManagerImpl *mSceneManagerImpl;

public:
    SceneManager();

    virtual ~SceneManager();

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

    ISceneDirectory *Directory();

    ISceneChooser *Chooser();

    ISceneLoader *Loader();

    IScenePlayer *Player();

    ISceneCamera *Camera();

    ICharacterAnimSaver *AnimSaver();

    void RegisterNotify(ISceneNotify *notify);

    void UnregisterNotify(ISceneNotify *notify);

    void AddEventHandlers();

    void ReleaseEventHandlers();

    void DisplayNISState();

    // 0x82F53F00
    SceneManagerImpl *GetImpl()
    {
        return mSceneManagerImpl;
    }
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SCENEMANAGER_H
