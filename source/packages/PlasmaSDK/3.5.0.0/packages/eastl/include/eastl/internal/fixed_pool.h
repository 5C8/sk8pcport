// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): the memory pools behind the fixed containers
/// (fixed_vector, fixed_string, fixed_list, fixed_map, fixed_hash_map): a free list over a buffer
/// the container owns, optionally falling back to a regular allocator when the buffer is used up.
///
/// The generated file had one explicit specialization per instantiation (101 functions of 26
/// members in the binary); these are the generic definitions they came from. The code is the
/// game's EASTL 1.05 (EASTL/internal/fixed_pool.h; within each class the PDB lines of the members
/// are the same distance apart) in this older EASTL's form: there is no overflow Allocator parameter, so
/// fixed_pool_with_overflow is a plain class overflowing to plasma_eastl::allocator. The k*
/// constants are those the binary has as data: kBucketCount counts one bucket more than the
/// bucket array (the hashtable's end marker), and kBufferSize adds a node of room for aligning
/// the first node only when the nodes need alignment.
///
/// The generator also put here five types of other headers that had no home in the generated
/// tree (end of the file); they stay here until those headers are rewritten.

#ifndef PLASMA_EASTL_INTERNAL_FIXED_POOL_H
#define PLASMA_EASTL_INTERNAL_FIXED_POOL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/allocator.h"
#include "eastl/type_traits.h"

#include <stddef.h>

/// PLASMA_EASTL_FIXED_POOL_DEFAULT_NAME: the name of a fixed pool's overflow allocator.
#ifndef PLASMA_EASTL_FIXED_POOL_DEFAULT_NAME
    #define PLASMA_EASTL_FIXED_POOL_DEFAULT_NAME "EASTL fixed_pool"
#endif

namespace plasma_eastl {

///////////////////////////////////////////////////////////////////////
// aligned_buffer
///////////////////////////////////////////////////////////////////////

/// aligned_buffer
///
/// size bytes of storage aligned to alignment: the buffer inside a fixed_vector or fixed_string.
/// The binary uses alignments 1 and 4.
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
public:
    // 0x832AC6B8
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

public:
    /// The header a free node carries: the next free node.
    struct Link
    {
        Link *mpNext;
    };

    Link        *mpHead;            ///< First free node, or NULL when the pool is used up.
    unsigned int mnCurrentSize;     ///< Nodes in use.
    unsigned int mnPeakSize;        ///< Most nodes ever in use at once.
};

/// fixed_pool
///
/// A fixed_pool_base that never grows: allocate() returns NULL when the buffer is used up.
///
class fixed_pool : public fixed_pool_base
{
public:
    fixed_pool(void *pMemory = NULL)
        : fixed_pool_base(pMemory)
    {
    }

    // 0x8334D078
    fixed_pool(void *pMemory, size_t memorySize, size_t nodeSize, size_t alignment, size_t alignmentOffset = 0)
    {
        init(pMemory, memorySize, nodeSize, alignment, alignmentOffset);
    }

    // 0x83361D78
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

    // 0x83355740
    void deallocate(void *p)
    {
        --mnCurrentSize;

        ((Link *)p)->mpNext = mpHead;
        mpHead = ((Link *)p);
    }

    const char *get_name() const
        { return PLASMA_EASTL_FIXED_POOL_DEFAULT_NAME; }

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
class fixed_pool_with_overflow : public fixed_pool_base
{
public:
    fixed_pool_with_overflow(void *pMemory = NULL)
        : fixed_pool_base(pMemory), mOverflowAllocator(PLASMA_EASTL_FIXED_POOL_DEFAULT_NAME)
    {
        // mpPoolBegin, mpPoolEnd and mnNodeSize are set by init.
    }

