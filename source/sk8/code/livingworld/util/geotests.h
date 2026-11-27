// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::geotest: geometry tests of the living world: facing quadrant, barycentric height, intersection
/// prediction of two moving lines, point in triangles, bounds, cone and line-sphere tests.

#ifndef LIVINGWORLD_UTIL_GEOTESTS_H
#define LIVINGWORLD_UTIL_GEOTESTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld/datatypes.h"
#include "livingworld_ai/pathogen/navrigvalidator.h"
#include "physics/collision/customcollision.h"
#include "state/StateCommon.h"
#include "state/statecomparisoncondition.h"
#include "state/statecondition.h"
#include "state/statetransitionhook.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "livingworld/rain/iroadterminator.h"

namespace Sk8 {
namespace geotest {

/// Quadrant of a point relative to an origin and heading (geotest::ResolveQuadrant).
enum eQuadrant
{
    eQuadrant_FrontLeft = 0,
    eQuadrant_FrontRight = 1,
    eQuadrant_RearLeft = 2,
    eQuadrant_RearRight = 3,
};

/// Result of geotest::PredictIntersectDistance: where and when the paths of two moving
/// entities cross.
struct tIntersectInfo
{
    Sk8::Physics::LineIntersectInfo lineIntersectInfo;
    rw::math::vpu::VecFloat predictTimeDistance1;
    rw::math::vpu::VecFloat predictTimeDistance2;
    rw::math::vpu::Vector3 lineNormal1;
    rw::math::vpu::Vector3 lineNormal2;
    rw::math::vpu::Vector3 lineStart1;
    rw::math::vpu::Vector3 lineStart2;
    rw::math::vpu::Vector3 lineClosestPoint1;
    rw::math::vpu::Vector3 lineClosestPoint2;
    rw::math::vpu::VecFloat lineDistance1;
    rw::math::vpu::VecFloat lineDistance2;
    bool bPathIntersect;
};

} // namespace geotest
} // namespace Sk8

namespace Sk8 {
namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace geotest {

eQuadrant ResolveQuadrant(const rw::math::vpu::Vector3 &origin, const rw::math::vpu::Vector3 &headingNormal, const rw::math::vpu::Vector3 &testPoint, Sk8::Debug::DebugOverlay *pDebugOverlay);

rw::math::vpu::VecFloat ComputeBarycentricY(bool &bValidNum, const rw::math::vpu::Vector3 &_pos, const rw::math::vpu::Vector3 &_p0, const rw::math::vpu::Vector3 &_p1, const rw::math::vpu::Vector3 &_p2);

void PredictIntersectDistance(tIntersectInfo &results, const rw::math::vpu::Vector3 &position1, const rw::math::vpu::Vector3 &velocity1, const rw::math::vpu::Vector3 &position2, const rw::math::vpu::Vector3 &velocity2, const rw::math::vpu::VecFloat &predictTime, const rw::math::vpu::VecFloat &lineIntersectTolerance, Sk8::Debug::DebugOverlay *pDebugOverlay);

void PointInTris_XZ(const rw::math::vpu::Vector3 &point, const rw::math::vpu::Vector3 *__restrict PointList, bool *__restrict pResultsList, const unsigned int numTris);

unsigned int FindFirstPointInTris_XZ(const rw::math::vpu::Vector3 &point, const rw::math::vpu::Vector3 *__restrict PointList, const rw::math::vpu::Vector3 *__restrict NormalList, const unsigned int numTris);

void PointInTris_XZ_UnitTest();

void InBounds4Way(const rw::math::vpu::Vector2 &pos, rw::math::vpu::Vector2 *testSubtractor, const rw::math::vpu::Vector2 &halfWidth, bool *bResults);

bool InBounds(const rw::math::vpu::Vector2 &pos, const rw::math::vpu::Vector2 &testSubtractor, const rw::math::vpu::Vector2 &halfWidth);

void InBounds_UnitTest();

bool PointInCone(const rw::math::vpu::Vector3 &testPos, const rw::math::vpu::Vector3 &origin, const rw::math::vpu::Vector3 &Normal, const rw::math::vpu::VecFloat &angle, const rw::math::vpu::VecFloat &coneLength);

void PointInCone_UnitTest();

void DebugDraw_PointInCone(const rw::math::vpu::Vector3 &testPos, const rw::math::vpu::Vector3 &origin, const rw::math::vpu::Vector3 &Normal, const rw::math::vpu::VecFloat &angle, const rw::math::vpu::VecFloat &outsideConeLength);

bool LineSphereIntersection(const rw::math::vpu::Vector3 &lineStart, const rw::math::vpu::Vector3 &lineNormal, rw::math::vpu::Vector3 CirclePos, const rw::math::vpu::VecFloat &CircleRadius, rw::math::vpu::VecFloat &output_intersectDistance);

} // namespace geotest
} // namespace Sk8

#endif // LIVINGWORLD_UTIL_GEOTESTS_H
