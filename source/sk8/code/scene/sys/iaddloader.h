// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::IAddLoader: the interface that takes the loaders a scene needs.

#ifndef SCENE_SYS_IADDLOADER_H
#define SCENE_SYS_IADDLOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "recipes/characterschema.h"

namespace Sk8 {
namespace Scene {

/// Receives the loaders of a scene's characters (model by schema category) and of their animations.
class IAddLoader
{
public:
    // 0x82F54030
    IAddLoader()
    {
    }

    // 0x82F54048
    virtual ~IAddLoader()
    {
    }

    virtual void AddSceneCharacterLoader(unsigned int, const char *, const Schema::CharacterSchema::Category) = 0;

    virtual void AddSceneCharacterAnimLoader(unsigned int, const char *) = 0;
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_IADDLOADER_H
