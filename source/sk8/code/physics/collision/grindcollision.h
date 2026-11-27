// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GrindCollision: grind primitive queries and collision tests of the skater's board.

#ifndef PHYSICS_COLLISION_GRINDCOLLISION_H
#define PHYSICS_COLLISION_GRINDCOLLISION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/collision/grinddata.h"
#include "interfaces/irenderobject.h"
#include "physics/physdata.h"
#include "scaffold/core/math/angle.h"
#include "physics/privatephysdata.h"   // GrindCollTestResult, GrindCollTestResultPair
#include "physics/grindutils.h"
#include "singletons/theglobalattributecollection.h"
#include "physics/systems/grindmanager.h"

namespace Sk8 {
namespace Physics {

/// The result of one grind collision test (48 bytes): whether it hit, the collision point and the index
/// of the nearby primitive it tested.
struct GrindCollTestResult : public GrindCollTestResultParent
{
    CustomCollisionInfo mCustomCollInfo;
    int mNearbyPrimitivesIndex;
    bool mHit;
};

/// The grind collision test results of the front and the rear (112 bytes), as
/// GrindCollision::CalcTruckCollisions and CalcTipCollisions return them for the GrindInvestigator.
struct GrindCollTestResultPair : public GrindCollTestResultParent
{
    GrindCollTestResult mFront;
    GrindCollTestResult mRear;
};

} // namespace Physics
} // namespace Sk8
namespace Sk8 {
namespace Physics {

struct ProcessedPhysIn;

/// The grind collision queries of the skater: the grind primitives near the board (one query per frame) and the
/// boardslide, truck and tip collision tests against them.
class GrindCollision
{
    ProcessedPhysIn *mProcessedPhysIn;
    GrindDataQueryResult mGrindDataQueryResult;

public:
    GrindCollision(ProcessedPhysIn *processedPhysIn);

    void FindNearbyPrimitives();

    // 0x82D498F0
    const GrindDataQueryResult &GetNearbyPrimitives() const
    {
        return mGrindDataQueryResult;
    }

    // 0x82D49900
    GrindDataQueryResult &GetNearbyPrimitives()
    {
        return mGrindDataQueryResult;
    }

    GrindCollTestResult CalcBoardslideCollision() const;

    GrindCollTestResultPair CalcTruckCollisions() const;

    GrindCollTestResultPair CalcTipCollisions() const;
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_COLLISION_GRINDCOLLISION_H
