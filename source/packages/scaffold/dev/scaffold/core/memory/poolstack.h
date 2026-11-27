// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PoolStack: a stack of objects built one after another in one preallocated buffer (the anim
/// tree nodes), and PoolStackElement, the base class of such objects.

#ifndef SCAFFOLD_CORE_MEMORY_POOLSTACK_H
#define SCAFFOLD_CORE_MEMORY_POOLSTACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"

/// Base of the objects a PoolStack holds. Built in a PoolStack's buffer, an object is marked pool
/// allocated: deleting it runs its destructor but leaves the memory to the PoolStack.
class PoolStackElement
{
    bool mPoolAllocated;

public:
    // 0x8283C2F8
    virtual ~PoolStackElement()
    {
    }

    /// Placement new into a PoolStack's buffer: marks the object as pool allocated.
    // 0x8283C310
    static void *operator new(unsigned int size, void *ptr_loc)
    {
        static_cast<PoolStackElement *>(ptr_loc)->mPoolAllocated = true;
        return ptr_loc;
    }

    static void *operator new(unsigned int, xcore::MemCategoryID, const char *, unsigned int);

    /// Frees the memory of an object unless it is pool allocated.
    // 0x8283C328
    static void operator delete(void *ptr)
    {
        if (!static_cast<PoolStackElement *>(ptr)->mPoolAllocated)
        {
            delete[] static_cast<char *>(ptr);
        }
    }
};

/// A stack of objects of classes derived from T (a PoolStackElement) built one after another in a
/// buffer of mMaxSize bytes, up to mMaxElements; Pop and Clear destroy them and free their space.
template <typename T>
class PoolStack
{
public:
    static const int NOT_IN_POOL = -1;
private:
    unsigned int mMaxSize;
    unsigned int mMaxElements;
    unsigned int mNbElements;
    unsigned int mLocation;
    T **mPoolElements;
    char *mMemory;
public:
    PoolStack(unsigned int maxSize, unsigned int maxElements, xcore::MemCategoryID catID, unsigned int flags, const char *debug_name);
    PoolStack();
    ~PoolStack();
    void Release();
    void Resize(unsigned int maxSize, unsigned int maxElements, xcore::MemCategoryID catID, unsigned int flags, const char *debug_name);
    template <typename U> U *Push();
    T *Top() const;
    unsigned int GetNbElements() const;
    T *GetElement(unsigned int) const;
    int GetIndex(T *);
    void Pop();
    void PopToInclusive(const T *);
    void PopToExclusive(const T *);
    void Clear();
    bool ContainsFast(T *element) const;
};

/// An empty PoolStack without buffers (Resize allocates them).
// 0x82840690
template <typename T>
inline PoolStack<T>::PoolStack()
  : mMaxSize(0), mMaxElements(0), mNbElements(0), mLocation(0), mPoolElements(NULL), mMemory(NULL)
{
}

/// A PoolStack with a buffer of maxSize bytes for up to maxElements elements (category catID).
// 0x828406B8
template <typename T>
inline PoolStack<T>::PoolStack(unsigned int maxSize, unsigned int maxElements, xcore::MemCategoryID catID, unsigned int flags, const char *debug_name)
  : mMaxSize(maxSize), mMaxElements(maxElements), mNbElements(0), mLocation(0), mPoolElements(NULL), mMemory(NULL)
{
    mPoolElements = new(catID, debug_name, flags) T *[mMaxElements];
    mMemory = new(catID, debug_name, flags) char[mMaxSize];
}

/// Destroys the elements and frees the buffers.
// 0x8284CDF8
template <typename T>
inline PoolStack<T>::~PoolStack()
{
    Release();
}

/// Destroys the elements and frees the buffers.
// 0x82848730
template <typename T>
inline void PoolStack<T>::Release()
{
    Clear();
    delete[] mMemory;
    mMemory = NULL;
    delete[] mPoolElements;
    mPoolElements = NULL;
}

/// Destroys the elements and replaces the buffers: maxSize bytes for up to maxElements elements.
// 0x82848798
template <typename T>
inline void PoolStack<T>::Resize(unsigned int maxSize, unsigned int maxElements, xcore::MemCategoryID catID, unsigned int flags, const char *debug_name)
{
    Release();
    mMaxSize = maxSize;
    mMaxElements = maxElements;
    mPoolElements = new(catID, debug_name, flags) T *[mMaxElements];
    mMemory = new(catID, debug_name, flags) char[mMaxSize];
    Clear();
}

/// Builds a U (a class derived from T) on top of the stack and returns it.
// 0x82849028: Push<Anim::AnimTree::Pose> (0x82849160 <AddSQT>, 0x82849288 <Clip>, 0x82849410 <BlendSpace>,
// 0x82849630 <Mirror>, 0x828579F0 <PhaseBlend>, 0x82A422C0 <SetSQT>, 0x82B2D6F8 <SetSQTById>)
template <typename T>
template <typename U>
inline U *PoolStack<T>::Push()
{
    // One element slot is kept free.
    XCORE_ASSERT_MSG(mNbElements < mMaxElements - 1, "PoolStack: trying to push in a full PoolStack (nbmax elements reached)");
    XCORE_ASSERT_MSG(mLocation + sizeof(U) < mMaxSize, "PoolStack: trying to push in a PoolStack (buffer full)");
    U *element = new(&mMemory[mLocation]) U();
    mPoolElements[mNbElements] = reinterpret_cast<T *>(&mMemory[mLocation]);
    ++mNbElements;
    mLocation += sizeof(U);
    return element;
}

/// Destroys the top element; its memory becomes the top of the buffer again.
// 0x82840770
template <typename T>
inline void PoolStack<T>::Pop()
{
    XCORE_ASSERT_MSG(mNbElements != 0, "PoolStack: trying to Pop from an empty PoolStack");
    --mNbElements;
    mLocation = reinterpret_cast<char *>(mPoolElements[mNbElements]) - mMemory;
    delete mPoolElements[mNbElements];
}

/// Destroys every element, empties the stack and fills the buffer with 0xBAADF00D.
// 0x82840840
template <typename T>
inline void PoolStack<T>::Clear()
{
    for (unsigned int i = 0; i < mNbElements; ++i)
    {
        delete mPoolElements[i];
    }
    mNbElements = 0;
    mLocation = 0;
    rw::core::stdc::MemFill32(mMemory, 0xBAADF00D, mMaxSize / 4);   // count in 32-bit words
}

/// Whether element lies in the used part of the buffer (an address test only).
// 0x828408F0
template <typename T>
inline bool PoolStack<T>::ContainsFast(T *element) const
{
    return element >= reinterpret_cast<T *>(mMemory) && element < reinterpret_cast<T *>(&mMemory[mLocation]);
}

#endif // SCAFFOLD_CORE_MEMORY_POOLSTACK_H
