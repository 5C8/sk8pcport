// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Intersection queries between pairs of collision primitives (volumes and their GPInstances).

#ifndef RW_COLLISION_PRIMITIVEPAIRQUERY_H
#define RW_COLLISION_PRIMITIVEPAIRQUERY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "volume.h"

namespace rw {
namespace collision {

/// The result of an intersection test between two collision primitives: the volumes and their tags,
/// the separating features, direction and distance, and up to MAXPOINTCOUNT pairs of contact points.
struct PrimitivePairIntersectResult
{
    enum
    {
        MAXPOINTCOUNT = 16,
    };

    const Volume *v1;
    unsigned int tag1;
    const Volume *v2;
    unsigned int tag2;
    int vNindex;
    Feature f1;
    Feature f2;
    rw::math::vpu::Vector3 sepDir;
    float sepDist;
    rw::math::vpu::Vector3 normal;
    rw::math::vpu::Vector3 pointOn1;
    rw::math::vpu::Vector3 pointOn2;
    float distance;
    rw::math::vpu::Vector3 pointsOn1[MAXPOINTCOUNT];
    rw::math::vpu::Vector3 pointsOn2[MAXPOINTCOUNT];
    float distances[MAXPOINTCOUNT];
    unsigned int numPoints;

    // 0x82D12BD8
    PrimitivePairIntersectResult()
    {
    }
};

float SetTriangleEdgeCullingTolerance(float newTolerance);

float SetTriangleFaceNormalTolerance(float newTolerance);

int GPInstanceBatchIntersect1xN(PrimitivePairIntersectResult *resBuf, int resBufMaxSize, const GPInstance &inst1, const GPInstance *insts2, int num, float padding);

int GPInstanceBatchIntersectNx1(PrimitivePairIntersectResult *resBuf, int resBufMaxSize, const GPInstance *insts1, int num, const GPInstance &inst2, float padding);

unsigned int PrimitivePairIntersect(PrimitivePairIntersectResult &res, const Volume *v1, const rw::math::vpu::Matrix44Affine *tm1, const Volume *v2, const rw::math::vpu::Matrix44Affine *tm2, float padding, const rw::math::vpu::Vector4 *sepDir);

void PrimitiveBatchInstance(GPInstance *resBuf, const Volume *vN, const rw::math::vpu::Matrix44Affine *tmN, int num);

void PrimitiveBatchInstance(GPInstance *resBuf, const Volume *vN, const rw::math::vpu::Matrix44Affine **tmN, int num);

int PrimitiveBatchIntersect1xN(PrimitivePairIntersectResult *resBuf, int resBufMaxSize, GPInstance *instancingSPR, const Volume *v1, const rw::math::vpu::Matrix44Affine *tm1, const Volume *vN, const rw::math::vpu::Matrix44Affine *tmN, int num);

int PrimitiveBatchIntersect1xN(PrimitivePairIntersectResult *resBuf, int resBufMaxSize, GPInstance *instancingSPR, const Volume *v1, const rw::math::vpu::Matrix44Affine *tm1, const Volume **vN, const rw::math::vpu::Matrix44Affine **tmN, int num);

int PrimitiveBatchIntersectNxM(PrimitivePairIntersectResult *resBuf, int resBufMaxSize, GPInstance *instancingSPR, const Volume **vN, const rw::math::vpu::Matrix44Affine **tmN, int numN, const Volume **vM, const rw::math::vpu::Matrix44Affine **tmM, int numM);

int PrimitiveBatchIntersect(PrimitivePairIntersectResult *resBuf, int resBufMaxSize, GPInstance *instancingSPR, VolRefPair *pairs, int numPairs, float padding);

unsigned int ComputeContactPoints(const GPInstance &gp1, const GPInstance &gp2, const float &padding, GPInstance::ContactPoints &result, float edgeCosBendNormalThreshold, float convexityEpsilon);

unsigned int ComputeContactPoints(const GPInstance &gp, const GPInstance *gps, unsigned int count, const float &padding, GPInstance::ContactPoints *results, unsigned int &intersectionCount);

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_PRIMITIVEPAIRQUERY_H
