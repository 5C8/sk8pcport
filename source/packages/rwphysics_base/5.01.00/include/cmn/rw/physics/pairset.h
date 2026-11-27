// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PairSet, the set of pair relationships (overlapping or jointed parts) of a physics world.
///
/// Written as the reference (rwphysics_world 6.01.09 detail/pairset.h) where this version matches;
/// this version has no pair count. The #line directives give the asserts the line numbers the
/// binary passes.

#ifndef RW_PHYSICS_PAIRSET_H
#define RW_PHYSICS_PAIRSET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace physics {

/**
Stores a set of pair relationships between parts, such as overlapping or jointed pairs. LinkParts
creates a pair as two links, one owned by each part and referring to the other; UnlinkPair,
UnlinkParts and UnlinkPart remove them. The pairs of one part are found with a LinkIterator:
\code
    PairSet::LinkIterator it = pairSet->PartLinksBegin(partIndex);
    for (; it != pairSet->PartLinksEnd(); ++it)
    {
        unsigned int otherPartIndex = it.GetOtherPartIndex();
    }
\endcode
*/
class PairSet
{
public:
    /// Steps through the links connecting one part to the parts it is paired with.
    class LinkIterator
    {
        PairSet *m_pairSet;
        unsigned int m_cur;

    public:
        /**
        \brief Constructs an iterator at a link of a pair set.
        \param pairSet    The pair set being iterated.
        \param linkIndex  Index of the current link, or NULL_LINK at the end.
        */
        // 0x82D080D0
        LinkIterator(PairSet *pairSet, unsigned int linkIndex)
        : m_pairSet(pairSet),
              m_cur(linkIndex)
        {
        }

        /**
        \brief Returns the index of the pair the current link belongs to.
        \return Index of the pair.
        */
        // 0x83440008
        unsigned int GetPairIndex()
        {
#line 327
            rwASSERT(IsValid());
            return m_cur >> 1;
        }

        /**
        \brief Returns the index of the other part, the one the current link refers to.
        \return Index of the part.
        */
        // 0x82D08358
        unsigned int GetOtherPartIndex()
        {
            // The two links of a pair are adjacent (2n, 2n+1); the other part owns the partner link.
#line 342
            rwASSERT(IsValid());
            return m_pairSet->m_links[m_cur ^ 1].partIndex;
        }

        /**
        \brief Moves the iterator to the part's next link.
        */
        // 0x82D08230
        PairSet::LinkIterator &operator++()
        {
#line 296
            rwASSERT(IsValid());
            m_cur = m_pairSet->m_links[m_cur].next;
            return *this;
        }

        /**
        \brief Tests the iterator for inequality against another.
        \param other  The other iterator.
        \return       TRUE if not equal.
        */
        // 0x82D08320
        unsigned int operator!=(const PairSet::LinkIterator &other)
        {
            return static_cast<unsigned int>((other.m_pairSet != m_pairSet) || (other.m_cur != m_cur));
        }

    private:
        /**
        \brief Tests whether the iterator references a valid link of a pair set.
        \return TRUE if valid.
        */
        // 0x82D081E0
        unsigned int IsValid()
        {
            return static_cast<unsigned int>((m_pairSet != 0) && m_pairSet->PairIsValid(m_cur >> 1));
        }
    };

    enum
    {
        NULL_PAIR = -1,
        NULL_LINK = -1,
        NULL_PART = -1,
    };

    /// One of the two links of a pair: links are used in pairs, each owned by one of the two parts,
    /// and chained into the owning part's list (or the free list).
    struct Link
    {
        unsigned int partIndex;
        unsigned int flags;
        unsigned int next;
        unsigned int prev;
    };

private:
    PairSet::Link *m_links;
    unsigned int *m_linkLists;
    unsigned int m_maxPairs;
    unsigned int m_maxParts;
    unsigned int m_freePair;

    PairSet();

public:
    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int maxParts, unsigned int maxPairs);

    static PairSet *Initialize(const rw::Resource &resource, unsigned int maxParts, unsigned int maxPairs);

    void Release();

    /**
    \brief Sets the externally defined flags of a pair.
    \param pairIndex  Index of the pair (the slot must hold a valid pair).
    \param flags      The flags.
    */
    // 0x8343FEC8
    void SetPairFlags(unsigned int pairIndex, unsigned int flags)
    {
#line 219
        rwASSERT(PairIsValid(pairIndex));
        m_links[pairIndex << 1].flags = flags;
    }

    /**
    \brief Returns the externally defined flags of a pair.
    \param pairIndex  Index of the pair (the slot must hold a valid pair).
    \return           The flags.
    */
    // 0x8343FF60
    unsigned int GetPairFlags(unsigned int pairIndex) const
    {
#line 237
        rwASSERT(PairIsValid(pairIndex));
        return m_links[pairIndex << 1].flags;
    }

    unsigned int LinkParts(unsigned int partIndex0, unsigned int partIndex1, unsigned int flags);

    void UnlinkParts(unsigned int partIndex0, unsigned int partIndex1);

    void UnlinkPair(unsigned int pairIndex);

    unsigned int UnlinkPart(unsigned int partIndex);

    void ClearAll();

    /**
    \brief Returns an iterator over the links owned by a part, at the beginning of its list.
    \param partIndex  Index of the part.
    \return           Iterator at the beginning of the list.
    */
    // 0x82D08118
    PairSet::LinkIterator PartLinksBegin(unsigned int partIndex)
    {
#line 256
        rwASSERT(partIndex < m_maxParts);
        return LinkIterator(this, m_linkLists[partIndex]);
    }

    /**
    \brief Returns the terminal iterator for iterating over the links of a part.
    \return Iterator at the end of the list.
    */
    // 0x82D081C8
    PairSet::LinkIterator PartLinksEnd()
    {
        return LinkIterator(this, static_cast<unsigned int>(NULL_LINK));
    }

    /**
    \brief Tests whether a pair index refers to a pair in use (not in the free list).
    \param pairIndex  Index of the pair.
    \return           TRUE if the pair is valid.
    */
    // 0x82D080E0
    unsigned int PairIsValid(unsigned int pairIndex) const
    {
        return static_cast<unsigned int>((pairIndex < m_maxPairs) && (m_links[pairIndex << 1].partIndex != NULL_PART));
    }

private:
    void InitializeLink(unsigned int linkIndex, unsigned int partIndex);

    void ReleaseLink(unsigned int linkIndex);
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_PAIRSET_H
