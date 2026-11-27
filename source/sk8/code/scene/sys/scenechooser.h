// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Scene::SceneChooser: picks scenes by name and trickbook animations by trick trigger name.

#ifndef SCENE_SYS_SCENECHOOSER_H
#define SCENE_SYS_SCENECHOOSER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/hash_map.h"
#include "scaffold/core/memory/eastl_allocator.h"
#include "scene/iscenechooser.h"

namespace Sk8 {
namespace Scene {

/// Scene chooser of the scene manager: VerifyScene turns a scene name into a scene hash (an unknown name gives
/// TestFlythrough1), ChooseTrick maps a trick trigger name to its trickbook animation name through a hash map
/// that the constructor and Init fill from gTrickStringConvert (102 trigger and animation name pairs).
/// Purge and Dump are empty.
class SceneChooser : public ISceneChooser
{
    typedef eastl::hash_map<unsigned int,char const *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,xcore::eastl_alloc<39>,0> TrickAnimMap_t;
    eastl::hash_map<unsigned int,char const *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,xcore::eastl_alloc<39>,0> mTrickAnimMap;

public:
    SceneChooser();

    virtual ~SceneChooser();

    virtual unsigned int VerifyScene(int sceneType, const char *sceneName);

    const char *ChooseTrick(const char *triggerName);

    void Init();

    void Purge();

    void AddTrickMapping(const char *triggerName, const char *animName);

    void Dump();
};

} // namespace Scene
} // namespace Sk8

extern const char *gTrickStringConvert[204];

#endif // SCENE_SYS_SCENECHOOSER_H
