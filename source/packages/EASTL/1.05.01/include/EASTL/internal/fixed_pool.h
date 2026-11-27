// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The memory pools behind EASTL's fixed containers (fixed_vector, fixed_list, fixed_hash_map,
/// ...): a free list over a buffer the container owns, optionally falling back to a regular
/// allocator when the buffer is used up.
///
/// The generated file had one explicit specialization per instantiation (849 functions of 32
/// members in the binary); this is the one generic definition they came from.

#ifndef EASTL_INTERNAL_FIXED_POOL_H
#define EASTL_INTERNAL_FIXED_POOL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/allocator.h"
#include "EASTL/functional.h"
#include "EASTL/type_traits.h"

#include <stddef.h>

/// EASTL_FIXED_POOL_DEFAULT_NAME: the name of a fixed pool's overflow allocator when it is given none.
#ifndef EASTL_FIXED_POOL_DEFAULT_NAME
    #define EASTL_FIXED_POOL_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " fixed_pool"  // "EASTL fixed_pool"
#endif

namespace eastl {

///////////////////////////////////////////////////////////////////////
// aligned_buffer
///////////////////////////////////////////////////////////////////////

/// aligned_buffer
///
/// size bytes of storage aligned to alignment: the buffer inside a fixed container. The binary
/// uses alignments 1, 4, 8 and 16.
///
template <size_t size, size_t alignment>
struct aligned_buffer { char buffer[size]; };

template <size_t size> struct aligned_buffer<size, 2>   { __declspec(align(2))   char buffer[size]; };
template <size_t size> struct aligned_buffer<size, 4>   { __declspec(align(4))   char buffer[size]; };
template <size_t size> struct aligned_buffer<size, 8>   { __declspec(align(8))   char buffer[size]; };
template <size_t size> struct aligned_buffer<size, 16>  { __declspec(align(16))  char buffer[size]; };
template <size_t size> struct aligned_buffer<size, 32>  { __declspec(align(32))  char buffer[size]; };
template <size_t size> struct aligned_buffer<size, 64>  { __declspec(align(64))  char buffer[size]; };
template <size_t size> struct aligned_buffer<size, 128> { __declspec(align(128)) char buffer[size]; };

///////////////////////////////////////////////////////////////////////
// fixed_pool_base, fixed_pool
///////////////////////////////////////////////////////////////////////

/// fixed_pool_base
///
/// A free list of equally sized nodes carved from one buffer. init() (fixed_pool.cpp) aligns the
/// buffer and links every node into the list.
///
struct fixed_pool_base
{
    /// The header a free node carries: the next free node.
    struct Link
    {
        Link *mpNext;
    };

    Link        *mpHead;            ///< First free node, or NULL when the pool is used up.
    unsigned int mnCurrentSize;     ///< Nodes in use.
    unsigned int mnPeakSize;        ///< Most nodes ever in use at once.

    // 0x827F1750
    fixed_pool_base(void *pMemory = NULL)
        : mpHead((Link *)pMemory), mnCurrentSize(0), mnPeakSize(0)
    {
    }

    /**
      \brief Makes the free list: nodes of nodeSize bytes, aligned to alignment at
             alignmentOffset, as many as fit in [pMemory, pMemory + memorySize).
    */
    void init(void *pMemory, size_t memorySize, size_t nodeSize, size_t alignment, size_t alignmentOffset = 0);

    size_t peak_size() const
        { return mnPeakSize; }
};

/// fixed_pool
///
/// A fixed_pool_base that never grows: allocate() returns NULL when the buffer is used up.
///
class fixed_pool : public fixed_pool_base
{
public:
    // 0x82842710
    fixed_pool(void *pMemory, size_t memorySize, size_t nodeSize, size_t alignment, size_t alignmentOffset = 0)
    {
        init(pMemory, memorySize, nodeSize, alignment, alignmentOffset);
    }

    fixed_pool(void *pMemory = NULL)
        : fixed_pool_base(pMemory)
    {
    }

    // 0x827F1790
    void *allocate()
    {
        Link *pLink = mpHead;

        if (pLink)  // there is a free node
        {
            if (++mnCurrentSize > mnPeakSize)
                mnPeakSize = mnCurrentSize;

            mpHead = pLink->mpNext;
            return pLink;
        }
        return NULL;
    }

    // 0x827F17E0
    void deallocate(void *p)
    {
        --mnCurrentSize;

        ((Link *)p)->mpNext = mpHead;
        mpHead = ((Link *)p);
    }

