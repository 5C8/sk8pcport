// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::IAddEntities: the interface that takes the entities a scene creates.

#ifndef SCENE_SYS_IADDENTITIES_H
#define SCENE_SYS_IADDENTITIES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Scene {

class IEntity;

/// Receives each entity (character) a scene creates.
class IAddEntities
{
public:
    // 0x82F53FA0
    IAddEntities()
    {
    }

    // 0x82F53FB8
    virtual ~IAddEntities()
    {
    }

    virtual void AddEntity(IEntity *) = 0;
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_IADDENTITIES_H
