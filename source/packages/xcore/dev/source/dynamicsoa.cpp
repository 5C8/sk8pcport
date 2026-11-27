// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore's small block allocator (EA::Allocator::DynamicSmallOjbectAllocator) and the page
/// allocator it takes its pages from.
///
/// The asserts sit on the lines the binary passes as __LINE__ (#line).

/// Block size of each of the small block allocator's buckets (DynamicSmallOjbectAllocator::
/// kNumBuckets of them, multiples of kBlockAlign): a request goes to the smallest bucket whose
/// blocks hold it and its header. Defined before the includes: dynamicsoa.h declares it extern
/// for its inline GetBinCount, and a static definition the extern declaration follows keeps
/// internal linkage (one local copy in the binary, at the start of this file's literals).  The
/// PC build compiles xcore's files as separate translation units (xallocator.cpp calls
/// GetBinCount too), so there the definition is the external one the header declares.
#if defined(EA_PLATFORM_XENON)
static
#else
extern
#endif
const unsigned int kBucketBlockSize[20] =
{
    16, 32, 48, 64, 80, 96, 144, 192, 256, 336,
    384, 512, 640, 896, 1024, 1216, 1424, 1728, 1872, 2048
};

#include "eathread/eathread.h"
#include "xcore/impl/dynamicsoa.h"
#include "xcore/impl/print.h"
#include "xcore/impl/util.h"        // xcore::IsPower2, xcore::IsAligned
#include "rw/core/stdc/string.h"    // rw::core::stdc::MemFill32, rw::core::stdc::Sprintf

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Check value in the header of every small block (tMemHeader::checkvalue).
const unsigned int kSmallBlockAllocatorCheckValue = 0xDECAFBAD;

/// Check value at the start of every free page (PageAllocator::tPageHeader::checkValue).
const unsigned int kPageCheckValue = 0xDECAFBAD;

/// The bucket of a block size: entry n is the bucket for blocks of up to n * 16 bytes (header
/// included). Built by the DynamicSmallOjbectAllocator constructor from kBucketBlockSize.
static int kBucketBlockIndexTable[129];

/// Whether Alloc and Free check the bucket's free lists afterwards (ValidateBlock); off.
#if defined(SK8_PC)
// PC debugging: SK8_DSOA_VALIDATE=1 checks the bucket's free lists after every Alloc / Free (the console's switch),
// =all every bucket's (finds a stomp of a freed block at the next allocation of any size).
static int Sk8DsoaValidateMode()
{
    const char *e = getenv("SK8_DSOA_VALIDATE");
    return e == NULL ? 0 : (strcmp(e, "all") == 0 ? 2 : 1);
}
static int gSk8ValidateMode = Sk8DsoaValidateMode();
static bool gEnableValidation = gSk8ValidateMode != 0;
#else
static bool gEnableValidation;
#endif

namespace EA {
namespace Allocator {

/// Offset of a page's first block: the page header rounded up to kBlockAlign (the map has the
/// variable in xcore_lib.obj's .data; its value is inferred: a page's blocks must be kBlockAlign
/// aligned, and the header is 24 bytes on the Xbox, so 32 there and on x86).
unsigned int DynamicSmallOjbectAllocator::kPageHeaderSize =
    (sizeof(DynamicSmallOjbectAllocator::Page) + DynamicSmallOjbectAllocator::kBlockAlign - 1) &
    ~(DynamicSmallOjbectAllocator::kBlockAlign - 1);

} // namespace Allocator
} // namespace EA

