// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::geotest: geometry tests of the living world (facing quadrant, barycentric height, path intersection
/// prediction, point in triangles, bounds, cone and line-sphere tests) and their unit tests.
#include "geotests.h"

#include "debug/debugoverlay.h"
#include "physics/collision/customcollision.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"

#include <xboxmath.h>

namespace Sk8 {
namespace geotest {

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;

/**
  \brief Which quadrant around origin testPoint lies in: in front of or behind origin along headingNormal, and left
         or right of it (left is the side of Cross(headingNormal, down)). With an overlay, draws the heading and
         side axes and a sphere in the quadrant found.
  \param origin         The centre of the quadrants.
  \param headingNormal  The forward direction (normalized).
  \param testPoint      The point to classify.
  \param pDebugOverlay  The overlay to draw with, or NULL.
  \return               The quadrant of testPoint.
*/
// 0x82ADFF50
#line 13
eQuadrant ResolveQuadrant(const rw::math::vpu::Vector3 &origin, const rw::math::vpu::Vector3 &headingNormal, const rw::math::vpu::Vector3 &testPoint, Sk8::Debug::DebugOverlay *pDebugOverlay)
{
    eQuadrant quadrant;

    const rw::math::vpu::Vector3 HeadingPlane_Normal = rw::math::vpu::Normalize(rw::math::vpu::Cross(headingNormal, rw::math::vpu::Vector3(0.0f, -1.0f, 0.0f)));

    // Signed distances of testPoint from the planes through origin across the heading and across the side axis.
    const rw::math::vpu::VecFloat sideDistance = rw::math::vpu::Dot(testPoint, HeadingPlane_Normal) - (HeadingPlane_Normal.GetX() * origin.GetX() + HeadingPlane_Normal.GetY() * origin.GetY() + HeadingPlane_Normal.GetZ() * origin.GetZ());
    const rw::math::vpu::VecFloat frontDistance = rw::math::vpu::Dot(testPoint, headingNormal) - (headingNormal.GetX() * origin.GetX() + headingNormal.GetY() * origin.GetY() + headingNormal.GetZ() * origin.GetZ());
    if (frontDistance > 0.0f)
    {
        if (sideDistance > 0.0f)
        {
            quadrant = eQuadrant_FrontLeft;
        }
        else
        {
            quadrant = eQuadrant_FrontRight;
        }
    }
    else
    {
        if (sideDistance > 0.0f)
        {
            quadrant = eQuadrant_RearLeft;
        }
        else
        {
            quadrant = eQuadrant_RearRight;
        }
    }

    if (pDebugOverlay != NULL)
    {
        const rw::math::vpu::Vector3 drawPos = origin + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
        pDebugOverlay->DrawSphere(drawPos, 0.1f, xcore::tRGBA::kBlack, xcore::tRGBA::kBlack, 5);
        pDebugOverlay->DrawLine3D(drawPos - headingNormal * 2.0f, drawPos + headingNormal * 2.0f, 1, xcore::tRGBA::kGreen, 12);
        pDebugOverlay->DrawLine3D(drawPos - HeadingPlane_Normal * 2.0f, drawPos + HeadingPlane_Normal * 2.0f, 1, xcore::tRGBA::kRed, 12);

        // A point in each quadrant, one unit along each axis.
        const rw::math::vpu::Vector3 frontLeft = headingNormal + HeadingPlane_Normal;
        const rw::math::vpu::Vector3 frontRight = headingNormal - HeadingPlane_Normal;
        const rw::math::vpu::Vector3 rearRight = -headingNormal - HeadingPlane_Normal;
        const rw::math::vpu::Vector3 rearLeft = -headingNormal + HeadingPlane_Normal;
        switch (quadrant)
        {
            case eQuadrant_FrontRight:
                pDebugOverlay->DrawSphere(drawPos + frontRight, 0.1f, xcore::tRGBA::kWhite, xcore::tRGBA::kGreen, 12);
                break;

            case eQuadrant_FrontLeft:
                pDebugOverlay->DrawSphere(drawPos + frontLeft, 0.1f, xcore::tRGBA::kWhite, xcore::tRGBA::kRed, 12);
                break;

            case eQuadrant_RearRight:
                pDebugOverlay->DrawSphere(drawPos + rearRight, 0.1f, xcore::tRGBA::kBlue, xcore::tRGBA::kGreen, 12);
                break;

            case eQuadrant_RearLeft:
                pDebugOverlay->DrawSphere(drawPos + rearLeft, 0.1f, xcore::tRGBA::kBlue, xcore::tRGBA::kRed, 12);
                break;
        }
    }

    return quadrant;
}

/**
  \brief The height (y) at _pos's x and z of the plane through the triangle _p0, _p1, _p2.
  \param bValidNum  Set to false when the triangle is vertical (no height defined), else true.
  \param _pos       The point (its y is the height the plane offset is added to).
  \param _p0        Triangle corner 0.
  \param _p1        Triangle corner 1.
  \param _p2        Triangle corner 2.
  \return           The height of the plane at _pos.
*/
// 0x82AE0560
#line 89
rw::math::vpu::VecFloat ComputeBarycentricY(bool &bValidNum, const rw::math::vpu::Vector3 &_pos, const rw::math::vpu::Vector3 &_p0, const rw::math::vpu::Vector3 &_p1, const rw::math::vpu::Vector3 &_p2)
{
    const rw::math::vpu::Vector3 planeCross = rw::math::vpu::Cross(_p2 - _p0, _p1 - _p0);
    const rw::math::vpu::Vector3 planeNormal = Math::NormalizeSafe(planeCross);
    const rw::math::vpu::VecFloat planeDistance = _p0[0] * planeNormal[0] + _p0[1] * planeNormal[1] + _p0[2] * planeNormal[2];
    const rw::math::vpu::Vector3 up(0.0f, 1.0f, 0.0f);
    const rw::math::vpu::VecFloat NormalDot = rw::math::vpu::Dot(up, planeNormal);
    const rw::math::vpu::VecFloat invDenominator = 1.0f / NormalDot;
    bValidNum = NormalDot != 0.0f;
    return (planeDistance - rw::math::vpu::Dot(_pos, planeNormal)) * invDenominator + _pos.GetY();
}

/**
  \brief Predicts where the paths of two entities moving in the XZ plane cross: the lines from each position along
         its velocity (y ignored, both at position1's height) are intersected; the paths intersect when the lines
         pass within lineIntersectTolerance of each other and each entity reaches the crossing within predictTime.
         With an overlay, draws the predicted path ends and lines and the crossing.
  \param results                 The lines, distances and closest points; bPathIntersect is the answer.
  \param position1               Position of entity 1.
  \param velocity1               Velocity of entity 1.
  \param position2               Position of entity 2.
  \param velocity2               Velocity of entity 2.
  \param predictTime             How far ahead to predict.
  \param lineIntersectTolerance  How close the lines must pass.
  \param pDebugOverlay           The overlay to draw with, or NULL.
*/
// 0x82AE0728
#line 215
void PredictIntersectDistance(tIntersectInfo &results, const rw::math::vpu::Vector3 &position1, const rw::math::vpu::Vector3 &velocity1, const rw::math::vpu::Vector3 &position2, const rw::math::vpu::Vector3 &velocity2, const rw::math::vpu::VecFloat &predictTime, const rw::math::vpu::VecFloat &lineIntersectTolerance, Sk8::Debug::DebugOverlay *pDebugOverlay)
{
    results.lineStart1 = position1;
    results.lineStart2 = position2;

    rw::math::vpu::Vector3 direction1 = rw::math::vpu::Normalize(velocity1);
    direction1.SetY(0.0f);
    rw::math::vpu::Vector3 direction2 = rw::math::vpu::Normalize(velocity2);
    direction2.SetY(0.0f);
    results.lineStart2.SetY(results.lineStart1.GetY());

    results.predictTimeDistance1 = predictTime * rw::math::vpu::Magnitude(velocity1);
    results.predictTimeDistance2 = predictTime * rw::math::vpu::Magnitude(velocity2);
    results.lineNormal2 = rw::math::vpu::Normalize(direction2);
    results.lineNormal1 = rw::math::vpu::Normalize(direction1);

    Sk8::Physics::CustomCollision::Line_Line_Test(results.lineStart1, results.lineNormal1, results.lineStart2, results.lineNormal2, results.lineIntersectInfo);
    results.bPathIntersect = false;
    if (results.lineIntersectInfo.info != Sk8::Physics::LineIntersectInfo::eIntersectInfo_Parallel)
    {
        // Closest point 1 is taken along line 2 and closest point 2 along line 1 (shipped).
        results.lineClosestPoint1 = results.lineNormal2 * results.lineIntersectInfo.distance2 + results.lineStart2;
        results.lineClosestPoint2 = results.lineNormal1 * results.lineIntersectInfo.distance1 + results.lineStart1;
        results.lineDistance1 = results.lineIntersectInfo.distance1;
        results.lineDistance2 = results.lineIntersectInfo.distance2;

        if (lineIntersectTolerance > rw::math::vpu::Magnitude(results.lineClosestPoint1 - results.lineClosestPoint2))
        {
            if (pDebugOverlay != NULL)
            {
                pDebugOverlay->DrawSphere(results.lineStart1 + results.lineNormal1 * results.predictTimeDistance1, 0.05f, xcore::tRGBA::kBlack, xcore::tRGBA::kBlack, 10);
                pDebugOverlay->DrawSphere(results.lineStart2 + results.lineNormal2 * results.predictTimeDistance2, 0.05f, xcore::tRGBA::kGray, xcore::tRGBA::kGray, 10);
                pDebugOverlay->DrawLine3D(results.lineStart1 - results.lineNormal1, results.lineNormal1 * results.predictTimeDistance1 + results.lineStart1, 1, xcore::tRGBA::kYellow, 10);
                pDebugOverlay->DrawLine3D(results.lineStart2 - results.lineNormal2, results.lineNormal2 * results.predictTimeDistance2 + results.lineStart2, 1, xcore::tRGBA::kYellow, 10);
            }

            if (results.predictTimeDistance2 > results.lineIntersectInfo.distance2 && results.predictTimeDistance1 > results.lineIntersectInfo.distance1)
            {
#line 264
                if (results.lineIntersectInfo.distance1 > 0.0f && results.lineIntersectInfo.distance2 > 0.0f)
                {
                    if (pDebugOverlay != NULL)
                    {
                        pDebugOverlay->DrawSphere(results.lineClosestPoint2, 0.1f, xcore::tRGBA::kRed, xcore::tRGBA::kOrange, 10);
                    }

                    results.bPathIntersect = true;
                }
            }
            else if (pDebugOverlay != NULL)
            {
                pDebugOverlay->DrawSphere(results.lineClosestPoint2, 0.05f, xcore::tRGBA::kGreen, xcore::tRGBA::kBlue, 10);
            }
        }
    }
}

/**
  \brief For each triangle of PointList (three corners each), whether point lies inside it in the XZ plane (on the
         same side of every edge as the opposite corner).
  \param point         The point to test.
  \param PointList     numTris * 3 triangle corners.
  \param pResultsList  Receives numTris results.
  \param numTris       The number of triangles.
*/
// 0x82AD51C0
#line 289
void PointInTris_XZ(const rw::math::vpu::Vector3 &point, const rw::math::vpu::Vector3 *__restrict PointList, bool *__restrict pResultsList, const unsigned int numTris)
{
    // Only x and z take part: y (and w) are masked to 0.
    rw::math::vpu::detail::VectorIntrinsicUnion maskUnion;
    maskUnion.scalarUInt[0] = 0xFFFFFFFF;
    maskUnion.scalarUInt[1] = 0;
    maskUnion.scalarUInt[2] = 0xFFFFFFFF;
    maskUnion.scalarUInt[3] = 0;
    const rw::math::vpu::Vector4 zero = rw::math::vpu::GetVector4_Zero();
    const rw::math::vpu::Vector4 position(point.GetX().GetFloat(), 0.0f, point.GetZ().GetFloat(), 0.0f);
    for (unsigned int i = 0; i < numTris; ++i)
    {
        const rw::math::vpu::Vector4 p0(__vand(PointList->mV, maskUnion.vector));
        ++PointList;
        const rw::math::vpu::Vector4 p1(__vand(PointList->mV, maskUnion.vector));
        ++PointList;
        const rw::math::vpu::Vector4 p2(__vand(PointList->mV, maskUnion.vector));
        ++PointList;

        const rw::math::vpu::Vector4 edge01 = p1 - p0;
        const rw::math::vpu::Vector4 edge12 = p2 - p1;
        const rw::math::vpu::Vector4 edge20 = p0 - p2;
        const rw::math::vpu::Mask4 side0 = rw::math::vpu::CompGreaterEqual(rw::math::vpu::Vector4(rw::math::vpu::Dot(rw::math::vpu::CrossXYZ(edge01, position - p0), rw::math::vpu::CrossXYZ(edge01, p2 - p0))), zero);
        const rw::math::vpu::Mask4 side1 = rw::math::vpu::CompGreaterEqual(rw::math::vpu::Vector4(rw::math::vpu::Dot(rw::math::vpu::CrossXYZ(edge12, position - p1), rw::math::vpu::CrossXYZ(edge12, p0 - p1))), zero);
        const rw::math::vpu::Mask4 side2 = rw::math::vpu::CompGreaterEqual(rw::math::vpu::Vector4(rw::math::vpu::Dot(rw::math::vpu::CrossXYZ(edge20, position - p2), rw::math::vpu::CrossXYZ(edge20, p1 - p2))), zero);
        const rw::math::vpu::Vector4 inside(rw::math::vpu::And(rw::math::vpu::And(side0, side1), side2).mV);
        pResultsList[i] = inside != zero;
    }
}

/**
  \brief The first triangle of PointList that contains point in the XZ plane.
  \param point      The point to test.
  \param PointList  numTris * 3 triangle corners.
  \param NormalList The triangles' edge normals (not used).
  \param numTris    The number of triangles (at most kMaxTris).
  \return           The index of the first triangle containing point, or kNoTriangle.
*/
// 0x82AD53D8
#line 354
unsigned int FindFirstPointInTris_XZ(const rw::math::vpu::Vector3 &point, const rw::math::vpu::Vector3 *__restrict PointList, const rw::math::vpu::Vector3 *__restrict NormalList, const unsigned int numTris)
{
    enum
    {
        kMaxTris = 256,
        kNoTriangle = 0xFFFFFFFF,
    };

    bool results[kMaxTris];
    PointInTris_XZ(point, PointList, results, numTris);
    for (unsigned int i = 0; i < numTris; ++i)
    {
        if (results[i])
        {
            return i;
        }
    }
    return kNoTriangle;
}

/**
  \brief Unit test of PointInTris_XZ and FindFirstPointInTris_XZ on eight triangles covering a 20 x 20 square
         (two per 10 x 10 cell); also builds the triangles' outward edge normals.
*/
// 0x82AE0EF0
#line 401
void PointInTris_XZ_UnitTest()
{
    const rw::math::vpu::Vector3 pointList[24] =
    {
        rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f), rw::math::vpu::Vector3(10.0f, 0.0f, 0.0f), rw::math::vpu::Vector3(0.0f, 0.0f, 10.0f),
        rw::math::vpu::Vector3(10.0f, 0.0f, 0.0f), rw::math::vpu::Vector3(10.0f, 0.0f, 10.0f), rw::math::vpu::Vector3(0.0f, 0.0f, 10.0f),
        rw::math::vpu::Vector3(0.0f, 0.0f, 10.0f), rw::math::vpu::Vector3(10.0f, 0.0f, 10.0f), rw::math::vpu::Vector3(0.0f, 0.0f, 20.0f),
        rw::math::vpu::Vector3(10.0f, 0.0f, 10.0f), rw::math::vpu::Vector3(10.0f, 0.0f, 20.0f), rw::math::vpu::Vector3(0.0f, 0.0f, 20.0f),
        rw::math::vpu::Vector3(10.0f, 0.0f, 0.0f), rw::math::vpu::Vector3(10.0f, 0.0f, 10.0f), rw::math::vpu::Vector3(20.0f, 0.0f, 0.0f),
        rw::math::vpu::Vector3(20.0f, 0.0f, 0.0f), rw::math::vpu::Vector3(10.0f, 0.0f, 10.0f), rw::math::vpu::Vector3(20.0f, 0.0f, 10.0f),
        rw::math::vpu::Vector3(10.0f, 0.0f, 10.0f), rw::math::vpu::Vector3(20.0f, 0.0f, 10.0f), rw::math::vpu::Vector3(10.0f, 0.0f, 20.0f),
        rw::math::vpu::Vector3(20.0f, 0.0f, 10.0f), rw::math::vpu::Vector3(10.0f, 0.0f, 20.0f), rw::math::vpu::Vector3(20.0f, 0.0f, 20.0f),
    };

