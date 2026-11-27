// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::RAINPedestrianTarget: walks a pedestrian along the RAIN sidewalks and crosswalks.
#include "rainpednaviterator.h"

#include "intersection.h"
#include "debug/debugoverlay.h"
#include "livingworld/livingworldmanager.h"
#include "sim/sim.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

#line 12
static cVarBoolRef kDrawRAINTargetsBasedOnID("AI_Navigation", "kDrawRAINTargetsBasedOnID", "Draw RAIN Targets Based on ID", false, NULL);
static cVarIntRef kDrawRAINTargetsOfID("AI_Navigation", "kDrawRAINTargetsOfID", "Draw RAIN Targets of ID:", 55, 0, 5000, NULL);

/**
  \brief Constructs an iterator with no target yet (it starts at the nearest intersection on the first increment).
  \param pEntity  The pedestrian.
*/
// 0x82B5D988
RAINPedestrianTarget::RAINPedestrianTarget(Sk8::ILivingEntity *pEntity)
    : mpEntity(pEntity)
    , mIntersectionID(0)
    , mCurrentRoadID(0)
    , mCrosswalkStartNavTargetId(-1)
    , mCrosswalkEndNavTargetId(-1)
    , mbIsTargetingStart(false)
    , mbIsReverse(false)
    , mbIsValid(false)
#line 25
{
}

/// Frees the crosswalk navigation targets the pedestrian holds.
// 0x82B6C1B0
RAINPedestrianTarget::~RAINPedestrianTarget()
#line 29
{
    DeInitCurrentTarget();
}

// 0x82B5B128
rw::math::vpu::Vector3 RAINPedestrianTarget::GetTarget() const
#line 35
{
    return mNavTarget;
}

// 0x82B6FC00
void RAINPedestrianTarget::Reset()
#line 41
{
    Start();
}

/**
  \brief Starts at the nearest corner of the nearest intersection (walking a random direction) and fills the
         look-ahead from it.
*/
// 0x82B6E530
void RAINPedestrianTarget::Start()
#line 47
{
    mbIsReverse = Manager::LWRand() > 0.5f;
    mbIsValid = true;

    for (unsigned int targetId = 0; targetId < eNumTargetLookAhead; ++targetId)
    {
        mPedRainNode[targetId].Reset();
    }

    RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
    Intersection *pIntersection = rainMan.GetNearestIntersection(mpEntity->GetPositionXZ());
    if (pIntersection == NULL)
    {
        Invalidate();
        return;
    }

    // Distance to where the walk would start at each corner (the crosswalk end when walking reversed).
    const rw::math::vpu::Vector3 entityPos = mpEntity->GetPosition();
    rw::math::vpu::VecFloat distances[Intersection::kINTERSECTION_SIDES];
    if (mbIsReverse)
    {
        distances[0] = rw::math::vpu::Magnitude(entityPos - pIntersection->GetPedRainNode(0).GetEnd());
        distances[1] = rw::math::vpu::Magnitude(entityPos - pIntersection->GetPedRainNode(1).GetEnd());
        distances[2] = rw::math::vpu::Magnitude(entityPos - pIntersection->GetPedRainNode(2).GetEnd());
        distances[3] = rw::math::vpu::Magnitude(entityPos - pIntersection->GetPedRainNode(3).GetEnd());
    }
    else
    {
        distances[0] = rw::math::vpu::Magnitude(entityPos - pIntersection->GetPedRainNode(0).GetStart());
        distances[1] = rw::math::vpu::Magnitude(entityPos - pIntersection->GetPedRainNode(1).GetStart());
        distances[2] = rw::math::vpu::Magnitude(entityPos - pIntersection->GetPedRainNode(2).GetStart());
        distances[3] = rw::math::vpu::Magnitude(entityPos - pIntersection->GetPedRainNode(3).GetStart());
    }

    unsigned int nearestCorner = 0;
    for (unsigned int corner = 0; corner < Intersection::kINTERSECTION_SIDES; ++corner)
    {
        if (distances[nearestCorner] > distances[corner])
        {
            nearestCorner = corner;
        }
    }

    mPedRainNode[0] = pIntersection->GetPedRainNode(nearestCorner);
    mPedRainNode[0].mReversed = mbIsReverse;
    if (!mPedRainNode[0].IsValid())
    {
        Invalidate();
        return;
    }

    for (unsigned int targetId = 0; targetId < eNumTargetLookAhead - 1; ++targetId)
    {
        if (!FindNextValidRAINNode(targetId))
        {
            break;
        }
    }
    mbIsTargetingStart = true;
    InitCurrentTarget();
}

