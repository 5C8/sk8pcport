// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The driven pair: the high-level description of a drive between two parts.
///
/// Written as the reference (rwphysics_parts 6.08 drivenpair.h) where this version matches. The
/// #line directives give the asserts the line numbers the binary passes (their places in the
/// original header).

#ifndef RW_PHYSICS_DRIVENPAIR_H
#define RW_PHYSICS_DRIVENPAIR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "drivedynamics.h"
#include "driveframes.h"
#include "simulation.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/physics/part.h"

/// Alignment of a driven pair (its drive frames hold vectors).
#define RWPDRIVENPAIRALIGNMENT 16

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core

namespace physics {

class Drive;
class Part;

/**
A driven pair is a high-level description of a drive: a motor or spring between two parts, with its
dynamics and frames. When it is added to the simulation a low-level Drive is allocated there
(m_drive).
*/
class DrivenPair
{
protected:
    Part *m_parent;
    Part *m_child;
    DriveFrames m_frames;
    DriveDynamics m_dynamics;
    Drive *m_drive;

public:
    /**
      \brief Constructs a driven pair with no parts and default dynamics. Initialize is the usual
      way to create one; this is for driven pairs on the stack or in fixed size arrays.
    */
    // 0x8343BDC0
    DrivenPair()
        : m_parent(NULL),
          m_child(NULL),
          m_drive(NULL)
    {
    }

    static rw::ResourceDescriptor GetResourceDescriptor(const Part *, const Part *, const rw::physics::DriveDynamics &, const DriveFrames &);

    /**
      \brief Gets the resource requirements of a driven pair.
    */
    // 0x8342EFA0
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(DrivenPair), RWPDRIVENPAIRALIGNMENT);
    }

    static DrivenPair *Initialize(const rw::Resource &resource, const Part *parent, const Part *child, const rw::physics::DriveDynamics &dyn, const DriveFrames &bodySpaceFrames);

    void Release();

    // 0x83440878
    const Part *GetParent() const
    {
        return m_parent;
    }

    void SetParent(Part *);

    // 0x83440880
    const Part *GetChild() const
    {
        return m_child;
    }

    void SetChild(Part *);

    rw::physics::DriveDynamics &DriveDynamics();

    const rw::physics::DriveDynamics &DriveDynamics() const;

    DriveFrames &BodySpaceFrames();

    const DriveFrames &BodySpaceFrames() const;

    // 0x83440888
    Drive *GetDrive()
    {
        return m_drive;
    }

    const Drive *GetDrive() const;

    /**
      \brief Adds the driven pair to a simulation: allocates the low-level drive between the parts'
      bodies there.
      \param stasis  The simulation.
      \return        Non-zero if the drive was allocated.
    */
    // 0x8342D5B8
    unsigned int AddToSimulation(Simulation *stasis)
    {
#line 325
        rwASSERT(stasis);
        rwASSERT(m_child);
        rwASSERT(m_parent);
        rwASSERT(m_parent->GetBody());
        rwASSERT(m_child->GetBody());
        m_drive = stasis->AddDrive(m_parent->GetBody(), m_child->GetBody(), &m_frames, &m_dynamics);
        return m_drive != NULL;
    }

    /**
      \brief Removes the driven pair from a simulation: frees its low-level drive there.
      \param stasis  The simulation.
    */
    // 0x8342D780
    void RemoveFromSimulation(Simulation *stasis)
    {
#line 354
        rwASSERT(m_drive);
        rwASSERT(stasis);
        stasis->RemoveDrive(m_drive);
        m_drive = NULL;
    }

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    ~DrivenPair();
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_DRIVENPAIR_H
