// (c) Electronic Arts. All Rights Reserved.
/// \file
/// AssemblyDefinition: its memory layout (the part definitions, joint and drive arrays and hashed
/// part names after the object), initialization, and the arena callbacks that unfix, refix and fix
/// up its part definitions and culling table.
///
/// Written as the reference (rwphysics_parts 6.08.04 rwpassemblydefinition.cpp) where this version
/// matches. The #line directives put the assertions on the lines of the original source (they pass
/// __LINE__).

#include "rw/core/arena/arena.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/drivedynamics.h"
#include "rw/physics/driveframes.h"
#include "rw/physics/jointframes.h"
#include "rw/physics/jointlimits.h"
#include "rw/physics/partdefinition.h"

/// size rounded up to a multiple of align (a power of 2).
#define rwpSIZEALIGN(size, align) (((size) + (align) - 1) & ~((align) - 1))

namespace rw {
namespace physics {

/**
  \brief Get the resource requirements for an assembly definition object.
  \param nParts   The number of parts.
  \param nJoints  The number of joints.
  \param nDrives  The number of drives.
  \return         The resource descriptor.
*/
// 0x8342F218
rw::ResourceDescriptor AssemblyDefinition::GetResourceDescriptor(unsigned int nParts, unsigned int nJoints, unsigned int nDrives)
{
    rw::ResourceDescriptor JLimitsResDesc = JointLimits::GetResourceDescriptor();
    rw::ResourceDescriptor JframesResDesc = JointFrames::GetResourceDescriptor();
    rw::ResourceDescriptor PDefResDesc = PartDefinition::GetResourceDescriptor();
    rw::ResourceDescriptor DDynamicsResDesc = DriveDynamics::GetResourceDescriptor();
    rw::ResourceDescriptor DFramesResDesc = DriveFrames::GetResourceDescriptor();

    unsigned int size = sizeof(AssemblyDefinition);

    // array of part definitions
    size = rwpSIZEALIGN(size, PDefResDesc.GetAlignment());
    size += PDefResDesc.GetSize() * nParts;

    // array of jointed part indices
    size += sizeof(PartPair) * nJoints;

    // array of joint limits
    size = rwpSIZEALIGN(size, JLimitsResDesc.GetAlignment());
    size += JLimitsResDesc.GetSize() * nJoints;

    // array of joint frames
    size = rwpSIZEALIGN(size, JframesResDesc.GetAlignment());
    size += JframesResDesc.GetSize() * nJoints;

    // array of driven part indices
    size += sizeof(PartPair) * nDrives;

    // array of drive dynamics
    size = rwpSIZEALIGN(size, DDynamicsResDesc.GetAlignment());
    size += DDynamicsResDesc.GetSize() * nDrives;

    // array of drive frames
    size = rwpSIZEALIGN(size, DFramesResDesc.GetAlignment());
    size += DFramesResDesc.GetSize() * nDrives;

    // hashed part names
    size += sizeof(unsigned int) * nParts;

    return rw::ResourceDescriptor(size, RWPASSEMBLYDEFINITIONALIGNMENT);
}

/**
  \brief Initialize a block of memory as an assembly definition.
  \param resource  The memory the AssemblyDefinition is initialized into.
  \param nParts    The number of parts the assembly will contain.
  \param nJoints   The number of joints the assembly needs to have.
  \param nDrives   The number of drives the assembly needs to have.
  \return          A pointer to the initialized assembly definition.
*/
// 0x8342FE30
AssemblyDefinition *AssemblyDefinition::Initialize(const rw::Resource &resource, unsigned int nParts, unsigned int nJoints, unsigned int nDrives)
{
    AssemblyDefinition *assyDef = static_cast<AssemblyDefinition *>(resource.GetMemoryResource());
    unsigned int i;

    // Set number of parts & joints & drives
    assyDef->m_numParts = nParts;
    assyDef->m_numJoints = nJoints;
    assyDef->m_numDrives = nDrives;

    // Set up pointers to blocks of data
    assyDef->InitializeMemoryLayout();

    for (i = 0; i < nParts; i++)
    {
        PartDefinition::Initialize(rw::Resource(&assyDef->m_partDef[i]), NULL);
        assyDef->m_hashedPartNames[i] = 0;
    }

    for (i = 0; i < nJoints; i++)
    {
        assyDef->m_jointParts[i].SetParent(-1);
        assyDef->m_jointParts[i].SetChild(-1);
    }

    for (i = 0; i < nDrives; i++)
    {
        assyDef->m_driveParts[i].SetParent(-1);
        assyDef->m_driveParts[i].SetChild(-1);
    }

    assyDef->m_cullingTable = NULL;
    return assyDef;
}

/**
  \internal
  \brief Initialize the pointers to the assembly definition data.
*/
// 0x8342F350
void AssemblyDefinition::InitializeMemoryLayout()
{
    unsigned int lastBlockSize;
    unsigned int memPtr;

    rw::ResourceDescriptor JLimitsResDesc = JointLimits::GetResourceDescriptor();
    rw::ResourceDescriptor JframesResDesc = JointFrames::GetResourceDescriptor();
    rw::ResourceDescriptor PDefResDesc = PartDefinition::GetResourceDescriptor();
    rw::ResourceDescriptor DDynamicsResDesc = DriveDynamics::GetResourceDescriptor();
    rw::ResourceDescriptor DFramesResDesc = DriveFrames::GetResourceDescriptor();

    // Block for part definitions offset by size of assembly definition object
    lastBlockSize = sizeof(AssemblyDefinition);
    memPtr = reinterpret_cast<unsigned int>(this) + lastBlockSize;
    m_partDef = reinterpret_cast<rw::physics::PartDefinition *>(rwpSIZEALIGN(memPtr, PDefResDesc.GetAlignment()));

    // Block for joint parts
    lastBlockSize = PDefResDesc.GetSize() * m_numParts;
    memPtr = reinterpret_cast<unsigned int>(m_partDef) + lastBlockSize;
    m_jointParts = reinterpret_cast<PartPair *>(memPtr);

    // Block for joint limits
    lastBlockSize = sizeof(PartPair) * m_numJoints;
    memPtr = reinterpret_cast<unsigned int>(m_jointParts) + lastBlockSize;
    m_jointLimits = reinterpret_cast<rw::physics::JointLimits *>(rwpSIZEALIGN(memPtr, JLimitsResDesc.GetAlignment()));

    // Block for joint frames
    lastBlockSize = JLimitsResDesc.GetSize() * m_numJoints;
    memPtr = reinterpret_cast<unsigned int>(m_jointLimits) + lastBlockSize;
    m_jointFrames = reinterpret_cast<rw::physics::JointFrames *>(rwpSIZEALIGN(memPtr, JframesResDesc.GetAlignment()));

    // Block for drive parts
    lastBlockSize = JframesResDesc.GetSize() * m_numJoints;
    memPtr = reinterpret_cast<unsigned int>(m_jointFrames) + lastBlockSize;
    m_driveParts = reinterpret_cast<PartPair *>(memPtr);

    // Block for drive dynamics
    lastBlockSize = sizeof(PartPair) * m_numDrives;
    memPtr = reinterpret_cast<unsigned int>(m_driveParts) + lastBlockSize;
    m_driveDynamics = reinterpret_cast<rw::physics::DriveDynamics *>(rwpSIZEALIGN(memPtr, DDynamicsResDesc.GetAlignment()));

    // Block for drive frames
    lastBlockSize = DDynamicsResDesc.GetSize() * m_numDrives;
    memPtr = reinterpret_cast<unsigned int>(m_driveDynamics) + lastBlockSize;
    m_driveFrames = reinterpret_cast<rw::physics::DriveFrames *>(rwpSIZEALIGN(memPtr, DFramesResDesc.GetAlignment()));

    // Block for hashed part names
    lastBlockSize = DFramesResDesc.GetSize() * m_numDrives;
    memPtr = reinterpret_cast<unsigned int>(m_driveFrames) + lastBlockSize;
    m_hashedPartNames = reinterpret_cast<unsigned int *>(memPtr);
}

/**
  \brief Arena unfix callback: unfixes the part definitions and replaces the culling table
         pointer with its arena id (the other pointers are recomputed by Fixup).
  \param ptr     The assembly definition.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x8342F498
rw::core::arena::SizeAndAlignment *AssemblyDefinition::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 204
    rwASSERT((ptr != NULL) && (offset != NULL));
    AssemblyDefinition *assyDef = static_cast<AssemblyDefinition *>(ptr);
    for (unsigned int i = 0; i < assyDef->m_numParts; ++i)
    {
        PartDefinition::Unfix(&assyDef->m_partDef[i], offset);
    }
    offset->iterator->m_arena->ReplaceObjectWithId(assyDef->m_cullingTable);
    return offset;
}

/**
  \brief Arena refix callback: refixes the part definitions and the culling table pointer of an
         unfixed assembly definition.
  \param ptr       The assembly definition.
  \param offset    The refix offset.
  \param iterator  The arena iterator.
*/
// 0x8342F558
void AssemblyDefinition::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
#line 250
    rwASSERT((ptr != NULL) && (offset != NULL));
    AssemblyDefinition *assyDef = static_cast<AssemblyDefinition *>(ptr);
    for (unsigned int i = 0; i < assyDef->m_numParts; ++i)
    {
        PartDefinition::Refix(&assyDef->m_partDef[i], offset, iterator);
    }
    iterator->m_arena->ReplaceIdWithObject(assyDef->m_cullingTable);
}

/**
  \brief Arena fixup callback: lays out the data pointers of a loaded assembly definition again,
         then fixes up its part definitions and culling table pointer.
  \param ptr       The assembly definition.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x8342F610
unsigned int AssemblyDefinition::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 297
    rwASSERT((ptr != NULL));
    AssemblyDefinition *assyDef = static_cast<AssemblyDefinition *>(ptr);
    assyDef->InitializeMemoryLayout();
    for (unsigned int i = 0; i < assyDef->m_numParts; ++i)
    {
        PartDefinition::Fixup(&assyDef->m_partDef[i], iterator);
    }
    iterator->m_arena->ReplaceIdWithObject(assyDef->m_cullingTable);
    return 1;
}

} // namespace physics
} // namespace rw
