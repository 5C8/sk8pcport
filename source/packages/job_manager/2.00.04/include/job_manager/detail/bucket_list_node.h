// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BucketListNode: the job manager's growable list of fixed-size buckets (job dependencies, events).
///
/// The library shipped without debug info, so this file was rebuilt from the binary; the #line
/// directive puts operator[]'s asserts on the binary's lines 82, 87 and 88.

#ifndef JOB_MANAGER_DETAIL_BUCKET_LIST_NODE_H
#define JOB_MANAGER_DETAIL_BUCKET_LIST_NODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eaassert/eaassert.h"
#include "coreallocator/icoreallocator.h"
#include "job_manager/entry_point.h"
#include "job_manager/allocator.h"

namespace EA {
namespace Jobs {
namespace Detail {

/**
  \brief A list of buckets of Capacity elements each: a node holds up to Capacity elements and chains
         another node, from the job allocator, for more. The first node is usually embedded (in a Job,
         for its dependencies, dependents and events), so short lists need no allocation.
  \tparam T         Element type.
  \tparam Capacity  Elements per node.
*/
template <typename T, int Capacity>
class __declspec(align(16)) BucketListNode
{
public:
    class Iterator;

    // Chained nodes come from the job allocator.
    static void *operator new(unsigned int, void *);
    // 0x83120338: <Job::Dependency, 10>
    // 0x831203E0: <Job *, 6>
    // 0x83120488: <Event, 10>
    // 0x83120550: <Event, 16>
    static void *operator new(unsigned int size) { return GetAllocator().Alloc(size, "EA::Jobs::Detail::BucketListNode", EA::Allocator::MEM_TEMP, 16, 0); }
    static void *operator new[](unsigned int);
    // 0x83120390: <Job::Dependency, 10>
    // 0x83120438: <Job *, 6>
    // 0x831204E0: <Event, 10>
    // 0x831205A8: <Event, 16>
    static void operator delete(void *ptr) { if (ptr != NULL) GetAllocator().Free(ptr, 0); }
    static void operator delete[](void *);

private:
    BucketListNode(const BucketListNode &);

public:
    // 0x8311FCA8: <Job::Dependency, 10>
    // 0x8311FED0: <Job *, 6>
    // 0x831200D0: <Event, 10>
    // 0x83120238: <Event, 16>
    BucketListNode() : mSize(0), mNext(NULL) {}

    // 0x83121CA0: <Job::Dependency, 10>
    // 0x83121DE0: <Job *, 6>
    // 0x83121EE0: <Event, 10>
    // 0x83122030: <Event, 16>
    /// Frees the chained nodes (deleting one destroys the rest of the chain after it).
    ~BucketListNode() { Clear(); }

    // 0x8311FCE0: <Job::Dependency, 10>
    // 0x8311FEE0: <Job *, 6>
    // 0x83120108: <Event, 10>
    // 0x83120268: <Event, 16>
    /// Frees the chained nodes and empties the list.
    void Clear() { delete mNext; mNext = NULL; mSize = 0; }

    // 0x83121D10: <Job::Dependency, 10>
    // 0x83121F50: <Event, 10>
    // 0x831220A0: <Event, 16>
    /// An iterator before the first element.
    Iterator GetIterator() { return Iterator(*this); }

    // 0x8311FD50: <Job::Dependency, 10>
    // 0x8311FF50: <Job *, 6>
    /// Number of elements in the whole list.
    unsigned int ListSize() const { return mSize + (mNext ? mNext->ListSize() : 0); }

    // 0x83121D20: <Job::Dependency, 10>
    // 0x83121E50: <Job *, 6>
    // 0x83121F60: <Event, 10>
    // 0x831220B0: <Event, 16>
    /**
      \brief Appends value, to the first node with room (chaining a new node when all are full).
      \param value  Element to append.
    */
    void Add(const T &value)
    {
        if (mSize >= Capacity)
        {
            // This node is full: append to the next one, chaining it first if needed.
            if (!mNext)
                mNext = new BucketListNode;
            mNext->Add(value);
            return;
        }
        mBucket[mSize] = value;
        ++mSize;
    }

#line 73
    // 0x8311FDB0: <Job::Dependency, 10>
    // 0x8311FFB0: <Job *, 6>
    /**
      \brief Element i of the whole list (only full nodes have a next node).
      \param i  Index in the whole list, below ListSize().
      \return   The element.
    */
    const T &operator[](int i) const
    {
        EA_ASSERT(i >= 0);

        if (i < static_cast<int>(mSize))
            return mBucket[i];

        EA_ASSERT(mNext);
        EA_ASSERT(mSize == Capacity);
        return (*mNext)[i - Capacity];
    }

    /// Walks a bucket list's elements in order; Next() moves onto the first one.
    class Iterator
    {
    public:
        // 0x83120530: <Job::Dependency, 10>
        // 0x83120540: <Event, 10>
        // 0x831205F8: <Event, 16>
        Iterator(BucketListNode &node) : mNode(&node), mIndex(-1) {}

        // 0x831201D8: <Event, 10>
        T &operator*() { return mNode->mBucket[mIndex]; }
        // 0x83120178: <Job::Dependency, 10>
        // 0x831202D8: <Event, 16>
        T *operator->() { return &mNode->mBucket[mIndex]; }

        // 0x83120190: <Job::Dependency, 10>
        // 0x831201F0: <Event, 10>
        // 0x831202F0: <Event, 16>
        /// Moves to the next element; false when there is none.
        bool Next()
        {
            ++mIndex;
            if (mIndex < static_cast<int>(mNode->mSize))
                return true;
            if (mNode->mNext == NULL)
                return false;
            mNode = mNode->mNext;
            mIndex = 0;
            return true;
        }

    private:
        BucketListNode *mNode;
        int mIndex;
    };

private:
    BucketListNode &operator=(const BucketListNode &);

    T mBucket[Capacity];
    unsigned int mSize;
    BucketListNode *mNext;
    unsigned int mPad0;     // unused (the node size is a multiple of 16 anyway)
    unsigned int mPad1;
};

} // namespace Detail
} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_DETAIL_BUCKET_LIST_NODE_H