    // 0x832AC610
    fixed_pool_with_overflow(void *pMemory, size_t memorySize, size_t nodeSize, size_t alignment, size_t alignmentOffset = 0)
        : mOverflowAllocator(PLASMA_EASTL_FIXED_POOL_DEFAULT_NAME)
    {
        fixed_pool_base::init(pMemory, memorySize, nodeSize, alignment, alignmentOffset);

        mpPoolBegin = pMemory;
        mpPoolEnd   = (void *)((char *)pMemory + memorySize);
        mnNodeSize  = (unsigned int)nodeSize;
    }

    void init(void *pMemory, size_t memorySize, size_t nodeSize, size_t alignment, size_t alignmentOffset = 0)
    {
        fixed_pool_base::init(pMemory, memorySize, nodeSize, alignment, alignmentOffset);

        mpPoolBegin = pMemory;
        mpPoolEnd   = (void *)((char *)pMemory + memorySize);
        mnNodeSize  = (unsigned int)nodeSize;
    }

    // 0x832B08F8
    void *allocate()
    {
        void *p;

        if (mpHead)     // a free node in the buffer
        {
            p = mpHead;
            mpHead = mpHead->mpNext;
        }
        else
            p = mOverflowAllocator.allocate(mnNodeSize);

        if (p)
        {
            if (++mnCurrentSize > mnPeakSize)
                mnPeakSize = mnCurrentSize;
        }

        return p;
    }

    // 0x832B0A10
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

protected:
    allocator    mOverflowAllocator;
    void        *mpPoolBegin;       ///< The buffer: nodes outside it came from mOverflowAllocator.
    void        *mpPoolEnd;
    unsigned int mnNodeSize;
};

///////////////////////////////////////////////////////////////////////
// fixed_node_pool
///////////////////////////////////////////////////////////////////////

/// fixed_node_pool
///
/// The allocator of the node-based fixed containers (fixed_list, fixed_map): all their
/// allocations are nodes of nodeSize bytes, nodeCount of which fit in the container's buffer.
///
template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow>
class fixed_node_pool
{
    typedef typename type_select<bEnableOverflow, fixed_pool_with_overflow, fixed_pool>::type pool_type;
    typedef fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> this_type;

public:
    static const size_t kNodeSize            = nodeSize;
    static const size_t kNodeCount           = nodeCount;
    static const size_t kNodesSize           = nodeCount * nodeSize;
    static const size_t kBufferSize          = kNodesSize + ((nodeAlignment > 1) ? nodeSize : 0) + nodeAlignmentOffset;    // room for aligning the first node
    static const size_t kNodeAlignment       = nodeAlignment;
    static const size_t kNodeAlignmentOffset = nodeAlignmentOffset;

protected:
    pool_type mPool;

public:
    // 0x832F4A78: fixed_node_pool<24,50,4,0,1> (and 5 more)
    fixed_node_pool(void *pNodeBuffer)
        : mPool(pNodeBuffer, kNodesSize, kNodeSize, kNodeAlignment, kNodeAlignmentOffset)
    {
    }

    /// Not meant to be used: a container never copies its allocator, it sets up its own buffer.
    // 0x832FE140: fixed_node_pool<24,50,4,0,1> (and 5 more)
    fixed_node_pool(const this_type &x)
        : mPool(x.mPool.mpHead, kNodesSize, kNodeSize, kNodeAlignment, kNodeAlignmentOffset)
    {
    }

    this_type &operator=(const this_type &x)
    {
        mPool = x.mPool;
        return *this;
    }

    // 0x83303BE8: fixed_node_pool<24,50,4,0,1> (and 5 more)
    void *allocate(size_t n, int /*flags*/ = 0)
    {
        (void)n;
        PLASMA_EASTL_ASSERT(n == kNodeSize);
        return mPool.allocate();
    }

    // 0x83303C38: fixed_node_pool<24,50,4,0,1> (and 5 more)
    void *allocate(size_t n, size_t /*alignment*/, size_t /*offset*/, int /*flags*/ = 0)
    {
        (void)n;
        PLASMA_EASTL_ASSERT(n == kNodeSize);
        return mPool.allocate();
    }

