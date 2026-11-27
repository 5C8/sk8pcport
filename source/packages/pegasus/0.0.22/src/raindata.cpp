// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus RAIN road network data (tRAINData and its roads, intersections, pins, passages, road segments,
/// curves and super roads): arena type registration and the pointer unfixup (Unfix) and fixup (Fixup, Refix).

#include "pegasus/raindata.h"

#include "rw/core/arena/typereg.h"

namespace pegasus {

/// Each intersection has four incoming and four outgoing road pins.
enum
{
    kNumIntersectionPins = 4
};

/**
  \brief Registers the callbacks that unfix and refix tRAINData objects when an arena is written.
*/
// 0x8376E5D0
#line 8
void tRAINData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *pTypeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    pTypeReg->refixCB = Refix;
    pTypeReg->unfixCB = Unfix;
}

/**
  \brief Registers the callback that fixes up tRAINData objects when an arena is read (no destructor).
*/
// 0x8376D360
#line 18
void tRAINData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *pTypeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    pTypeReg->fixupCB = Fixup;
    pTypeReg->destructCB = NULL;
}

/**
  \brief Returns the arena object type of tRAINData.
*/
// 0x8375EA70
#line 30
RwObjectType tRAINData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_RAINDATA);
}

/**
  \brief Prepares the road network for saving: unfixes each road and intersection, then turns the road,
         intersection and super road array pointers into offsets from the tRAINData.
  \param pV       The tRAINData.
  \param pOffset  Passed through.
  \return         pOffset.
*/
// 0x8376BE08
#line 37
rw::core::arena::SizeAndAlignment *tRAINData::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    tRAINData *pRAINData = static_cast<tRAINData *>(pV);

    for (unsigned int roadIndex = 0; roadIndex < pRAINData->m_iNumRoads; ++roadIndex)
    {
        tRAINRoad::Unfix(&pRAINData->m_pRoads[roadIndex], pOffset);
    }
    UnfixAddress(pRAINData->m_pRoads, pV);

    for (unsigned int intersectionIndex = 0; intersectionIndex < pRAINData->m_iNumIntersections; ++intersectionIndex)
    {
        tRAINIntersection::Unfix(&pRAINData->m_pIntersections[intersectionIndex], pOffset);
    }
    UnfixAddress(pRAINData->m_pIntersections, pV);

    // The super roads hold no pointers.
    UnfixAddress(pRAINData->m_pSuperRoads, pV);

    return pOffset;
}

/**
  \brief Turns the offsets of an unfixed road network back into pointers (as Fixup).
*/
// 0x8376D3A0
#line 77
void tRAINData::Refix(void *pV, void *pOffset, rw::core::arena::ArenaIterator *pIterator)
{
    Fixup(pV, pIterator);
}

/**
  \brief Fixes up a loaded road network: the super road, intersection and road array offsets become pointers,
         and each intersection and road is fixed up.
  \param pV         The tRAINData.
  \param pIterator  Arena iterator, passed through.
  \return           1 (success).
*/
// 0x8376BEC8
#line 84
unsigned int tRAINData::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    tRAINData *pRAINData = static_cast<tRAINData *>(pV);

    FixupAddress(pRAINData->m_pSuperRoads, pV);

    FixupAddress(pRAINData->m_pIntersections, pV);
    for (unsigned int intersectionIndex = 0; intersectionIndex < pRAINData->m_iNumIntersections; ++intersectionIndex)
    {
        tRAINIntersection::Fixup(&pRAINData->m_pIntersections[intersectionIndex], pIterator);
    }

    FixupAddress(pRAINData->m_pRoads, pV);
    for (unsigned int roadIndex = 0; roadIndex < pRAINData->m_iNumRoads; ++roadIndex)
    {
        tRAINRoad::Fixup(&pRAINData->m_pRoads[roadIndex], pIterator);
    }

    return 1;
}

