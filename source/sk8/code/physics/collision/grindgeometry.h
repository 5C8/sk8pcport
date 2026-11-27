// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindGeometryAnalyzer: classifies the geometry around a grind primitive (rail, ledge, curb, stair).

#ifndef PHYSICS_COLLISION_GRINDGEOMETRY_H
#define PHYSICS_COLLISION_GRINDGEOMETRY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"
#include "physics/physicsutility.h"

namespace Sk8 {
namespace Physics {

class Island;

/// Works out the geometry around a grind primitive. CalcGrindGeometry probes the surroundings of the grind position
/// with line collision tests (DoGeometryTest: two close, two far and one centre result) and classifies the grind as
/// a thin rail, fat rail or ledge, and as curb or stair, returning a GrindGeometry with the surface info. Static
/// functions only.
class GrindGeometryAnalyzer
{
public:
    /// Index of a collision test result in CollResultsArray: the close, far and centre test lines.
    enum eGrindGeometryTestID
    {
        CLOSE_RESULT_1 = 0,
        CLOSE_RESULT_2 = 1,
        FAR_RESULT_1 = 2,
        FAR_RESULT_2 = 3,
        CENTRE_RESULT = 4,
        NUM_GRIND_GEOMETRY_TEST_IDS = 5,
    };

    /// The five collision test results of one geometry test (320 bytes), indexed by eGrindGeometryTestID.
    struct CollResultsArray
    {
        PhysicsUtility::CollTestResult mResults[5];
    };

    static GrindGeometry CalcGrindGeometry(const GrindPrimitive &primitive, const rw::math::vpu::Vector3 &grindPosition, Island &physicsIsland);

    static float GetGeometryCollisionOffset();

private:
    static void DoGeometryTest(float closeDistFromPrimitive, float closeLength, float farDistFromPrimitive, float farLength, const rw::math::vpu::Vector3 &position, const rw::math::vpu::Vector3 &normal, const rw::math::vpu::Vector3 &grindDir, Island &island, GrindGeometryAnalyzer::CollResultsArray &collResults, rw::math::vpu::Vector3 *farLine1LowPoint_outArg, rw::math::vpu::Vector3 *farLine2LowPoint_outArg);

    static bool IsCurb(const GrindGeometryAnalyzer::CollResultsArray &collResults, const rw::math::vpu::Vector3 &upmostNormal, const rw::math::vpu::Vector3 &grindPos, const eGrindGeometryType geometryType);

    static bool IsStair(const GrindGeometryAnalyzer::CollResultsArray &collResults);

    static bool IsTestAStair(const PhysicsUtility::CollTestResult &collResult);

    static GrindSurfaceInfo GetSurfaceInfo(const GrindGeometryAnalyzer::CollResultsArray &collResults, GrindGeometryAnalyzer::eGrindGeometryTestID testID);

    static GrindSurfaceInfo ResolveSurfaceInfo(const GrindGeometryAnalyzer::CollResultsArray &collResults, eGrindGeometryType grindGeometryType, bool isCurb);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_COLLISION_GRINDGEOMETRY_H
