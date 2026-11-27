// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PathPreProcessor: bounding volumes of the AI paths and the branches added where two paths cross.

#include "aipathpreprocessor.h"

#include "aipath.h"
#include "aipathnode.h"
#include "scaffold/core/math/hermite.h"
#include "scaffold/core/math/math.h"
#include "scaffold/core/math/mathstd.h" // Math::PI (the asserts spell it so)





namespace Sk8 {
namespace AIPath {

// Two crossing segments only get a branch when their directions differ by less than this (30 degrees).
#define AIPATH_MAX_BRANCH_ANGLE 0.5235988f

// 0x827F5EA8
#line 19
PathPreProcessor::PathPreProcessor()
{
}

// 0x827F5EB0
#line 24
PathPreProcessor::~PathPreProcessor()
{
}

/**
    \brief Sets the bounding box of a path: the box around all its node positions, grown by 0.2 on every side.
    \param path  The path (at least two nodes).
*/
// 0x82812B70
#line 29
void PathPreProcessor::ComputeBoundingVolume(Path *path)
{
    const int nodeCount = path->GetNodeCount();

    XCORE_ASSERT(nodeCount > 1);

    rw::math::vpu::Vector3 minVect = path->GetNode(0)->GetPos();
    rw::math::vpu::Vector3 maxVect = path->GetNode(0)->GetPos();
    for (int nodeIndex = 1; nodeIndex < nodeCount; ++nodeIndex)
    {
        const rw::math::vpu::Vector3 nodePos = path->GetNode(nodeIndex)->GetPos();
        minVect.X() = rw::math::vpu::Min(nodePos.X(), minVect.X());
        minVect.Y() = rw::math::vpu::Min(nodePos.Y(), minVect.Y());
        minVect.Z() = rw::math::vpu::Min(nodePos.Z(), minVect.Z());
        maxVect.X() = rw::math::vpu::Max(nodePos.X(), maxVect.X());
        maxVect.Y() = rw::math::vpu::Max(nodePos.Y(), maxVect.Y());
        maxVect.Z() = rw::math::vpu::Max(nodePos.Z(), maxVect.Z());
    }

    const rw::math::vpu::Vector3 growVector(0.2f, 0.2f, 0.2f);
    path->SetBoundingBox(minVect - growVector, maxVect + growVector);
}

/**
    \brief The bounding box of two points, grown by growSize on every side.
    \param pointA    The first point.
    \param pointB    The second point.
    \param growSize  How far the box reaches past the points on each axis.
    \return          The box.
*/
// 0x82812FB8
#line 64
AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> CalculateBoundingBox(const rw::math::vpu::Vector3 &pointA, const rw::math::vpu::Vector3 &pointB, float growSize)
{
    const rw::math::vpu::Vector3 growVector(growSize, growSize, growSize);
    rw::math::vpu::Vector3 minimum;
    minimum.SetZero();
    minimum.X() = rw::math::vpu::Min(pointA.X(), pointB.X());
    minimum.Y() = rw::math::vpu::Min(pointA.Y(), pointB.Y());
    minimum.Z() = rw::math::vpu::Min(pointA.Z(), pointB.Z());
    rw::math::vpu::Vector3 maximum;
    maximum.SetZero();
    maximum.X() = rw::math::vpu::Max(pointA.X(), pointB.X());
    maximum.Y() = rw::math::vpu::Max(pointA.Y(), pointB.Y());
    maximum.Z() = rw::math::vpu::Max(pointA.Z(), pointB.Z());
    return AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy>(minimum - growVector, maximum + growVector);
}

/**
    \brief Twice the signed area of the triangle a, b, c projected on the XZ plane.
    \return  Positive or negative by the winding of the triangle, 0 when the points are collinear.
*/
// 0x828039E8
#line 90
float Signed2DTriAreaXZ(const rw::math::vpu::Vector3 &a, const rw::math::vpu::Vector3 &b, const rw::math::vpu::Vector3 &c)
{
    return (a.GetX() - c.GetX()) * (b.GetZ() - c.GetZ()) - (a.GetZ() - c.GetZ()) * (b.GetX() - c.GetX());
}

/**
    \brief Tests whether the segments ab and cd cross in the XZ plane (the 2D segment test of Real-Time
           Collision Detection, on signed triangle areas).
    \param outIntersectionRatioAB  Set to where the crossing lies along ab (0 at a, 1 at b).
    \param outIntersectionRatioCD  Set to where the crossing lies along cd (0 at c, 1 at d).
    \return                        Whether the segments cross; the ratios are only set when they do.
*/
// 0x82803A50
#line 103
bool IntersectLinesXZ(const rw::math::vpu::Vector3 &a, const rw::math::vpu::Vector3 &b, const rw::math::vpu::Vector3 &c, const rw::math::vpu::Vector3 &d, float &outIntersectionRatioAB, float &outIntersectionRatioCD)
{
    // c and d on opposite sides of ab.
    const float areaABD = Signed2DTriAreaXZ(a, b, d);
    const float areaABC = Signed2DTriAreaXZ(a, b, c);
    if (areaABC * areaABD < 0.0f)
    {
        // a and b on opposite sides of cd (the fourth area follows from the other three).
        const float areaCDA = Signed2DTriAreaXZ(c, d, a);
        const float areaCDB = areaCDA + areaABC - areaABD;
        if (areaCDA * areaCDB < 0.0f)
        {
            outIntersectionRatioAB = areaCDA / (areaCDA - areaCDB);
#line 132
            XCORE_ASSERT((outIntersectionRatioAB>=0.0f) && (outIntersectionRatioAB<=1.0f));
#line 136
            outIntersectionRatioCD = areaABC / (areaABC - areaABD);
            XCORE_ASSERT((outIntersectionRatioCD>=0.0f) && (outIntersectionRatioCD<=1.0f));
            return true;
        }
    }

    return false;
}

/**
    \brief Finds where the curves of two path segments cross and adds a branch to each path at every crossing
           whose directions differ by less than 30 degrees. Each curve is sampled as 4 straight pieces.
    \param pathA           The first path.
    \param pathANodeIndex  The node starting the segment of pathA (its curve runs to the next node).
    \param pathB           The second path.
    \param pathBNodeIndex  The node starting the segment of pathB.
*/
// 0x82831C08
#line 147
void PathPreProcessor::FindSegmentIntersections(Path *pathA, int pathANodeIndex, Path *pathB, int pathBNodeIndex)
{
    enum { kNumCurveSamples = 4 };
    const float kSampleStep = 1.0f / kNumCurveSamples;

    const Node *startNodeA = pathA->GetNode(pathANodeIndex);
    const Node *endNodeA = pathA->GetNode(pathANodeIndex + 1);
    const Node *startNodeB = pathB->GetNode(pathBNodeIndex);
    const Node *endNodeB = pathB->GetNode(pathBNodeIndex + 1);

    rw::math::vpu::Vector3 subSegmentAStart = startNodeA->GetPos();
    float ratioA = 0.0f;
    for (int sampleA = 0; sampleA < kNumCurveSamples; ++sampleA)
    {
        const rw::math::vpu::Vector3 subSegmentAEnd = Math::Hermite::Evaluate(Node::GetCurveMatrix(startNodeA, endNodeA), rw::math::vpu::VecFloat(ratioA + kSampleStep));

        rw::math::vpu::Vector3 subSegmentBStart = startNodeB->GetPos();
        float ratioB = 0.0f;
        for (int sampleB = 0; sampleB < kNumCurveSamples; ++sampleB)
        {
            const rw::math::vpu::Vector3 subSegmentBEnd = Math::Hermite::Evaluate(Node::GetCurveMatrix(startNodeB, endNodeB), rw::math::vpu::VecFloat(ratioB + kSampleStep));

            float subSegmentARatio;
            float subSegmentBRatio;
            if (IntersectLinesXZ(subSegmentAStart, subSegmentAEnd, subSegmentBStart, subSegmentBEnd, subSegmentARatio, subSegmentBRatio))
            {
                const float angle = Math::AngleBetweenVectors(subSegmentAEnd - subSegmentAStart, subSegmentBEnd - subSegmentBStart);
#line 191
                XCORE_ASSERT((angle >= 0.0f) && (angle <= Math::PI));

                if (angle < AIPATH_MAX_BRANCH_ANGLE)
                {
                    // The ratios along the sampled pieces become ratios along the whole segments.
                    const float branchRatioA = subSegmentARatio * kSampleStep + ratioA;
                    const float branchRatioB = subSegmentBRatio * kSampleStep + ratioB;
                    pathA->AddBranch(pathANodeIndex, pathB, pathBNodeIndex, branchRatioA);
                    pathB->AddBranch(pathBNodeIndex, pathA, pathANodeIndex, branchRatioB);
                }
            }

            ratioB += kSampleStep;
            subSegmentBStart = subSegmentBEnd;
        }

        ratioA += kSampleStep;
        subSegmentAStart = subSegmentAEnd;
    }
}

/**
    \brief Finds where two paths cross and adds branches between them there (FindSegmentIntersections on
           every pair of segments whose grown bounding boxes overlap). A path tested against itself skips
           the 4 segments after each segment, which always touch it.
    \param pathA  The first path.
    \param pathB  The second path (may be pathA).
*/
// 0x82831F68
#line 222
void PathPreProcessor::FindIntersections(Path *pathA, Path *pathB)
{
    if (pathA->GetBoundingBox().Overlaps(pathB->GetBoundingBox()))
    {
        const int segmentCountA = pathA->GetNodeCount() - 1;
        for (int segmentA = 0; segmentA < segmentCountA; ++segmentA)
        {
            const rw::math::vpu::Vector3 startPosA = pathA->GetNode(segmentA)->GetPos();
            const rw::math::vpu::Vector3 endPosA = pathA->GetNode(segmentA + 1)->GetPos();
            const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> lineABound = CalculateBoundingBox(startPosA, endPosA, 0.1f);

            const int segmentCountB = pathB->GetNodeCount() - 1;
            for (int segmentB = (pathA == pathB) ? segmentA + 5 : 0; segmentB < segmentCountB; ++segmentB)
            {
                const rw::math::vpu::Vector3 startPosB = pathB->GetNode(segmentB)->GetPos();
                const rw::math::vpu::Vector3 endPosB = pathB->GetNode(segmentB + 1)->GetPos();
                const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> lineBBound = CalculateBoundingBox(startPosB, endPosB, 0.1f);
                if (lineABound.Overlaps(lineBBound))
                {
                    FindSegmentIntersections(pathA, segmentA, pathB, segmentB);
                }
            }
        }
    }
}

} // namespace AIPath
} // namespace Sk8
