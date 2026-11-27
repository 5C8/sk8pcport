// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::RAIN::PedRainNode, a crosswalk or road node of the pedestrian RAIN network.

#ifndef LIVINGWORLD_RAIN_PEDRAINNODE_H
#define LIVINGWORLD_RAIN_PEDRAINNODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace LivingWorld {

/// Navigation target slot of a pedestrian RAIN node (crosswalk start/end point): position, slot
/// id and the entity occupying it.
struct tNavTarget
{
    rw::math::vpu::Vector3 mPosition;
    int mId;
    unsigned int mEntityId;
    bool mbOccupied;
};

} // namespace LivingWorld
} // namespace Sk8

namespace Sk8 {
namespace LivingWorld {

struct tNavTarget;

namespace RAIN {

/// A pedestrian node of the RAIN road network: a crosswalk or a road (with its pins), the crosswalks and roads before
/// and after it, and whether it is walked reversed; hands out the start/end navigation targets of the node.
struct PedRainNode
{
    /// One linked crosswalk or road: its RAIN id and its two pins.
    struct tSubNode
    {
        unsigned __int64 id;
        unsigned int pin0;
        unsigned int pin1;
    };

    /// What the node is.
    enum eType
    {
        eType_UNITIALIZED = 0,
        eType_Crosswalk = 1,
        eType_Road = 2,
    };

    PedRainNode::eType mType;
    PedRainNode::tSubNode mThisCrossWalk;
    PedRainNode::tSubNode mThisRoad;
    PedRainNode::tSubNode mNextCrossWalk1;
    PedRainNode::tSubNode mPrevCrossWalk1;
    PedRainNode::tSubNode mNextCrossWalk2;
    PedRainNode::tSubNode mPrevCrossWalk2;
    PedRainNode::tSubNode mIncomingRoad1;
    PedRainNode::tSubNode mOutgoingRoad1;
    PedRainNode::tSubNode mIncomingRoad2;
    PedRainNode::tSubNode mOutgoingRoad2;
    bool mReversed;

    // 0x82B5A948
    PedRainNode(const PedRainNode &rhs)
    {
        mType = rhs.mType;

        mThisCrossWalk.id = rhs.mThisCrossWalk.id;
        mThisCrossWalk.pin0 = rhs.mThisCrossWalk.pin0;
        mThisCrossWalk.pin1 = rhs.mThisCrossWalk.pin1;

        mThisRoad.id = rhs.mThisRoad.id;
        mThisRoad.pin0 = rhs.mThisRoad.pin0;
        mThisRoad.pin1 = rhs.mThisRoad.pin1;

        mNextCrossWalk1.id = rhs.mNextCrossWalk1.id;
        mNextCrossWalk1.pin0 = rhs.mNextCrossWalk1.pin0;
        mNextCrossWalk1.pin1 = rhs.mNextCrossWalk1.pin1;

        mPrevCrossWalk1.id = rhs.mPrevCrossWalk1.id;
        mPrevCrossWalk1.pin0 = rhs.mPrevCrossWalk1.pin0;
        mPrevCrossWalk1.pin1 = rhs.mPrevCrossWalk1.pin1;

        mNextCrossWalk2.id = rhs.mNextCrossWalk2.id;
        mNextCrossWalk2.pin0 = rhs.mNextCrossWalk2.pin0;
        mNextCrossWalk2.pin1 = rhs.mNextCrossWalk2.pin1;

        mPrevCrossWalk2.id = rhs.mPrevCrossWalk2.id;
        mPrevCrossWalk2.pin0 = rhs.mPrevCrossWalk2.pin0;
        mPrevCrossWalk2.pin1 = rhs.mPrevCrossWalk2.pin1;

        mIncomingRoad1.id = rhs.mIncomingRoad1.id;
        mIncomingRoad1.pin0 = rhs.mIncomingRoad1.pin0;
        mIncomingRoad1.pin1 = rhs.mIncomingRoad1.pin1;

        mOutgoingRoad1.id = rhs.mOutgoingRoad1.id;
        mOutgoingRoad1.pin0 = rhs.mOutgoingRoad1.pin0;
        mOutgoingRoad1.pin1 = rhs.mOutgoingRoad1.pin1;

        mIncomingRoad2.id = rhs.mIncomingRoad2.id;
        mIncomingRoad2.pin0 = rhs.mIncomingRoad2.pin0;
        mIncomingRoad2.pin1 = rhs.mIncomingRoad2.pin1;

        mOutgoingRoad2.id = rhs.mOutgoingRoad2.id;
        mOutgoingRoad2.pin0 = rhs.mOutgoingRoad2.pin0;
        mOutgoingRoad2.pin1 = rhs.mOutgoingRoad2.pin1;

        mReversed = rhs.mReversed;
    }

