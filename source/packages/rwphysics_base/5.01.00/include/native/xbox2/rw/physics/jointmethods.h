// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The joint of the simulation (rw::physics::Joint), Xbox 360 version: a constraint between a
/// parent and a child rigid body, kept in the simulation's doubly linked joint lists.
///
/// On this platform a link value (m_right, m_left, m_bodyA, m_bodyB) is the address of the object
/// it refers to (AddressFromOffset / OffsetFromAddress convert). The #line directives give the
/// asserts the line numbers the binary passes (their places in the original header).

#ifndef RW_PHYSICS_JOINTMETHODS_H
#define RW_PHYSICS_JOINTMETHODS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"

/// Alignment of a joint.
#define RWPJOINTALIGNMENT 4

namespace rw {
namespace physics {

class JointFrames;
class JointLimits;
class RigidBody;
class Simulation;

/**
A joint of the simulation: the joint frames (JointFrames) and joint limits (JointLimits) constraining
a child body (m_bodyA) to a parent body (m_bodyB), with a user tag, the spy (diagnostic) index,
and the right/left links of the joint list it is in.
*/
class Joint
{
    JointFrames *m_skel;
    JointLimits *m_limit;
    int m_right;
    int m_left;
    int m_bodyA;
    int m_bodyB;
    unsigned int m_tag;
    unsigned int m_spy;

    // The simulation links, moves and initializes them through the private members.
    friend class Simulation;

public:
    Joint();

    ~Joint();

    /**
      \brief Gets the resource requirements of a joint.
      \return The size and alignment of a joint.
    */
    // 0x83434AF8
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(Joint), RWPJOINTALIGNMENT);
    }

    /**
      \brief Gets a joint from its link value (on this platform the link is the address).
      \param off  The link value.
    */
    // 0x82D06FD0
    static Joint *AddressFromOffset(Simulation *, const int off)
    {
        return reinterpret_cast<Joint *>(off);
    }

    /**
      \brief Gets the link value of this joint (its address).
    */
    // 0x83430290
    int OffsetFromAddress() const
    {
        return reinterpret_cast<int>(this);
    }

    // 0x83433910
    RigidBody *GetParent() const
    {
        return reinterpret_cast<RigidBody *>(m_bodyB);
    }

    // 0x83433918
    RigidBody *GetChild() const
    {
        return reinterpret_cast<RigidBody *>(m_bodyA);
    }

    // 0x82D06FE0
    JointFrames *GetFrames() const
    {
        return m_skel;
    }

    // 0x83430298
    JointLimits *GetLimits() const
    {
        return m_limit;
    }

    // 0x834302A0
    unsigned int GetTag() const
    {
        return m_tag;
    }

    // 0x834302A8
    unsigned int GetSpy() const
    {
        return m_spy;
    }

    void SetParent(RigidBody *);

    void SetChild(RigidBody *);

    void SetFrames(JointFrames *);

    void SetLimits(JointLimits *);

    void SetTag(const unsigned int);

    void SetSpy(const unsigned int);

    // 0x82D06FF0
    Joint *GetRight() const
    {
        return reinterpret_cast<Joint *>(m_right);
    }

private:
    // 0x834302B0
    Joint *GetLeft() const
    {
        return reinterpret_cast<Joint *>(m_left);
    }

    // 0x834302B8
    void SetRight(Joint *ri)
    {
#line 526
        rwASSERTM(ri, ("Corrupted right link submitted to the joint chaining process"));
        m_right = reinterpret_cast<int>(ri);
    }

    // 0x83430358
    void SetLeft(Joint *le)
    {
#line 555
        rwASSERTM(le, ("Corrupted left link submitted to the joint chaining process"));
        m_left = reinterpret_cast<int>(le);
    }

    /**
      \brief Moves the joint from its list to the list of src, linking it in just before src.
      \param src  The anchor of the destination list.
    */
    // 0x834303F8
    void Move(Joint *src)
    {
#line 584
        rwASSERTM(src, ("Corrupted joint anchor submitted to the list migration process"));

        // Unlink from the current list.
        GetRight()->m_left = m_left;
        GetLeft()->m_right = m_right;

        // Link in between src's left neighbour and src. One chained assignment, as in the binary:
        // src->m_left takes the value read back from the neighbour's m_right (a clrlwi).
        m_right = reinterpret_cast<int>(src);
        m_left = src->m_left;
        src->m_left = src->GetLeft()->m_right = OffsetFromAddress();
    }

    /**
      \brief Sets up the joint between two bodies; the tag is left as it is and the spy cleared.
      \param pa  The parent rigid body.
      \param ch  The child rigid body.
      \param sk  The joint frames.
      \param jl  The joint limits.
    */
    // 0x83433920
    void Initialize(RigidBody *pa, RigidBody *ch, JointFrames *sk, JointLimits *jl)
    {
#line 620
        rwASSERTM(sk, ("Invalid joint frames in joint initialization"));
        rwASSERTM(jl, ("Invalid joint limits in joint initialization"));
        rwASSERTM(pa, ("Invalid parent rigid body in joint initialization"));
        rwASSERTM(ch, ("Invalid child rigid body in joint initialization"));
        m_skel = sk;
        m_limit = jl;
        m_bodyB = reinterpret_cast<int>(pa);
        m_bodyA = reinterpret_cast<int>(ch);
        m_spy = 0;
    }
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_JOINTMETHODS_H
