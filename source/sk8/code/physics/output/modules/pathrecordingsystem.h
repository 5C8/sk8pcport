// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutModule_PathRecording: the AI path recording module of the physics output.

#ifndef PHYSICS_OUTPUT_MODULES_PATHRECORDINGSYSTEM_H
#define PHYSICS_OUTPUT_MODULES_PATHRECORDINGSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutmodule.h"

namespace Sk8 {
namespace AIPath {

class Node;

} // namespace AIPath

namespace Physics {

struct PhysOut;

/// Module that records AI paths from the skaters; AddTrajectoryIfRequired stores the air trajectory of a PhysOut (which
/// must be valid) in an AIPath node and clears newTrajectoryNeedsStoring once the node took it.
class PhysOutModule_PathRecording : public IPhysOutModule
{
public:
    virtual void Update(Sk8::SimulationFlags updateMask);
};

void AddTrajectoryIfRequired(const PhysOut *physOut, bool &newTrajectoryNeedsStoring, Sk8::AIPath::Node *node);

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_MODULES_PATHRECORDINGSYSTEM_H
