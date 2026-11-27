// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Assembly: a set of parts connected by jointed and driven pairs; its memory layout,
/// initialization from an assembly definition, adding to and removing from a simulation, and the
/// arena callbacks that unfix, refix and fix up its pointers.
///
/// Written as the reference (rwphysics_parts 6.08.04 rwpassembly.cpp) where this version matches.
/// The #line directives put the assertions on the lines of the original source (they pass
/// __LINE__).
#include "rw/math/fpu/constants.h"
#include "eabase/eabase.h"
#include "rw/core/arena/arena.h"
#include "rw/core/base/rwptr/ptrnative.h"
#include "rw/core/bittable/bittable.h"
#include "rw/physics/assembly.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/drivenpair.h"
#include "rw/physics/jointedpair.h"
#include "rw/physics/jointframes.h"
#include "rw/physics/jointlimits.h"
#include "rw/physics/part.h"
#include "rw/physics/partdefinition.h"

/// size rounded up to a multiple of align (a power of 2).
#define rwpSIZEALIGN(size, align) (((size) + (align) - 1) & ~((align) - 1))

namespace rw {
namespace physics {

/// The world index of an assembly that is in no world.
enum
{
    INVALID_MAP_INDEX = 0xFFFF
};

/**
  \internal
  \brief Get the resource requirements for an assembly object.
  \param nParts   The number of parts in the assembly.
  \param nJoints  The number of joints in the assembly.
  \param nDrives  The number of drives in the assembly.
  \return         The resource descriptor.
*/
// 0x8342EFD8
rw::ResourceDescriptor Assembly::GetResourceDescriptor(const unsigned int nParts, const unsigned int nJoints, const unsigned int nDrives)
{
    unsigned int size;

    size = sizeof(Assembly);

    size = rwpSIZEALIGN(size, rw::physics::Part::GetResourceDescriptor().GetAlignment());
    size += rw::physics::Part::GetResourceDescriptor().GetSize() * nParts;

    size = rwpSIZEALIGN(size, rw::physics::JointedPair::GetResourceDescriptor().GetAlignment());
    size += rw::physics::JointedPair::GetResourceDescriptor().GetSize() * nJoints;

    size = rwpSIZEALIGN(size, rw::physics::DrivenPair::GetResourceDescriptor().GetAlignment());
    size += rw::physics::DrivenPair::GetResourceDescriptor().GetSize() * nDrives;

    return rw::ResourceDescriptor(size, RWPASSEMBLYALIGNMENT);
}

/**
  \internal
  \brief Initialize a block of memory as a physics assembly.

  The group id is initialized to zero. The assembly's definition pointer is initialized to NULL:
  assemblies initialized without a definition pointer are not suitable for use in arenas. The
  parts and joints are not initialized by this function.

  \param resource    The memory the Assembly is initialized into.
  \param dataOffset  The offset from the start of the memory block where data can start. It must
                     be at least the size of an Assembly object; it receives the offset of the end
                     of the assembly's data.
  \param numParts    The number of parts in the assembly.
  \param numJoints   The number of joints in the assembly.
  \param numDrives   The number of drives in the assembly.
  \return            A pointer to the initialized assembly.
*/
// 0x8342F770
Assembly *Assembly::Initialize(const rw::Resource &resource, unsigned int &dataOffset, unsigned int numParts, unsigned int numJoints, unsigned int numDrives)
{
    Assembly *assy = static_cast<Assembly *>(resource.GetMemoryResource());

    assy->m_definition = NULL;
    assy->m_worldIndex = INVALID_MAP_INDEX;

#line 76
    rwASSERT(dataOffset >= sizeof(Assembly));

    assy->InitializeDataBlockPointers(dataOffset, numParts, numJoints, numDrives);

    assy->m_numJoints = numJoints;
    assy->m_numParts = numParts;
    assy->m_numDrives = numDrives;
    assy->m_groupID = 0;

    return assy;
}

/**
  \brief Initialize a block of memory as a physics assembly getting the parameters from an
         assembly definition.

  An assembly initialized this way keeps a pointer to its definition, which allows it to be used
  with arenas.

  \param resource  The memory the Assembly is initialized into.
  \param def       The assembly definition.
  \return          A pointer to the initialized assembly.
*/
// 0x8342F820
Assembly *Assembly::Initialize(const rw::Resource &resource, const AssemblyDefinition &def)
{
    unsigned int dataOffset = sizeof(Assembly);

    // Call the basic initialization
    Assembly *assy = Assembly::Initialize(resource, dataOffset, def.GetNumParts(), def.GetNumJoints(), def.GetNumDrives());
    // This must happen after the basic initialization, which annuls the definition pointer.
    assy->m_definition = &def;
    // Set up the parts and joints to use data supplied by the definition. Also use the
    // definition's culling table pointer.
    assy->InitializeComponentsFromDefinition();

    return assy;
}

/**
  \brief Initializes the assembly's parts, joints and drives from the data of its definition,
         and takes the definition's culling table.
*/
// 0x8342E158
void Assembly::InitializeComponentsFromDefinition()
{
    unsigned int i;

    // Initialize the parts
    for (i = 0; i < GetNumParts(); i++)
    {
        rw::physics::Part::Initialize(rw::Resource(&m_partList[i]), m_definition->PartDef(i));
    }

    // Initialize the joints
    for (i = 0; i < GetNumJoints(); i++)
    {
        int parentIndex = m_definition->JointedParts(i).GetParent();
        int childIndex = m_definition->JointedParts(i).GetChild();
#line 151
        rwASSERT(parentIndex >= 0 && parentIndex < (int32_t)m_definition->GetNumParts());
        rwASSERT(childIndex >= 0 && childIndex < (int32_t)m_definition->GetNumParts());
        rwASSERT(parentIndex != childIndex);
        rw::physics::JointedPair::Initialize(rw::Resource(&m_jointList[i]),
                                             m_partList[parentIndex],
                                             m_partList[childIndex],
                                             m_definition->JointLimits(i),
                                             m_definition->BodySpaceJointFrames(i));
    }

    // Initialize the drives
    for (i = 0; i < GetNumDrives(); i++)
    {
        int parentIndex = m_definition->DrivenParts(i).GetParent();
        int childIndex = m_definition->DrivenParts(i).GetChild();
#line 166
        rwASSERT(parentIndex >= 0 && parentIndex < (int32_t)m_definition->GetNumParts());
        rwASSERT(childIndex >= 0 && childIndex < (int32_t)m_definition->GetNumParts());
        rwASSERT(parentIndex != childIndex);
        rw::physics::DrivenPair::Initialize(rw::Resource(&m_driveList[i]),
                                            &m_partList[parentIndex],
                                            &m_partList[childIndex],
                                            m_definition->DriveDynamics(i),
                                            m_definition->BodySpaceDriveFrames(i));
    }

    m_cullingTable = m_definition->GetCullingTable();
}

/**
  \internal
  \brief Initializes the assembly's pointers to its part, joint and drive lists.
  \param dataOffset  The offset from the start of the memory block where data can start. It must
                     be at least the size of an Assembly object; it receives the offset of the end
                     of the assembly's data.
  \param numParts    The number of parts in the assembly.
  \param numJoints   The number of joints in the assembly.
  \param numDrives   The number of drives in the assembly.
*/
// 0x8342F108
void Assembly::InitializeDataBlockPointers(unsigned int &dataOffset, const unsigned int numParts, const unsigned int numJoints, const unsigned int numDrives)
{
    unsigned int blockSize;

    // Initialize pointers and update dataOffset
    Assembly *mem = rw::MemAlign(rw::MemAddOffset(this, dataOffset), rw::physics::Part::GetResourceDescriptor().GetAlignment());
    m_partList = reinterpret_cast<rw::physics::Part *>(mem);
    blockSize = rw::physics::Part::GetResourceDescriptor().GetSize() * numParts;

    mem = rw::MemAlign(rw::MemAddOffset(mem, blockSize), rw::physics::JointedPair::GetResourceDescriptor().GetAlignment());
    m_jointList = reinterpret_cast<rw::physics::JointedPair *>(mem);
    blockSize = rw::physics::JointedPair::GetResourceDescriptor().GetSize() * numJoints;

    mem = rw::MemAlign(rw::MemAddOffset(mem, blockSize), rw::physics::DrivenPair::GetResourceDescriptor().GetAlignment());
    m_driveList = reinterpret_cast<rw::physics::DrivenPair *>(mem);
    blockSize = rw::physics::DrivenPair::GetResourceDescriptor().GetSize() * numDrives;

    // Update data offset to end of Assembly data
    mem = rw::MemAddOffset(mem, blockSize);
    dataOffset = rw::MemCalculateOffset(mem, this);
}

/**
  \brief Adds the parts, joints and drives of the assembly to a simulation. If one of them fails,
         the ones already added are removed again.
  \param simulation  The simulation.
  \param state       The body state the parts are added in.
  \return            Whether everything was added.
*/
// 0x8342E7E8
unsigned int Assembly::AddToSimulation(Simulation *simulation, const BodyState state)
{
    unsigned int i;

    for (i = 0; i < GetNumParts(); i++)
    {
        if (!Part(i).AddToSimulation(simulation, state))
        {
            // If the part failed, remove all previous parts.
            while (i-- > 0)
            {
                Part(i).RemoveFromSimulation(simulation);
            }
            return FALSE;
        }
    }

    //-- Joints Creation Process -----------------------------
    for (i = 0; i < GetNumJoints(); i++)
    {
        if (!JointedPair(i).AddToSimulation(simulation))
        {
            // If the joint failed, remove all previous joints and parts.
            while (i-- > 0)
            {
                JointedPair(i).RemoveFromSimulation(simulation);
            }
            for (i = 0; i < GetNumParts(); i++)
            {
                Part(i).RemoveFromSimulation(simulation);
            }
            return FALSE;
        }
    }

    //-- Drives Creation Process -----------------------------
    for (i = 0; i < GetNumDrives(); i++)
    {
        if (!DrivenPair(i).AddToSimulation(simulation))
        {
            // If the drive failed, remove all previous drives, joints and parts.
            while (i-- > 0)
            {
                DrivenPair(i).RemoveFromSimulation(simulation);
            }

            for (i = 0; i < GetNumParts(); i++)
            {
                Part(i).RemoveFromSimulation(simulation);
            }

            for (i = 0; i < GetNumJoints(); i++)
            {
                JointedPair(i).RemoveFromSimulation(simulation);
            }
            return FALSE;
        }
    }

    return TRUE;
}

/**
  \brief Removes the parts, joints and drives of the assembly from a simulation.
  \param simulation  The simulation.
*/
// 0x8342D8E8
void Assembly::RemoveFromSimulation(Simulation *simulation)
{
    unsigned int i;

    for (i = 0; i < GetNumParts(); i++)
    {
        Part(i).RemoveFromSimulation(simulation);
    }

    for (i = 0; i < GetNumJoints(); i++)
    {
        JointedPair(i).RemoveFromSimulation(simulation);
    }

    for (i = 0; i < GetNumDrives(); i++)
    {
        DrivenPair(i).RemoveFromSimulation(simulation);
    }
}

/**
  \brief Activates the bodies of all the parts of the assembly; it must have been added to a
         simulation.
*/
// 0x8342DA50
void Assembly::Activate()
{
#line 366
    rwASSERTM(Part(0).GetBody(), ("Assembly must be added to simulation."));
    for (unsigned int i = 0; i < GetNumParts(); i++)
    {
        Part(i).Activate();
    }
}

/**
  \brief Freezes the bodies of all the parts of the assembly; it must have been added to a
         simulation.
*/
// 0x8342DB18
void Assembly::Freeze()
{
#line 384
    rwASSERTM(Part(0).GetBody(), ("Assembly must be added to simulation."));
    for (unsigned int i = 0; i < GetNumParts(); i++)
    {
        Part(i).Freeze();
    }
}

/**
  \brief Unfixes the assembly for writing to an arena: its definition and culling table become
         arena ids, its parts, joints and drives are unfixed, and its list pointers become offsets
         from the assembly.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x8342F880
rw::core::arena::SizeAndAlignment *Assembly::DoUnfix(rw::core::arena::SizeAndAlignment *offset)
{
    unsigned int i;

#line 403
    rwASSERT(offset != NULL);

    // An assembly in an arena must have a definition (it is initialized from one), whose id is
    // stored.
    rwASSERT(m_definition);
    offset->iterator->m_arena->ReplaceObjectWithId(m_definition);

    for (i = 0; i < GetNumParts(); i++)
    {
        rw::physics::Part::Unfix(&m_partList[i], offset);
    }

    for (i = 0; i < GetNumJoints(); i++)
    {
        rw::physics::JointedPair::Unfix(&m_jointList[i], offset);
    }

    for (i = 0; i < GetNumDrives(); i++)
    {
        rw::physics::DrivenPair::Unfix(&m_driveList[i], offset);
    }

    m_partList = rw::RwPtrSubtractBasePtr(m_partList, this);
    m_jointList = rw::RwPtrSubtractBasePtr(m_jointList, this);
    m_driveList = rw::RwPtrSubtractBasePtr(m_driveList, this);

    offset->iterator->m_arena->ReplaceObjectWithId(m_cullingTable);

    return offset;
}

/**
  \brief Refixes an unfixed assembly after writing it to an arena.
  \param offset    The refix offset.
  \param iterator  The arena iterator.
*/
// 0x8342FA28
void Assembly::DoRefix(void *offset, rw::core::arena::ArenaIterator *iterator)
{
    unsigned int i;

#line 461
    rwASSERT(offset != NULL);

    iterator->m_arena->ReplaceIdWithObject(m_definition);

    m_partList = rw::RwPtrAddBasePtr(m_partList, this);
    m_jointList = rw::RwPtrAddBasePtr(m_jointList, this);
    m_driveList = rw::RwPtrAddBasePtr(m_driveList, this);

    for (i = 0; i < GetNumParts(); i++)
    {
        rw::physics::Part::Refix(&m_partList[i], offset, iterator);
    }

    for (i = 0; i < GetNumJoints(); i++)
    {
        rw::physics::JointedPair::Refix(&m_jointList[i], offset, iterator);
    }

    for (i = 0; i < GetNumDrives(); i++)
    {
        rw::physics::DrivenPair::Refix(&m_driveList[i], offset, iterator);
    }

    iterator->m_arena->ReplaceIdWithObject(m_cullingTable);
}

/**
  \brief Fixes up an assembly loaded from an arena: its definition and culling table pointers,
         its list pointers, and its parts, joints and drives.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x8342FB88
unsigned int Assembly::DoFixup(rw::core::arena::ArenaIterator *iterator)
{
    unsigned int i;

    iterator->m_arena->ReplaceIdWithObject(m_definition);

    m_partList = rw::RwPtrAddBasePtr(m_partList, this);
    m_jointList = rw::RwPtrAddBasePtr(m_jointList, this);
    m_driveList = rw::RwPtrAddBasePtr(m_driveList, this);

    for (i = 0; i < GetNumParts(); i++)
    {
        rw::physics::Part::Fixup(&m_partList[i], iterator);
    }

    for (i = 0; i < GetNumJoints(); i++)
    {
        rw::physics::JointedPair::Fixup(&m_jointList[i], iterator);
    }

    for (i = 0; i < GetNumDrives(); i++)
    {
        rw::physics::DrivenPair::Fixup(&m_driveList[i], iterator);
    }

    iterator->m_arena->ReplaceIdWithObject(m_cullingTable);

    return 1;
}

/**
  \brief Arena unfix callback of an assembly.
  \param ptr     The assembly.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x8342FC98
rw::core::arena::SizeAndAlignment *Assembly::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 569
    rwASSERT((ptr != NULL) && (offset != NULL));
    return static_cast<Assembly *>(ptr)->DoUnfix(offset);
}

/**
  \brief Arena refix callback of an assembly.
  \param ptr       The assembly.
  \param offset    The refix offset.
  \param iterator  The arena iterator.
*/
// 0x8342FD28
void Assembly::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
#line 583
    rwASSERT((ptr != NULL) && (offset != NULL));
    static_cast<Assembly *>(ptr)->DoRefix(offset, iterator);
}

/**
  \brief Arena fixup callback of an assembly.
  \param ptr       The assembly.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x8342FDA8
unsigned int Assembly::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 599
    rwASSERT((ptr != NULL));
    return static_cast<Assembly *>(ptr)->DoFixup(iterator);
}

} // namespace physics
} // namespace rw
