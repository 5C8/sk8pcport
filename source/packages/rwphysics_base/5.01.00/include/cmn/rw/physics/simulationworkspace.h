// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SimulationWorkspace, the scratch memory the simulation uses for its joint, drive and contact
/// jacobians.

#ifndef RW_PHYSICS_SIMULATIONWORKSPACE_H
#define RW_PHYSICS_SIMULATIONWORKSPACE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace physics {

/// Workspace memory for the simulation: GetResourceDescriptor sizes it for a number of joints,
/// drives and contacts (one jacobian each), and Initialize returns the workspace a resource holds.
class SimulationWorkspace
{
public:
    // 0x83431070
    SimulationWorkspace()
    {
    }

    ~SimulationWorkspace();

    static rw::ResourceDescriptor GetResourceDescriptor(const unsigned int max_joints, const unsigned int max_drives, const unsigned int max_contacts);

    static SimulationWorkspace *Initialize(const rw::Resource &resource, const unsigned int /*max_joints*/, const unsigned int /*max_drives*/, const unsigned int /*max_contacts*/);

    unsigned int Release();
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_SIMULATIONWORKSPACE_H
