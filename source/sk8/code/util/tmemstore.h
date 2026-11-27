// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::util::tMemStore: a fixed-size pool that hands out the elements of one array in order.

#ifndef UTIL_TMEMSTORE_H
#define UTIL_TMEMSTORE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/memory.h"
#include "xcore/impl/print.h"
#include "scaffold/core/memory/memcategories.h"

#include <string.h>
#include "util/tlistproxy.h"
namespace Sk8 {
namespace util {

/// Pool of maxItems elements of T in one array allocated by AllocBuffer (zero-filled raw memory: no
/// constructor or destructor of T is ever run). Alloc hands out the next unused element until the
/// array is full, Clear makes them all available again. Holds the KD tree nodes of the living world
/// (RAIN items, entities, waypoints), Pathogen's path cells and the world painter's nodes.
template <typename T>
class tMemStore
{
    unsigned int mNextIdx;
    unsigned int maxItems;
    T *mpTArray;

public:
    tMemStore();

    virtual ~tMemStore();

    void Clear();

    void DeAllocBuffer();

    void AllocBuffer(unsigned int numItems, xcore::MemCategoryID catID, const char *debug_name);

    T *Alloc();

    unsigned int GetNextIndex() const;

    unsigned int GetNumAllocated() const;

    unsigned int GetMaxItems() const;

    bool IsFull() const;

    bool HasSpaceFor(unsigned int more) const;