    const char *get_name() const
        { return EASTL_FIXED_POOL_DEFAULT_NAME; }

    void set_name(const char *)
        { }
};

///////////////////////////////////////////////////////////////////////
// fixed_pool_with_overflow
///////////////////////////////////////////////////////////////////////

/// fixed_pool_with_overflow
///
/// A fixed_pool_base that takes nodes from mOverflowAllocator once its buffer is used up, and
/// gives them back to it (it tells them apart by address).
///
template <typename Allocator = EASTLAllocatorType>
class fixed_pool_with_overflow : public fixed_pool_base
{
protected:
    Allocator    mOverflowAllocator;
    void        *mpPoolBegin;       ///< The buffer: nodes outside it came from mOverflowAllocator.
    void        *mpPoolEnd;
    unsigned int mnNodeSize;

public:
    // 0x828828C8: fixed_pool_with_overflow<allocator> (and 2 more)
    fixed_pool_with_overflow(void *pMemory, size_t memorySize, size_t nodeSize, size_t alignment, size_t alignmentOffset = 0)
        : mOverflowAllocator(EASTL_FIXED_POOL_DEFAULT_NAME)
    {
        fixed_pool_base::init(pMemory, memorySize, nodeSize, alignment, alignmentOffset);

        mpPoolBegin = pMemory;
        mpPoolEnd   = (void *)((char *)pMemory + memorySize);
        mnNodeSize  = (unsigned int)nodeSize;
    }

    fixed_pool_with_overflow(void *pMemory = NULL)
        : fixed_pool_base(pMemory), mOverflowAllocator(EASTL_FIXED_POOL_DEFAULT_NAME)
    {
        // mpPoolBegin, mpPoolEnd and mnNodeSize are set by init.
    }

    void init(void *pMemory, size_t memorySize, size_t nodeSize, size_t alignment, size_t alignmentOffset = 0)
    {
        fixed_pool_base::init(pMemory, memorySize, nodeSize, alignment, alignmentOffset);

        mpPoolBegin = pMemory;
        mpPoolEnd   = (void *)((char *)pMemory + memorySize);
        mnNodeSize  = (unsigned int)nodeSize;
    }

    // 0x828864B0: fixed_pool_with_overflow<allocator> (and 2 more)
    void *allocate()
    {
        void *p = mpHead;

        if (p)
            mpHead = ((Link *)p)->mpNext;
        else
            p = mOverflowAllocator.allocate(mnNodeSize);

        if (p)
        {
            if (++mnCurrentSize > mnPeakSize)
                mnPeakSize = mnCurrentSize;
        }

        return p;
    }

    // 0x827FD518: fixed_pool_with_overflow<allocator> (and 2 more)
    void deallocate(void *p)
    {
        --mnCurrentSize;

        if ((p >= mpPoolBegin) && (p < mpPoolEnd))     // a node of the buffer: back on the free list
        {
            ((Link *)p)->mpNext = mpHead;
            mpHead = ((Link *)p);
        }
        else
            mOverflowAllocator.deallocate(p, (size_t)mnNodeSize);
    }

    const char *get_name() const
        { return mOverflowAllocator.get_name(); }

    void set_name(const char *pName)
        { mOverflowAllocator.set_name(pName); }
};

///////////////////////////////////////////////////////////////////////
// fixed_node_pool
///////////////////////////////////////////////////////////////////////

/// fixed_node_pool
///
/// The allocator of the node-based fixed containers (fixed_list, fixed_map, ...): all their
/// allocations are nodes of nodeSize bytes, nodeCount of which fit in the container's buffer.
///
template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow, typename Allocator = EASTLAllocatorType>
class fixed_node_pool
{
    typedef typename type_select<bEnableOverflow, fixed_pool_with_overflow<Allocator>, fixed_pool>::type pool_type;
    typedef fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> this_type;

public:
    static const size_t kNodeSize            = nodeSize;
    static const size_t kNodeCount           = nodeCount;
    static const size_t kNodesSize           = nodeCount * nodeSize;
    static const size_t kBufferSize          = kNodesSize + ((nodeAlignment > 1) ? nodeSize : 0);  // one node of room for aligning the start, when there is an alignment (later EASTL: nodeSize - 1)
    static const size_t kNodeAlignment       = nodeAlignment;
    static const size_t kNodeAlignmentOffset = nodeAlignmentOffset;

protected:
    pool_type mPool;

public:
    // 0x82848BA0: fixed_node_pool<12,4,4,0,0,allocator> (and 48 more)
    fixed_node_pool(void *pNodeBuffer)
        : mPool(pNodeBuffer, kNodesSize, kNodeSize, kNodeAlignment, kNodeAlignmentOffset)
    {
    }