    // 0x83300D38: fixed_node_pool<24,50,4,0,1> (and 5 more)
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

template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow>
inline bool operator==(const fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> &a,
                       const fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> &b)
{
    return (&a == &b);  // each one is tied to its own buffer
}

template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow>
inline bool operator!=(const fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> &a,
                       const fixed_node_pool<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> &b)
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
template <size_t bucketCount, size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow>
class fixed_hashtable_allocator
{
    typedef typename type_select<bEnableOverflow, fixed_pool_with_overflow, fixed_pool>::type pool_type;
    typedef fixed_hashtable_allocator<bucketCount, nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> this_type;

public:
    static const size_t kBucketCount         = bucketCount + 1;     // + the hashtable's end marker bucket
    static const size_t kBucketsSize         = bucketCount * sizeof(void *);
    static const size_t kNodeSize            = nodeSize;
    static const size_t kNodeCount           = nodeCount;
    static const size_t kNodesSize           = nodeCount * nodeSize;
    static const size_t kBufferSize          = kNodesSize + ((nodeAlignment > 1) ? nodeSize : 0) + nodeAlignmentOffset + kBucketsSize;  // counts the bucket array too, though the containers keep it in a buffer of its own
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

    // 0x832AC5B0: fixed_hashtable_allocator<66,92,64,4,0,1>
    fixed_hashtable_allocator(void *pNodeBuffer, void *pBucketBuffer)
        : mPool(pNodeBuffer, kNodesSize, kNodeSize, kNodeAlignment, kNodeAlignmentOffset),
          mpBucketBuffer(pBucketBuffer)
    {
    }

    /// Not meant to be used: a container never copies its allocator, it sets up its own buffers.
    // 0x832AEB48: fixed_hashtable_allocator<66,92,64,4,0,1>
    fixed_hashtable_allocator(const this_type &x)
        : mPool(x.mPool.mpHead, kNodesSize, kNodeSize, kNodeAlignment, kNodeAlignmentOffset),
          mpBucketBuffer(x.mpBucketBuffer)
    {
    }

    this_type &operator=(const this_type &x)
    {
        mPool = x.mPool;
        return *this;
    }

    /// Nodes come from the pool; anything else is the bucket array, which is the bucket buffer.
    // 0x832B0890: fixed_hashtable_allocator<66,92,64,4,0,1>
    void *allocate(size_t n, int /*flags*/ = 0)
    {
        if (n == kNodeSize)
            return mPool.allocate();

        PLASMA_EASTL_ASSERT(n <= kBucketsSize);
        return mpBucketBuffer;
    }

    // 0x832B1578: fixed_hashtable_allocator<66,92,64,4,0,1>
    void *allocate(size_t n, size_t /*alignment*/, size_t /*offset*/, int /*flags*/ = 0)
    {
        if (n == kNodeSize)
            return mPool.allocate();

        PLASMA_EASTL_ASSERT(n <= kBucketsSize);
        return mpBucketBuffer;
    }

    // 0x832B09C8: fixed_hashtable_allocator<66,92,64,4,0,1>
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

template <size_t bucketCount, size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow>
inline bool operator==(const fixed_hashtable_allocator<bucketCount, nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> &a,
                       const fixed_hashtable_allocator<bucketCount, nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> &b)
{
    return (&a == &b);  // each one is tied to its own buffers
}

template <size_t bucketCount, size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow>
inline bool operator!=(const fixed_hashtable_allocator<bucketCount, nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> &a,
                       const fixed_hashtable_allocator<bucketCount, nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> &b)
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
template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow>
class fixed_vector_allocator
{
    typedef fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> this_type;

public:
    static const size_t kNodeSize            = nodeSize;
    static const size_t kNodeCount           = nodeCount;
    static const size_t kNodesSize           = nodeCount * nodeSize;
    static const size_t kBufferSize          = kNodesSize + ((nodeAlignment > 1) ? nodeSize : 0) + nodeAlignmentOffset;    // room for aligning the first node
    static const size_t kNodeAlignment       = nodeAlignment;
    static const size_t kNodeAlignmentOffset = nodeAlignmentOffset;

protected:
    allocator mOverflowAllocator;
    void     *mpPoolBegin;      ///< The container's buffer, which is never freed.

public:
    // 0x8327AA80: fixed_vector_allocator<80,8,4,0,1> (and 13 more)
    fixed_vector_allocator(void *pNodeBuffer)
        : mOverflowAllocator(), mpPoolBegin(pNodeBuffer)
    {
    }

