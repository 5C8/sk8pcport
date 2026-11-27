// (c) Electronic Arts. All Rights Reserved.
/// \file
/// JointedPair: initialization of a joint between two parts in its resource, and the arena
/// callbacks that unfix, refix and fix up its pointers (parts, frames, limits and joint).
///
/// The #line directives put the assertions on the lines of the original source (they pass
/// __LINE__).

#include "rw/core/arena/arena.h"
#include "rw/physics/jointedpair.h"
#include "rw/physics/jointframes.h"
#include "rw/physics/jointlimits.h"
#include "rw/physics/part.h"

namespace rw {
namespace physics {

/**
  \brief Initializes a jointed pair in the given memory; the joint itself is created when the pair
         is added to a simulation.
  \param resource         Memory of the size and alignment GetResourceDescriptor gives.
  \param parent           The parent part.
  \param child            The child part.
  \param lims             The joint limits.
  \param bodySpaceFrames  The joint frames in the bodies' spaces.
  \return                 The jointed pair.
*/
// 0x8343BEB8
JointedPair *JointedPair::Initialize(const rw::Resource &resource, const Part &parent, const Part &child, const JointLimits &lims, const JointFrames &bodySpaceFrames)
{
    JointedPair *jointedPair = static_cast<JointedPair *>(resource.GetMemoryResource());
    jointedPair->m_parent = const_cast<Part *>(&parent);
    jointedPair->m_child = const_cast<Part *>(&child);
    jointedPair->m_limits = const_cast<JointLimits *>(&lims);
    jointedPair->m_frames = const_cast<JointFrames *>(&bodySpaceFrames);
    return jointedPair;
}

/**
  \brief Arena unfix callback: replaces the pointers of a jointed pair with the arena ids of the
         objects.
  \param ptr     The jointed pair.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x8343EBB8
rw::core::arena::SizeAndAlignment *JointedPair::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 66
    rwASSERT((ptr != NULL) && (offset != NULL));
    JointedPair *jointedPair = static_cast<JointedPair *>(ptr);
    offset->iterator->m_arena->ReplaceObjectWithId(jointedPair->m_parent);
    offset->iterator->m_arena->ReplaceObjectWithId(jointedPair->m_child);
    offset->iterator->m_arena->ReplaceObjectWithId(jointedPair->m_frames);
    offset->iterator->m_arena->ReplaceObjectWithId(jointedPair->m_limits);
    offset->iterator->m_arena->ReplaceObjectWithId(jointedPair->m_joint);
    return offset;
}

/**
  \brief Arena refix callback: replaces the ids in an unfixed jointed pair with the objects'
         addresses again.
  \param ptr       The jointed pair.
  \param offset    The refix offset.
  \param iterator  The arena iterator.
*/
// 0x8343ECA8
void JointedPair::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
#line 92
    rwASSERT((ptr != NULL) && (offset != NULL));
    JointedPair *jointedPair = static_cast<JointedPair *>(ptr);
    iterator->m_arena->ReplaceIdWithObject(jointedPair->m_parent);
    iterator->m_arena->ReplaceIdWithObject(jointedPair->m_child);
    iterator->m_arena->ReplaceIdWithObject(jointedPair->m_frames);
    iterator->m_arena->ReplaceIdWithObject(jointedPair->m_limits);
    iterator->m_arena->ReplaceIdWithObject(jointedPair->m_joint);
}

/**
  \brief Arena fixup callback: replaces the ids in a loaded jointed pair with the objects'
         addresses.
  \param ptr       The jointed pair.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x8343ED78
unsigned int JointedPair::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 118
    rwASSERT(ptr != NULL);
    JointedPair *jointedPair = static_cast<JointedPair *>(ptr);
    iterator->m_arena->ReplaceIdWithObject(jointedPair->m_parent);
    iterator->m_arena->ReplaceIdWithObject(jointedPair->m_child);
    iterator->m_arena->ReplaceIdWithObject(jointedPair->m_frames);
    iterator->m_arena->ReplaceIdWithObject(jointedPair->m_limits);
    iterator->m_arena->ReplaceIdWithObject(jointedPair->m_joint);
    return 1;
}

} // namespace physics
} // namespace rw
