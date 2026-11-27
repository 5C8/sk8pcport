// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PathPreProcessor: preparation of the AI paths (bounding volumes, intersections between paths).

#ifndef AI_AIPATHS_AIPATHPREPROCESSOR_H
#define AI_AIPATHS_AIPATHPREPROCESSOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/collision/aabbox.h"

namespace Sk8 {
namespace AIPath {

class Path;

/// Pre-processing of the AI paths: ComputeBoundingVolume sets the bounding box of a path; FindIntersections finds where two
/// paths cross (FindSegmentIntersections for a pair of segments: the Hermite curves of their nodes are sampled and tested in
/// the XZ plane) and adds branches between the paths at the crossings (Path::AddBranch).
class PathPreProcessor
{
public:
    PathPreProcessor();

    ~PathPreProcessor();

    static void ComputeBoundingVolume(Path *path);

    static void FindIntersections(Path *pathA, Path *pathB);

private:
    static void FindSegmentIntersections(Path *pathA, int pathANodeIndex, Path *pathB, int pathBNodeIndex);
};

// Bounding box of two points, grown by growSize on every side.
AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> CalculateBoundingBox(const rw::math::vpu::Vector3 &pointA, const rw::math::vpu::Vector3 &pointB, float growSize);

// Signed area (cross product) of the triangle a, b, c in the XZ plane.
float Signed2DTriAreaXZ(const rw::math::vpu::Vector3 &a, const rw::math::vpu::Vector3 &b, const rw::math::vpu::Vector3 &c);

// Whether the segments ab and cd cross in the XZ plane; outputs the position of the crossing as a ratio along each of them.
bool IntersectLinesXZ(const rw::math::vpu::Vector3 &a, const rw::math::vpu::Vector3 &b, const rw::math::vpu::Vector3 &c, const rw::math::vpu::Vector3 &d, float &outIntersectionRatioAB, float &outIntersectionRatioCD);

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_AIPATHPREPROCESSOR_H
