// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The jointed pair: the high-level description of a joint between two parts.
///
/// Written as the reference (rwphysics_parts 6.08 jointedpair.h) where this version matches. The
/// #line directives give the asserts the line numbers the binary passes (their places in the
/// original header).

#ifndef RW_PHYSICS_JOINTEDPAIR_H
#define RW_PHYSICS_JOINTEDPAIR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/physics/part.h"
#include "simulation.h"

/// Alignment of a jointed pair (pointer size).
#define RWPJOINTEDPAIRALIGNMENT 4

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core

namespace physics {

class Joint;
class JointFrames;
class JointLimits;
class Part;

/**
A jointed pair is a high-level description of a joint: a persistent constraint between two parts,
with its limits and frames. When it is added to the simulation a low-level Joint is allocated
there (m_joint).
*/
class JointedPair
{
protected:
    Part *m_parent;
    Part *m_child;
    JointFrames *m_frames;
    JointLimits *m_limits;
    Joint *m_joint;

public:
    JointedPair();

    static rw::ResourceDescriptor GetResourceDescriptor(const Part &, const Part &, const JointLimits &, const JointFrames &);

    /**
      \brief Gets the resource requirements of a jointed pair.
    */
    // 0x8342EF68
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(JointedPair), RWPJOINTEDPAIRALIGNMENT);
    }

    static JointedPair *Initialize(const rw::Resource &resource, const Part &parent, const Part &child, const JointLimits &lims, const JointFrames &bodySpaceFrames);

    void Release();

    // 0x82D07BD0
    const Part *GetParent() const
    {
        return m_parent;
    }

    void SetParent(Part *);

    // 0x82D07BE0
    const Part *GetChild() const
    {
        return m_child;
    }

    void SetChild(Part *);

    const JointLimits *GetLimits() const;

    void SetLimits(JointLimits *);

    const JointFrames *GetBodySpaceFrames() const;

    void SetBodySpaceFrames(JointFrames *);

    // 0x82D07BF0
    Joint *GetJoint()
    {
        return m_joint;
    }

    const Joint *GetJoint() const;

    /**
      \brief Adds the jointed pair to a simulation: allocates the low-level joint between the
      parts' bodies there.
      \param stasis  The simulation.
      \return        Non-zero if the joint was allocated.
    */
    // 0x8342DF00
    unsigned int AddToSimulation(Simulation *stasis)
    {
#line 281
        rwASSERT(stasis);
        rwASSERT(m_child);
        rwASSERT(m_parent);
        rwASSERT(m_frames);
        rwASSERT(m_limits);
        rwASSERT(m_parent->GetBody());
        rwASSERT(m_child->GetBody());
        m_joint = stasis->AddJoint(m_parent->GetBody(), m_child->GetBody(), m_frames, m_limits);
        return m_joint != NULL;
    }

    /**
      \brief Removes the jointed pair from a simulation: frees its low-level joint there.
      \param stasis  The simulation.
    */
    // 0x8342D4E8
    void RemoveFromSimulation(Simulation *stasis)
    {
#line 312
        rwASSERT(m_joint);
        rwASSERT(stasis);
        stasis->RemoveJoint(m_joint);
        m_joint = NULL;
    }

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_JOINTEDPAIR_H