/**
  \brief Prepares a road for saving: unfixes its two pins and its segments, then turns the segment array pointer
         into an offset from the road.
  \param pV       The tRAINRoad.
  \param pOffset  Passed through.
  \return         pOffset.
*/
// 0x8376B050
#line 124
rw::core::arena::SizeAndAlignment *tRAINRoad::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    tRAINRoad *pRoad = static_cast<tRAINRoad *>(pV);

    tRAINPin::Unfix(&pRoad->m_OriginPin, pOffset);
    tRAINPin::Unfix(&pRoad->m_DestinationPin, pOffset);

    for (unsigned int i = 0; i < pRoad->m_iNumSegments; ++i)
    {
        tRAINRoadSegment::Unfix(&pRoad->m_pSegments[i], pOffset);
    }
    UnfixAddress(pRoad->m_pSegments, pV);

    return pOffset;
}

/**
  \brief Fixes up a loaded road: the segment array offset becomes a pointer, and each segment and both pins are
         fixed up.
  \param pV         The tRAINRoad.
  \param pIterator  Arena iterator, passed through.
  \return           1 (success).
*/
// 0x8376B138
#line 162
unsigned int tRAINRoad::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    tRAINRoad *pRoad = static_cast<tRAINRoad *>(pV);

    FixupAddress(pRoad->m_pSegments, pV);
    for (unsigned int i = 0; i < pRoad->m_iNumSegments; ++i)
    {
        tRAINRoadSegment::Fixup(&pRoad->m_pSegments[i], pIterator);
    }

    tRAINPin::Fixup(&pRoad->m_OriginPin, pIterator);
    tRAINPin::Fixup(&pRoad->m_DestinationPin, pIterator);

    return 1;
}

/**
  \brief Prepares an intersection for saving: unfixes its incoming and outgoing pins and its passages, then
         turns the passage array pointer into an offset from the intersection.
  \param pV       The tRAINIntersection.
  \param pOffset  Passed through.
  \return         pOffset.
*/
// 0x8376B230
#line 198
rw::core::arena::SizeAndAlignment *tRAINIntersection::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    tRAINIntersection *pIntersection = static_cast<tRAINIntersection *>(pV);

    for (int i = 0; i < kNumIntersectionPins; ++i)
    {
        tRAINPin::Unfix(&pIntersection->m_IncomingRoads[i], pOffset);
        tRAINPin::Unfix(&pIntersection->m_OutgoingRoads[i], pOffset);
    }

    for (unsigned int iPassage = 0; iPassage < pIntersection->m_iNumPassages; ++iPassage)
    {
        tRAINPassage::Unfix(&pIntersection->m_pPassages[iPassage], pOffset);
    }
    UnfixAddress(pIntersection->m_pPassages, pV);

    return pOffset;
}

/**
  \brief Fixes up a loaded intersection: the passage array offset becomes a pointer, and each passage and the
         incoming and outgoing pins are fixed up.
  \param pV         The tRAINIntersection.
  \param pIterator  Arena iterator, passed through.
  \return           1 (success).
*/
// 0x8376B330
#line 233
unsigned int tRAINIntersection::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    tRAINIntersection *pIntersection = static_cast<tRAINIntersection *>(pV);

    FixupAddress(pIntersection->m_pPassages, pV);
    for (unsigned int iPassage = 0; iPassage < pIntersection->m_iNumPassages; ++iPassage)
    {
        tRAINPassage::Fixup(&pIntersection->m_pPassages[iPassage], pIterator);
    }

    for (int i = 0; i < kNumIntersectionPins; ++i)
    {
        tRAINPin::Fixup(&pIntersection->m_IncomingRoads[i], pIterator);
        tRAINPin::Fixup(&pIntersection->m_OutgoingRoads[i], pIterator);
    }

    return 1;
}