    /// Not meant to be used: a container never copies its allocator, it sets up its own buffer.
    // 0x82849BE0: fixed_node_pool<12,4,4,0,0,allocator> (and 48 more)
    fixed_node_pool(const this_type &x)
        : mPool(x.mPool.mpHead, kNodesSize, kNodeSize, kNodeAlignment, kNodeAlignmentOffset)
    {
    }

    /// (Declared in the 1.05 PDB; not in the binary: body per later EASTL.)
    this_type &operator=(const this_type &x)
    {
        mPool = x.mPool;
        return *this;
    }

    // 0x8284A790: fixed_node_pool<12,4,4,0,0,allocator> (and 48 more)
    void *allocate(size_t n, int /*flags*/ = 0)
    {
        (void)n;
        EASTL_ASSERT(n == kNodeSize);
        return mPool.allocate();
    }

    // 0x8284A838: fixed_node_pool<12,4,4,0,0,allocator> (and 48 more)
    void *allocate(size_t n, size_t /*alignment*/, size_t /*offset*/, int /*flags*/ = 0)
    {
        (void)n;
        EASTL_ASSERT(n == kNodeSize);
        return mPool.allocate();
    }

    // 0x82849C50: fixed_node_pool<12,4,4,0,0,allocator> (and 48 more)
    void deallocate(void *p, size_t)
    {
        mPool.deallocate(p);
    }

    /// Starts over on pNodeBuffer, forgetting every node handed out.
    void reset(void *pNodeBuffer)
    {
        mPool.init(pNodeBuffer, kBufferSize, kNodeSize, kNodeAlignment, kNodeAlignmentOffset);
    }

    const char *get_name() const
        { return mPool.get_name(); }

    void set_name(const char *pName)
        { mPool.set_name(pName); }
};

template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow, typename Allocator>
inline bool operator==(const fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> &a,
                       const fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> &b)
{
    return (&a == &b);  // each one is tied to its own buffer
}

template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow, typename Allocator>
inline bool operator!=(const fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> &a,
                       const fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> &b)
{
    return (&a != &b);
}

///////////////////////////////////////////////////////////////////////
// fixed_hashtable_allocator
///////////////////////////////////////////////////////////////////////

/// fixed_hashtable_allocator
///
/// The allocator of the fixed hashed containers: node-size allocations come from the node pool,
/// and the one array allocation (the bucket array) is the bucket buffer the container provides.
///
template <size_t bucketCount, size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow, typename Allocator = EASTLAllocatorType>
class fixed_hashtable_allocator
{
    typedef typename type_select<bEnableOverflow, fixed_pool_with_overflow<Allocator>, fixed_pool>::type pool_type;
    typedef fixed_hashtable_allocator<bucketCount, nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> this_type;

public:
    static const size_t kBucketCount         = bucketCount + 1;   // '+1' because the hash table needs a null terminating bucket.
    static const size_t kBucketsSize         = bucketCount * sizeof(void *);
    static const size_t kNodeSize            = nodeSize;
    static const size_t kNodeCount           = nodeCount;
    static const size_t kNodesSize           = nodeCount * nodeSize;
    static const size_t kBufferSize          = kNodesSize + kBucketsSize + ((nodeAlignment > 1) ? nodeSize : 0);  // EASTL 1.05 counts the bucket array too, though the containers keep it in a buffer of its own
    static const size_t kNodeAlignment       = nodeAlignment;
    static const size_t kNodeAlignmentOffset = nodeAlignmentOffset;

protected:
    pool_type mPool;
    void     *mpBucketBuffer;

public:
    /// Not meant to be called: a hashtable always passes its bucket buffer too.
    fixed_hashtable_allocator(void *pNodeBuffer)
        : mPool(pNodeBuffer, kNodesSize, kNodeSize, kNodeAlignment, kNodeAlignmentOffset),
          mpBucketBuffer(NULL)
    {
    }

    // 0x82FD3E68: fixed_hashtable_allocator<6,52,4,4,0,0,allocator> (and 35 more)
    fixed_hashtable_allocator(void *pNodeBuffer, void *pBucketBuffer)
        : mPool(pNodeBuffer, kNodesSize, kNodeSize, kNodeAlignment, kNodeAlignmentOffset),
          mpBucketBuffer(pBucketBuffer)
    {
    }

