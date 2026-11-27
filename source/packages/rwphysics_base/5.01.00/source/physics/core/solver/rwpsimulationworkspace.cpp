// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SimulationWorkspace: the scratch memory of the simulation, one stack each of joint, drive and
/// contact jacobians.
///
/// The #line directives give the asserts the line numbers the binary passes.

#include "rw/core/debug/debug.h"
#include "rw/physics/simulationworkspace.h"
#include "source/physics/core/solver/host/xbox2/private_contactjacobian.hpp"
#include "source/physics/core/solver/host/xbox2/private_drivejacobian.hpp"
#include "source/physics/core/solver/host/xbox2/private_jointjacobian.hpp"

namespace rw {
namespace physics {

/**
  \brief Gets the size and alignment of a workspace for the given numbers of joints, drives and
  contacts: the three jacobian stacks one after the other, at the joint jacobian's alignment (the
  largest of the three).
  \param max_joints    The number of joint jacobians.
  \param max_drives    The number of drive jacobians.
  \param max_contacts  The number of contact jacobians.
*/
// 0x83434C48
#line 92
rw::ResourceDescriptor SimulationWorkspace::GetResourceDescriptor(const unsigned int max_joints, const unsigned int max_drives, const unsigned int max_contacts)
{
    rw::ResourceDescriptor JJResDesc = JointJacobian::GetResourceDescriptor();
    rw::ResourceDescriptor DJResDesc = DriveJacobian::GetResourceDescriptor();
    rw::ResourceDescriptor CJResDesc = ContactJacobian::GetResourceDescriptor();

    const unsigned int alignment = JJResDesc.GetAlignment();
    rwASSERT(JJResDesc.GetAlignment() >= DJResDesc.GetAlignment());
    rwASSERT(JJResDesc.GetAlignment() >= CJResDesc.GetAlignment());

    // The total rounded up to the alignment (a power of 2).
    const unsigned int size = JJResDesc.GetSize() * max_joints + DJResDesc.GetSize() * max_drives + CJResDesc.GetSize() * max_contacts;
    return rw::ResourceDescriptor((size + alignment - 1) & ~(alignment - 1), alignment);
}

/**
  \brief Gets the workspace held by a resource (its memory).
  \param resource  The memory of the workspace (from GetResourceDescriptor).
*/
// 0x83433C60
#line 138
SimulationWorkspace *SimulationWorkspace::Initialize(const rw::Resource &resource, const unsigned int, const unsigned int, const unsigned int)
{
    rwASSERTM(resource, ("Invalid workspace submitted to the simulation"));
    return reinterpret_cast<SimulationWorkspace *>(resource.GetMemoryResource());
}

} // namespace physics
} // namespace rw