/**
  \brief Picks the node after a look-ahead node walking forward: a random one of the next crosswalk and the next
         roads (the previous ones for a road walked reversed).
  \param thisId  The look-ahead node.
  \return        Whether a node was found (it is stored at thisId + 1).
*/
// 0x82B6C208
bool RAINPedestrianTarget::FindForwardValidRAINNode(unsigned int thisId)
#line 116
{
    if (thisId + 1 >= eNumTargetLookAhead || !mPedRainNode[thisId].IsValid())
    {
        return false;
    }

    eTargetSelectionType choices[3];
    unsigned int numChoices = 0;
    if (mPedRainNode[thisId].mType == PedRainNode::eType_Crosswalk || !mPedRainNode[thisId].IsReversed())
    {
        if (mPedRainNode[thisId].NextCrossWalk1IsValid())
        {
            choices[numChoices++] = eNextCrosswalk1;
        }
        if (mPedRainNode[thisId].NextRoad1IsValid())
        {
            choices[numChoices++] = eNextRoad1;
        }
        if (mPedRainNode[thisId].NextRoad2IsValid())
        {
            choices[numChoices++] = eNextRoad2;
        }
    }
    else
    {
        if (mPedRainNode[thisId].PrevCrossWalk2IsValid())
        {
            choices[numChoices++] = ePrevCrosswalk2;
        }
        if (mPedRainNode[thisId].PrevRoad1IsValid())
        {
            choices[numChoices++] = ePrevRoad1;
        }
        if (mPedRainNode[thisId].PrevRoad2IsValid())
        {
            choices[numChoices++] = ePrevRoad2;
        }
    }

    if (numChoices == 0)
    {
        return false;
    }

    const unsigned int choiceSelection = static_cast<unsigned int>(Manager::LWRand() * numChoices);
#line 166
    XCORE_ASSERT(choiceSelection<numChoices);
    const eTargetSelectionType selection = choices[choiceSelection];
    mPedRainNode[thisId + 1] = GetTargetSelection(thisId, selection);
    // These roads are entered at their end.
    mPedRainNode[thisId + 1].mReversed = false;
    if (selection == eNextRoad2 || selection == ePrevRoad1)
    {
        mPedRainNode[thisId + 1].mReversed = true;
    }
    return true;
}

/**
  \brief Picks the node after a look-ahead node walking backward: a random one of the previous crosswalk and the
         previous roads (the next ones for a road walked forward).
  \param thisId  The look-ahead node.
  \return        Whether a node was found (it is stored at thisId + 1).
*/
// 0x82B6C470
bool RAINPedestrianTarget::FindBackwardValidRAINNode(unsigned int thisId)
#line 180
{
    if (thisId + 1 >= eNumTargetLookAhead || !mPedRainNode[thisId].IsValid())
    {
        return false;
    }

    eTargetSelectionType choices[3];
    unsigned int numChoices = 0;
    if (mPedRainNode[thisId].mType == PedRainNode::eType_Crosswalk || mPedRainNode[thisId].IsReversed())
    {
        if (mPedRainNode[thisId].PrevCrossWalk1IsValid())
        {
            choices[numChoices++] = ePrevCrosswalk1;
        }
        if (mPedRainNode[thisId].PrevRoad1IsValid())
        {
            choices[numChoices++] = ePrevRoad1;
        }
        if (mPedRainNode[thisId].PrevRoad2IsValid())
        {
            choices[numChoices++] = ePrevRoad2;
        }
    }
    else
    {
        if (mPedRainNode[thisId].NextCrossWalk2IsValid())
        {
            choices[numChoices++] = eNextCrosswalk2;
        }
        if (mPedRainNode[thisId].NextRoad1IsValid())
        {
            choices[numChoices++] = eNextRoad1;
        }
        if (mPedRainNode[thisId].NextRoad2IsValid())
        {
            choices[numChoices++] = eNextRoad2;
        }
    }

    if (numChoices == 0)
    {
        return false;
    }

    const unsigned int choiceSelection = static_cast<unsigned int>(Manager::LWRand() * numChoices);
#line 231
    XCORE_ASSERT(choiceSelection<numChoices);
    const eTargetSelectionType selection = choices[choiceSelection];
    mPedRainNode[thisId + 1] = GetTargetSelection(thisId, selection);
    // Walking backward, roads are walked reversed except these, entered at their start.
    mPedRainNode[thisId + 1].mReversed = true;
    if (selection == ePrevRoad2 || selection == eNextRoad1)
    {
        mPedRainNode[thisId + 1].mReversed = false;
    }
    return true;
}

