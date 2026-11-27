// (c) Electronic Arts. All Rights Reserved.

/// \file
/// tAnimData, the animation state of a living world pedestrian (anim data, motion graph, animation and the reduced
/// simulation-LOD skeleton).

#ifndef LIVINGWORLD_LIVINGWORLDANIMDATA_H
#define LIVINGWORLD_LIVINGWORLDANIMDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "entity/motiongraph.h"
#include "livingworld/entity/pedestrian/anim/PedestrianAnim.h"
#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/profiling/impl/profileimpl.h"

namespace Anim {

struct HierarchyData;

} // namespace Anim

namespace Attrib {

class Instance;
class RefSpec;

} // namespace Attrib

namespace Sk8 {

class Entity;

namespace LivingWorld {

/// The animation state of a living world pedestrian: its anim data, motion graph and animation, the model category,
/// and a reduced skeleton for the simulation LOD (SimLODPoseBuffer, plus the global matrices of the eAnimBoneLookup
/// bones; SimLODBoneLookupID maps those bones to pose buffer indices).
struct tAnimData
{
    enum eAnimBoneLookup
    {
        eAnimBoneLookup_Head = 0,
        eAnimBoneLookup_RightForeArm = 1,
        eAnimBoneLookup_RightHand = 2,
        eAnimBoneLookup_LeftForeArm = 3,
        eAnimBoneLookup_LeftHand = 4,
        eAnimBoneLookup_Hips = 5,
        eAnimBoneLookup_Spine1 = 6,
        eAnimBoneLookup_Count = 7,
    };

    enum
    {
        kMaxSimLODBones = 20,
        kMaxPedestrianMotionGraphPool = 2,  // motion graph update pools (Pedestrian::BuildAnimTree)
    };

    Sk8::cPedAnimData PedAnimData;
    Sk8::MotionGraph PedMotionGraph;
    Anim::cPedestrianAnim PedestrianAnim;
    eLivingWorldModelCategory ModelType;
    rw::math::vpu::Matrix44Affine SimLODPoseBuffer[20];
    rw::math::vpu::Matrix44Affine SimLODBoneGlobal[7];
    float OffsetTime;
    bool ValidBlendPoseBuffer;
    unsigned int MotionGraphPoolIndex;
    static int SimLODBoneLookupID[7];

    // 0x82B4BF80
    tAnimData(Sk8::Entity *owner, unsigned int bindposeId, const Anim::HierarchyData *hir, const Attrib::RefSpec &animRef, eLivingWorldModelCategory modelType, unsigned int motionGraphPoolIndex)
        : PedAnimData(animRef),
          PedMotionGraph(owner, StateGraph::DEBUG_NONE, StateGraph::DEBUG_NO_BUFFER),
          PedestrianAnim(owner, bindposeId, hir),
          ModelType(modelType),
          OffsetTime(0.0f),
          ValidBlendPoseBuffer(false),
          MotionGraphPoolIndex(motionGraphPoolIndex)
#line 64
    {
        PROFILE_SCOPE(tAnimData_constr);
    }

    // 0x82B4C070
#line 72
    virtual ~tAnimData()
    {
    }

    static void InitSimLODBoneLookupIDs(const Anim::HierarchyData *hierarchy);

    /**
      \brief The simulation-LOD pose of a bone.
      \param bone  The bone.
      \return      Its matrix in SimLODPoseBuffer.
    */
    // 0x82AC72D8
    const rw::math::vpu::Matrix44Affine &GetSimLODBone(tAnimData::eAnimBoneLookup bone) const
#line 82
    {
        XCORE_ASSERT(tAnimData::SimLODBoneLookupID[ bone ] != -1);
        return SimLODPoseBuffer[tAnimData::SimLODBoneLookupID[bone]];
    }

    /**
      \brief Computes the global matrix of every looked-up bone from its simulation-LOD pose and the entity's
             transform.
      \param transform  The entity's transform.
    */
    // 0x82B26FB8
#line 88
    void UpdateSimLODGlobal(const rw::math::vpu::Matrix44Affine &transform)
    {
        for (int i = 0; i < eAnimBoneLookup_Count; ++i)
#line 90
        {
            XCORE_ASSERT(tAnimData::SimLODBoneLookupID[ i ] != -1);
            SimLODBoneGlobal[i] =SimLODPoseBuffer[tAnimData::SimLODBoneLookupID[i]] * transform;
        }
    }

    // 0x82AC7350
#line 98
    const rw::math::vpu::Matrix44Affine &GetSimLODBoneGlobal(tAnimData::eAnimBoneLookup bone) const
    {
        return SimLODBoneGlobal[bone];
    }

    /**
      \brief The motion graph pool after currentPool (the pools alternate).
      \param currentPool  The current pool.
      \return             The next pool.
    */
    // 0x82AC7368
#line 125
    static unsigned int IncrementMotionGraphPool(unsigned int currentPool)
    {
        return (currentPool - 1) & 1;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_LIVINGWORLDANIMDATA_H