    /// Not meant to be used: a container never copies its allocator, it sets up its own buffers.
    // 0x82FD44F8: fixed_hashtable_allocator<6,52,4,4,0,0,allocator> (and 35 more)
    fixed_hashtable_allocator(const this_type &x)
        : mPool(x.mPool.mpHead, kNodesSize, kNodeSize, kNodeAlignment, kNodeAlignmentOffset),
          mpBucketBuffer(x.mpBucketBuffer)
    {
    }

    /// (Declared in the 1.05 PDB; not in the binary: body per later EASTL.)
    this_type &operator=(const this_type &x)
    {
        mPool = x.mPool;
        return *this;
    }

    /// Nodes come from the pool; anything else is the bucket array, which is the bucket buffer.
    // 0x82FD46A8: fixed_hashtable_allocator<6,52,4,4,0,0,allocator> (and 35 more)
    void *allocate(size_t n, int /*flags*/ = 0)
    {
        if (n == kNodeSize)
            return mPool.allocate();

        EASTL_ASSERT(n <= kBucketsSize);
        return mpBucketBuffer;
    }

    // 0x82FD4940: fixed_hashtable_allocator<6,52,4,4,0,0,allocator> (and 35 more)
    void *allocate(size_t n, size_t /*alignment*/, size_t /*offset*/, int /*flags*/ = 0)
    {
        if (n == kNodeSize)
            return mPool.allocate();

        EASTL_ASSERT(n <= kBucketsSize);
        return mpBucketBuffer;
    }

    // 0x82FD4778: fixed_hashtable_allocator<6,52,4,4,0,0,allocator> (and 35 more)
    void deallocate(void *p, size_t)
    {
        if (p != mpBucketBuffer)    // the bucket buffer is the container's own
            mPool.deallocate(p);
    }

    /// Starts over on pNodeBuffer, forgetting every node handed out.
    void reset(void *pNodeBuffer)
    {
        mPool.init(pNodeBuffer, kBufferSize, kNodeSize, kNodeAlignment, kNodeAlignmentOffset);
    }

    const char *get_name() const
        { return mPool.get_name(); }

    void set_name(const char *pName)
        { mPool.set_name(pName); }
};

template <size_t bucketCount, size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow, typename Allocator>
inline bool operator==(const fixed_hashtable_allocator<bucketCount, nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> &a,
                       const fixed_hashtable_allocator<bucketCount, nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> &b)
{
    return (&a == &b);  // each one is tied to its own buffers
}

template <size_t bucketCount, size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow, typename Allocator>
inline bool operator!=(const fixed_hashtable_allocator<bucketCount, nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> &a,
                       const fixed_hashtable_allocator<bucketCount, nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> &b)
{
    return (&a != &b);
}

///////////////////////////////////////////////////////////////////////
// fixed_vector_allocator
///////////////////////////////////////////////////////////////////////

/// fixed_vector_allocator
///
/// The allocator of fixed_vector and fixed_string. Their first allocation is the buffer itself,
/// set up by the container, so the allocator is only asked when the container outgrows it: with
/// overflow enabled it then allocates from mOverflowAllocator.
///
template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow, typename Allocator = EASTLAllocatorType>
class fixed_vector_allocator
{
    typedef fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> this_type;
    typedef Allocator overflow_allocator_type;

public:
    static const size_t kNodeSize            = nodeSize;
    static const size_t kNodeCount           = nodeCount;
    static const size_t kNodesSize           = nodeCount * nodeSize;
    static const size_t kBufferSize          = kNodesSize + ((nodeAlignment > 1) ? nodeSize : 0);  // one node of room for aligning the start, when there is an alignment (later EASTL: nodeSize - 1)
    static const size_t kNodeAlignment       = nodeAlignment;
    static const size_t kNodeAlignmentOffset = nodeAlignmentOffset;

protected:
    overflow_allocator_type mOverflowAllocator;
    void                   *mpPoolBegin;        ///< The container's buffer, which is never freed.

public:
    // No user-declared copy constructor: the PDB marks it compiler-generated, and the binary's
    // copies (e.g. 0x82849BC0) have no source lines. It copies mOverflowAllocator and mpPoolBegin.