/**
  \brief Picks the node after a look-ahead node in the walking direction.
  \param thisId  The look-ahead node.
  \return        Whether a node was found (it is stored at thisId + 1).
*/
// 0x82B6C6D0
bool RAINPedestrianTarget::FindNextValidRAINNode(unsigned int thisId)
#line 249
{
    if (thisId + 1 >= eNumTargetLookAhead || !mPedRainNode[thisId].IsValid())
    {
        return false;
    }
    if (mbIsReverse)
    {
        return FindBackwardValidRAINNode(thisId);
    }
    return FindForwardValidRAINNode(thisId);
}

/**
  \brief Enters the current node: on a crosswalk, the end target held so far becomes the start target and free
         start/end navigation targets are requested; on a road, the road becomes the current road.
*/
// 0x82B69810
void RAINPedestrianTarget::InitCurrentTarget()
#line 270
{
    PedRainNode &currentNode = mPedRainNode[0];
    if (currentNode.IsValid())
    {
        if (currentNode.mType == PedRainNode::eType_Crosswalk)
        {
            mCrosswalkStartNavTargetId = mCrosswalkEndNavTargetId;
            mCrosswalkEndNavTargetId = -1;

            if (mCrosswalkStartNavTargetId == -1)
            {
                tNavTarget *pStartNavTarget = currentNode.IsReversed() ? currentNode.RequestEndNavTarget() : currentNode.RequestStartNavTarget();
                if (pStartNavTarget != NULL)
                {
                    mCrosswalkStartNavTargetId = pStartNavTarget->mId;
                    pStartNavTarget->mEntityId = mpEntity->GetID().ID;
                }
            }

            if (mCrosswalkEndNavTargetId == -1)
            {
                tNavTarget *pEndNavTarget = currentNode.IsReversed() ? currentNode.RequestStartNavTarget() : currentNode.RequestEndNavTarget();
                if (pEndNavTarget != NULL)
                {
                    mCrosswalkEndNavTargetId = pEndNavTarget->mId;
                    pEndNavTarget->mEntityId = mpEntity->GetID().ID;
                    mCurrentRoadID = 0;
                }
            }

            mIntersectionID = currentNode.mThisCrossWalk.id;
        }
        else
        {
            mCurrentRoadID = currentNode.mThisRoad.id;
            mIntersectionID = 0;
        }
    }
}