    // 0x82B5CA98
    PedRainNode()
    {
        Reset();
    }

    /**
      \brief Clears the node: uninitialized type, no sub nodes (ids and pins 0), not reversed.
    */
    // 0x82B5A898
    void Reset()
    {
        mType = eType_UNITIALIZED;

        mThisCrossWalk.id = 0;
        mThisCrossWalk.pin0 = 0;
        mThisCrossWalk.pin1 = 0;

        mThisRoad.id = 0;
        mThisRoad.pin0 = 0;
        mThisRoad.pin1 = 0;

        mNextCrossWalk1.id = 0;
        mNextCrossWalk1.pin0 = 0;
        mNextCrossWalk1.pin1 = 0;

        mPrevCrossWalk1.id = 0;
        mPrevCrossWalk1.pin0 = 0;
        mPrevCrossWalk1.pin1 = 0;

        mNextCrossWalk2.id = 0;
        mNextCrossWalk2.pin0 = 0;
        mNextCrossWalk2.pin1 = 0;

        mPrevCrossWalk2.id = 0;
        mPrevCrossWalk2.pin0 = 0;
        mPrevCrossWalk2.pin1 = 0;

        mIncomingRoad1.id = 0;
        mIncomingRoad1.pin0 = 0;
        mIncomingRoad1.pin1 = 0;

        mOutgoingRoad1.id = 0;
        mOutgoingRoad1.pin0 = 0;
        mOutgoingRoad1.pin1 = 0;

        mIncomingRoad2.id = 0;
        mIncomingRoad2.pin0 = 0;
        mIncomingRoad2.pin1 = 0;

        mOutgoingRoad2.id = 0;
        mOutgoingRoad2.pin0 = 0;
        mOutgoingRoad2.pin1 = 0;

        mReversed = false;
    }

    // 0x82B5AA90
    const PedRainNode &operator=(const PedRainNode &rhs)
    {
        if (this != &rhs)
        {
            mType = rhs.mType;

            mThisCrossWalk.id = rhs.mThisCrossWalk.id;
            mThisCrossWalk.pin0 = rhs.mThisCrossWalk.pin0;
            mThisCrossWalk.pin1 = rhs.mThisCrossWalk.pin1;

            mThisRoad.id = rhs.mThisRoad.id;
            mThisRoad.pin0 = rhs.mThisRoad.pin0;
            mThisRoad.pin1 = rhs.mThisRoad.pin1;

            mNextCrossWalk1.id = rhs.mNextCrossWalk1.id;
            mNextCrossWalk1.pin0 = rhs.mNextCrossWalk1.pin0;
            mNextCrossWalk1.pin1 = rhs.mNextCrossWalk1.pin1;

            mPrevCrossWalk1.id = rhs.mPrevCrossWalk1.id;
            mPrevCrossWalk1.pin0 = rhs.mPrevCrossWalk1.pin0;
            mPrevCrossWalk1.pin1 = rhs.mPrevCrossWalk1.pin1;

            mNextCrossWalk2.id = rhs.mNextCrossWalk2.id;
            mNextCrossWalk2.pin0 = rhs.mNextCrossWalk2.pin0;
            mNextCrossWalk2.pin1 = rhs.mNextCrossWalk2.pin1;

            mPrevCrossWalk2.id = rhs.mPrevCrossWalk2.id;
            mPrevCrossWalk2.pin0 = rhs.mPrevCrossWalk2.pin0;
            mPrevCrossWalk2.pin1 = rhs.mPrevCrossWalk2.pin1;

            mIncomingRoad1.id = rhs.mIncomingRoad1.id;
            mIncomingRoad1.pin0 = rhs.mIncomingRoad1.pin0;
            mIncomingRoad1.pin1 = rhs.mIncomingRoad1.pin1;

            mOutgoingRoad1.id = rhs.mOutgoingRoad1.id;
            mOutgoingRoad1.pin0 = rhs.mOutgoingRoad1.pin0;
            mOutgoingRoad1.pin1 = rhs.mOutgoingRoad1.pin1;

            mIncomingRoad2.id = rhs.mIncomingRoad2.id;
            mIncomingRoad2.pin0 = rhs.mIncomingRoad2.pin0;
            mIncomingRoad2.pin1 = rhs.mIncomingRoad2.pin1;

            mOutgoingRoad2.id = rhs.mOutgoingRoad2.id;
            mOutgoingRoad2.pin0 = rhs.mOutgoingRoad2.pin0;
            mOutgoingRoad2.pin1 = rhs.mOutgoingRoad2.pin1;

            mReversed = rhs.mReversed;
        }
        return *this;
    }

