// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Feature intersection: the contact points of a pair of features (rwcfeatureintersection.cpp) and
/// the best separating direction of a triangle and a box (defined in rwcseparation.cpp; the primitive
/// pair query calls it through its table of separating direction functions).

#ifndef RW_COLLISION_FEATUREINTERSECTION_H
#define RW_COLLISION_FEATUREINTERSECTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/vpu/vector3.h"

namespace rw {
namespace collision {

struct GPInstance;

/// Contact points of a feature pair (FindPointPointPrism, FindEdgeEdgePrism, ...): up to 16 point
/// pairs on the two volumes and the contact normal.
struct rwc_FeatureIntersectionPrism
{
    rw::math::vpu::Vector3 m_ptsOn1[16];
    rw::math::vpu::Vector3 m_ptsOn2[16];
    rw::math::vpu::Vector3 normal;
    int m_numpts;
    unsigned int normalOverride;
};

rw::math::vpu::VecFloat FindBestSeparatingDirection(rw::math::vpu::Vector3 &bestSepDir, const GPInstance &gp1, const GPInstance &gp2);

rw::math::vpu::VecFloat FindBestSeparatingDirectionBoxBox(rw::math::vpu::Vector3 &bestSepDir, const GPInstance &gp1, const GPInstance &gp2);

rw::math::vpu::VecFloat FindBestSeparatingDirectionTriBox(rw::math::vpu::Vector3 &bestSepDir, const GPInstance &gp1, const GPInstance &gp2);

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_FEATUREINTERSECTION_H