    // Outward normals of each triangle's edges in the XZ plane.
    rw::math::vpu::Vector3 normals[24];
    for (int i = 0; i < 24; i += 3)
    {
        const rw::math::vpu::Vector3 centre = (pointList[i] + pointList[i + 1] + pointList[i + 2]) * 0.33333334f;
        for (unsigned int j = 0; j < 3; ++j)
        {
            const rw::math::vpu::Vector3 &corner = pointList[i + j];
            const rw::math::vpu::Vector3 edge = pointList[i + (j + 1) % 3] - corner;
            const rw::math::vpu::Vector3 temp = rw::math::vpu::Normalize(rw::math::vpu::Vector3(edge.GetX().GetFloat(), 0.0f, edge.GetZ().GetFloat()));
            const rw::math::vpu::Vector3 edgeNormal(-temp.GetZ().GetFloat(), 0.0f, temp.GetX().GetFloat());
            normals[i + j] = edgeNormal * Math::Fsel(rw::math::vpu::Dot(corner - centre, edgeNormal).GetFloat(), 1.0f, -1.0f);
        }
    }

    bool bResults0[8];
    bool bResults1[8];
    bool bResults2[8];
    bool bResults3[8];
#line 469
    PointInTris_XZ(rw::math::vpu::Vector3(3.0f, 0.0f, 3.0f), pointList, bResults0, 8);
    PointInTris_XZ(rw::math::vpu::Vector3(9.0f, 0.0f, 9.0f), pointList, bResults1, 8);
    PointInTris_XZ(rw::math::vpu::Vector3(3.0f, 0.0f, 13.0f), pointList, bResults2, 8);
    PointInTris_XZ(rw::math::vpu::Vector3(7.0f, 0.0f, 17.0f), pointList, bResults3, 8);

