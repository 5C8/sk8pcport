// (c) Electronic Arts. All Rights Reserved.
/// \file
/// WorldWorkspace: the scratch memory of a physics world, holding the simulation workspace and the
/// contact generator workspace sized for the world's limits.
///
/// The functions sit on the lines of the original source (the assertions pass __LINE__).

#include "rw/core/debug/debug.h"
#include "rw/physics/simulationworkspace.h"
#include "rw/physics/world.h"
#include "rw/physics/worldworkspace.h"
#include "rw/physics/contactgenerator.h"

namespace rw {
namespace physics {

/// Alignment of the memory of a WorldWorkspace.
#define rwp_WorldWorkspaceALIGN 128

/// size rounded up to a multiple of align (a power of 2; unlike rw::SizeAlign, no test for 0 or 1).
#define rwpSIZEALIGN(size, align) (((size) + (align) - 1) & ~((align) - 1))

/**
  \brief Lays out the memory of a world workspace: the WorldWorkspace itself, then the simulation
         workspace and the contact generator workspace, each at the alignment its descriptor asks.
  \param wp  The world parameters (the joint, drive, contact, pair and query limits).
  \return    Sizes and alignments of the two workspaces and the total size.
*/


























































// 0x834438A0
static WorldWorkspaceMemoryLayout GetWorldWorkspaceMemoryLayout(const WorldParameters &wp)
{
    WorldWorkspaceMemoryLayout layout;

    // Simulation workspace: one jacobian per joint, drive and contact.
    rw::ResourceDescriptor simRD = SimulationWorkspace::GetResourceDescriptor(wp.maxJoint, wp.maxDrive, wp.maxContact);

    // Contact generator workspace: the pairs and the volume-volume query.
    rw::ResourceDescriptor cgRD = ContactGeneratorWorkspace::GetResourceDescriptor(wp.maxPair, wp.maxQueryStackDepth, wp.maxQueryResults);

    //   +--------------------+ mem
    //   | WorldWorkspace     |
    //   +--------------------+ aligned to simulationWorkspaceAlign
    //   | simulation         |
    //   | workspace          |
    //   +--------------------+ aligned to contactGeneratorWorkspaceAlign
    //   | contact generator  |
    //   | workspace          |
    //   +--------------------+ total
    //
    layout.simulationWorkspaceAlign = simRD.GetAlignment();
    layout.simulationWorkspaceSize = simRD.GetSize();
    layout.contactGeneratorWorkspaceAlign = cgRD.GetAlignment();
    layout.contactGeneratorWorkspaceSize = cgRD.GetSize();

    layout.total = sizeof(WorldWorkspace);
    layout.total = rwpSIZEALIGN(layout.total, layout.simulationWorkspaceAlign) + layout.simulationWorkspaceSize;
    layout.total = rwpSIZEALIGN(layout.total, layout.contactGeneratorWorkspaceAlign) + layout.contactGeneratorWorkspaceSize;


    return layout;
}

/**
  \brief Resources required for a WorldWorkspace.
  \param wp  The world parameters.
  \return    Resource descriptor for the WorldWorkspace (aligned to 128 bytes).
*/

// 0x834446B8
rw::ResourceDescriptor WorldWorkspace::GetResourceDescriptor(const WorldParameters &wp)
{

    WorldWorkspaceMemoryLayout layout = GetWorldWorkspaceMemoryLayout(wp);
    return rw::ResourceDescriptor(layout.total, rwp_WorldWorkspaceALIGN);
}

/**
  \brief Initializes a WorldWorkspace and its two workspaces in the given resource.
  \param resource  Memory of the size and alignment GetResourceDescriptor gives.
  \param wp        The world parameters.
  \return          Pointer to the WorldWorkspace.
*/












// 0x83443970
WorldWorkspace *WorldWorkspace::Initialize(const rw::Resource &resource, const WorldParameters &wp)
{

    WorldWorkspaceMemoryLayout layout = GetWorldWorkspaceMemoryLayout(wp);
    void *mem = resource.GetMemoryResource();
    rwASSERTALIGN(mem, rwp_WorldWorkspaceALIGN);

    WorldWorkspace *worldWorkspace = static_cast<WorldWorkspace *>(mem);

    // Carve the two workspaces out of mem as GetWorldWorkspaceMemoryLayout laid them out.






    unsigned int memused = sizeof(WorldWorkspace);
    memused = rwpSIZEALIGN(memused, layout.simulationWorkspaceAlign);
    void *simulationMem = reinterpret_cast<char *>(mem) + memused;
    memused += layout.simulationWorkspaceSize;
    worldWorkspace->m_simulationWorkspace = SimulationWorkspace::Initialize(rw::Resource(simulationMem), wp.maxJoint, wp.maxDrive, wp.maxContact);


    memused = rwpSIZEALIGN(memused, layout.contactGeneratorWorkspaceAlign);
    void *contactGeneratorMem = reinterpret_cast<char *>(mem) + memused;
    memused += layout.contactGeneratorWorkspaceSize;
    // The limits go in another order than ContactGeneratorWorkspace::Initialize names them, as in
    // the binary (maxQueryStackDepth, maxQueryResults, maxPair); it uses none of them.
    worldWorkspace->m_contactGeneratorWorkspace = ContactGeneratorWorkspace::Initialize(rw::Resource(contactGeneratorMem), wp.maxQueryStackDepth, wp.maxQueryResults, wp.maxPair);

    rwASSERTM(memused==layout.total, ("Total size calculated in WorldWorkspace::GetResourceDescriptor (%d bytes) does not match size used in WorldWorkspace::Initialize (%d bytes).", layout.total, memused));

    worldWorkspace->m_maxContact = wp.maxContact;
    worldWorkspace->m_maxJoint = wp.maxJoint;
    worldWorkspace->m_maxDrive = wp.maxDrive;

    return worldWorkspace;
}

/**
  \brief Releases the WorldWorkspace (its memory belongs to the caller).
  \return  1.
*/





// 0x83441C20
unsigned int WorldWorkspace::Release()
{


    m_simulationWorkspace = NULL;
    m_contactGeneratorWorkspace = NULL;

    return 1;
}

#undef rwp_WorldWorkspaceALIGN
#undef rwpSIZEALIGN

} // namespace physics
} // namespace rw
