// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SceneCharacterManager: manages the characters the scenes instance and the render models they are drawn with.

#ifndef SCENE_SYS_SCENECHARACTERMANAGER_H
#define SCENE_SYS_SCENECHARACTERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sceneloader.h"
#include "presentation/skater/skaterpresentity.h"

namespace Anim {

struct HierarchyData;

} // namespace Anim

namespace Sk8 {

class PresentationEntity;
namespace Scene {

class IEntity;
class SceneCharacter;

/// Manages the characters (SceneCharacter, at most 8) the NIS scenes instance: InstanceCharacter creates the SceneCharacter
/// for an animation and a render model for it (InstanceCharacterRenderable, a SkaterPresEntity added to the render views
/// chosen by SetSceneRenderMode), RemoveCharacter releases both. As the skater presentation callbacks it hands out the
/// hips position, bone buffer and local-to-world matrix of a render model by index.
class SceneCharacterManager : public Sk8::RenderPresentation, public Sk8::ISkaterPresentationEntityCallbacks
{
    typedef eastl::array<SceneCharacter *,8> SceneCharacters_t;
    typedef eastl::intrusive_ptr<Sk8::SkaterPresEntity> SkaterRMIPtr_t;
    typedef eastl::array<eastl::intrusive_ptr<Sk8::SkaterPresEntity>,8> SceneRenderModels_t;
    eSceneRenderMode mSceneRenderMode;
    eastl::array<SceneCharacter *,8> mSceneCharacters;
    eastl::array<eastl::intrusive_ptr<Sk8::SkaterPresEntity>,8> mSceneRenderModels;
    bool mRenderModelOwnerships[8];
    Sk8::eEntityType mRenderModelSavedEntityTypes[8];
    int mRenderModelSavedEntityIndexes[8];
    Sk8::ISkaterPresentationEntityCallbacks *mSkaterPresCallbackHandlers[8];

public:
    SceneCharacterManager();

    virtual ~SceneCharacterManager();

    virtual rw::math::vpu::Vector3 GetHipsPos(unsigned int idx) const;

    virtual const rw::math::vpu::Matrix44 *GetSkaterBoneBuffer(unsigned int idx) const;

    virtual void RemoveSkater(Sk8::SkaterPresEntity *pSkaterPresEnt);

    virtual void Init();

    virtual void Purge();

    void SetSceneRenderMode(eSceneRenderMode sceneRenderMode);

    IEntity *InstanceCharacter(unsigned int sceneHash, const char *schemaName, const char *animDBName, const char *animPlayName);

    void RemoveCharacter(SceneCharacter *sceneCharacter);

    rw::math::vpu::Matrix44 *GetInvBindPoseBuffer(unsigned int idx);

    void SetLocalToWorldMatrix(unsigned int idx, const rw::math::vpu::Matrix44 &matLtoW);

    const rw::math::vpu::Matrix44 &GetLocalToWorldMatrix(unsigned int idx);

private:
    void AddToView(Sk8::PresentationEntity *pPresEntity);

    void RemoveFromView(Sk8::PresentationEntity *pPresEntity);

    int FindFreeManagerIndex();

    bool InstanceCharacterRenderable(int sceneCharacterIndex, const Anim::HierarchyData *hir, const char *schemaName, assman::cAssetID schemaAssetID, bool clothDisabled);

    void RemoveCharacterRenderable(int sceneCharacterIndex);
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_SCENECHARACTERMANAGER_H
