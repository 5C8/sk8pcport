// (c) Electronic Arts. All Rights Reserved.
/// \file
/// PairSet: dynamic management of a set of links between pairs of parts (overlapping or jointed).
///
/// Written as the reference (rwphysics_world 6.01.09 pairset.cpp) where this version matches: this
/// version keeps no pair count. The functions sit on the lines of the original source (the
/// assertions pass __LINE__).
#include <new>
#include "eabase/eabase.h"
#include "rw/core/debug/debug.h"
#include "rw/math/fpu/constants.h"
#include "rw/physics/pairset.h"
namespace rw {
namespace physics {

/// Takes count objects of type from mem at byte offset i (the next free byte), as a type pointer,
/// and advances i past them.
#define rwp_SUBALLOC(mem, i, type, count) reinterpret_cast<type *> \
    (reinterpret_cast<char *>(mem) + (i)); (i) += (count) * sizeof(type)

/// Alignment of the memory of a PairSet.
#define rwpPAIRSET_ALIGNMENT 4

/**
  \brief Resources required for a PairSet object.
  \param maxParts  Maximum number of parts to maintain pairs for.
  \param maxPairs  Maximum number of pairs.
  \return          Resource descriptor for the PairSet.
*/











// 0x83443B20
rw::ResourceDescriptor PairSet::GetResourceDescriptor(unsigned int maxParts, unsigned int maxPairs)
{
    unsigned int size;

    size = sizeof(PairSet);

    // m_links: two links per pair (links 2 * i and 2 * i + 1 belong to pair i, the first one
    // owned by partIndex0 and the second by partIndex1)
    size += sizeof(PairSet::Link) * 2 * maxPairs;

    // m_linkLists: the first link of each part's list of links (NULL_LINK when the part is in no
    // pair)

    size += sizeof(unsigned int) * maxParts;
    return rw::ResourceDescriptor(size, rwpPAIRSET_ALIGNMENT);
}

/**
  \brief Initializes a PairSet object in the given resource.
  \param resource  Memory of the size and alignment GetResourceDescriptor gives.
  \param maxParts  Maximum number of parts to maintain pairs for.
  \param maxPairs  Maximum number of pairs.
  \return          Pointer to the PairSet, all pairs free.
*/


// 0x83443B68
PairSet *PairSet::Initialize(const rw::Resource &resource, unsigned int maxParts, unsigned int maxPairs)
{
    void *mem = resource.GetMemoryResource();


    rwASSERTALIGN(mem, GetResourceDescriptor(maxParts, maxPairs).GetAlignment());

    unsigned int memUsed = 0;
    PairSet *pairSet = rwp_SUBALLOC(mem, memUsed, PairSet, 1);
    pairSet->m_links = rwp_SUBALLOC(mem, memUsed, PairSet::Link, 2 * maxPairs);
    pairSet->m_linkLists = rwp_SUBALLOC(mem, memUsed, unsigned int, maxParts);

    rwASSERT(memUsed == GetResourceDescriptor(maxParts, maxPairs).GetSize());

    pairSet->m_maxPairs = maxPairs;
    pairSet->m_maxParts = maxParts;

    pairSet->ClearAll();

    return pairSet;
}

/**
  \brief Releases a PairSet object (nothing to do: it lives in the caller's resource).
*/



// 0x834400B0
void PairSet::Release()
{


}

/**
  \brief Clears all link pairs that have been created in the PairSet.

  This returns the PairSet to the state it is in after initialization: every pair on the free
  list (chained through the first link of each pair) and every part's list empty.
*/







// 0x834400B8
void PairSet::ClearAll()
{
    unsigned int i;


    // The free list runs through the pairs in order.
    if (m_maxPairs > 0)
    {
        m_freePair = 0;
        for (i = 0; i < m_maxPairs; ++i)
        {
            Link *link = &m_links[i << 1];
            link->partIndex = static_cast<unsigned int>(NULL_PART);
            link->next = i + 1;
        }

        m_links[2 * (m_maxPairs - 1)].next = static_cast<unsigned int>(NULL_PAIR);
    }
    else
    {
        m_freePair = static_cast<unsigned int>(NULL_PAIR);
    }

    for (i = 0; i < m_maxParts; ++i)
    {
        m_linkLists[i] = static_cast<unsigned int>(NULL_LINK);
    }


}

/**
  \internal
  \brief Initializes a link for a given part and inserts it at the head of the list of links owned
         by that part.
  \param linkIndex  Index of the link.
  \param partIndex  Index of the part.
*/



// 0x83440158
inline void PairSet::InitializeLink(unsigned int linkIndex, unsigned int partIndex)
{

    rwASSERT(linkIndex < (2*m_maxPairs));
    rwASSERT(partIndex < m_maxParts);

    Link &link = m_links[linkIndex];
    link.partIndex = partIndex;
    link.flags = 0;
    link.prev = static_cast<unsigned int>(NULL_LINK);
    link.next = m_linkLists[partIndex];
    if (link.next != static_cast<unsigned int>(NULL_LINK))
    {
        rwASSERT(m_links[link.next].prev == static_cast<uint32_t>(NULL_LINK));
        m_links[link.next].prev = linkIndex;
    }
    m_linkLists[partIndex] = linkIndex;


}

/**
  \internal
  \brief Releases a link: removes it from the list of links owned by its part.
  \param linkIndex  Index of the link.
*/





// 0x834402C8
inline void PairSet::ReleaseLink(unsigned int linkIndex)
{

    rwASSERT(linkIndex < (2*m_maxPairs));

    Link &link = m_links[linkIndex];

    if (link.prev == static_cast<unsigned int>(NULL_LINK))
    {
        // The link is the first in its part's list.
        rwASSERT(link.partIndex < m_maxParts);
        m_linkLists[link.partIndex] = link.next;
    }
    else
    {
        m_links[link.prev].next = link.next;
    }

    if (link.next != static_cast<unsigned int>(NULL_LINK))
    {
        m_links[link.next].prev = link.prev;
    }


}

/**
  \brief Creates a pair of links to connect up two parts.
  \param partIndex0  First part index.
  \param partIndex1  Second part index.
  \param flags       Externally defined flags for the pair.
  \return            Index of the pair (NULL_PAIR when all pairs are already in use).
*/



// 0x834403F0
unsigned int PairSet::LinkParts(unsigned int partIndex0, unsigned int partIndex1, unsigned int flags)
{

    rwASSERT(partIndex0 < m_maxParts);
    rwASSERT(partIndex1 < m_maxParts);

    if (NULL_PAIR == m_freePair)
    {
        return static_cast<unsigned int>(NULL_PAIR);
    }

    unsigned int pairIndex = m_freePair;
    rwASSERT(pairIndex < m_maxPairs);
    unsigned int linkIndex = 2 * pairIndex;

    m_freePair = m_links[linkIndex].next;

    rwASSERT((m_freePair == NULL_PAIR) || ((m_freePair < m_maxPairs) && (m_links[2*m_freePair].partIndex == NULL_PART)));

    InitializeLink(linkIndex, partIndex0);
    InitializeLink(linkIndex + 1, partIndex1);

    m_links[linkIndex].flags = flags;

    return pairIndex;
}

/**
  \brief Removes the links of a pair, which must exist in the PairSet, and puts the pair on the
         free list.
  \param pairIndex  Index of the pair to be removed.
*/



// 0x834405A8
inline void PairSet::UnlinkPair(unsigned int pairIndex)
{

    rwASSERT(PairIsValid(pairIndex));

    unsigned int linkIndex = 2 * pairIndex;

    ReleaseLink(linkIndex);
    ReleaseLink(linkIndex + 1);

    m_links[linkIndex].next = m_freePair;
    m_links[linkIndex].partIndex = static_cast<unsigned int>(NULL_PART);
    m_freePair = pairIndex;


}

/**
  \brief Removes the links connecting a specific pair of parts. The pair must exist in the PairSet.
  \param partIndex0  First part index.
  \param partIndex1  Second part index.
*/




// 0x83440668
void PairSet::UnlinkParts(unsigned int partIndex0, unsigned int partIndex1)
{

    rwASSERT(partIndex0 < m_maxParts);
    rwASSERT(partIndex1 < m_maxParts);

    // Search partIndex0's links for one whose partner link (index ^ 1) belongs to partIndex1.
    unsigned int link;
    for (link = m_linkLists[partIndex0]; link != static_cast<unsigned int>(NULL_LINK); link = m_links[link].next)
    {
        if (m_links[link ^ 1].partIndex == partIndex1)
        {
            break;
        }
    }

    rwASSERTM(link != static_cast<uint32_t>(NULL_LINK), ("Pair not found in set."));

    unsigned int pairIndex = link >> 1;
    UnlinkPair(pairIndex);


}

/**
  \brief Removes all pairs of a part.
  \param partIndex  Index of the part.
  \return           Number of pairs removed.
*/



// 0x834407B8
unsigned int PairSet::UnlinkPart(unsigned int partIndex)
{

    rwASSERT(partIndex < m_maxParts);

    unsigned int count = 0;
    while (m_linkLists[partIndex] != static_cast<unsigned int>(NULL_LINK))
    {
        unsigned int pairIndex = m_linkLists[partIndex] >> 1;
        UnlinkPair(pairIndex);
        count++;
    }

    return count;
}

#undef rwp_SUBALLOC
#undef rwpPAIRSET_ALIGNMENT

} // namespace physics
} // namespace rw
