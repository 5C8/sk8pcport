// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Collector: a fixed-capacity collection of object pointers, the base of the entity manager and the
/// physical collection.

#ifndef UTIL_COLLECTOR_H
#define UTIL_COLLECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/algorithm.h"
#include "EASTL/fixed_vector.h"
#include "entity/Entity.h"

/// Up to N pointers to T in a fixed vector without overflow (Collector<Sk8::Entity, 7> is the base of
/// EntityManager, Collector<Sk8::Physics::IPhysical, 7> that of PhysicalCollection). Its constructors,
/// destructor and assignment are compiler-generated (PDB attr 0x103).
template <typename T, int N>
class Collector : public eastl::fixed_vector<T *, N, false, eastl::allocator>
{
    typedef eastl::fixed_vector<T *, N, false, eastl::allocator> Container;

public:
    typedef T **iterator;
    typedef T *const *const_iterator;

    // 0x82D3EDB0: Collector<Sk8::Physics::IPhysical,7>
    void Add(T *pDatum)
    {
        this->push_back(pDatum);
    }

    // 0x82A4CF50: Collector<Sk8::Entity,7>
    // 0x82D388B0: Collector<Sk8::Physics::IPhysical,7>
    void Remove(T *pDatum)
    {
        this->erase(eastl::remove(this->begin(), this->end(), pDatum), this->end());
    }

    void DeleteAll();

    T *GetByIndex(int);

    const T *GetConstByIndex(int);

    // 0x82FC4BA8: Collector<Sk8::Physics::IPhysical,7>
    int GetNumElements() const
    {
        return (int)this->size();
    }
};

#endif // UTIL_COLLECTOR_H
