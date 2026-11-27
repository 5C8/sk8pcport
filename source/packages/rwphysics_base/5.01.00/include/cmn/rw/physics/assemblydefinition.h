// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AssemblyDefinition: the data an Assembly is created from (part definitions, joint limits and
/// frames, drive dynamics and frames, the part pairs they connect, a part culling table and hashed
/// part names), in one block of memory.
///
/// Written as the reference (rwphysics_parts 6.08 assemblydefinition.h) where this version matches.
/// The #line directives give the asserts the line numbers the binary passes (their places in the
/// original header).

#ifndef RW_PHYSICS_ASSEMBLYDEFINITION_H
#define RW_PHYSICS_ASSEMBLYDEFINITION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/arena/typereg.h"
#include "rw/core/bittable/bittable.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/physics/drivedynamics.h"
#include "rw/physics/driveframes.h"
#include "rw/physics/jointframes.h"
#include "rw/physics/jointlimits.h"
#include "rw/physics/partdefinition.h"

/// Alignment of an assembly definition (AssemblyDefinition::GetResourceDescriptor).
#define RWPASSEMBLYDEFINITIONALIGNMENT 16

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core

namespace physics {

class DriveDynamics;
class DriveFrames;
class JointFrames;
class JointLimits;
class PartDefinition;

/// Definition of an assembly: the definitions of its parts, and of the joints and drives between
/// pairs of them, in one block of memory (InitializeMemoryLayout sets the array pointers; arena
/// object type OBJECTTYPE_ASSEMBLYDEFINITION).
class AssemblyDefinition
{
public:
    /// Indices of the parent and child parts a joint or drive connects.
    class PartPair
    {
        int m_parentIndex;
        int m_childIndex;

    public:
        PartPair();

        // 0x8342CF78
        int GetParent() const
        {
            return m_parentIndex;
        }

        // 0x8342CF80
        int GetChild() const
        {
            return m_childIndex;
        }

        // 0x82D70778
        void SetParent(int index)
        {
            m_parentIndex = index;
        }

        // 0x82D70788
        void SetChild(int index)
        {
            m_childIndex = index;
        }

        // 0x8342CF88
        void EndianSwap()
        {
        }
    };

protected:
    PartDefinition *m_partDef;
    unsigned int m_numParts;
    unsigned int m_numJoints;
    JointLimits *m_jointLimits;
    JointFrames *m_jointFrames;
    AssemblyDefinition::PartPair *m_jointParts;
    unsigned int m_numDrives;
    DriveDynamics *m_driveDynamics;
    DriveFrames *m_driveFrames;
    AssemblyDefinition::PartPair *m_driveParts;
    rw::BitTable *m_cullingTable;
    unsigned int *m_hashedPartNames;

private:
    AssemblyDefinition();

public:
    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int nParts, unsigned int nJoints, unsigned int nDrives);

    static AssemblyDefinition *Initialize(const rw::Resource &resource, unsigned int nParts, unsigned int nJoints, unsigned int nDrives);

    void InitializeMemoryLayout();

    // 0x82B54528
    void Release()
    {
    }

    // 0x82A5FCA8
    unsigned int GetNumParts() const
    {
        return m_numParts;
    }

    // 0x82A5FDC8
    const PartDefinition &PartDef(unsigned int index) const
    {
#line 255
        rwASSERT(m_partDef);
        rwASSERT(m_numParts && index < m_numParts);
        return m_partDef[index];
    }

    // 0x82A5FCB8
    PartDefinition &PartDef(unsigned int index)
    {
#line 238
        rwASSERT(m_partDef);
        rwASSERT(m_numParts && index < m_numParts);
        return m_partDef[index];
    }

    // 0x82D07FC8
    unsigned int GetNumJoints() const
    {
        return m_numJoints;
    }

    // 0x8342CF90
    const rw::physics::JointLimits &JointLimits(unsigned int index) const
    {
#line 302
        rwASSERT(m_numJoints && index < m_numJoints);
        return m_jointLimits[index];
    }

    // 0x82D70798
    rw::physics::JointLimits &JointLimits(unsigned int index)
    {
#line 286
        rwASSERT(m_numJoints && index < m_numJoints);
        return m_jointLimits[index];
    }

    // 0x8342D028
    const JointFrames &BodySpaceJointFrames(unsigned int index) const
    {
#line 336
        rwASSERT(m_numJoints && index < m_numJoints);
        return m_jointFrames[index];
    }

    // 0x82D70858
    JointFrames &BodySpaceJointFrames(unsigned int index)
    {
#line 319
        rwASSERT(m_numJoints && index < m_numJoints);
        return m_jointFrames[index];
    }

    // 0x8342D0C8
    const AssemblyDefinition::PartPair &JointedParts(unsigned int index) const
    {
#line 368
        rwASSERT(m_numJoints && index < m_numJoints);
        return m_jointParts[index];
    }

    // 0x82D70920
    AssemblyDefinition::PartPair &JointedParts(unsigned int index)
    {
#line 352
        rwASSERT(m_numJoints && index < m_numJoints);
        return m_jointParts[index];
    }

    // 0x82D07FD8
    unsigned int GetNumDrives() const
    {
        return m_numDrives;
    }

    // 0x8342D160
    const rw::physics::DriveDynamics &DriveDynamics(unsigned int index) const
    {
#line 415
        rwASSERT(m_numDrives && index < m_numDrives);
        return m_driveDynamics[index];
    }

    rw::physics::DriveDynamics &DriveDynamics(unsigned int);

    // 0x8342D1F8
    const DriveFrames &BodySpaceDriveFrames(unsigned int index) const
    {
#line 449
        rwASSERT(m_numDrives && index < m_numDrives);
        return m_driveFrames[index];
    }

    rw::physics::DriveFrames &BodySpaceDriveFrames(unsigned int);

    // 0x8342D290
    const AssemblyDefinition::PartPair &DrivenParts(unsigned int index) const
    {
#line 480
        rwASSERT(m_numDrives && index < m_numDrives);
        return m_driveParts[index];
    }

    AssemblyDefinition::PartPair &DrivenParts(unsigned int);

    // 0x8342D328
    const rw::BitTable *GetCullingTable() const
    {
        return m_cullingTable;
    }

    // 0x82A5FED8
    void SetCullingTable(rw::BitTable *table)
    {
        m_cullingTable = table;
    }

    unsigned int GetHashedPartName(unsigned int);

    void SetHashedPartName(unsigned int, unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    /**
      \brief Register the arena callback that fixes up a loaded assembly definition.
    */
    // 0x8342F6F8
    static void RegisterArenaReadCallbacks()
    {
        rw::core::arena::ArenaTypeRegGetType(OBJECTTYPE_ASSEMBLYDEFINITION)->fixupCB = AssemblyDefinition::Fixup;
    }

    /**
      \brief Register the arena callbacks that unfix and refix an assembly definition written to an
      arena.
    */
    // 0x8342F730
    static void RegisterArenaWriteCallbacks()
    {
        rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(OBJECTTYPE_ASSEMBLYDEFINITION);
        typeReg->unfixCB = AssemblyDefinition::Unfix;
        typeReg->refixCB = AssemblyDefinition::Refix;
    }
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_ASSEMBLYDEFINITION_H
