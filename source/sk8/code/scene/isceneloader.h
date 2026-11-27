// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::ISceneLoader and IAnimPoolLoader: the interfaces that load scenes and their animations.

#ifndef SCENE_ISCENELOADER_H
#define SCENE_ISCENELOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sceneerror.h"

namespace Sk8 {
namespace Scene {

/// Loads the animations a scene's characters play from the anim pool, by name.
class IAnimPoolLoader
{
public:
    // 0x82F54180
    IAnimPoolLoader()
    {
    }

    // 0x82F54198
    virtual ~IAnimPoolLoader()
    {
    }

    virtual void Init() = 0;

    virtual void Purge() = 0;

    virtual void RequestAnim(const char *) = 0;

    virtual bool GetViewingAnimName(char *, char *, unsigned int) = 0;
};

/// Loads and unloads scenes by hash (optionally with a completion callback); implemented by
/// SceneLoader.
class ISceneLoader
{
public:
    // 0x82F54210
    ISceneLoader()
    {
    }

    // 0x82F54228
    virtual ~ISceneLoader()
    {
    }

    virtual bool IsLoaded(unsigned int) = 0;

    virtual SceneError Load(unsigned int) = 0;

    virtual SceneError LoadAndCallback(unsigned int, void (*)(unsigned int)) = 0;

    virtual SceneError Unload(unsigned int) = 0;

    virtual IAnimPoolLoader *GetAnimPoolLoader() = 0;
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_ISCENELOADER_H