    XCORE_ASSERT(bResults0[0] && !bResults0[1]);
    XCORE_ASSERT(bResults1[1] && !bResults1[0]);
    XCORE_ASSERT(bResults2[2] && !bResults2[0]);
    XCORE_ASSERT(bResults3[3] && !bResults3[0]);

    const unsigned int r1 = FindFirstPointInTris_XZ(rw::math::vpu::Vector3(3.0f, 0.0f, 3.0f), pointList, normals, 8);
    const unsigned int r2 = FindFirstPointInTris_XZ(rw::math::vpu::Vector3(9.0f, 0.0f, 9.0f), pointList, normals, 8);
    const unsigned int r3 = FindFirstPointInTris_XZ(rw::math::vpu::Vector3(3.0f, 0.0f, 13.0f), pointList, normals, 8);
    const unsigned int r4 = FindFirstPointInTris_XZ(rw::math::vpu::Vector3(7.0f, 0.0f, 17.0f), pointList, normals, 8);

    XCORE_ASSERT(r1 == 0);
    XCORE_ASSERT(r2 == 1);
    XCORE_ASSERT(r3 == 2);
    XCORE_ASSERT(r4 == 3);
}

/**
  \brief InBounds for four boxes at once.
  \param pos             The point to test.
  \param testSubtractor  The four box centres.
  \param halfWidth       The half extents of the boxes.
  \param bResults        Receives the four results.
*/
// 0x82AD5440
#line 490
void InBounds4Way(const rw::math::vpu::Vector2 &pos, rw::math::vpu::Vector2 *testSubtractor, const rw::math::vpu::Vector2 &halfWidth, bool *bResults)
{
    // Each offset is formed twice (once per element read), as the binary does.
#line 508
    const rw::math::vpu::Vector4 offset0((pos - testSubtractor[0]).GetX().GetFloat(), (pos - testSubtractor[0]).GetY().GetFloat(), 0.0f, 0.0f);
    const rw::math::vpu::Vector4 offset1((pos - testSubtractor[1]).GetX().GetFloat(), (pos - testSubtractor[1]).GetY().GetFloat(), 0.0f, 0.0f);
    const rw::math::vpu::Vector4 offset2((pos - testSubtractor[2]).GetX().GetFloat(), (pos - testSubtractor[2]).GetY().GetFloat(), 0.0f, 0.0f);
    const rw::math::vpu::Vector4 offset3((pos - testSubtractor[3]).GetX().GetFloat(), (pos - testSubtractor[3]).GetY().GetFloat(), 0.0f, 0.0f);
#line 513
    const UINT inBounds0 = XMVector4InBoundsR(offset0.mV, halfWidth.mV);
    const UINT inBounds1 = XMVector4InBoundsR(offset1.mV, halfWidth.mV);
    const UINT inBounds2 = XMVector4InBoundsR(offset2.mV, halfWidth.mV);
    const UINT inBounds3 = XMVector4InBoundsR(offset3.mV, halfWidth.mV);

    bResults[0] = XMComparisonAllInBounds(inBounds0);
    bResults[1] = XMComparisonAllInBounds(inBounds1);
    bResults[2] = XMComparisonAllInBounds(inBounds2);
    bResults[3] = XMComparisonAllInBounds(inBounds3);
}

/**
  \brief Whether pos lies in the box of half extents halfWidth around testSubtractor.
  \param pos             The point to test.
  \param testSubtractor  The box centre.
  \param halfWidth       The half extents of the box.
  \return                True when inside (edges included).
*/
// 0x82AD55E0
#line 543
bool InBounds(const rw::math::vpu::Vector2 &pos, const rw::math::vpu::Vector2 &testSubtractor, const rw::math::vpu::Vector2 &halfWidth)
{
    // The offset is formed twice (once per element read), as the binary does.
    return XMVector4InBounds(rw::math::vpu::Vector4((pos - testSubtractor).GetX().GetFloat(), (pos - testSubtractor).GetY().GetFloat(), 0.0f, 0.0f).mV, halfWidth.mV) != 0;
}

/**
  \brief Unit test of InBounds.
*/
// 0x82AD5650
#line 575
void InBounds_UnitTest()
{
    const bool test1 = InBounds(rw::math::vpu::Vector2(6.0f, 6.0f), rw::math::vpu::Vector2(64.0f, 64.0f), rw::math::vpu::Vector2(64.0f, 64.0f));
    const bool test2 = InBounds(rw::math::vpu::Vector2(-6.0f, -6.0f), rw::math::vpu::Vector2(64.0f, 64.0f), rw::math::vpu::Vector2(64.0f, 64.0f));
    const bool test3 = InBounds(rw::math::vpu::Vector2(0.1f, 0.1f), rw::math::vpu::Vector2(64.0f, 64.0f), rw::math::vpu::Vector2(64.0f, 64.0f));

    XCORE_ASSERT(test1);
    XCORE_ASSERT(!test2);
    XCORE_ASSERT(test3);
}

/**
  \brief Whether testPos lies in the cone from origin along Normal, at most coneLength long, whose half angle has
         the cosine |cos(angle)|.
  \param testPos     The point to test.
  \param origin      The cone apex.
  \param Normal      The cone axis (normalized).
  \param angle       The cone half angle (radians).
  \param coneLength  The cone length.
  \return            True when inside.
*/
// 0x82AD5920
#line 592
bool PointInCone(const rw::math::vpu::Vector3 &testPos, const rw::math::vpu::Vector3 &origin, const rw::math::vpu::Vector3 &Normal, const rw::math::vpu::VecFloat &angle, const rw::math::vpu::VecFloat &coneLength)
{
    const rw::math::vpu::Vector3 toPoint = testPos - origin;
    if (rw::math::vpu::Magnitude(toPoint) > coneLength)
    {
        return false;
    }

    if (rw::math::vpu::Dot(rw::math::vpu::Normalize(testPos - origin), Normal) > rw::math::vpu::Abs(rw::math::vpu::Cos(angle)))
    {
        return true;
    }
    return false;
}

/**
  \brief Unit test of PointInCone.
*/
// 0x82AD5AA8
#line 616
void PointInCone_UnitTest()
{
    bool test[1];
    test[0] = PointInCone(rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f), rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), rw::math::vpu::VecFloat(12.0f), rw::math::vpu::VecFloat(100.0f));