/**
  \brief Prepares a pin for saving: the available passage list of each lane becomes an offset from the pin.
  \param pV       The tRAINPin.
  \param pOffset  Passed through.
  \return         pOffset.
*/
// 0x837679A8
#line 268
rw::core::arena::SizeAndAlignment *tRAINPin::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    tRAINPin *pPin = static_cast<tRAINPin *>(pV);

    for (unsigned int iLane = 0; iLane < pPin->m_uiNumLanes; ++iLane)
    {
        UnfixAddress(pPin->m_AvailablePassages[iLane], pV);
    }

    return pOffset;
}

/**
  \brief Fixes up a loaded pin: the available passage list offset of each lane becomes a pointer.
  \param pV         The tRAINPin.
  \param pIterator  Arena iterator (not used).
  \return           1 (success).
*/
// 0x837679F0
#line 304
unsigned int tRAINPin::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    tRAINPin *pPin = static_cast<tRAINPin *>(pV);

    for (unsigned int iLane = 0; iLane < pPin->m_uiNumLanes; ++iLane)
    {
        FixupAddress(pPin->m_AvailablePassages[iLane], pV);
    }

    return 1;
}

/**
  \brief Prepares a passage for saving: the arc length table of its curve becomes an offset from the passage.
  \param pV       The tRAINPassage.
  \param pOffset  Passed through.
  \return         pOffset.
*/
// 0x8376A1A0
#line 340
rw::core::arena::SizeAndAlignment *tRAINPassage::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    tRAINPassage *pPassage = static_cast<tRAINPassage *>(pV);

    UnfixAddress(pPassage->m_Curve.m_pParameterArcLengths, pV);

    return pOffset;
}

/**
  \brief Fixes up a loaded passage: the arc length table offset of its curve becomes a pointer.
  \return 1 (success).
*/
// 0x8376A1C0
#line 357
unsigned int tRAINPassage::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    tRAINPassage *pPassage = static_cast<tRAINPassage *>(pV);

    FixupAddress(pPassage->m_Curve.m_pParameterArcLengths, pV);

    return 1;
}

/**
  \brief Prepares a road segment for saving: the arc length table of its curve becomes an offset from the
         segment.
  \return pOffset.
*/
// 0x8376A1F8
#line 374
rw::core::arena::SizeAndAlignment *tRAINRoadSegment::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    tRAINRoadSegment *pSegment = static_cast<tRAINRoadSegment *>(pV);

    UnfixAddress(pSegment->m_Curve.m_pParameterArcLengths, pV);

    return pOffset;
}

/**
  \brief Fixes up a loaded road segment: the arc length table offset of its curve becomes a pointer.
  \return 1 (success).
*/
// 0x8376A218
#line 393
unsigned int tRAINRoadSegment::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    tRAINRoadSegment *pSegment = static_cast<tRAINRoadSegment *>(pV);

    FixupAddress(pSegment->m_Curve.m_pParameterArcLengths, pV);

    return 1;
}

/**
  \brief Fixes up a loaded curve: the arc length table offset becomes a pointer.
  \return 1 (success).
*/
// 0x83767A50
#line 412
unsigned int tRAINCurve::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    tRAINCurve *pCurve = static_cast<tRAINCurve *>(pV);

    FixupAddress(pCurve->m_pParameterArcLengths, pV);

    return 1;
}

/**
  \brief Prepares a curve for saving: the arc length table becomes an offset from the curve.
  \return pOffset.
*/
// 0x83767A88
#line 432
rw::core::arena::SizeAndAlignment *tRAINCurve::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    tRAINCurve *pCurve = static_cast<tRAINCurve *>(pV);

    UnfixAddress(pCurve->m_pParameterArcLengths, pV);

    return pOffset;
}

/**
  \brief Nothing to fix up: a super road holds no pointers.
  \return 1 (success).
*/
// 0x8375EA80
#line 471
unsigned int tRAINSuperRoad::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    return 1;
}

/**
  \brief Nothing to unfix: a super road holds no pointers.
  \return pOffset.
*/
// 0x8375EA88
#line 477
rw::core::arena::SizeAndAlignment *tRAINSuperRoad::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    return pOffset;
}

} // namespace pegasus
