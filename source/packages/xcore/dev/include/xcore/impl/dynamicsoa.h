// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore's small block allocator, EA::Allocator::DynamicSmallOjbectAllocator, and the page
/// allocator it takes its pages from. The generator also placed the EA allocator factory
/// interface (IFactory and its query tags) and the small block header (tMemHeader) here, and
/// PPMalloc's GeneralAllocator, which now is in its own header (ppmalloc/EAGeneralAllocator.h,
/// included here for the files that took it from this one).

#ifndef XCORE_IMPL_DYNAMICSOA_H
#define XCORE_IMPL_DYNAMICSOA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assert.h"
#include "ppmalloc/EAGeneralAllocator.h" // EA::Allocator::GeneralAllocator, PPMAutoMutex
#include "source/cheap.h"

namespace EA {

struct TagValuePair;

namespace Allocator {

class IAllocator;

} // namespace Allocator
} // namespace EA

/// Block size of each of the small block allocator's buckets (DynamicSmallOjbectAllocator::
/// kNumBuckets of them, multiples of kBlockAlign): a request goes to the smallest bucket whose
/// blocks hold it and its header.
///
/// Declared only (for the inline GetBinCount); dynamicsoa.cpp defines it, static, before it
/// includes this header, so the declaration names that internal table there. The binary has one
/// copy, a local symbol in xcore_lib.obj at the start of dynamicsoa.cpp's literals, and none in
/// render_lib.obj, which includes this header: a definition here would be emitted by every unit
/// that parses GetBinCount (the XDK compiler emits internal data any parsed function body names).
extern const unsigned int kBucketBlockSize[20];

namespace EA {
namespace Allocator {

/// Hands out the fixed-size pages of one memory block: the free pages form a list threaded
/// through their first bytes (tPageHeader), each marked with a check value.
class PageAllocator
{
public:
    /// The start of a free page: the next free page and the check value (0xDECAFBAD).
    struct tPageHeader
    {
        PageAllocator::tPageHeader *pNext;
        unsigned int checkValue;
    };

private:
    void *mData;
    unsigned int mHeapSize;
    unsigned int mPageSize;
    unsigned int mNumPages;
    unsigned int mNumAlloc;
    PageAllocator::tPageHeader *mFreePages;

public:
    PageAllocator();

    ~PageAllocator();

    void Init(void *pData, unsigned int heapSize, unsigned int pageSize);

    void *MallocPage();

    void FreePage(void *mem);

    // 0x83910C18
    unsigned int GetNumAlloc() const
    {
        return mNumAlloc;
    }
};

/// xcore's small block allocator (the misspelt name is the original's): serves allocations of
/// up to 2 KB, header included, from 32 KB pages (kPageSize) of a PageAllocator. Each page is
/// cut into equal blocks of one bucket's size (kBucketBlockSize); each bucket keeps a list of
/// its pages, those with free blocks at the head and full ones at the tail. Every block starts
/// with a tMemHeader.
class DynamicSmallOjbectAllocator
{
public:
    /// A free block: the free blocks of a page form a list.
    struct Block
    {
        DynamicSmallOjbectAllocator::Block *Next;
    };

    /// The header at the start of each page: the links in its bucket's page list, the page's
    /// free block list, the block size and counts, and the first block (kPageHeaderSize bytes
    /// into the page).
    struct Page
    {
        DynamicSmallOjbectAllocator::Page *Next;
        DynamicSmallOjbectAllocator::Page *Prev;
        DynamicSmallOjbectAllocator::Block *FreeBlock;
        unsigned short BlockSize;
        unsigned short NumBlocks;
        unsigned short NumBlocksAlloc;
        unsigned short Pad;
        void *DataPtr;

        // 0x83910CE8
        const DynamicSmallOjbectAllocator::Page *GetNext() const
        {
            return Next;
        }

        // 0x83910CE0
        DynamicSmallOjbectAllocator::Page *GetNext()
        {
            return Next;
        }

        const DynamicSmallOjbectAllocator::Page *GetPrev() const;

        DynamicSmallOjbectAllocator::Page *GetPrev();
    };

    /// A doubly linked list of pages, from mHead to mTail through Page::Next and Page::Prev.
    class PageList
    {
        DynamicSmallOjbectAllocator::Page *mHead;
        DynamicSmallOjbectAllocator::Page *mTail;

    public:
        // 0x83910CF0
        PageList()
            : mHead(NULL),
              mTail(NULL)
        {
        }

        // 0x83910D00
        void Clear()
        {
            mHead = NULL;
            mTail = NULL;
        }

