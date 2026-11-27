// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::ISceneDirectory: the interface of the scene directory.

#ifndef SCENE_ISCENEDIRECTORY_H
#define SCENE_ISCENEDIRECTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sk8extern/scene/scenetypeids.h"
#include "scene/isceneloader.h"
namespace Sk8 {
namespace Scene {

/// The directory of the loaded scenes: count, hash by index or name, per-scene flags (skippable,
/// replay control, characters), name, type and camera track; implemented by SceneBinDirectory.
class ISceneDirectory
{
public:
    // 0x82F53F10
    ISceneDirectory()
    {
    }

    // 0x82F53F28
    virtual ~ISceneDirectory()
    {
    }

    virtual unsigned int GetSceneCount() = 0;

    virtual unsigned int GetSceneHashFromIndex(unsigned int) = 0;

    virtual unsigned int ConvertStringToSceneHash(const char *) = 0;

    virtual bool IsSceneHashValid(unsigned int) = 0;

    virtual bool IsSceneSkippable(unsigned int) = 0;

    virtual bool IsSceneControllingReplay(unsigned int) = 0;

    virtual bool IsSceneNonVisIndicator(unsigned int) = 0;

    virtual bool IsSceneWithCharacters(unsigned int) = 0;

    virtual void GetSceneName(unsigned int, char *, unsigned int) = 0;

    virtual eSceneType GetSceneType(unsigned int) = 0;

    virtual void GetSceneTypeName(eSceneType, char *, unsigned int) = 0;

    virtual int GetSceneCameraTrack(unsigned int) = 0;

    virtual void DumpScene(unsigned int) = 0;
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_ISCENEDIRECTORY_H