/**
  \brief On a crosswalk whose navigation targets could not all be had, turns onto a road at the corner instead
         (one the pedestrian did not come from, else back onto that one) and refills the look-ahead.
*/
// 0x82B6C778
void RAINPedestrianTarget::ReCheckCurrentTarget()
#line 334
{
    PedRainNode &currentNode = mPedRainNode[0];
    if (!currentNode.IsValid() || currentNode.mType != PedRainNode::eType_Crosswalk
        || (mCrosswalkStartNavTargetId != -1 && mCrosswalkEndNavTargetId != -1))
    {
        return;
    }

    DeInitCurrentTarget();
    mCrosswalkStartNavTargetId = -1;
    mCrosswalkEndNavTargetId = -1;

    eTargetSelectionType choices[3];
    unsigned int numChoices = 0;
    if (currentNode.IsReversed())
    {
        if (currentNode.mOutgoingRoad1.id == 0 && currentNode.mIncomingRoad1.id == 0 && currentNode.PrevRoad2IsValid())
        {
            choices[numChoices++] = ePrevRoad2;
        }
        if (mCurrentRoadID != currentNode.mOutgoingRoad1.id && currentNode.NextRoad1IsValid())
        {
            choices[numChoices++] = eNextRoad1;
        }
        if (mCurrentRoadID != currentNode.mOutgoingRoad2.id && currentNode.NextRoad2IsValid())
        {
            choices[numChoices++] = eNextRoad2;
        }

        // No other road: go back along the one the pedestrian came from.
        if (numChoices == 0 && mCurrentRoadID != 0)
        {
            if (mCurrentRoadID == currentNode.mOutgoingRoad1.id && currentNode.NextRoad1IsValid())
            {
                choices[numChoices++] = eNextRoad1;
            }
            else if (mCurrentRoadID == currentNode.mOutgoingRoad2.id && currentNode.NextRoad2IsValid())
            {
                choices[numChoices++] = eNextRoad2;
            }
        }
    }
    else
    {
        if (currentNode.mOutgoingRoad1.id == 0 && currentNode.mIncomingRoad1.id == 0 && currentNode.NextRoad2IsValid())
        {
            choices[numChoices++] = eNextRoad2;
        }
        if (mCurrentRoadID != currentNode.mIncomingRoad1.id && currentNode.PrevRoad1IsValid())
        {
            choices[numChoices++] = ePrevRoad1;
        }
        if (mCurrentRoadID != currentNode.mIncomingRoad2.id && currentNode.PrevRoad2IsValid())
        {
            choices[numChoices++] = ePrevRoad2;
        }

        // No other road: go back along the one the pedestrian came from.
        if (numChoices == 0 && mCurrentRoadID != 0)
        {
            if (mCurrentRoadID == currentNode.mIncomingRoad1.id && currentNode.PrevRoad1IsValid())
            {
                choices[numChoices++] = ePrevRoad1;
            }
            else if (mCurrentRoadID == currentNode.mIncomingRoad2.id && currentNode.PrevRoad2IsValid())
            {
                choices[numChoices++] = ePrevRoad2;
            }
        }
    }

    if (numChoices == 0)
    {
        Invalidate();
        return;
    }

    const unsigned int choiceSelection = static_cast<unsigned int>(Manager::LWRand() * numChoices);
#line 432
    XCORE_ASSERT(choiceSelection<numChoices);
    const eTargetSelectionType selection = choices[choiceSelection];
    currentNode = GetTargetSelection(0, selection);
    // The new node is walked in the iterator's direction, except roads entered from their other end.
    currentNode.mReversed = mbIsReverse;
    if (currentNode.IsReversed())
    {
        if (selection == ePrevRoad2 || selection == eNextRoad1)
        {
            currentNode.mReversed = false;
        }
    }
    else if (selection == eNextRoad2 || selection == ePrevRoad1)
    {
        currentNode.mReversed = true;
    }

    for (unsigned int targetId = 0; targetId < eNumTargetLookAhead - 1; ++targetId)
    {
        if (!FindNextValidRAINNode(targetId))
        {
            break;
        }
    }
    mbIsTargetingStart = true;
    InitCurrentTarget();
}

/// Leaves the current node: frees the crosswalk navigation targets it holds (on a road, just forgets them).
// 0x82B69970
void RAINPedestrianTarget::DeInitCurrentTarget()
#line 471
{
    PedRainNode &currentNode = mPedRainNode[0];
    if (currentNode.IsValid())
    {
        if (currentNode.mType == PedRainNode::eType_Crosswalk)
        {
            if (mCrosswalkStartNavTargetId != -1)
            {
                if (currentNode.IsReversed())
                {
                    currentNode.FreeEndNavTarget(mCrosswalkStartNavTargetId);
                }
                else
                {
                    currentNode.FreeStartNavTarget(mCrosswalkStartNavTargetId);
                }
            }
            if (mCrosswalkEndNavTargetId != -1)
            {
                if (currentNode.IsReversed())
                {
                    currentNode.FreeStartNavTarget(mCrosswalkEndNavTargetId);
                }
                else
                {
                    currentNode.FreeEndNavTarget(mCrosswalkEndNavTargetId);
                }
            }
        }
        else
        {
            mCrosswalkEndNavTargetId = -1;
            mCrosswalkStartNavTargetId = -1;
        }
    }
}

/**
  \brief Where a look-ahead node starts or ends.
  \param targetId     The look-ahead node.
  \param targetStart  Its start (else its end).
  \return             The point (the pedestrian's position when the node is invalid).
*/
// 0x82B6CBE8
rw::math::vpu::Vector3 RAINPedestrianTarget::GetTargetPosition(unsigned int targetId, bool targetStart) const
#line 514
{
    rw::math::vpu::Vector3 position = mpEntity->GetPosition();
    if (targetStart)
    {
        position = GetTargetStartPosition(targetId);
    }
    else
    {
        position = GetTargetEndPosition(targetId);
    }
    return position;
}

