// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::RAIN::Intersection: road intersection of the RAIN traffic network.

#ifndef LIVINGWORLD_RAIN_INTERSECTION_H
#define LIVINGWORLD_RAIN_INTERSECTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "irainitem.h"
#include "passage.h"
#include "pedrainnode.h"
#include "pin.h"
#include "livingworld_ai/Navigation/targetlist.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// Intersection of the RAIN road network (wraps a pegasus::tRAINIntersection): four sides with incoming and
/// outgoing pins, the passages through it with their traffic approval and occupancy, the pedestrian nodes
/// of its corners and the navigation targets generated for them.
class Intersection : public IRAINItem
{
    typedef eastl::fixed_vector<Pin,4,0,eastl::allocator> PinVector;
    typedef eastl::vector<Passage,eastl::allocator> PassageVector;
public:
    /// Result of PassageApproved: approved, or what stops the vehicle.
    enum PassageApproval
    {
        PASSAGE_APPROVED = 0,
        PASSAGE_LIGHTSTATE = 1,
        PASSAGE_SPEED = 2,
        PASSAGE_OCCUPIED = 3,
        PASSAGE_CAPACITY = 4,
        PASSAGE_NUMAPPROVAL = 5,
    };
    /// Occupancy of a passage (CheckIfPassage, PassageApproved).
    enum PassageState
    {
        PASSAGESTATE_EMPTY = 0,
        PASSAGESTATE_OCCUPIED_STANDARD = 1,
        PASSAGESTATE_OCCUPIED_RULEBROKEN = 2,
        PASSAGESTATE_NUMPASSAGESTATES = 3,
    };
    static const unsigned int kINTERSECTION_SIDES = 4;
private:
    pegasus::tRAINIntersection *mpPegasusIntersection;
    eastl::vector<Passage,eastl::allocator> mPassages;
    eastl::fixed_vector<Pin,4,0,eastl::allocator> mIncomingPins;
    eastl::fixed_vector<Pin,4,0,eastl::allocator> mOutgoingPins;
    PedRainNode mPedRainNode[4];
    Sk8::LivingWorld::NavTargetList mNavTargetLists[4];
    bool mbNavTargetsGenerated;

public:
    Intersection(pegasus::tRAINIntersection *pPegasusIntersection);
    virtual ~Intersection();
    // 0x82B724E0
    virtual Sk8::LivingWorld::eRAINItemType GetType() const { return eRAINItemType_Intersection; }
    void Init();
    void Deinit();
    void Update(float dT);
    bool CheckIfPassage(unsigned int vehicleIndex, unsigned int fromPin, unsigned int toPin, Intersection::PassageState *pState, bool doProximityCheck, float proximityThreshold);
    bool CheckIfPassageToLane(unsigned int vehicleIndex, unsigned int fromPin, unsigned int toPin, unsigned int toLane, Intersection::PassageState *pState, bool doProximityCheck, float proximityThreshold);
    // 0x82B5ADB8 (on line 71 like the original: the assert passes __LINE__)
    PedRainNode GetPedRainNode(unsigned int cornerId) { XCORE_ASSERT(cornerId<static_cast<uint32_t>(kINTERSECTION_SIDES)); return mPedRainNode[cornerId]; }

    bool IsPointInIntersection(const rw::math::vpu::Vector3 &pos);

    bool IsPointOnRoad(const rw::math::vpu::Vector3 &pos);

    bool PedestrianApproved(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &dir);

    Intersection::PassageApproval PassageApproved(unsigned int vehicleIndex, Passage *passage, Intersection::PassageState *passageState, bool checkLight);

    // 0x82AC8620
    unsigned __int64 GetID() const
    {
        return mpPegasusIntersection->m_NameID;
    }

    void PopulatePedData();

    // 0x82AC8630
    bool NavTargetsAreGenerated()
    {
        return mbNavTargetsGenerated;
    }

    void GenerateNavTargets();

    // 0x82B27558
    rw::math::vpu::Vector3 GetInnerCornerPos(unsigned int index) const
    {
        return mpPegasusIntersection->m_InnerVertices[index];
    }

    // 0x82AD63B8
    rw::math::vpu::Vector3 GetOuterCornerPos(unsigned int index) const
    {
        return mpPegasusIntersection->m_OuterVertices[index];
    }

    // 0x82AD63D8
    Pin &GetIncomingPin(int incomingPinIndex)
    {
        return mIncomingPins[incomingPinIndex];
    }

    // 0x82AD63E8
    Pin &GetOutgoingPin(int outgoingPinIndex)
    {
        return mOutgoingPins[outgoingPinIndex];
    }

    // 0x82B5AE30
    unsigned int GetLightControlled() const
    {
        return mpPegasusIntersection->m_bLightControlled;
    }

    // 0x82B7AFC8
    float GetSpeedLimit() const
    {
        return mpPegasusIntersection->m_fSpeedLimit;
    }

    // 0x82AD63F8
    int GetNumPassages() const
    {
        return (int)mPassages.size();
    }

    // 0x82AD6430
    Passage &GetPassage(int passageIndex)
    {
        return mPassages[passageIndex];
    }

    // 0x82B5AE40
    Sk8::LivingWorld::NavTargetList &GetTargetList(int outgoingPinIndex)
    {
        return mNavTargetLists[outgoingPinIndex];
    }

private:
    void GenerateNavTargetSet(unsigned int cornerId);

    void GenerateNavTargetSet(unsigned int, const rw::math::vpu::Vector3 &);
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_INTERSECTION_H
