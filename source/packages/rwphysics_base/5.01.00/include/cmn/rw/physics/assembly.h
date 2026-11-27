// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Assembly: a run-time group of parts with the joints and drives connecting them.
///
/// Written as the reference (rwphysics_parts 6.08 assembly.h) where this version matches. The
/// #line directives give the asserts the line numbers the binary passes (their places in the
/// original header).

#ifndef RW_PHYSICS_ASSEMBLY_H
#define RW_PHYSICS_ASSEMBLY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"
#include "rw/core/debug/debug.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/bittable/bittable.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/part.h"
#include "rw/physics/jointedpair.h"
#include "rw/physics/drivenpair.h"

/// Alignment of an assembly (Assembly::GetResourceDescriptor).
#define RWPASSEMBLYALIGNMENT 16

namespace rw {
namespace physics {

class Part;
class Simulation;

/**
A run-time assembly: parts, the jointed pairs and driven pairs connecting them, and the culling
table that switches off collisions between parts of the assembly. Created from an
AssemblyDefinition (Initialize) and added to a simulation as a whole (AddToSimulation).
*/
class Assembly
{
protected:
    const rw::BitTable *m_cullingTable;
    const AssemblyDefinition *m_definition;
    rw::physics::Part *m_partList;
    rw::physics::JointedPair *m_jointList;
    rw::physics::DrivenPair *m_driveList;
    unsigned int m_worldIndex;
    unsigned int m_groupID;
    unsigned int m_numParts;
    unsigned int m_numJoints;
    unsigned int m_numDrives;
    void *m_userData;

private:
    Assembly();

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const unsigned int nParts, const unsigned int nJoints, const unsigned int nDrives);

    /**
      \brief Get the resource requirements for an assembly object.
      \param def  The definition the assembly will be initialized from.
      \return     The resource descriptor for its part, joint and drive counts.
    */
    // 0x82D12CD8
    static rw::ResourceDescriptor GetResourceDescriptor(const AssemblyDefinition &def)
    {
        return GetResourceDescriptor(def.GetNumParts(), def.GetNumJoints(), def.GetNumDrives());
    }

protected:
    static Assembly *Initialize(const rw::Resource &resource, unsigned int &dataOffset, unsigned int numParts, unsigned int numJoints, unsigned int numDrives);

public:
    static Assembly *Initialize(const rw::Resource &resource, const AssemblyDefinition &def);

protected:
    void InitializeDataBlockPointers(unsigned int &dataOffset, const unsigned int numParts, const unsigned int numJoints, const unsigned int numDrives);

    void InitializeComponentsFromDefinition();

public:
    // 0x82D07FE8
    void Release()
    {
    }

    const AssemblyDefinition *Definition() const;

    // 0x82D07FF0
    const unsigned int GetWorldIndex() const
    {
        return m_worldIndex;
    }

    // 0x83440918
    void SetWorldIndex(unsigned int index)
    {
        m_worldIndex = index;
    }

    // 0x82A5FEE8
    unsigned int GetNumParts() const
    {
        return m_numParts;
    }

    /**
      \brief Access a part of the assembly.
      \param index  The index of the part.
      \return       A reference to the part.
    */
    // 0x82A5FEF8
    rw::physics::Part &Part(unsigned int index) const
    {
#line 194
        rwASSERT(index < m_numParts);
        return m_partList[index];
    }

    // 0x82D08000
    unsigned int GetNumJoints() const
    {
        return m_numJoints;
    }

    const rw::physics::JointedPair &JointedPair(unsigned int) const;

    /**
      \brief Access a jointed pair of the assembly.
      \param index  The index of the joint.
      \return       A reference to the jointed pair.
    */
    // 0x82D08010
    rw::physics::JointedPair &JointedPair(unsigned int index)
    {
#line 226
        rwASSERT(index < m_numJoints);
        return m_jointList[index];
    }

    // 0x8342D850
    unsigned int GetNumDrives() const
    {
        return m_numDrives;
    }

    const rw::physics::DrivenPair &DrivenPair(unsigned int) const;

    /**
      \brief Access a driven pair of the assembly.
      \param index  The index of the drive.
      \return       A reference to the driven pair.
    */
    // 0x8342D858
    rw::physics::DrivenPair &DrivenPair(unsigned int index)
    {
#line 276
        rwASSERT(index < m_numDrives);
        return m_driveList[index];
    }

    // 0x82AC9A00
    int GetGroup() const
    {
        return m_groupID;
    }

    // 0x82A5FFB8
    void SetGroup(unsigned int group)
    {
        m_groupID = group;
    }

    unsigned int AddToSimulation(Simulation *simulation, const BodyState state);

    void RemoveFromSimulation(Simulation *simulation);

    void Activate();

    void Freeze();

    // 0x83440920
    const rw::BitTable *GetCullingTable() const
    {
        return m_cullingTable;
    }

    /**
      \brief Set the culling table for collisions between the parts of the assembly.
      \param table  The culling table (at least m_numParts rows and columns), or NULL for no culling.
    */
    // 0x82D8D7F8
    void SetCullingTable(rw::BitTable *table)
    {
#line 388
        rwASSERTM(!table || table->GetRowCount()>=m_numParts && table->GetColumnCount()>=m_numParts,
                  ("BitTable size is too small.  Number of parts = %d.", m_numParts));
        m_cullingTable = table;
    }

    void SetUserData(void *);

    void *GetUserData() const;

protected:
    rw::core::arena::SizeAndAlignment *DoUnfix(rw::core::arena::SizeAndAlignment *offset);

    void DoRefix(void *offset, rw::core::arena::ArenaIterator *iterator);

    unsigned int DoFixup(rw::core::arena::ArenaIterator *iterator);

public:
    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    /**
      \brief Register the arena callback that fixes up a loaded assembly.
    */
    // 0x8342FF40
    static void RegisterArenaReadCallbacks()
    {
        rw::core::arena::ArenaTypeRegGetType(OBJECTTYPE_ASSEMBLY)->fixupCB = Assembly::Fixup;
    }

    /**
      \brief Register the arena callbacks that unfix and refix an assembly written to an arena.
    */
    // 0x8342FF78
    static void RegisterArenaWriteCallbacks()
    {
        rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(OBJECTTYPE_ASSEMBLY);
        typeReg->unfixCB = Assembly::Unfix;
        typeReg->refixCB = Assembly::Refix;
    }
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_ASSEMBLY_H
