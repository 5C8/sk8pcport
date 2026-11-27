// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::cLivingWorldPostAdjust: head and spine yaw/pitch post-adjustments that turn a pedestrian towards a target.
#ifndef LIVINGWORLD_POSTADJUST_LIVINGWORLDPOSTADJUST_H
#define LIVINGWORLD_POSTADJUST_LIVINGWORLDPOSTADJUST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/livingworld_entity_animation_postadjust.h"
#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"

namespace Attrib {

class RefSpec;

} // namespace Attrib

namespace Sk8 {
namespace LivingWorld {

/// Head tracking of a living world pedestrian: the yaw towards a target is spread over six bones (head, neck1, neck,
/// spine3, spine2, spine1; ePedestrianBoneAdjust order), each within its limit, and the head also pitches; the rotations
/// are packed into BoneAdjustments each Update. Limits and speeds come from livingworld_entity_animation_postadjust.
class cLivingWorldPostAdjust
{
    Sk8::tPedestrianAnimConstructInfo PedAnimInfo;
    Attrib::Gen::livingworld_entity_animation_postadjust PostAdjustAttribInfo;
    tReplayBonePostAdjust BoneAdjustments[6];
    rw::math::vpu::VecFloat BoneYaws[6];
    rw::math::vpu::VecFloat MaxBoneYaws[6];
    rw::math::vpu::VecFloat HeadYaw;
    rw::math::vpu::VecFloat MaxHeadYaw;
    rw::math::vpu::VecFloat HeadPitch;
    rw::math::vpu::VecFloat MaxHeadPitch;

public:
    cLivingWorldPostAdjust(const Sk8::tPedestrianAnimConstructInfo &info, const Attrib::RefSpec &postAdjustRef);

    virtual ~cLivingWorldPostAdjust();

    void Update(float dT, const rw::math::vpu::Matrix44Affine &transform, const rw::math::vpu::Matrix44Affine *poseBuffer, const rw::math::vpu::Vector3 &target);

    int GetNumPostAdjustment() const
    {
        return 6;
    }

    const tReplayBonePostAdjust &GetBonePostAdjustment(int index) const
    {
        return BoneAdjustments[index];
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_POSTADJUST_LIVINGWORLDPOSTADJUST_H
