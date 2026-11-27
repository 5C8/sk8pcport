// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cLivingWorldSkinnedPresEntity: a skinned living world presentation entity, and the animation data of an entity type.

#ifndef PRESENTATION_LIVINGWORLD_LIVINGWORLDSKINNEDPRESENTITY_H
#define PRESENTATION_LIVINGWORLD_LIVINGWORLDSKINNEDPRESENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworldpresentity.h"
#include "animcmd/animcommandsystem.h"
#include "xcore/impl/xvectorallocator.h"

namespace Anim {

struct HierarchyData;

} // namespace Anim

namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {
namespace LivingWorld {

struct tLivingWorldReplayData;

} // namespace LivingWorld

/// A living world presentation entity with skinned meshes (pedestrians, vehicles): per mesh a bone remap
/// table and its bone count; the derived class supplies the pose bone matrices.
class cLivingWorldSkinnedPresEntity : public cLivingWorldPresEntity
{
protected:
    unsigned int *msBoneRemapTable[64];
    unsigned int m_uiMaxBones[64];

public:
    cLivingWorldSkinnedPresEntity(LivingWorld::tEntityLivingWorldID entityID, unsigned __int64 modelAttribKey, Schema::CharacterSchema *recipe, eEntityType entType);

    virtual ~cLivingWorldSkinnedPresEntity();

    virtual rw::math::vpu::Matrix44 *GetPoseBoneMatrixBuffer() const = 0;

    // 0x82E8D868
    virtual void DebugDraw()
    {
    }

    virtual void Update();

    virtual const xcore::xvector<SORT_KEY_TYPE,37,0> &GetMtlSrtKeyList();

    // 0x82E8D870
    virtual void UpdateFromReplayData(const LivingWorld::tLivingWorldReplayData &prevData, const LivingWorld::tLivingWorldReplayData &currentData, float percent)
    {
    }

protected:
    virtual void InitSkinning();

    virtual void SwitchLOD(unsigned int uiNewLOD);
};

/// The animation data shared by the entities of one type: bind pose SQTs, hierarchy and inverse bind
/// pose matrices.
struct tLivingWorldPresEntityTypeAnimData
{
    xcore::XVectorPtr<AnimCmdSys::SQTExt> mBindPoseSQTs;
    const Anim::HierarchyData *mHir;
    rw::math::vpu::Matrix44 *mInvBindPoseBuffer;

    // 0x82E90878
    tLivingWorldPresEntityTypeAnimData()
        : mHir(NULL),
          mInvBindPoseBuffer(NULL)
    {
    }
};

} // namespace Sk8

#endif // PRESENTATION_LIVINGWORLD_LIVINGWORLDSKINNEDPRESENTITY_H
