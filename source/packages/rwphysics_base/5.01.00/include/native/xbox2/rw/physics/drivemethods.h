// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The drive of the simulation (rw::physics::Drive), Xbox 360 version: a motor between a parent
/// and a child rigid body, kept in the simulation's doubly linked drive lists.
///
/// On this platform a link value (m_right, m_left, m_bodyA, m_bodyB) is the address of the object
/// it refers to (AddressFromOffset / OffsetFromAddress convert). The #line directives give the
/// asserts the line numbers the binary passes (their places in the original header).

#ifndef RW_PHYSICS_DRIVEMETHODS_H
#define RW_PHYSICS_DRIVEMETHODS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"

/// Alignment of a drive.
#define RWPDRIVEALIGNMENT 4

namespace rw {
namespace physics {

class DriveDynamics;
class DriveFrames;
class RigidBody;
class Simulation;

/**
A drive of the simulation: the constraint frames (DriveFrames) and drive dynamics (DriveDynamics)
acting between a parent body (m_bodyB) and a child body (m_bodyA), with a user tag, the spy
(diagnostic) index, and the right/left links of the drive list it is in.
*/
class Drive
{
    DriveFrames *m_skel;
    DriveDynamics *m_crtl;
    int m_right;
    int m_left;
    int m_bodyA;
    int m_bodyB;
    unsigned int m_tag;
    unsigned int m_spy;

    // The simulation links, moves and initializes them through the private members.
    friend class Simulation;

public:
    Drive();

    ~Drive();

    /**
      \brief Gets the resource requirements of a drive.
      \return The size and alignment of a drive.
    */
    // 0x83434B30
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(Drive), RWPDRIVEALIGNMENT);
    }

    /**
      \brief Gets a drive from its link value (on this platform the link is the address).
      \param off  The link value.
    */
    // 0x82D07058
    static Drive *AddressFromOffset(Simulation *, const int off)
    {
        return reinterpret_cast<Drive *>(off);
    }

    /**
      \brief Gets the link value of this drive (its address).
    */
    // 0x83430610
    int OffsetFromAddress() const
    {
        return reinterpret_cast<int>(this);
    }

    // 0x83433AB8
    RigidBody *GetParent() const
    {
        return reinterpret_cast<RigidBody *>(m_bodyB);
    }

    // 0x83433AC0
    RigidBody *GetChild() const
    {
        return reinterpret_cast<RigidBody *>(m_bodyA);
    }

    // 0x82D07068
    DriveFrames *GetFrames() const
    {
        return m_skel;
    }

    // 0x83430618
    DriveDynamics *GetDynamics() const
    {
        return m_crtl;
    }

    // 0x83430620
    unsigned int GetTag() const
    {
        return m_tag;
    }

    // 0x83430628
    unsigned int GetSpy() const
    {
        return m_spy;
    }

    void SetParent(RigidBody *);

    void SetChild(RigidBody *);

    void SetFrames(DriveFrames *);

    void SetDynamics(DriveDynamics *);

    void SetTag(const unsigned int);

    void SetSpy(const unsigned int);

    // 0x82D07078
    Drive *GetRight() const
    {
        return reinterpret_cast<Drive *>(m_right);
    }

private:
    // 0x83430630
    Drive *GetLeft() const
    {
        return reinterpret_cast<Drive *>(m_left);
    }

    // 0x83430638
    void SetRight(Drive *ri)
    {
#line 526
        rwASSERTM(ri, ("Corrupted right link submitted to the drive chaining process"));
        m_right = reinterpret_cast<int>(ri);
    }

    // 0x834306D8
    void SetLeft(Drive *le)
    {
#line 555
        rwASSERTM(le, ("Corrupted left link submitted to the drive chaining process"));
        m_left = reinterpret_cast<int>(le);
    }

    /**
      \brief Moves the drive from its list to the list of src, linking it in just before src.
      \param src  The anchor of the destination list.
    */
    // 0x83430778
    void Move(Drive *src)
    {
#line 584
        rwASSERTM(src, ("Corrupted drive anchor submitted to the list migration process"));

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
      \brief Sets up the drive between two bodies; the tag is left as it is and the spy cleared.
      \param pa  The parent rigid body.
      \param ch  The child rigid body.
      \param sk  The constraint frames.
      \param dd  The drive dynamics.
    */
    // 0x83433AC8
    void Initialize(RigidBody *pa, RigidBody *ch, DriveFrames *sk, DriveDynamics *dd)
    {
#line 620
        rwASSERTM(sk, ("Invalid constraint frames in drive initialization"));
        rwASSERTM(dd, ("Invalid drive dynamics in drive initialization"));
        rwASSERTM(pa, ("Invalid parent rigid body in drive initialization"));
        rwASSERTM(ch, ("Invalid child rigid body in drive initialization"));
        m_skel = sk;
        m_crtl = dd;
        m_bodyB = reinterpret_cast<int>(pa);
        m_bodyA = reinterpret_cast<int>(ch);
        m_spy = 0;
    }
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_DRIVEMETHODS_H
