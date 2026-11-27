// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The pair: two parts that may collide, produced by the far-field collision and submitted to the
/// contact generator.
///
/// Written as the reference (rwphysics_parts 6.08 pair.h) where this version matches. The #line
/// directive gives the asserts the line numbers the binary passes (their places in the original
/// header).

#ifndef RW_PHYSICS_PAIR_H
#define RW_PHYSICS_PAIR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"

/// Alignment of a pair (pointer size).
#define RWP_PAIR_ALIGNMENT 4

namespace rw {
namespace physics {

class Part;

/**
A pair of parts that can potentially collide. Pairs are produced by the far-field collision
process and submitted to the contact generator, which may use the index and flags to cache data
per pair.
*/
class Pair
{
    Part *m_partA;
    Part *m_partB;
    unsigned int m_index;
    unsigned int m_flags;

public:
    Pair();

    /**
      \brief Gets the resource requirements of a pair.
    */
    // 0x8343C920
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(Pair), RWP_PAIR_ALIGNMENT);
    }

    /**
      \brief Sets the two parts of the pair.
      \param pa  The first part (A).
      \param pb  The second part (B).
    */
    // 0x82D07C00
    void SetParts(Part *pa, Part *pb)
    {
#line 119
        rwASSERT(pa);
        rwASSERT(pb);
        m_partA = pa;
        m_partB = pb;
    }

    // 0x82D07CF0
    Part *GetPartA() const
    {
        return m_partA;
    }

    // 0x82D07D00
    Part *GetPartB() const
    {
        return m_partB;
    }

    /// Sets the PairFlags of the pair (PAIR_NEW marks a pair submitted for the first time).
    // 0x82D07D10
    void SetFlags(unsigned int flags)
    {
        m_flags = flags;
    }

    // 0x82D07D20
    unsigned int GetFlags() const
    {
        return m_flags;
    }

    /// Sets the index of the pair in the higher-level physics management (used for caching).
    // 0x82D07D30
    void SetIndex(unsigned int index)
    {
        m_index = index;
    }

    // 0x83439BD8
    unsigned int GetIndex() const
    {
        return m_index;
    }
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_PAIR_H