#line 622
    XCORE_ASSERT(test[0]);
}

/**
  \brief Debug: draws the cone of PointInCone (its rim as twelve segments and the spokes from the apex) and, at
         testPos, a sphere (green when inside) with the cone's cosine and testPos's cosine to the axis.
  \param testPos            The point tested.
  \param origin             The cone apex.
  \param Normal             The cone axis (normalized).
  \param angle              The cone half angle (radians).
  \param outsideConeLength  The cone length.
*/
// 0x82AE1A38
#line 626
void DebugDraw_PointInCone(const rw::math::vpu::Vector3 &testPos, const rw::math::vpu::Vector3 &origin, const rw::math::vpu::Vector3 &Normal, const rw::math::vpu::VecFloat &angle, const rw::math::vpu::VecFloat &outsideConeLength)
{
    Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
    xcore::tRGBA colour = xcore::tRGBA::kWhite;

    // An axis across the cone to open it by angle (the Z axis when the cone points along X).
    rw::math::vpu::Vector3 CrossWithUp = rw::math::vpu::Cross(rw::math::vpu::Vector3(1.0f, 0.0f, 0.0f), Normal);
    if (rw::math::vpu::IsZero(CrossWithUp))
    {
        CrossWithUp = rw::math::vpu::Vector3(0.0f, 0.0f, 1.0f);
    }

    const rw::math::vpu::VecFloat numSegments(12.0f);
    const rw::math::vpu::VecFloat stepAngle = 360.0f / numSegments;
    const rw::math::vpu::Matrix44Affine rotMat = rw::math::vpu::Matrix44AffineFromAxisRotationAngle(CrossWithUp, angle * rw::math::fpu::DEGREES_TO_RADIANS);
    const rw::math::vpu::Matrix44Affine outerRotMat = rw::math::vpu::Matrix44AffineFromAxisRotationAngle(Normal, stepAngle * rw::math::fpu::DEGREES_TO_RADIANS);

    const rw::math::vpu::VecFloat targetDotProd = rw::math::vpu::Dot(rw::math::vpu::Normalize(testPos - origin), Normal);
    const rw::math::vpu::VecFloat cosAngle = rw::math::vpu::Cos(angle);
    const rw::math::vpu::Vector3 axis = Normal * outsideConeLength;
    if (PointInCone(testPos, origin, Normal, angle, outsideConeLength))
    {
        colour = xcore::tRGBA::kGreen;
    }

    debugOverlay.DrawText3D(testPos, 25.0f, colour, "cosAngle: %f", cosAngle.GetFloat());
    debugOverlay.DrawText3D(testPos + rw::math::vpu::Vector3(0.0f, 0.1f, 0.0f), 25.0f, colour, "targetDotProd: %f", targetDotProd.GetFloat());
    debugOverlay.DrawSphere(testPos, 0.01f, xcore::tRGBA::kWhite, colour, 12);

    // The rim: the opened axis turned round the cone axis in steps.
    rw::math::vpu::Vector3 rimOffset = rw::math::vpu::TransformVector(axis, rotMat);
    for (rw::math::vpu::VecFloat turn(0.0f); turn < 360.0f; turn += stepAngle)
    {
        const rw::math::vpu::Vector3 previousRimPoint = origin + rimOffset;
        rimOffset = rw::math::vpu::TransformVector(rimOffset, outerRotMat);
        debugOverlay.DrawLine3D(previousRimPoint, origin + rimOffset, 1, xcore::tRGBA::kWhite, 12);
        debugOverlay.DrawLine3D(origin, origin + rimOffset, 1, xcore::tRGBA::kWhite, 12);
    }
}