        /**
          \brief Puts a page at the head of the list.
          \param page  The page, in no list.
        */
        // 0x83910D10
        void AddToHead(DynamicSmallOjbectAllocator::Page *page)
        {
#line 173
            XCORE_ASSERT(page);
            if (mHead != NULL)
            {
                page->Next = mHead;
                page->Prev = NULL;
                mHead->Prev = page;
            }
            else
            {
                page->Next = NULL;
                page->Prev = NULL;
                mTail = page;
            }
            mHead = page;
        }

        /**
          \brief Puts a page at the tail of the list.
          \param page  The page, in no list.
        */
        // 0x83910DA0
        void AddToTail(DynamicSmallOjbectAllocator::Page *page)
        {
#line 194
            XCORE_ASSERT(page);
            if (mTail != NULL)
            {
                page->Next = NULL;
                page->Prev = mTail;
                mTail->Next = page;
            }
            else
            {
                page->Next = NULL;
                page->Prev = NULL;
                mHead = page;
            }
            mTail = page;
        }

        /**
          \brief Takes a page out of the list and clears its links.
          \param page  A page of this list.
        */
        // 0x83910E30
        void Remove(DynamicSmallOjbectAllocator::Page *page)
        {
            if (page == mHead && page == mTail)
            {
                mHead = NULL;
                mTail = NULL;
            }
            else if (page == mHead)
            {
                page->Next->Prev = NULL;
                mHead = page->Next;
            }
            else if (page == mTail)
            {
                page->Prev->Next = NULL;
                mTail = page->Prev;
            }
            else
            {
                page->Next->Prev = page->Prev;
                page->Prev->Next = page->Next;
            }
            page->Next = NULL;
            page->Prev = NULL;
        }

        // 0x83910EE0
        const DynamicSmallOjbectAllocator::Page *GetHead() const
        {
            return mHead;
        }

        // 0x83910ED0
        DynamicSmallOjbectAllocator::Page *GetHead()
        {
            return mHead;
        }

        const DynamicSmallOjbectAllocator::Page *GetTail() const;

        // 0x83910ED8
        DynamicSmallOjbectAllocator::Page *GetTail()
        {
            return mTail;
        }
    };

    // Initialized here: the binary has these as COMDAT constants, and its code uses the values.
    static const int kNumBuckets = 20;          ///< Number of buckets (block sizes).
    static const unsigned int kBlockAlign = 16; ///< Alignment of every block, and the most a request may ask for.
    static const int kPageSize = 0x8000;        ///< Size and alignment of a page.
protected:
    DynamicSmallOjbectAllocator::PageList mPageTable[20];
private:
    mutable EA::Thread::Mutex mMutex;   // locked by the const GetNumBlocksFree too
    PageAllocator mAllocator;
    static unsigned int kPageHeaderSize;
#if defined(SK8_PC)
    void Sk8ReportStomps(unsigned int size);   // SK8_DSOA_VALIDATE=all (dynamicsoa.cpp)
#endif
    void *mHeapStart;
    void *mHeapEnd;
    int pagesForBucket[20];
    unsigned int mNumPages;
    unsigned int mHighWaterPages;
    int bytesAlloced[20];
    int timesAlloced[20];
    int blockHistogram[129];

public:
    DynamicSmallOjbectAllocator();

    virtual ~DynamicSmallOjbectAllocator();

    void Init(void *start, unsigned int size);

    void Purge();

    // 0x83910C20
    unsigned int GetHeapSize() const
    {
        return (char *)mHeapEnd - (char *)mHeapStart;
    }

    void *Alloc(unsigned int size, unsigned int align, unsigned int flags, xcore::MemCategoryID catID);

    bool Free(void *ptr);

    bool Contains(const void *ptr) const;

    unsigned int GetBlockSize(void *p) const;

    void Trace();

    /// The number of blocks of blockSize bytes that fit in a page, after its header.
    // 0x82EEAB90
    static int GetAllocsPerPage(unsigned int blockSize)
    {
        return (kPageSize - kPageHeaderSize) / blockSize;
    }

    static int GetBucketSize(int bucket);

    unsigned int GetNumPages() const;

    unsigned int GetNumBlocks(int bucket) const;

    unsigned int GetNumBlocksFree(int bucket) const;

    unsigned int GetMemoryUsage() const;

    unsigned int GetMemoryHighWater() const;

    /// The average size of the requests a bucket has served (0 before the first).
    // 0x83910C30
    int GetAverageAlloc(int bucket) const
    {
        return timesAlloced[bucket] == 0 ? 0 : bytesAlloced[bucket] / timesAlloced[bucket];
    }

