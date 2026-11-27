// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cPresVehicle: the skinned presentation entity of a living world vehicle.

#ifndef PRESENTATION_LIVINGWORLD_VEHICLE_PRESVEHICLE_H
#define PRESENTATION_LIVINGWORLD_VEHICLE_PRESVEHICLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presentation/livingworld/livingworldskinnedpresentity.h"

namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {
namespace LivingWorld {

struct tLivingWorldReplayData;

} // namespace LivingWorld

class MemStore;

/// Skinned living world vehicle: chassis and wheel bones (mOrderedBoneIndices: chassis, front left/right,
/// rear left/right x2), light status shader constants, tint colours, pose and inverse bind pose matrices and
/// the procedural wheel SQTs.
class cPresVehicle : public cLivingWorldSkinnedPresEntity
{
    eastl::vector<int,eastl::allocator> mOrderedBoneIndices;
    rw::math::vpu::Vector4 mLightsStatus[2];
    rw::math::vpu::Vector4 Colours[2];
    rw::math::vpu::Matrix44 *PoseBuffer;
    rw::math::vpu::Matrix44 *InvBindPoseBuffer;
    AnimCmdSys::SQTExt *ProceduralAnimSQTs;
    tLivingWorldPresEntityTypeAnimData &AnimTypeData;
    MemStore &MatrixMemStore;
    MemStore &ProceduralSQTMemStore;

public:
    cPresVehicle(LivingWorld::tEntityLivingWorldID entityID, unsigned __int64 modelAttribKey, Schema::CharacterSchema *recipe, MemStore &matrixMemStore, MemStore &proceduralSQTMemStore, rw::math::vpu::Vector4 colours[2], tLivingWorldPresEntityTypeAnimData &animData);

    virtual ~cPresVehicle();

    // 0x82E94990
    virtual rw::math::vpu::Matrix44 *GetPoseBoneMatrixBuffer() const
    {
        return PoseBuffer;
    }

    // 0x82E949A0
    virtual rw::math::vpu::Matrix44 *GetInvBindPoseMatrixBuffer() const
    {
        return InvBindPoseBuffer;
    }

    // 0x82E8CB98
    AnimCmdSys::SQTExt *GetProceduralAnimSQTs()
    {
        return ProceduralAnimSQTs;
    }

    const AnimCmdSys::SQTExt *GetProceduralAnimSQTs() const;

    // 0x82E8CBA8
    const tLivingWorldPresEntityTypeAnimData &GetAnimTypeData() const
    {
        return AnimTypeData;
    }

    virtual void DebugDraw();

    virtual void UpdateFromReplayData(const LivingWorld::tLivingWorldReplayData &prevData, const LivingWorld::tLivingWorldReplayData &currentData, float percent);

protected:
    virtual void BindConstants();

    virtual void InitSkinning();
};

} // namespace Sk8

#endif // PRESENTATION_LIVINGWORLD_VEHICLE_PRESVEHICLE_H
