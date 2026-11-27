// (c) Electronic Arts. All Rights Reserved.

/// \file
/// WorldWorkspace, the scratch memory of a physics world: the simulation and contact generator
/// workspaces sized for its contact, joint and drive limits.

#ifndef RW_PHYSICS_WORLDWORKSPACE_H
#define RW_PHYSICS_WORLDWORKSPACE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace physics {

class ContactGeneratorWorkspace;
class SimulationWorkspace;
struct WorldParameters;

/// The workspace of a World: holds the SimulationWorkspace and ContactGeneratorWorkspace sized for
/// the maximum numbers of contacts, joints and drives of the WorldParameters.
class WorldWorkspace
{
    // World::SetWorkspace reads the workspace's members (not in the PDB, which lists no friends).
    friend class World;

protected:
    unsigned int m_maxContact;
    unsigned int m_maxJoint;
    unsigned int m_maxDrive;
    SimulationWorkspace *m_simulationWorkspace;
    ContactGeneratorWorkspace *m_contactGeneratorWorkspace;

private:
    WorldWorkspace();

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const WorldParameters &wp);

    static WorldWorkspace *Initialize(const rw::Resource &resource, const WorldParameters &wp);

    unsigned int Release();
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_WORLDWORKSPACE_H