    /// The bytes of the pages in use.
    // 0x83915320
    unsigned int GetMemAllocs() const
    {
        return mNumPages * kPageSize;
    }

    // 0x83910C78
    unsigned int GetMemReservedSize() const
    {
        return (char *)mHeapEnd - (char *)mHeapStart;
    }

    // 0x83910C88
    float GetFragmentationOverhead() const
    {
        return 0.0f;
    }

    /// The number of blocks in a bucket's pages (as GetNumBlocks).
    // 0x83915330
    unsigned int GetBinCount(int bin) const
    {
        return GetAllocsPerPage(kBucketBlockSize[bin]) * pagesForBucket[bin];
    }

    // 0x83915370
    unsigned int GetMaxBinCount(int bin) const
    {
        return GetNumBlocksFree(bin);
    }

    /// The same value as GetAverageAlloc: the average request size of the bucket.
    // 0x83910C98
    unsigned int GetSpillCount(int bin) const
    {
        return timesAlloced[bin] == 0 ? 0 : bytesAlloced[bin] / timesAlloced[bin];
    }

    /// Whether ptr lies in the allocator's memory.
    // 0x83915378
    bool IsSmallBlock(const void *ptr) const
    {
        if (ptr >= mHeapStart && ptr < mHeapEnd)
            return true;
        return false;
    }

    bool ValidateBlock(int bucket);

protected:
    static void TraceFunction(const char *text, void *context);

    /**
      \brief The page a block lies in. Pages are kPageSize-aligned and no block starts at the
             start of its page (the page header is there), so rounding the block address up to
             a page boundary and stepping back one page gives the page.
      \param ptr  Address of the block (of its tMemHeader).
      \return     The page header.
    */
    // 0x83910EE8
    DynamicSmallOjbectAllocator::Page *GetPage(unsigned int ptr) const
    {
        return reinterpret_cast<DynamicSmallOjbectAllocator::Page *>(((ptr + kPageSize - 1) & ~(kPageSize - 1)) - kPageSize);
    }
};

/// Tags of the requirements an allocator query (IFactory::QueryAllocator) lists: required
/// tags fail the query when unsupported, optional ones are hints; users add their own.
enum QueryAllocatorTag
{
    QAT_NULL = 0,
    QAT_REQUIRED_TAG = 16777216,
    QAT_ALIGNMENT = 16777217,
    QAT_ALIGNMENT_OFFSET = 16777218,
    QAT_HANDLE_ALLOC_TVP = 16777219,
    QAT_THREAD_SAFE = 16777220,
    QAT_OPTIONAL_TAG = 33554432,
    QAT_POOL_ID = 33554433,
    QAT_POOL_SIZE = 33554434,
    QAT_FIXED_BLOCK_SIZE = 33554435,
    QAT_NUM_FIXED_BLOCKS = 33554436,
    QAT_ALLOC_HIGH = 33554437,
    QAT_LIFESPAN = 33554438,
    QAT_FREQUENCY = 33554439,
    QAT_SIZE_COHERENCY = 33554440,
    QAT_USER_TAG = -2147483648,
    QAT_USER_REQUIRED_TAG = -2130706432,
    QAT_USER_OPTIONAL_TAG = -2113929216,
};

/// What IFactory::QueryAllocator does when no allocator satisfies the query.
enum QueryFlags
{
    QF_RETURN_NULL_ON_ERROR = 0,
    QF_ASSERT_ON_ERROR = 1,
};

/// The EA allocator factory interface: finds or makes an IAllocator that satisfies a list of
/// tag/value requirements (QueryAllocatorTag).
class IFactory
{
public:
    virtual ~IFactory();

    virtual IAllocator *QueryAllocator(const EA::TagValuePair &, QueryFlags) = 0;
};

/// The header in front of every small block (DynamicSmallOjbectAllocator): the size of the
/// block and of the request (with the header), the check value (0xDECAFBAD), and the IHeap
/// header (category and allocation flags) xcore reads from any block.
struct tMemHeader
{
    unsigned short size;
    unsigned short size_request;
    unsigned int checkvalue;
    xcore::IHeap::tMemHeader iheap_header;
};

/// An allocation function that never provides memory (returns NULL); referenced nowhere.
void *NullAllocationFunction(unsigned int nSize, unsigned int *pSizeResult, void *pContext);

} // namespace Allocator
} // namespace EA

#endif // XCORE_IMPL_DYNAMICSOA_H
