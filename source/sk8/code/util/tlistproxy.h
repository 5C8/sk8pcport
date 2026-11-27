// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::util::tListProxy: a pointer wrapper stored by value in the living world's sorted containers.

#ifndef UTIL_TLISTPROXY_H
#define UTIL_TLISTPROXY_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

namespace Sk8 {
namespace util {

/// Pointer to a T kept as the element of EASTL containers (ExecutionGroup's bucket set, the
/// Pathogen solver's open/closed cell sets, the pedestrian AI's intent map, the KD tree's entities):
/// copying copies the pointer, and the const operator< compares the objects pointed at
/// (T::operator<), so a sorted container of proxies is ordered by the objects themselves.
template <typename T>
struct tListProxy
{
    T *mData;

    tListProxy(const tListProxy<T> &rhs);

    tListProxy(T *pData);

    tListProxy();

    const tListProxy<T> &operator=(const tListProxy<T> &rhs);

    T *operator->();

    const T *operator*() const;

    T *operator*();

    bool operator!=(const tListProxy<T> &) const;

    bool operator==(const tListProxy<T> &) const;

    bool operator<(tListProxy<T> &rhs);

    bool operator<(const tListProxy<T> &rhs) const;
};

// The members are defined in the order of the original header (PDB lines 14-69). operator->,
// operator!= and operator== are declared by the PDB but never emitted, so they have no body here.

// 0x82ACBE58: tListProxy<LivingWorld::tRAINItemData> (0x82ACBEF8 <ILivingEntity>,
//             0x82B7EB20 <LivingWorld::cIntentGenPacket>, 0x82E3C350 <pegasus::tWayPoint>)
template <typename T>
inline tListProxy<T>::tListProxy()
: mData(NULL)
{
}

// 0x82ACBE68: tListProxy<LivingWorld::tRAINItemData> (0x82ACBE88 <LivingWorld::ExecutionGroup::tBucket>,
//             0x82ACBF08 <ILivingEntity>, 0x82B7E0C0 <LivingWorld::cIntentGenPacket>,
//             0x82B7E120 <Pathogen::PathCellProxy>, 0x82E3C360 <pegasus::tWayPoint>)
template <typename T>
inline tListProxy<T>::tListProxy(T *pData)
: mData(pData)
{
}

// 0x82ACBE98: tListProxy<LivingWorld::ExecutionGroup::tBucket> (0x82ACC328 <LivingWorld::tRAINItemData>,
//             0x82ACC700 <ILivingEntity>, 0x82B7E0D0 <LivingWorld::cIntentGenPacket>,
//             0x82B7E130 <Pathogen::PathCellProxy>, 0x82E3C4C0 <pegasus::tWayPoint>)
template <typename T>
inline tListProxy<T>::tListProxy(const tListProxy<T> &rhs)
: mData(rhs.mData)
{
}

/**
  \brief Copies the pointer (nothing is done on self-assignment).
  \param rhs  The proxy to copy.
  \return     This proxy.
*/
// 0x82ACC338: operator=<LivingWorld::tRAINItemData> (0x82ACC710 <ILivingEntity>,
//             0x82AD0B80 <LivingWorld::ExecutionGroup::tBucket>, 0x82B7E0E0 <LivingWorld::cIntentGenPacket>,
//             0x82E3C4D0 <pegasus::tWayPoint>)
template <typename T>
inline const tListProxy<T> &tListProxy<T>::operator=(const tListProxy<T> &rhs)
{
    if (this != &rhs)
        mData = rhs.mData;
    return *this;
}

// 0x82ACBE78: operator*<LivingWorld::tRAINItemData> (0x82ACBEA8 <LivingWorld::ExecutionGroup::tBucket>,
//             0x82ACBF18 <ILivingEntity>, 0x82B7E100 <LivingWorld::cIntentGenPacket>,
//             0x82B7E140 <Pathogen::PathCellProxy>)
template <typename T>
inline T *tListProxy<T>::operator*()
{
    return mData;
}

// 0x82B7E110: operator* const<LivingWorld::cIntentGenPacket>
template <typename T>
inline const T *tListProxy<T>::operator*() const
{
    return mData;
}

/**
  \brief Orders two proxies by the objects they point at (T::operator<): the order of the sorted
         containers (tBucket compares its entity count, PathCellProxy its path weight).
  \param rhs  The proxy to compare with.
  \return     true when this proxy's object sorts before rhs's.
*/
// 0x82AD1BD0: operator< const<LivingWorld::ExecutionGroup::tBucket> (0x82B7E150 <Pathogen::PathCellProxy>)
template <typename T>
inline bool tListProxy<T>::operator<(const tListProxy<T> &rhs) const
{
    return *mData < *rhs.mData;
}

/**
  \brief Orders two proxies by address (unlike the const overload, the objects are not compared).
  \param rhs  The proxy to compare with.
  \return     true when this proxy's pointer is the lower address.
*/
// 0x82AD2240: operator<<LivingWorld::ExecutionGroup::tBucket>
template <typename T>
inline bool tListProxy<T>::operator<(tListProxy<T> &rhs)
{
    return mData < rhs.mData;
}

} // namespace util
} // namespace Sk8

#endif // UTIL_TLISTPROXY_H