/**
  \brief Where a look-ahead node starts in the walking direction: on the current crosswalk, its start navigation
         target.
  \param targetId  The look-ahead node.
  \return          The point (the pedestrian's position when the node or its target is invalid).
*/
// 0x82B69A58
rw::math::vpu::Vector3 RAINPedestrianTarget::GetTargetStartPosition(unsigned int targetId) const
#line 531
{
    const PedRainNode &node = mPedRainNode[targetId];
    rw::math::vpu::Vector3 position = mpEntity->GetPosition();
    if (node.IsValid())
    {
        const bool reversed = node.IsReversed();
        if (targetId == 0 && node.mType == PedRainNode::eType_Crosswalk && mCrosswalkStartNavTargetId != -1)
        {
            const tNavTarget *pNavTarget = reversed ? node.GetEndNavTarget(mCrosswalkStartNavTargetId) : node.GetStartNavTarget(mCrosswalkStartNavTargetId);
            if (pNavTarget != NULL)
            {
                position = pNavTarget->mPosition;
            }
        }
        else
        {
            if (reversed)
            {
                position = node.GetEnd();
            }
            else
            {
                position = node.GetStart();
            }
        }
    }
    return position;
}

/**
  \brief Where a look-ahead node ends in the walking direction: on the current crosswalk, its end navigation
         target.
  \param targetId  The look-ahead node.
  \return          The point (the pedestrian's position when the node or its target is invalid).
*/
// 0x82B69B70
rw::math::vpu::Vector3 RAINPedestrianTarget::GetTargetEndPosition(unsigned int targetId) const
#line 574
{
    const PedRainNode &node = mPedRainNode[targetId];
    rw::math::vpu::Vector3 position = mpEntity->GetPosition();
    if (node.IsValid())
    {
        const bool reversed = node.IsReversed();
        if (targetId == 0 && node.mType == PedRainNode::eType_Crosswalk && mCrosswalkEndNavTargetId != -1)
        {
            const tNavTarget *pNavTarget = reversed ? node.GetStartNavTarget(mCrosswalkEndNavTargetId) : node.GetEndNavTarget(mCrosswalkEndNavTargetId);
            if (pNavTarget != NULL)
            {
                position = pNavTarget->mPosition;
            }
        }
        else if (reversed)
        {
            position = node.GetStart();
        }
        else
        {
            position = node.GetEnd();
        }
    }
    return position;
}

/**
  \brief A node linked to a look-ahead node.
  \param thisId           The look-ahead node.
  \param targetSelection  Which linked crosswalk or road.
  \return           The node (a reset one when the look-ahead node is invalid).
*/
// 0x82B69C88
PedRainNode RAINPedestrianTarget::GetTargetSelection(unsigned int thisId, RAINPedestrianTarget::eTargetSelectionType targetSelection) const
#line 617
{
    PedRainNode selectedNode;
    if (thisId < eNumTargetLookAhead && mPedRainNode[thisId].IsValid())
    {
        const PedRainNode &node = mPedRainNode[thisId];
        switch (targetSelection)
        {
        case ePrevCrosswalk1:
            selectedNode = node.GetPrevCrossWalk1();
            break;
        case ePrevCrosswalk2:
            selectedNode = node.GetPrevCrossWalk2();
            break;
        case ePrevRoad1:
            selectedNode = node.GetPrevRoad1();
            break;
        case ePrevRoad2:
            selectedNode = node.GetPrevRoad2();
            break;
        case eNextCrosswalk1:
            selectedNode = node.GetNextCrossWalk1();
            break;
        case eNextCrosswalk2:
            selectedNode = node.GetNextCrossWalk2();
            break;
        case eNextRoad1:
            selectedNode = node.GetNextRoad1();
            break;
        case eNextRoad2:
            selectedNode = node.GetNextRoad2();
            break;
        }
    }
    return selectedNode;
}

