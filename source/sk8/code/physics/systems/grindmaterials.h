// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindMaterialsManager: switches the skateboard's physics materials for grinding.

#ifndef PHYSICS_SYSTEMS_GRINDMATERIALS_H
#define PHYSICS_SYSTEMS_GRINDMATERIALS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Physics {

class GrindCollision;
struct ProcessedPhysIn;
class Skateboard;
class TrajectorySelector;

/// Switches the skateboard's physics materials for grinding. Update calls Skateboard::SetMaterialsForGrind while the skater
/// is in the air with grind data nearby, is grinding, or has just stopped targeting a grind on the ground, and
/// RestoreMaterialsFromGrind otherwise (it does nothing during a wipeout on the ground); mWasTargetingGrind remembers
/// whether the trajectory selector was targeting a grind.
class GrindMaterialsManager
{
    ProcessedPhysIn *mProcessedPhysIn;
    Skateboard *mSkateboard;
    GrindCollision *mGrindCollision;
    TrajectorySelector *mTrajectorySelector;
    bool mWasTargetingGrind;

public:
    GrindMaterialsManager(ProcessedPhysIn *processedPhysIn, Skateboard *skateboard, GrindCollision *grindCollision, TrajectorySelector *trajectorySelector);

    void Update();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_GRINDMATERIALS_H