/**
  \brief Intersects the line from lineStart along lineNormal with the sphere at CirclePos.
  \param lineStart                 The line start.
  \param lineNormal                The line direction (normalized).
  \param CirclePos                 The sphere centre.
  \param CircleRadius              The sphere radius.
  \param output_intersectDistance  Receives the distance along the line to the first intersection.
  \return                          True when the line meets the sphere.
*/
// 0x82AD5C20
#line 681
bool LineSphereIntersection(const rw::math::vpu::Vector3 &lineStart, const rw::math::vpu::Vector3 &lineNormal, rw::math::vpu::Vector3 CirclePos, const rw::math::vpu::VecFloat &CircleRadius, rw::math::vpu::VecFloat &output_intersectDistance)
{
    const rw::math::vpu::Vector3 toCentre = CirclePos - lineStart;
    const rw::math::vpu::VecFloat alongLine = rw::math::vpu::Dot(toCentre, lineNormal);
    const rw::math::vpu::VecFloat discriminant = alongLine * alongLine + (CircleRadius * CircleRadius - rw::math::vpu::Dot(toCentre, toCentre));
    output_intersectDistance = alongLine - rw::math::vpu::Sqrt(discriminant);
    return discriminant >= 0.0f;
}

} // namespace geotest
} // namespace Sk8
