// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindPrediction: prediction of how a skater lands on a grind.

#ifndef PHYSICS_COLLISION_GRINDPREDICTION_H
#define PHYSICS_COLLISION_GRINDPREDICTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Physics {

struct GrindGeometry;
struct GrindPrimitive;
class Island;
struct PossibleGrindOrientations;

/// Static helpers that predict how a skater lands on a grind: FindBestGrindUpVectorOnLanding analyses the geometry of a
/// grind primitive at the grind position (GrindGeometryAnalyzer::CalcGrindGeometry), returns the best up vector for the
/// landing and fills the possible grind orientations (an output argument that must not be null); CalcTiltedUpmostNormal
/// gives the upmost normal of a grind geometry, rotating its primitive direction to a limit angle of the normal or
/// their mean, or keeping the stored upmost normal.
class GrindPrediction
{
public:
    static rw::math::vpu::Vector3 FindBestGrindUpVectorOnLanding(const GrindPrimitive &primitive, const rw::math::vpu::Vector3 &takeoffPos, const rw::math::vpu::Vector3 &grindPos, const rw::math::vpu::Vector3 &landingVelocity, const rw::math::vpu::Vector3 &takeoffUpVector, Island &physicsIsland, PossibleGrindOrientations *grindOrientations_outArg);

    static rw::math::vpu::Vector3 CalcTiltedUpmostNormal(const GrindGeometry &grindGeometry);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_COLLISION_GRINDPREDICTION_H
