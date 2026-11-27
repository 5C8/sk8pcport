// (c) Electronic Arts. All Rights Reserved.
/// \file
/// DrivenPair: initialization of a drive between two parts in its resource, and the arena
/// callbacks that unfix, refix and fix up its pointers (parts and drive).
///
/// The #line directives put the assertions on the lines of the original source (they pass
/// __LINE__).

#include "rw/core/arena/arena.h"
#include "rw/physics/drivenpair.h"
#include "rw/physics/part.h"

#include <new>

namespace rw {
namespace physics {

/**
  \brief Initializes a driven pair in the given memory; the drive itself is created when the pair
         is added to a simulation.
  \param resource         Memory of the size and alignment GetResourceDescriptor gives.
  \param parent           The part on the parent side of the driven pair.
  \param child            The part on the child side of the driven pair.
  \param dyn              The drive dynamics.
  \param bodySpaceFrames  The drive frames mapping from drive space to the parent and child body
                          spaces.
  \return                 The driven pair.
*/
// 0x8343BE00
DrivenPair *DrivenPair::Initialize(const rw::Resource &resource, const Part *parent, const Part *child, const rw::physics::DriveDynamics &dyn, const DriveFrames &bodySpaceFrames)
{
    DrivenPair *drivenPair = new (resource.GetMemoryResource()) DrivenPair();

    drivenPair->m_parent = const_cast<Part *>(parent);
    drivenPair->m_child = const_cast<Part *>(child);
    drivenPair->m_dynamics = dyn;
    drivenPair->m_frames = bodySpaceFrames;

    return drivenPair;
}

/**
  \brief Arena unfix callback: replaces the pointers of a driven pair with the arena ids of the
         objects.
  \param ptr     The driven pair.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x8343E160
rw::core::arena::SizeAndAlignment *DrivenPair::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 63
    rwASSERT((ptr != NULL) && (offset != NULL));
    DrivenPair *drivenPair = static_cast<DrivenPair *>(ptr);
    offset->iterator->m_arena->ReplaceObjectWithId(drivenPair->m_parent);
    offset->iterator->m_arena->ReplaceObjectWithId(drivenPair->m_child);
    offset->iterator->m_arena->ReplaceObjectWithId(drivenPair->m_drive);
    return offset;
}

/**
  \brief Arena refix callback: replaces the ids in an unfixed driven pair with the objects'
         addresses again.
  \param ptr       The driven pair.
  \param offset    The refix offset.
  \param iterator  The arena iterator.
*/
// 0x8343E228
void DrivenPair::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
#line 87
    rwASSERT((ptr != NULL) && (offset != NULL));
    DrivenPair *drivenPair = static_cast<DrivenPair *>(ptr);
    iterator->m_arena->ReplaceIdWithObject(drivenPair->m_parent);
    iterator->m_arena->ReplaceIdWithObject(drivenPair->m_child);
    iterator->m_arena->ReplaceIdWithObject(drivenPair->m_drive);
}

/**
  \brief Arena fixup callback: replaces the ids in a loaded driven pair with the objects'
         addresses.
  \param ptr       The driven pair.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x8343E2D8
unsigned int DrivenPair::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 111
    rwASSERT(ptr != NULL);
    DrivenPair *drivenPair = static_cast<DrivenPair *>(ptr);
    iterator->m_arena->ReplaceIdWithObject(drivenPair->m_parent);
    iterator->m_arena->ReplaceIdWithObject(drivenPair->m_child);
    iterator->m_arena->ReplaceIdWithObject(drivenPair->m_drive);
    return 1;
}

} // namespace physics
} // namespace rw
