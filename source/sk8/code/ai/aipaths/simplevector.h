// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AIPath::SimpleVector: the minimal growable array of the AI paths (AI memory category).

#ifndef AI_AIPATHS_SIMPLEVECTOR_H
#define AI_AIPATHS_SIMPLEVECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/singletonholder.h"

#include <string.h>

namespace xcore {

class MemCategoryID;

} // namespace xcore

namespace Sk8 {
namespace AIPath {

enum
{
    /// The allocation flags of SimpleVector blocks (the array flag operator new[] passes).
    kSimpleVectorAllocFlags = 0x1000000
};

/// A growable array for the AI path data (BranchGroups, Branches): elements are copied in with
/// push_back and the block doubles whenever the length reaches a power of two of at least
/// kInitialCapacity; blocks come from the AI memory category.
template <typename ElementType>
class SimpleVector
{
    ElementType *mData;
    unsigned int mLength;
    static const unsigned int kInitialCapacity = 4;

public:
    SimpleVector(const SimpleVector<ElementType> &v);

    SimpleVector();

    ~SimpleVector();

    void push_back(const ElementType &value);

    unsigned int size() const;

    void clear();

    const ElementType &operator[](unsigned int n) const;

    ElementType &operator[](unsigned int n);

    SimpleVector<ElementType> &operator=(const SimpleVector<ElementType> &v);

private:
    void init();

    static bool is_power_of_two(unsigned int x);

    void do_clear(bool reinit);

    ElementType *do_alloc(unsigned int size);

    void do_free(ElementType *data);
};

// The functions are defined in the order of the original header (PDB lines); the asserting ones
// sit on the lines the binary reports (#line).

// 0x82824298: SimpleVector<Branch> (0x82824300 <BranchGroup>)
template <typename ElementType>
inline SimpleVector<ElementType>::SimpleVector()
{
    init();
}

// 0x8281AF28: SimpleVector<Branch>
template <typename ElementType>
inline SimpleVector<ElementType>::SimpleVector(const SimpleVector<ElementType> &v)
{
    init();

    for (unsigned int i = 0; i < v.size(); ++i)
        push_back(v[i]);
}

// 0x828242F0: ~SimpleVector<Branch> (0x82832688 <BranchGroup>)
template <typename ElementType>
inline SimpleVector<ElementType>::~SimpleVector()
{
    do_clear(false);
}

// 0x8280A6F8: do_alloc<Branch> (0x8280A890 <BranchGroup>; the assert reports line 67)
#line 61
template <typename ElementType>
inline ElementType *SimpleVector<ElementType>::do_alloc(unsigned int size)
{
    ElementType *data = static_cast<ElementType *>(SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get()
                            .GetCoreAllocator(kMemCategory_AI)
                            .Alloc(size, "AIPath::SimpleVector::mData", kSimpleVectorAllocFlags, 4, 0));
    XCORE_ASSERT(data);
    return data;
}

// 0x8280A7E8: do_free<Branch> (0x8280A980 <BranchGroup>)
template <typename ElementType>
inline void SimpleVector<ElementType>::do_free(ElementType *data)
{
    SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get()
        .GetCoreAllocator(kMemCategory_AI)
        .Free(data, 0);
}

// 0x8281AC70: push_back<Branch> (0x8282BB50 <BranchGroup>)
template <typename ElementType>
inline void SimpleVector<ElementType>::push_back(const ElementType &value)
{
    // The block holds kInitialCapacity elements at first and doubles when it is full: the length
    // is then a power of two.
    if (mLength >= kInitialCapacity && is_power_of_two(mLength))
    {
        const unsigned int newCapacity = (mLength == 0) ? 1 : mLength * 2;
        ElementType *newData = do_alloc(newCapacity * sizeof(ElementType));
        memcpy(newData, mData, mLength * sizeof(ElementType));
        if (mData != NULL)
            do_free(mData);
        mData = newData;
    }

    new (&mData[mLength]) ElementType(value);
    ++mLength;
}

// 0x8281AD88: init<Branch> (0x8281AEB0 <BranchGroup>)
template <typename ElementType>
inline void SimpleVector<ElementType>::init()
{
    mData = do_alloc(kInitialCapacity * sizeof(ElementType));
    mLength = 0;
}

// 0x827FC978: is_power_of_two<Branch> (0x827FCAB8 <BranchGroup>)
template <typename ElementType>
inline bool SimpleVector<ElementType>::is_power_of_two(unsigned int x)
{
    return ((x - 1) & x) == 0;
}

// 0x827FC8E0: size<Branch> (0x827FC998 <BranchGroup>)
template <typename ElementType>
inline unsigned int SimpleVector<ElementType>::size() const
{
    return mLength;
}

// 0x82832830: clear<BranchGroup>
template <typename ElementType>
inline void SimpleVector<ElementType>::clear()
{
    do_clear(true);
}

// 0x8281ADD8: do_clear<Branch> (0x82831040 <BranchGroup>)
template <typename ElementType>
inline void SimpleVector<ElementType>::do_clear(bool reinit)
{
    if (mData != NULL)
    {
        for (unsigned int i = 0; i < mLength; ++i)
            mData[i].~ElementType();

        do_free(mData);
        mData = NULL;
    }

    mLength = 0;
    if (reinit)
        init();
}

// 0x827FCA30: operator[]<BranchGroup> (the assert reports line 154)
#line 151
template <typename ElementType>
inline ElementType &SimpleVector<ElementType>::operator[](unsigned int n)
{
    XCORE_ASSERT(n < mLength);
    return mData[n];
}

// 0x827FC8F0: operator[] const<Branch> (0x827FC9A8 <BranchGroup>; the assert reports line 162)
#line 159
template <typename ElementType>
inline const ElementType &SimpleVector<ElementType>::operator[](unsigned int n) const
{
    XCORE_ASSERT(n < mLength);
    return mData[n];
}

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_SIMPLEVECTOR_H