    // 0x82848CD8: fixed_vector_allocator<...,1,allocator> (and 46 more)
    fixed_vector_allocator(void *pNodeBuffer)
        : mOverflowAllocator(), mpPoolBegin(pNodeBuffer)
    {
    }

    /// (Declared in the 1.05 PDB; not in the binary: body per later EASTL, which leaves
    /// mpPoolBegin alone.)
    this_type &operator=(const this_type &x)
    {
        mOverflowAllocator = x.mOverflowAllocator;
        return *this;
    }

    // 0x8284A268: fixed_vector_allocator<...,1,allocator> (and 42 more)
    void *allocate(size_t n, size_t alignment, size_t offset, int flags = 0)
    {
        return mOverflowAllocator.allocate(n, alignment, offset, flags);
    }

    // 0x8284A240: fixed_vector_allocator<...,1,allocator> (and 46 more)
    void *allocate(size_t n, int flags = 0)
    {
        return mOverflowAllocator.allocate(n, flags);
    }

    // 0x82849DA8: fixed_vector_allocator<...,1,allocator> (and 46 more)
    void deallocate(void *p, size_t n)
    {
        if (p != mpPoolBegin)   // the buffer is the container's own
            mOverflowAllocator.deallocate(p, n);
    }

    const char *get_name() const
        { return mOverflowAllocator.get_name(); }

    void set_name(const char *pName)
        { mOverflowAllocator.set_name(pName); }
};

/// fixed_vector_allocator without overflow: the container never allocates beyond its buffer, so
/// allocating at all is an error.
template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, typename Allocator>
class fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, false, Allocator>
{
    typedef fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, false, Allocator> this_type;

public:
    static const size_t kNodeSize            = nodeSize;
    static const size_t kNodeCount           = nodeCount;
    static const size_t kNodesSize           = nodeCount * nodeSize;
    static const size_t kBufferSize          = kNodesSize + ((nodeAlignment > 1) ? nodeSize : 0);  // one node of room for aligning the start, when there is an alignment (later EASTL: nodeSize - 1)
    static const size_t kNodeAlignment       = nodeAlignment;
    static const size_t kNodeAlignmentOffset = nodeAlignmentOffset;

    // 0x827FBAB0: fixed_vector_allocator<...,0,allocator> (and 57 more)
    fixed_vector_allocator(void * /*pNodeBuffer*/)
    {
    }

    // 0x827FDA00: fixed_vector_allocator<...,0,allocator> (and 46 more)
    void *allocate(size_t /*n*/, size_t /*alignment*/, size_t /*offset*/, int /*flags*/ = 0)
    {
        EASTL_ASSERT(false);    // a fixed_vector without overflow ran out of room
        return NULL;
    }

    // 0x827FD9C8: fixed_vector_allocator<...,0,allocator> (and 56 more)
    void *allocate(size_t /*n*/, int /*flags*/ = 0)
    {
        EASTL_ASSERT(false);    // a fixed_vector without overflow ran out of room
        return NULL;
    }

    // 0x827FD508: fixed_vector_allocator<...,0,allocator> (and 57 more)
    void deallocate(void * /*p*/, size_t /*n*/)
    {
    }

    const char *get_name() const
        { return EASTL_FIXED_POOL_DEFAULT_NAME; }

    // 0x82B7EB30: fixed_vector_allocator<...,0,...>
    void set_name(const char * /*pName*/)
    {
    }
};

/// Fixed allocators are tied to their container's buffer, so only an allocator equals itself.
// 0x82A8A860: operator==<1,128,1,0,1,allocator> (and 4 more)
template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow, typename Allocator>
inline bool operator==(const fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> &a,
                       const fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> &b)
{
    return (&a == &b);
}

template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow, typename Allocator>
inline bool operator!=(const fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> &a,
                       const fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow, Allocator> &b)
{
    return (&a != &b);
}

///////////////////////////////////////////////////////////////////////
// fixed_swap
///////////////////////////////////////////////////////////////////////

/// fixed_swap
///
/// Swaps two fixed containers by copying: they cannot exchange buffers, which are part of them.
///
// 0x82CFE820: fixed_swap<fixed_vector<Sk8::Net::InboundMessageQueue::MessageData,32,1,allocator> >
template <typename Container>
void fixed_swap(Container &a, Container &b)
{
    Container temp(a);  // not the global swap, which may call this function again
    a = b;
    b = temp;
}

} // namespace eastl

#endif // EASTL_INTERNAL_FIXED_POOL_H
