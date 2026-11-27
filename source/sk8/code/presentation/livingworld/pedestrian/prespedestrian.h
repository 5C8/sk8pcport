// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cPresPedestrian: the skinned presentation entity of a living world pedestrian.

#ifndef PRESENTATION_LIVINGWORLD_PEDESTRIAN_PRESPEDESTRIAN_H
#define PRESENTATION_LIVINGWORLD_PEDESTRIAN_PRESPEDESTRIAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presentation/livingworld/livingworldskinnedpresentity.h"

namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {
namespace LivingWorld {

struct tLivingWorldBlendPoseDataBlock;
struct tLivingWorldReplayData;

} // namespace LivingWorld

class MemStore;

/// Skinned living world pedestrian: blend pose buffer slot, tint colours, pose matrices and post-adjust SQTs.
class cPresPedestrian : public cLivingWorldSkinnedPresEntity
{
public:
    static const int kInvalidBlendPoseBufferIndex = -1;    // in-class: a COMDAT symbol (audioobjs_lib)
private:
    int BlendPoseBufferIndex;
    int PreviousFrameProcSQTBoneIndices[6];
    rw::math::vpu::Vector4 Colours[2];
    rw::math::vpu::Matrix44 *PoseBuffer;
    AnimCmdSys::SQTExt *PostAdjustAnimSQTs;
    tLivingWorldPresEntityTypeAnimData &AnimTypeData;
    MemStore &MatrixMemStore;
    MemStore &PostAdjustSQTMemStore;

public:
    cPresPedestrian(LivingWorld::tEntityLivingWorldID entityID, unsigned __int64 modelAttribKey, Schema::CharacterSchema *recipe, MemStore &matrixMemStore, MemStore &postAdjustSQTMemStore, rw::math::vpu::Vector4 colours[2], tLivingWorldPresEntityTypeAnimData &animData, rw::math::vpu::Matrix44 *InvBPBuffer);

    virtual ~cPresPedestrian();

    // 0x82E8DA38
    virtual rw::math::vpu::Matrix44 *GetPoseBoneMatrixBuffer() const
    {
        return PoseBuffer;
    }

    // 0x82E8CB38
    AnimCmdSys::SQTExt *GetPostAdjustAnimSQTs()
    {
        return PostAdjustAnimSQTs;
    }

    const AnimCmdSys::SQTExt *GetPostAdjustAnimSQTs() const;

    virtual void DebugDraw(const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData);

    virtual void BindConstants();

    virtual void InitSkinning();

    // 0x82E8DA48
    virtual LivingWorld::ePedestrianHandFaceTypes GetHandFaceType() const
    {
        return LivingWorld::ePedestrianHandFaceTypes_4BoneHands6BoneFace;
    }

    virtual void UpdateFromReplayData(const LivingWorld::tLivingWorldReplayData &prevData, const LivingWorld::tLivingWorldReplayData &currentData, float percent);

    // 0x82E8CB48
    int GetBlendPoseBufferIndex()
    {
        return BlendPoseBufferIndex;
    }
};

} // namespace Sk8

#endif // PRESENTATION_LIVINGWORLD_PEDESTRIAN_PRESPEDESTRIAN_H