    void DebugDraw() const;

    rw::math::vpu::Vector3 GetStart() const;

    rw::math::vpu::Vector3 GetEnd() const;

    bool IsValid() const;

    // 0x82B5ABE0
    bool IsReversed() const
    {
        return mReversed;
    }

    rw::math::vpu::Vector3 GetNextCrosswalk1Start() const;

    rw::math::vpu::Vector3 GetNextCrosswalk1End() const;

    rw::math::vpu::Vector3 GetPrevCrosswalk1Start() const;

    rw::math::vpu::Vector3 GetPrevCrosswalk1End() const;

    rw::math::vpu::Vector3 GetNextCrosswalk2Start() const;

    rw::math::vpu::Vector3 GetNextCrosswalk2End() const;

    rw::math::vpu::Vector3 GetPrevCrosswalk2Start() const;

    rw::math::vpu::Vector3 GetPrevCrosswalk2End() const;

    rw::math::vpu::Vector3 GetNextRoad1Start() const;

    rw::math::vpu::Vector3 GetNextRoad1End() const;

    rw::math::vpu::Vector3 GetPrevRoad1Start() const;

    rw::math::vpu::Vector3 GetPrevRoad1End() const;

    rw::math::vpu::Vector3 GetNextRoad2Start() const;

    rw::math::vpu::Vector3 GetNextRoad2End() const;

    rw::math::vpu::Vector3 GetPrevRoad2Start() const;

    rw::math::vpu::Vector3 GetPrevRoad2End() const;

    PedRainNode GetNextRoad1() const;

    PedRainNode GetNextRoad2() const;

    PedRainNode GetPrevRoad1() const;

    PedRainNode GetPrevRoad2() const;

    PedRainNode GetNextCrossWalk1() const;

    PedRainNode GetNextCrossWalk2() const;

    PedRainNode GetPrevCrossWalk1() const;

    PedRainNode GetPrevCrossWalk2() const;

    Sk8::LivingWorld::tNavTarget *RequestStartNavTarget();

    Sk8::LivingWorld::tNavTarget *RequestEndNavTarget();

    Sk8::LivingWorld::tNavTarget *GetStartNavTarget(int id) const;

    Sk8::LivingWorld::tNavTarget *GetEndNavTarget(int id) const;

    void FreeStartNavTarget(int id);

    void FreeEndNavTarget(int id);

    bool NextRoad1IsValid() const;

    bool NextRoad2IsValid() const;

    bool PrevRoad1IsValid() const;

    bool PrevRoad2IsValid() const;

    bool NextCrossWalk1IsValid() const;

    bool NextCrossWalk2IsValid() const;

    bool PrevCrossWalk1IsValid() const;

    bool PrevCrossWalk2IsValid() const;
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_PEDRAINNODE_H