    T &operator[](unsigned int id);
};

// The members are defined in the order of the original header (PDB lines 18-89).

// 0x82ACC318: tMemStore<KDNode<tListProxy<LivingWorld::tRAINItemData>,Vector2,2> >
//             (0x82ACC6F0 <KDNode<tListProxy<ILivingEntity>,Vector2,2> >, 0x82B7E1C8 <Pathogen::PathCellProxy>,
//             0x82E3C4B0 <KDNode<tListProxy<pegasus::tWayPoint>,Vector2,2> >, 0x830A5608 <WorldPainter::Node>)
/// Makes every element available again (the array is kept, its contents are not cleared).
template <typename T>
inline void tMemStore<T>::Clear()
{
    mNextIdx = 0;
}

// 0x830A4C20: GetNextIndex<WorldPainter::Node>
template <typename T>
inline unsigned int tMemStore<T>::GetNextIndex() const
{
    return mNextIdx;
}

// 0x82B7E1D8: GetNumAllocated<Pathogen::PathCellProxy> (0x82E3C690 <KDNode<tListProxy<pegasus::tWayPoint>,Vector2,2> >,
//             0x830A4C30 <WorldPainter::Node>)
template <typename T>
inline unsigned int tMemStore<T>::GetNumAllocated() const
{
    return mNextIdx;
}

// 0x82B7E1E8: GetMaxItems<Pathogen::PathCellProxy> (0x82E3C6A0 <KDNode<tListProxy<pegasus::tWayPoint>,Vector2,2> >)
template <typename T>
inline unsigned int tMemStore<T>::GetMaxItems() const
{
    return maxItems;
}

// 0x82E3DC28: IsFull<KDNode<tListProxy<pegasus::tWayPoint>,Vector2,2> >
template <typename T>
inline bool tMemStore<T>::IsFull() const
{
    return mNextIdx == maxItems;
}

// 0x82E3DC48: HasSpaceFor<KDNode<tListProxy<pegasus::tWayPoint>,Vector2,2> >
/// \return  true when more than more elements are still free.
template <typename T>
inline bool tMemStore<T>::HasSpaceFor(unsigned int more) const
{
    return maxItems - mNextIdx > more;
}

// 0x830A4C40: operator[]<WorldPainter::Node>
template <typename T>
inline T &tMemStore<T>::operator[](unsigned int id)
{
    return mpTArray[id];
}

// 0x82ACD2C0: tMemStore<KDNode<tListProxy<ILivingEntity>,Vector2,2> >
//             (0x82ACD908 <KDNode<tListProxy<LivingWorld::tRAINItemData>,Vector2,2> >, 0x82B7E658 <Pathogen::PathCellProxy>,
//             0x82E3C9B0 <KDNode<tListProxy<pegasus::tWayPoint>,Vector2,2> >, 0x830A4D40 <WorldPainter::Node>)
template <typename T>
inline tMemStore<T>::tMemStore()
: mNextIdx(0),
  maxItems(0),
  mpTArray(NULL)
{
}

// 0x82ACD2E8: ~tMemStore<KDNode<tListProxy<ILivingEntity>,Vector2,2> >
//             (0x82ACD930 <KDNode<tListProxy<LivingWorld::tRAINItemData>,Vector2,2> >, 0x82B7E680 <Pathogen::PathCellProxy>,
//             0x82E3C9D8 <KDNode<tListProxy<pegasus::tWayPoint>,Vector2,2> >, 0x830A4D68 <WorldPainter::Node>)
template <typename T>
inline tMemStore<T>::~tMemStore()
{
    if (mpTArray != NULL)
    {
        operator delete[](mpTArray);
        mpTArray = NULL;
    }
}

/**
  \brief Allocates the array of numItems elements, zero-filled, and empties the pool.
  \param numItems    Number of elements.
  \param catID       Memory category of the array.
  \param debug_name  Allocation name.
*/
// 0x82ACD3A8: AllocBuffer<KDNode<tListProxy<ILivingEntity>,Vector2,2> >
//             (0x82ACD9F0 <KDNode<tListProxy<LivingWorld::tRAINItemData>,Vector2,2> >, 0x82B7E6E0 <Pathogen::PathCellProxy>,
//             0x82E3CA98 <KDNode<tListProxy<pegasus::tWayPoint>,Vector2,2> >, 0x830A4DC8 <WorldPainter::Node>)
template <typename T>
inline void tMemStore<T>::AllocBuffer(unsigned int numItems, xcore::MemCategoryID catID, const char *debug_name)
{
    mNextIdx = 0;
    maxItems = numItems;
    mpTArray = (T *)operator new[](numItems * sizeof(T), catID, debug_name, EA::Allocator::MEM_PERM);
    memset(mpTArray, 0, numItems * sizeof(T));
}

/// Frees the array; the pool holds nothing until the next AllocBuffer.
// 0x82ACD348: DeAllocBuffer<KDNode<tListProxy<ILivingEntity>,Vector2,2> >
//             (0x82ACD990 <KDNode<tListProxy<LivingWorld::tRAINItemData>,Vector2,2> >,
//             0x82E3CA38 <KDNode<tListProxy<pegasus::tWayPoint>,Vector2,2> >, 0x830B4640 <WorldPainter::Node>)
template <typename T>
inline void tMemStore<T>::DeAllocBuffer()
{
    mNextIdx = 0;
    operator delete[](mpTArray);
    mpTArray = NULL;
    maxItems = 0;
}

/**
  \brief Hands out the next unused element (its contents are whatever the last user left).
  \return  The element, or NULL (with a message on the LivingWorld channel) when the pool is full.
*/
// 0x82ACD438: Alloc<KDNode<tListProxy<ILivingEntity>,Vector2,2> >
//             (0x82ACDA80 <KDNode<tListProxy<LivingWorld::tRAINItemData>,Vector2,2> >, 0x82B7E768 <Pathogen::PathCellProxy>,
//             0x82E3CB28 <KDNode<tListProxy<pegasus::tWayPoint>,Vector2,2> >, 0x830A4E50 <WorldPainter::Node>)
// On the original lines: the message reports line 98.
#line 87
template <typename T>
inline T *tMemStore<T>::Alloc()
{
    T *item = NULL;

    if (mNextIdx < maxItems)
    {
        item = &mpTArray[mNextIdx];
        mNextIdx++;
    }
    else
        XCORE_PRINT("LivingWorld", "tMemStore is not big enough to handle the request. Max Number of Allocs allowed: %d\n", maxItems);

    return item;
}

} // namespace util
} // namespace Sk8

#endif // UTIL_TMEMSTORE_H
