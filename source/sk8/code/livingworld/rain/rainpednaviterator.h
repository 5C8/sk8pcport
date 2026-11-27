// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RAINPedestrianTarget, the navigation target iterator that walks a pedestrian along the RAIN road network.

#ifndef LIVINGWORLD_RAIN_RAINPEDNAVITERATOR_H
#define LIVINGWORLD_RAIN_RAINPEDNAVITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pedrainnode.h"
#include "livingworld_ai/Navigation/itargetiterator.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/impl/assert.h"
#include "livingworld/rain/road.h"
#line 17

namespace Sk8 {

class ILivingEntity;

namespace LivingWorld {
namespace RAIN {

/// A pedestrian's navigation targets on the RAIN road network: looks ahead eNumTargetLookAhead nodes (sidewalks of
/// roads and crosswalks of intersections), crossing streets when the traffic light allows it.
class RAINPedestrianTarget : public Sk8::LivingWorld::ITargetIterator
{
public:
    enum eTargetSelectionType
    {
        ePrevCrosswalk1 = 0,
        ePrevCrosswalk2 = 1,
        eNextCrosswalk1 = 2,
        eNextCrosswalk2 = 3,
        ePrevRoad1 = 4,
        ePrevRoad2 = 5,
        eNextRoad1 = 6,
        eNextRoad2 = 7,
    };

    enum
    {
        eNumTargetLookAhead = 4,
    };

private:
    rw::math::vpu::Vector3 mNavTarget;
    PedRainNode mPedRainNode[4];
    Sk8::ILivingEntity *mpEntity;
    unsigned __int64 mIntersectionID;
    unsigned __int64 mCurrentRoadID;
    int mCrosswalkStartNavTargetId;
    int mCrosswalkEndNavTargetId;
    bool mbIsTargetingStart;
    bool mbIsReverse;
    bool mbIsValid;

public:
    RAINPedestrianTarget(Sk8::ILivingEntity *pEntity);

    virtual ~RAINPedestrianTarget();

    // 0x82B5DAA0
    virtual bool HasTarget() const
    {
        return mbIsValid;
    }

    virtual void IncrementTarget(const rw::math::vpu::Vector3 &position, float deltaTime);

    virtual rw::math::vpu::Vector3 GetTarget() const;

    // 0x82B5DAB0
    virtual bool CanProceedToTarget() const
    {
        return true;
    }

    virtual void DebugDraw() const;

    virtual void Reset();

    /**
      \brief A node of the look-ahead.
      \param targetId  The look-ahead index (below eNumTargetLookAhead).
      \return          A copy of the node.
    */
    // 0x82B76A90
    PedRainNode GetTargetPedRainNode(unsigned int targetId)
#line 49
    {   XCORE_ASSERT(targetId<eNumTargetLookAhead);
        return mPedRainNode[targetId];
    }

    PedRainNode GetTargetPedRainNode(unsigned int) const;

    bool IsTargetingStart() const;

    bool IsTargetProceedable() const;

    bool IsCrossingStreet() const;

private:
    void Start();

    bool FindNextValidRAINNode(unsigned int thisId);

    // 0x82B5AD28
    void Invalidate()
    {
        mbIsValid = false;
    }

    bool FindForwardValidRAINNode(unsigned int thisId);

    bool FindBackwardValidRAINNode(unsigned int thisId);

    void InitCurrentTarget();

    void DeInitCurrentTarget();

    void ReCheckCurrentTarget();

    rw::math::vpu::Vector3 GetTargetPosition(unsigned int targetId, bool cx) const;

    rw::math::vpu::Vector3 GetTargetStartPosition(unsigned int targetId) const;

    rw::math::vpu::Vector3 GetTargetEndPosition(unsigned int targetId) const;

    PedRainNode GetTargetSelection(unsigned int targetId, RAINPedestrianTarget::eTargetSelectionType selection) const;

    void CheckLight();

    void TargetNextIntersection();

    void TargetFarSideOfCrossWalk();
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_RAINPEDNAVITERATOR_H
