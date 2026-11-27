// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The living world animation manager: pedestrian animation command buffers.

#ifndef LIVINGWORLD_LIVINGWORLDANIMMANAGER_H
#define LIVINGWORLD_LIVINGWORLDANIMMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld/entity/pedestrian/Pedestrian.h"

namespace Anim {

class PlaybackData;

} // namespace Anim

namespace AnimCmdSys {

class AnimCommandSystem;

} // namespace AnimCmdSys

namespace Sk8 {

class ILivingEntity;

namespace LivingWorld {

/// Animates the living world pedestrians: builds and evaluates their animation command buffers (full and
/// trajectory-only skeletons), the simulation LOD anim world and the mid-sim blend pose buffers.
class cLivingWorldAnimManager
{
    typedef eastl::fixed_vector<Sk8::Pedestrian *,60,0,eastl::allocator> tPedestrianAnimUpdateVector;
    typedef void (Sk8::Pedestrian::*tSetupAnimationCallback)(const Anim::PlaybackData *, bool);
public:
    static const int kMaxMidSimAnimCharacters = 10;
    static const int kMaxMidSimAnimDistance = 30;
private:
    unsigned int BindPoseSQTId;
    xcore::XVectorPtr<AnimCmdSys::SQTExt> SetIdentitySQTs;
    xcore::XVectorPtr<AnimCmdSys::SQTExt> ExtractSQTs;
    unsigned int InvBindPoseMatId;
    Util::FastString<36> AnimRigNameFull;
    unsigned int AnimCommandBufferSize;
    char *AnimCommandBuffer;
    unsigned int ActiveMotionGraphPool;
    char *SimLODFileBuffer;
    Anim::PlaybackData *mTrajPlaybackData;
    Anim::PlaybackData *mFullPlaybackData;

public:
    cLivingWorldAnimManager();

    virtual ~cLivingWorldAnimManager();

    void Init();

    void DeInit();

    void Update(float dT, eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrianList, unsigned int numMidSimAnimCharacters, Sk8::ILivingEntity *midSimAnimPedestrians[kMaxMidSimAnimCharacters]);

    void DebugAnims(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrianList);

    void SyncAnimationTrees(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrianList);

    const unsigned int GetPedestrianBindPose() const;

    // 0x82AC8D80
    unsigned int GetPedestrianBindPose()
    {
        return BindPoseSQTId;
    }

private:
    static void FillAnimationPedestrianList(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &allpedestrians, eastl::fixed_vector<Sk8::Pedestrian *,60,0,eastl::allocator> &animatingPedestrians);

    void UpdateAnimationTrees(float dT, eastl::fixed_vector<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrianList);

    void UpdateBlendPoseBuffers(float dt, unsigned int numMidSimAnimCharacters, Sk8::ILivingEntity *midSimAnimPedestrians[kMaxMidSimAnimCharacters]);

public:
    static bool ValidAnimatingPedestrian(Sk8::ILivingEntity *entity);

    void BuildFullSkeletonCommandBuffer(eastl::fixed_vector<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrianList, bool updateOldTime);

    void SyncFullSkeletonCommandBuffer();

    void EvaluatePedCommandBuffer(eastl::fixed_vector<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrianList, void (Sk8::Pedestrian::*setupAnimationCallback)(const Anim::PlaybackData *, bool), bool updateOldTime);

    void SyncPedCommandBuffer(AnimCmdSys::AnimCommandSystem *acs);

private:
    void BuildSimLODAnimWorld(xcore::XVectorPtr<AnimCmdSys::SQTExt> BindPoseSQTs, xcore::XVectorPtr<rw::math::vpu::Matrix44Affine> InvBindPoseMats);

    static unsigned int GetPedestrianPoseBufferFromCharacterID(unsigned int userdata, unsigned char callbackID, unsigned int bufferID);

    static unsigned int SetPedestrianSQTCommandCallback(unsigned int userdata, unsigned char callbackID, unsigned int bufferID);

    static unsigned int GetPedestrianInvBindPoseBufferFromCharacterID(unsigned int userdata, unsigned char callbackID, unsigned int bufferID);

    static unsigned int GetPedestrianSQTBufferFromCharacterID(unsigned int userdata, unsigned char callbackID, unsigned int bufferID);

public:
    // 0x82E8D640
    unsigned int GetAnimCommandBufferSize() const
    {
        return AnimCommandBufferSize;
    }

    // 0x82AC8D90
    unsigned int &GetAnimCommandBufferSizeRef()
    {
        return AnimCommandBufferSize;
    }

    // 0x82AC8DA0
    char *GetAnimCommandBuffer() const
    {
        return AnimCommandBuffer;
    }

    // 0x82AC8DB0
    const Anim::PlaybackData *GetFullSkeletonPlaybackData() const
    {
        return mFullPlaybackData;
    }

    // 0x82B21F18
    const Anim::PlaybackData *GetTrajSkeletonPlaybackData() const
    {
        return mTrajPlaybackData;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_LIVINGWORLDANIMMANAGER_H