namespace EA {
namespace Allocator {

/**
  \brief An allocation function that never provides memory.
  \return NULL.
*/
// 0x83913248
void *NullAllocationFunction(unsigned int nSize, unsigned int *pSizeResult, void *pContext)
{
    return NULL;
}

/**
  \brief Constructs an allocator with no memory (Init gives it its pages), and builds the table
         from block sizes to buckets.
*/
// 0x839179F0
DynamicSmallOjbectAllocator::DynamicSmallOjbectAllocator()
    : mHeapStart(NULL),
      mHeapEnd(NULL)
{
    // Always true, so compiled out; their strings remain in the binary.
    XCORE_ASSERT(sizeof(kBucketBlockIndexTable)/sizeof(int) == (kBucketBlockSize[DynamicSmallOjbectAllocator::kNumBuckets-1]/16)+1);
    XCORE_ASSERT(sizeof(blockHistogram) == sizeof(kBucketBlockIndexTable));

    for (int i = 0; i < kNumBuckets; ++i)
    {
        pagesForBucket[i] = 0;
        mPageTable[i].Clear();
        bytesAlloced[i] = 0;
        timesAlloced[i] = 0;
    }
    mNumPages = 0;
    mHighWaterPages = 0;

    // Blocks of up to 16 bytes go to bucket 0; then each bucket takes the sizes above the
    // previous bucket's block size, up to its own.
    kBucketBlockIndexTable[0] = 0;
    kBucketBlockIndexTable[1] = 0;
    for (int bucket = 1; bucket < kNumBuckets; ++bucket)
    {
        const int prevBlockSize = kBucketBlockSize[bucket - 1];
        const int blockSize = kBucketBlockSize[bucket];
        const int count = (blockSize - prevBlockSize) / 16;
        const int first = prevBlockSize / 16 + 1;
        for (int n = 0; n < count; ++n)
            kBucketBlockIndexTable[first + n] = bucket;
    }
}

/**
  \brief Destroys the allocator; every page must have been freed.
*/
// 0x83917B28
DynamicSmallOjbectAllocator::~DynamicSmallOjbectAllocator()
{
#line 78
    XCORE_ASSERT(mAllocator.GetNumAlloc() == 0);
}

/**
  \brief The header of a small block.
  \param mem  The block's memory, as Alloc returned it.
  \return     The tMemHeader in front of it.
*/
// 0x83913250
static tMemHeader *GetHeader(const void *mem)
{
    return reinterpret_cast<tMemHeader *>(const_cast<char *>(static_cast<const char *>(mem)) - sizeof(tMemHeader));
}

/**
  \brief Gives the allocator its memory, which the page allocator cuts into pages.
  \param start  The memory; aligned to kPageSize.
  \param size   Its size; a multiple of kPageSize.
*/
// 0x8391A640
void DynamicSmallOjbectAllocator::Init(void *start, unsigned int size)
{
#line 109
    XCORE_ASSERT(start);
    XCORE_ASSERT_MSG(xcore::IsAligned(start, kPageSize), "DynamicSmallOjbectAllocator::Init memory must be aligned to pageSize %d", kPageSize);
    XCORE_ASSERT_MSG(xcore::IsAligned(size, kPageSize), "DynamicSmallOjbectAllocator::Init memory heap must be a multiple of pageSize %d", kPageSize);
    mHeapStart = start;
    mHeapEnd = static_cast<char *>(start) + size;
    mAllocator.Init(start, size, kPageSize);
}

/**
  \brief Gives every page of every bucket back to the page allocator. The page lists and counts
         are left as they are.
*/
// 0x8391A708
void DynamicSmallOjbectAllocator::Purge()
{
    for (int i = 0; i < kNumBuckets; ++i)
    {
        Page *page = mPageTable[i].GetHead();
        while (page != NULL)
        {
            Page *next = page->Next;
            mAllocator.FreePage(page);
            page = next;
        }
    }
}

/**
  \brief Allocates a small block, from the head page of the bucket that fits it or, when that
         page has no free block, from a new page. A page that becomes full moves to the tail
         of its bucket's list.
  \param size   Bytes requested.
  \param align  Alignment needed; at most kBlockAlign.
  \param flags  Allocation flags, kept in the block header.
  \param catID  Memory category, kept in the block header.
  \return       The memory (after its tMemHeader); NULL for an empty request, one too large or
                too aligned for a small block, or when no page is left.
*/
// 0x8391A760
void *DynamicSmallOjbectAllocator::Alloc(unsigned int size, unsigned int align, unsigned int flags, xcore::MemCategoryID catID)
{
    if (align > kBlockAlign)
        return NULL;
    if (size == 0)
        return NULL;

    // From here on, size is that of the block: the request rounded up to kBlockAlign, and the
    // header.
    size = ((size + kBlockAlign - 1) & ~(kBlockAlign - 1)) + sizeof(tMemHeader);
    if (size > kBucketBlockSize[kNumBuckets - 1])
        return NULL;

    mMutex.Lock();

    // The table and the histogram are indexed by the size in 16-byte units, rounded up.
    const unsigned int sizeUnits = (size - 1) / 16;
    const int i = kBucketBlockIndexTable[sizeUnits + 1];
#line 160
    XCORE_ASSERT(i < kNumBuckets);
    XCORE_ASSERT(size <= kBucketBlockSize[i]);

    void *mem = NULL;
    ++blockHistogram[sizeUnits + 1];
    bytesAlloced[i] += size;
    ++timesAlloced[i];

    Block *block = NULL;
    Page *headPage = mPageTable[i].GetHead();
    if (headPage != NULL)
        block = headPage->FreeBlock;
    if (block == NULL)
    {
        // A new page: its first block is this allocation, the others go on its free list.
        const unsigned int blockSize = (kBucketBlockSize[i] + kBlockAlign - 1) & ~(kBlockAlign - 1);
        const int numblocks = GetAllocsPerPage(blockSize);
#line 187
        XCORE_ASSERT(numblocks);
        Page *page = static_cast<Page *>(mAllocator.MallocPage());
        if (page != NULL)
        {
            ++pagesForBucket[i];
            ++mNumPages;
            if (mNumPages > mHighWaterPages)
                mHighWaterPages = mNumPages;

            page->BlockSize = static_cast<unsigned short>(kBucketBlockSize[i]);
            page->NumBlocks = static_cast<unsigned short>(numblocks);
            page->NumBlocksAlloc = 1;
            page->DataPtr = reinterpret_cast<char *>(page) + kPageHeaderSize;
            mPageTable[i].AddToHead(page);

            mem = page->DataPtr;
            block = reinterpret_cast<Block *>(static_cast<char *>(mem) + blockSize);
            page->FreeBlock = block;
            for (int n = 0; n < numblocks - 2; ++n)
            {
                block->Next = reinterpret_cast<Block *>(reinterpret_cast<char *>(block) + blockSize);
                block = block->Next;
            }
            block->Next = NULL;
        }
    }
    else
    {
        // Take the first free block of the head page; a page that becomes full moves to the
        // tail of the list.
        mem = block;
        Page *page = GetPage(reinterpret_cast<unsigned int>(block));
        ++page->NumBlocksAlloc;
        page->FreeBlock = block->Next;
        if (page->FreeBlock == NULL && page != mPageTable[i].GetTail())
        {
            mPageTable[i].Remove(page);
            mPageTable[i].AddToTail(page);
        }
    }

    if (mem != NULL)
    {
        mem = static_cast<char *>(mem) + sizeof(tMemHeader);
        const unsigned short blockSize = static_cast<unsigned short>(GetBlockSize(mem));
        tMemHeader *memHeader = GetHeader(mem);
        memHeader->size_request = static_cast<unsigned short>(size);
        memHeader->size = blockSize;
        memHeader->iheap_header.mFlags = flags;
        memHeader->iheap_header.mCategoryID = catID.GetID();
        memHeader->checkvalue = kSmallBlockAllocatorCheckValue;
    }

#line 273
    if (gEnableValidation)
    {
#if defined(SK8_PC)
        if (gSk8ValidateMode == 2)
            Sk8ReportStomps(size);
        else
#endif
        XCORE_ASSERT(ValidateBlock(i));
    }
    mMutex.Unlock();
    return mem;
}

/**
  \brief Checks the free lists of a bucket's pages: every free block must lie in the
         allocator's memory, and no list may loop (asserted).
  \param bucket  The bucket.
  \return        false when a free block lies outside the allocator's memory.
*/
// 0x83917BB0
#if defined(SK8_PC)
/// SK8_DSOA_VALIDATE=all: every free list is walked after each Alloc; a free block whose link leaves the allocator's
/// memory was overwritten by the block in front of it (a write past its end): that block's header and first words
/// (its vtable pointer, if any) are logged once per stomped block, then the list is cut there so the game goes on.
void DynamicSmallOjbectAllocator::Sk8ReportStomps(unsigned int size)
{
    for (int b = 0; b < kNumBuckets; ++b)
        for (Page *page = mPageTable[b].GetHead(); page != NULL; page = page->Next)
        {
            Block **link = &page->FreeBlock;
            int guard = 0;
            while (*link != NULL && guard++ < 100000)
            {
                Block *block = *link;
                if (!Contains(block) || (block->Next != NULL && !Contains(block->Next)))
                {
                    Block *bad = Contains(block) ? block : NULL;
                    const unsigned int blockSize = (page->BlockSize + kBlockAlign - 1) & ~(kBlockAlign - 1);
                    if (bad != NULL && reinterpret_cast<char *>(bad) - blockSize >= static_cast<char *>(page->DataPtr))
                    {
                        const unsigned int *prev = reinterpret_cast<const unsigned int *>(reinterpret_cast<char *>(bad) - blockSize);
                        const tMemHeader *h = reinterpret_cast<const tMemHeader *>(prev);
                        fprintf(stderr, "[dsoa] STOMP bucket %d page %p block %p next %p (blocksize %u, at an Alloc of %u): block before it "
                                      "%p request %u cat %u check %08x words %08x %08x %08x %08x\n",
                                      b, page, bad, bad->Next, blockSize, size, prev, h->size_request, h->iheap_header.mCategoryID,
                                      h->checkvalue, prev[sizeof(tMemHeader) / 4], prev[sizeof(tMemHeader) / 4 + 1],
                                      prev[sizeof(tMemHeader) / 4 + 2], prev[sizeof(tMemHeader) / 4 + 3]);
                        bad->Next = NULL;   // cut the list: report each stomp once
                    }
                    else
                    {
                        fprintf(stderr, "[dsoa] STOMP bucket %d page %p: free link %p outside the heap\n", b, page, block);
                        *link = NULL;
                    }
                    break;
                }
                link = &block->Next;
            }
        }
}
#endif

bool DynamicSmallOjbectAllocator::ValidateBlock(int bucket)
{
    for (Page *page = mPageTable[bucket].GetHead(); page != NULL; page = page->Next)
    {
        Block *block = page->FreeBlock;
        if (block == NULL)
            continue;
        if (!Contains(block))
            return false;

        // fast moves two blocks for each one block moves: on a loop it catches up with block.
        Block *fast = block->Next;
        while (block->Next != NULL)
        {
#line 297
            XCORE_ASSERT_MSG(block != fast, "You just created a loop in the free list... that will lead to pain.");
            if (!Contains(block->Next))
                return false;
            block = block->Next;
            if (fast != NULL && fast->Next != NULL)
                fast = fast->Next->Next;
            else
                fast = NULL;
        }
    }
    return true;
}

/**
  \brief Frees a small block: it goes on its page's free list (the page moves to the head of
         its bucket's list), and a page with no block left goes back to the page allocator.
  \param ptr  The memory, as Alloc returned it.
  \return     false when ptr is not in the allocator's memory (or not in a page).
*/
// 0x8391AA80
bool DynamicSmallOjbectAllocator::Free(void *ptr)
{
    if (ptr < mHeapStart || ptr >= mHeapEnd)
        return false;

#line 323
    XCORE_ASSERT(ptr != NULL);
    tMemHeader *memHeader = GetHeader(ptr);
#line 327
    XCORE_ASSERT(memHeader->checkvalue == kSmallBlockAllocatorCheckValue);

    Block *block = reinterpret_cast<Block *>(memHeader);
    Page *page = GetPage(reinterpret_cast<unsigned int>(block));
    if (reinterpret_cast<char *>(block) < reinterpret_cast<char *>(page) ||
        reinterpret_cast<char *>(block) >= reinterpret_cast<char *>(page) + kPageSize)
    {
#line 338
        XCORE_ASSERT_MSG(false, "Page is out of range ptr = %d, page = %d, size = %d", block, page, kPageSize);
        return false;
    }

    mMutex.Lock();

    const int i = kBucketBlockIndexTable[(page->BlockSize - 1u) / 16 + 1];
    if (--page->NumBlocksAlloc == 0)
    {
        // The page is empty: give it back.
        mPageTable[i].Remove(page);
        mAllocator.FreePage(page);
        --pagesForBucket[i];
        --mNumPages;
    }
    else
    {
        // The block goes on the page's free list, the page to the head of the list.
        block->Next = page->FreeBlock;
        page->FreeBlock = block;
        if (page != mPageTable[i].GetHead())
        {
            mPageTable[i].Remove(page);
            mPageTable[i].AddToHead(page);
        }
    }

#line 379
    if (gEnableValidation)
        XCORE_ASSERT(ValidateBlock(i));
    mMutex.Unlock();
    return true;
}

/**
  \brief The block size of a bucket.
*/
// 0x83913258
int DynamicSmallOjbectAllocator::GetBucketSize(int bucket)
{
#line 389
    XCORE_ASSERT(bucket < DynamicSmallOjbectAllocator::kNumBuckets);
    return kBucketBlockSize[bucket];
}

/**
  \brief The size of the block that holds p (its page's block size).
  \param p  The memory, as Alloc returned it.
  \return   The block size; 0 for NULL or a block outside its page.
*/
// 0x839132B8
unsigned int DynamicSmallOjbectAllocator::GetBlockSize(void *p) const
{
    if (p != NULL)
    {
        const char *block = reinterpret_cast<const char *>(GetHeader(p));
        const Page *page = GetPage(reinterpret_cast<unsigned int>(block));
        if (block >= reinterpret_cast<const char *>(page) && block < reinterpret_cast<const char *>(page) + kPageSize)
            return page->BlockSize;
    }
    return 0;
}

/**
  \brief Whether ptr lies in the allocator's memory.
*/
// 0x83913300
bool DynamicSmallOjbectAllocator::Contains(const void *ptr) const
{
    if (ptr >= mHeapStart && ptr < mHeapEnd)
        return true;
    return false;
}

/**
  \brief Prints a trace line.
  \param text     The line.
  \param context  Unused.
*/
// 0x83913328
void DynamicSmallOjbectAllocator::TraceFunction(const char *text, void *context)
{
    printf("%s", text);
}

/**
  \brief Prints a line per page of every bucket: address of the first block, page size, block
         size and block count.
*/
// 0x83913338
void DynamicSmallOjbectAllocator::Trace()
{
    for (int i = 0; i < kNumBuckets; ++i)
    {
        for (Page *page = mPageTable[i].GetHead(); page != NULL; page = page->Next)
        {
            char buffer[2048];
            rw::core::stdc::MemFill32(buffer, 0, sizeof(buffer));
            rw::core::stdc::Sprintf(buffer, "addr: 0x%08x\tpage:\t%10u\tblock:\t%8u\tcount:\t%6u\n",
                                    page->DataPtr, kPageSize, page->BlockSize, page->NumBlocks);
            TraceFunction(buffer, NULL);
        }
    }
}

// 0x839133C8
unsigned int DynamicSmallOjbectAllocator::GetNumPages() const
{
    return mNumPages;
}

/**
  \brief The number of blocks in a bucket's pages.
*/
// 0x839133D0
unsigned int DynamicSmallOjbectAllocator::GetNumBlocks(int bucket) const
{
    return GetAllocsPerPage(kBucketBlockSize[bucket]) * pagesForBucket[bucket];
}

/**
  \brief The number of free blocks in a bucket's pages.
*/
// 0x83913410
unsigned int DynamicSmallOjbectAllocator::GetNumBlocksFree(int bucket) const
{
    unsigned int count = 0;
    mMutex.Lock();
    for (const Page *page = mPageTable[bucket].GetHead(); page != NULL; page = page->Next)
    {
        for (const Block *block = page->FreeBlock; block != NULL; block = block->Next)
            ++count;
    }
    mMutex.Unlock();
    return count;
}

/**
  \brief The bytes of the pages in use.
*/
// 0x83913490
unsigned int DynamicSmallOjbectAllocator::GetMemoryUsage() const
{
    return mNumPages * kPageSize;
}

/**
  \brief The most bytes of pages that were ever in use at once.
*/
// 0x839134A0
unsigned int DynamicSmallOjbectAllocator::GetMemoryHighWater() const
{
    return mHighWaterPages * kPageSize;
}

// 0x839134B0
PageAllocator::PageAllocator()
    : mData(NULL),
      mPageSize(0),
      mNumPages(0),
      mNumAlloc(0),
      mFreePages(NULL)
{
}

/**
  \brief Destroys the page allocator; every page must have been freed.
*/
// 0x839134D0
PageAllocator::~PageAllocator()
{
#line 512
    XCORE_ASSERT_MSG(mNumAlloc == 0, "Unfreed pages detected");
    mData = NULL;
    mFreePages = NULL;
}

/**
  \brief Cuts a memory block into pages, all free.
  \param pData     The memory; aligned to pageSize.
  \param heapSize  Its size; a multiple of pageSize.
  \param pageSize  The page size; a power of two.
*/
// 0x83917D40
void PageAllocator::Init(void *pData, unsigned int size, unsigned int pageSize)
{
#line 522
    XCORE_ASSERT_MSG(mData == NULL, "PageAllocator::Init already Initialized");
    XCORE_ASSERT_MSG(xcore::IsPower2(pageSize), "PageAllocator::Init pageSize must be a power of two");
    XCORE_ASSERT_MSG(xcore::IsAligned(pData, pageSize), "PageAllocator::Init page memory must be aligned to pageSize");
    XCORE_ASSERT_MSG(size % pageSize == 0, "PageAllocator::Init page memory heap must be a multiple of pageSize");

    mData = pData;
    mHeapSize = size;
    mPageSize = pageSize;
    mFreePages = static_cast<tPageHeader *>(pData);
    mNumPages = size / pageSize;

    // The free list runs through the pages in address order.
    tPageHeader *page = static_cast<tPageHeader *>(pData);
    for (unsigned int n = 0; n < mNumPages - 1; ++n)
    {
        page->checkValue = kPageCheckValue;
        page->pNext = reinterpret_cast<tPageHeader *>(reinterpret_cast<char *>(page) + pageSize);
        page = page->pNext;
    }
    page->checkValue = kPageCheckValue;
    page->pNext = NULL;
}

/**
  \brief Takes a free page.
  \return The page; NULL when none is left.
*/
// 0x83913538
void *PageAllocator::MallocPage()
{
    void *page = NULL;
    tPageHeader *freePage = mFreePages;
    if (freePage != NULL)
    {
#line 554
        XCORE_ASSERT_MSG(freePage->checkValue == kPageCheckValue, "Page memory stomp detected");
        mFreePages = mFreePages->pNext;
        ++mNumAlloc;
        page = freePage;
    }
    return page;
}

/**
  \brief Gives a page back.
  \param mem  The page, as MallocPage returned it.
*/
// 0x83917EA0
void PageAllocator::FreePage(void *mem)
{
#line 566
    XCORE_ASSERT(mem);
    XCORE_ASSERT_MSG(mem >= mData && mem < static_cast<char *>(mData) + mHeapSize, "memory ptr is not in heap range!");
    XCORE_ASSERT_MSG(xcore::IsAligned(mem, mPageSize), "mem is not a page ptr");

    tPageHeader *page = static_cast<tPageHeader *>(mem);
    page->pNext = mFreePages;
    page->checkValue = kPageCheckValue;
    mFreePages = page;
    --mNumAlloc;
}

} // namespace Allocator
} // namespace EA