/**
  \brief Draws the path through the look-ahead targets (yellow, numbered) and the look-ahead nodes (red,
         numbered), for every pedestrian or only the one kDrawRAINTargetsOfID names.
*/
// 0x82B6CC70
void RAINPedestrianTarget::DebugDraw() const
#line 656
{
    Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();

    // Lines are drawn a metre up.
    const rw::math::vpu::Vector3 offset(0.0f, 1.0f, 0.0f);

    bool draw = true;
    if (kDrawRAINTargetsBasedOnID && kDrawRAINTargetsOfID != static_cast<int>(mpEntity->GetID().ID))
    {
        draw = false;
    }

    if (draw)
    {
        // One arrow per segment of the path: from the pedestrian through each target in turn.
        bool targetingStart = mbIsTargetingStart;
        rw::math::vpu::Vector3 start = mpEntity->GetTargetPosition();
        rw::math::vpu::Vector3 end = start;
        for (unsigned int targetId = 0; targetId < eNumTargetLookAhead; )
        {
            end = GetTargetPosition(targetId, targetingStart);
            debugOverlay.DrawArrow(offset + start, offset + end, xcore::tRGBA::kYellow, xcore::tRGBA::kTransparent, 1);
            debugOverlay.DrawText3D(offset + (start + end) * 0.5f, 20.0f, xcore::tRGBA::kYellow, "%d", targetId);
            start = end;

            // Each node has a start then an end target.
            targetingStart = !targetingStart;
            if (targetingStart)
            {
                ++targetId;
            }
        }

        for (unsigned int targetId = 0; targetId < eNumTargetLookAhead; ++targetId)
        {
            start = mPedRainNode[targetId].GetStart();
            end = mPedRainNode[targetId].GetEnd();
            debugOverlay.DrawArrow(offset + start, offset + end, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 1);
            debugOverlay.DrawText3D(offset + (start + end) * 0.5f, 20.0f, xcore::tRGBA::kRed, "%d", targetId);
        }
    }
}

/**
  \brief Whether the pedestrian may walk on to its target: always on a road; on a crosswalk once it holds both
         navigation targets and, crossing a light-controlled street, when the pedestrian light is green.
*/
// 0x82B69E88
bool RAINPedestrianTarget::IsTargetProceedable() const
#line 714
{
    bool proceedable = false;
    const PedRainNode &currentNode = mPedRainNode[0];
    if (currentNode.IsValid())
    {
        if (currentNode.mType == PedRainNode::eType_Crosswalk)
        {
            if (mCrosswalkStartNavTargetId != -1 && mCrosswalkEndNavTargetId != -1)
            {
                proceedable = true;
                // A crosswalk across a road waits for the light before the pedestrian steps on it.
                if (currentNode.mIncomingRoad1.id != 0 || currentNode.mOutgoingRoad1.id != 0)
                {
                    RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
                    Intersection *pIntersection = rainMan.GetIntersection(currentNode.mThisCrossWalk.id);
                    if (pIntersection != NULL && pIntersection->GetLightControlled() && !mbIsTargetingStart)
                    {
                        proceedable = rainMan.GetTrafficLight(currentNode.mThisCrossWalk.pin1).GetCurrentPedState().lightState == TrafficLight::LIGHTSTATE_GREEN;
                    }
                }
            }
        }
        else
        {
            proceedable = true;
        }
    }
    return proceedable;
}

/// Whether the pedestrian is on a crosswalk, past its start.
// 0x82B69FB8
bool RAINPedestrianTarget::IsCrossingStreet() const
#line 752
{
    bool crossing = false;
    const PedRainNode &currentNode = mPedRainNode[0];
    if (currentNode.IsValid() && currentNode.mType == PedRainNode::eType_Crosswalk && mCrosswalkStartNavTargetId != -1
        && mCrosswalkEndNavTargetId != -1)
    {
        crossing = !mbIsTargetingStart;
    }
    return crossing;
}

/**
  \brief Moves to the next target: the end of the current node, or the start of the next one (the look-ahead
         shifts and a new last node is picked); starts over when the iterator is invalid.
  \param position   The pedestrian's position (unused).
  \param deltaTime  Frame time (unused).
*/
// 0x82B6ED40
void RAINPedestrianTarget::IncrementTarget(const rw::math::vpu::Vector3 &position, float deltaTime)
#line 773
{
    if (mbIsValid && mPedRainNode[0].IsValid())
    {
        if (!mbIsTargetingStart)
        {
            // The end of the current node is reached: move on to the next node.
            DeInitCurrentTarget();
            for (unsigned int targetId = 0; targetId < eNumTargetLookAhead - 1; ++targetId)
            {
                mPedRainNode[targetId] = mPedRainNode[targetId + 1];
            }
            FindNextValidRAINNode(eNumTargetLookAhead - 2);
            InitCurrentTarget();
            ReCheckCurrentTarget();
        }

        if (mbIsValid || mPedRainNode[0].IsValid())
        {
            mbIsTargetingStart = !mbIsTargetingStart;
            mNavTarget = GetTargetPosition(0, mbIsTargetingStart);
        }
    }
    else
    {
        Start();
        ReCheckCurrentTarget();
        if (mbIsValid || mPedRainNode[0].IsValid())
        {
            mNavTarget = GetTargetPosition(0, mbIsTargetingStart);
        }
    }
}

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8