    /// Copies nothing: each allocator is tied to its own container's buffer.
    this_type &operator=(const this_type & /*x*/)
    {
        return *this;
    }

    // 0x83289550: fixed_vector_allocator<1,64,1,0,1> (and 13 more)
    void *allocate(size_t n, int flags = 0)
    {
        return mOverflowAllocator.allocate(n, flags);
    }

    // 0x8328BE58: fixed_vector_allocator<80,8,4,0,1> (and 7 more)
    void *allocate(size_t n, size_t alignment, size_t offset, int flags = 0)
    {
        return mOverflowAllocator.allocate(n, alignment, offset, flags);
    }

    // 0x832852A0: fixed_vector_allocator<80,8,4,0,1> (and 13 more)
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
template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset>
class fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, false>
{
    typedef fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, false> this_type;

public:
    static const size_t kNodeSize            = nodeSize;
    static const size_t kNodeCount           = nodeCount;
    static const size_t kNodesSize           = nodeCount * nodeSize;
    static const size_t kBufferSize          = kNodesSize + ((nodeAlignment > 1) ? nodeSize : 0) + nodeAlignmentOffset;    // room for aligning the first node
    static const size_t kNodeAlignment       = nodeAlignment;
    static const size_t kNodeAlignmentOffset = nodeAlignmentOffset;

    // 0x8327AAD0: fixed_vector_allocator<1,65,1,0,0> (and 1 more)
    fixed_vector_allocator(void * /*pNodeBuffer*/)
    {
    }

    // 0x83289490: fixed_vector_allocator<1,65,1,0,0> (and 1 more)
    void *allocate(size_t /*n*/, int /*flags*/ = 0)
    {
        PLASMA_EASTL_ASSERT(false);     // a fixed_vector without overflow ran out of room
        return NULL;
    }

    // 0x8328BEE8: fixed_vector_allocator<84,32,4,0,0>
    void *allocate(size_t /*n*/, size_t /*alignment*/, size_t /*offset*/, int /*flags*/ = 0)
    {
        PLASMA_EASTL_ASSERT(false);     // a fixed_vector without overflow ran out of room
        return NULL;
    }

    // 0x832853B8: fixed_vector_allocator<84,32,4,0,0> (and 1 more)
    void deallocate(void * /*p*/, size_t /*n*/)
    {
    }

    const char *get_name() const
        { return PLASMA_EASTL_FIXED_POOL_DEFAULT_NAME; }

    void set_name(const char * /*pName*/)
    {
    }
};

/// Fixed allocators are tied to their container's buffer, so only an allocator equals itself.
// 0x832E1AB8: operator==<1,64,1,0,1> (and 1 more)
template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow>
inline bool operator==(const fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> &a,
                       const fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> &b)
{
    return (&a == &b);
}

template <size_t nodeSize, size_t nodeCount, size_t nodeAlignment, size_t nodeAlignmentOffset, bool bEnableOverflow>
inline bool operator!=(const fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> &a,
                       const fixed_vector_allocator<nodeSize, nodeCount, nodeAlignment, nodeAlignmentOffset, bEnableOverflow> &b)
{
    return (&a != &b);
}

} // namespace plasma_eastl

#endif // PLASMA_EASTL_INTERNAL_FIXED_POOL_H
