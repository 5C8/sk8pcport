// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionSmallAlloc: Lion's small-block allocator: pages carved into zones of 8 to 254 bytes, kept in
/// free lists by size and merged with their free neighbours on release.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals, the data members of the three structures and the assert macro are reconstructions;
/// the layouts come from the code; the page allocation sits on the line the binary passes, 418).

#include "lionsmallalloc.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <stddef.h>

/// Lion's fatal check: a failed one writes to address 0.  Volatile so the store stays: a plain
/// store through a null pointer is undefined, and clang deleted it and treated the failure path as
/// unreachable (assuming every checked condition true) instead of faulting as the console does.
#define LSA_ASSERT(expr) if (!(expr)) { *(volatile int *)NULL = 0; }

namespace LionSmallAlloc
{

/// Header of a zone (6 bytes): its size (even, at most eZONE_SIZE_MAX) with the allocated flag in bit 0,
/// and, while the zone is free, the offsets (from the page's mpData) of its neighbours in the free list
/// of its size. The zone's last byte repeats its size, so the zone before an address can be found. An
/// allocated block starts right after the size byte.
struct sLSABinItem
{
    unsigned char mSizeFlag;
    unsigned char mPad;
    unsigned short mPrevOff;
    unsigned short mNextOff;

    // 0x831E88D0
    unsigned char GetSize() const
    {
        return mSizeFlag & 0xFE;
    }

    // 0x831E88E0: also clears the allocated flag.
    void SetSize(unsigned char aSize)
    {
        mSizeFlag = aSize & 0xFE;
    }

    // 0x831E88F0
    unsigned char GetAllocFlag() const
    {
        return mSizeFlag & 1;
    }

    // 0x831E8900
    void SetAllocFlag(unsigned char aFlag)
    {
        mSizeFlag = (mSizeFlag & 0xFE) | (aFlag & 1);
    }

    // 0x831E8910
    unsigned short GetNextOff() const
    {
        return mNextOff;
    }

    // 0x831E8918
    void SetNextOff(unsigned short aOffset)
    {
        mNextOff = aOffset;
    }

    // 0x831E8920
    unsigned short GetPrevOff() const
    {
        return mPrevOff;
    }

    // 0x831E8928
    void SetPrevOff(unsigned short aOffset)
    {
        mPrevOff = aOffset;
    }

    void MarkZone(unsigned int);
};

/// A page (1044-byte header, then mDataSize bytes of zones): the free lists by zone size, the
/// allocation counts, and the next page.
struct sLSAPage
{
    sLSABinItem *mpBins[255];           ///< Free zones by size (even sizes 8..254).
    int mAllocCount;
    unsigned int mAllocBytes;
    int mDataSize;
    unsigned int mPermanentFlag;        ///< The first page (Init's): never released.
    unsigned char *mpData;
    sLSAPage *mpNext;

    void BinItemUnlink(sLSABinItem *);
    void BinItemLink(sLSABinItem *, unsigned int);
    void Init(unsigned int);
};

/// A run of free bytes being gathered (from a released zone and its free neighbours) and put back into
/// the free lists.
struct sLSAMerge
{
    sLSABinItem *mpItem;
    unsigned int mSize;
    sLSAPage *mpPage;

    void Init(sLSABinItem *, sLSAPage *);
    void MergeForward();
    void MergeBackward();
    void BinsBuild();
};

enum
{
    eZONE_SIZE_MIN = 8,
    eZONE_SIZE_MAX = 0xFE
};

// The map puts these in LionSmallAlloc.obj (in this order).
unsigned int mGrowthSize;
sLSAPage *mpPages;
unsigned int mMainSize;
EA::Allocator::ITaggedAllocator *mpAllocator;

/**
  \brief Releases every page (the page list is left as it was).
*/
// 0x831E8930
void DeInit()
{
    sLSAPage *pPage = mpPages;

    while (pPage != NULL)
    {
        sLSAPage *pNext = pPage->mpNext;

        mpAllocator->Free(pPage, 0);
        pPage = pNext;
    }
}

// 0x831E8998
void Flush()
{
}

/**
  \brief Takes a zone out of the free list of its size.
  \param apItem  The zone (NULL is ignored).
*/
// 0x831E89A0
void sLSAPage::BinItemUnlink(sLSABinItem *apItem)
{
    sLSABinItem *pNext = NULL;

    if (apItem == NULL)
    {
        return;
    }

    const unsigned int size = apItem->GetSize();

    if (apItem->GetNextOff() != 0)
    {
        pNext = reinterpret_cast<sLSABinItem *>(mpData + apItem->GetNextOff());
        pNext->SetPrevOff(apItem->GetPrevOff());
    }

    if (apItem->GetPrevOff() != 0)
    {
        reinterpret_cast<sLSABinItem *>(mpData + apItem->GetPrevOff())->SetNextOff(apItem->GetNextOff());
    }

    if (mpBins[size] == apItem)
    {
        mpBins[size] = pNext;
    }

    apItem->SetNextOff(0);
    apItem->SetPrevOff(0);
}

/**
  \brief Page that holds an address.
  \param apBlock  The address.
  \return         Its page, NULL when no page holds it.
*/
// 0x831E8A10
sLSAPage *PageFind(void *apBlock)
{
    for (sLSAPage *pPage = mpPages; pPage != NULL; pPage = pPage->mpNext)
    {
        const int offset = static_cast<unsigned char *>(apBlock) - pPage->mpData;

        if (offset < pPage->mDataSize && offset >= 0)
        {
            return pPage;
        }
    }

    return NULL;
}

/**
  \brief Starts a run at a zone.
  \param apItem  The zone.
  \param apPage  Its page.
*/
// 0x831E8A58
void sLSAMerge::Init(sLSABinItem *apItem, sLSAPage *apPage)
{
    mpItem = apItem;
    mpPage = apPage;
    mSize = 0;
}

/**
  \brief Sets the run to the zone's size and adds the free zones after it, until an allocated one (or
         until both the run and the next zone are of the largest size).
*/
// 0x831E8A70
void sLSAMerge::MergeForward()
{
    unsigned char *pStart = reinterpret_cast<unsigned char *>(mpItem);

    mSize = mpItem->GetSize();

    sLSABinItem *pItem = reinterpret_cast<sLSABinItem *>(pStart + mSize);

    while (!pItem->GetAllocFlag())
    {
        if (pItem->GetSize() >= eZONE_SIZE_MAX && mSize >= eZONE_SIZE_MAX)
        {
            break;
        }

        mpPage->BinItemUnlink(pItem);
        mSize += pItem->GetSize();
        pItem = reinterpret_cast<sLSABinItem *>(pStart + mSize);
    }
}

/**
  \brief Adds the free zones before the run to it, until an allocated one (or until both the run and
         the zone are of the largest size); the run then starts at the first of them.
*/
// 0x831E8B40
void sLSAMerge::MergeBackward()
{
    unsigned char *pItemBytes = reinterpret_cast<unsigned char *>(mpItem);
    sLSABinItem *pItem = reinterpret_cast<sLSABinItem *>(pItemBytes - pItemBytes[-1]);

    while (!pItem->GetAllocFlag())
    {
        if (pItem->GetSize() >= eZONE_SIZE_MAX && mSize >= eZONE_SIZE_MAX)
        {
            break;
        }

        mpPage->BinItemUnlink(pItem);
        mSize += pItem->GetSize();
        mpItem = pItem;

        pItemBytes = reinterpret_cast<unsigned char *>(pItem);
        pItem = reinterpret_cast<sLSABinItem *>(pItemBytes - pItemBytes[-1]);
    }
}

/**
  \brief Writes a zone's size into its first byte (allocated flag cleared) and its last byte.
  \param aSize  The size (must be even).
*/
// 0x831E8C10
void sLSABinItem::MarkZone(unsigned int aSize)
{
    LSA_ASSERT((aSize & 1) == 0);

    SetSize((unsigned char)aSize);
    reinterpret_cast<unsigned char *>(this)[aSize - 1] = (unsigned char)aSize;
}

/**
  \brief Allocates a free zone of exactly the needed size, from the first page that has one.
  \param aSize  Bytes wanted.
  \return       The block, NULL when no page has such a zone (or above 251 bytes).
*/
// 0x831E8C38
void *BinBestAlloc(unsigned int aSize)
{
    // The size byte and the trailing size byte, rounded up to even.
    int size = (aSize + 3) & ~1;

    if (size >= 255)
    {
        return NULL;
    }

    if (size < eZONE_SIZE_MIN)
    {
        size = eZONE_SIZE_MIN;
    }

    for (sLSAPage *pPage = mpPages; pPage != NULL; pPage = pPage->mpNext)
    {
        if (pPage->mpBins[size] != NULL)
        {
            sLSABinItem *pItem = pPage->mpBins[size];

            pPage->BinItemUnlink(pItem);
            pItem->MarkZone(size);
            pItem->SetAllocFlag(1);
            ++pPage->mAllocCount;
            pPage->mAllocBytes += size;

            return reinterpret_cast<unsigned char *>(pItem) + 1;
        }
    }

    return NULL;
}

/**
  \brief Puts a zone at the head of the free list of its size.
  \param apItem  The zone (NULL is ignored).
  \param aSize   Its size (above eZONE_SIZE_MAX is ignored).
*/
// 0x831E8D18
void sLSAPage::BinItemLink(sLSABinItem *apItem, unsigned int aSize)
{
    if (apItem != NULL && aSize <= eZONE_SIZE_MAX)
    {
        apItem->MarkZone(aSize);
        apItem->SetAllocFlag(0);

        sLSABinItem *pHead = mpBins[aSize];

        apItem->SetPrevOff(0);

        if (pHead != NULL)
        {
            pHead->SetPrevOff(reinterpret_cast<unsigned char *>(apItem) - mpData);
            apItem->SetNextOff(reinterpret_cast<unsigned char *>(pHead) - mpData);
        }
        else
        {
            apItem->SetNextOff(0);
        }

        mpBins[aSize] = apItem;
    }
}

/**
  \brief Puts the run back into the free lists: zones of the largest size while more than
         eZONE_SIZE_MAX + eZONE_SIZE_MIN bytes are left, then the rest as one zone, or as two even
         halves when it is too big for one.
*/
// 0x831E8D98
void sLSAMerge::BinsBuild()
{
    sLSABinItem *pItem = mpItem;

    while (mSize > eZONE_SIZE_MAX + eZONE_SIZE_MIN)
    {
        mpPage->BinItemLink(pItem, eZONE_SIZE_MAX);
        pItem = reinterpret_cast<sLSABinItem *>(reinterpret_cast<unsigned char *>(pItem) + eZONE_SIZE_MAX);
        mSize -= eZONE_SIZE_MAX;
    }

    unsigned int size = mSize;

    if (size > eZONE_SIZE_MAX)
    {
        unsigned int firstSize = size >> 1;
        unsigned int secondSize = size >> 1;

        // Keep both halves even.
        if (firstSize & 1)
        {
            ++firstSize;
            --secondSize;
        }

        mpPage->BinItemLink(pItem, firstSize);
        size = secondSize;
        pItem = reinterpret_cast<sLSABinItem *>(reinterpret_cast<unsigned char *>(pItem) + firstSize);
    }

    mpPage->BinItemLink(pItem, size);
}

/**
  \brief Allocates from the first free zone of at least the needed size, splitting off the front of
         the zone as a free zone when at least eZONE_SIZE_MIN bytes are left over.
  \param aSize  Bytes wanted.
  \return       The block, NULL when no page has a big enough zone.
*/
// 0x831E8E90
void *BinSplitAlloc(unsigned int aSize)
{
    int size = (aSize + 3) & ~1;
    sLSAPage *pPage = mpPages;

    if (size < eZONE_SIZE_MIN)
    {
        size = eZONE_SIZE_MIN;
    }

    for (; pPage != NULL; pPage = pPage->mpNext)
    {
        for (int binSize = size; binSize <= eZONE_SIZE_MAX; binSize += 2)
        {
            if (pPage->mpBins[binSize] != NULL)
            {
                unsigned char *pZone = reinterpret_cast<unsigned char *>(pPage->mpBins[binSize]);

                pPage->BinItemUnlink(reinterpret_cast<sLSABinItem *>(pZone));

                const int rest = binSize - size;

                if (rest >= eZONE_SIZE_MIN)
                {
                    pPage->BinItemLink(reinterpret_cast<sLSABinItem *>(pZone), rest);
                    pZone += rest;
                }
                else
                {
                    // Too little left over: the whole zone is handed out.
                    size = binSize;
                }

                ++pPage->mAllocCount;
                pPage->mAllocBytes += size;

                sLSABinItem *pItem = reinterpret_cast<sLSABinItem *>(pZone);

                pItem->MarkZone(size);
                pItem->SetAllocFlag(1);

                return pZone + 1;
            }
        }
    }

    return NULL;
}

/**
  \brief Releases a block: merges its zone with the free zones around it, and releases its page when
         nothing is allocated there any more (except the first page).
  \param apBlock  The block (NULL is ignored).
*/
// 0x831E9058
void DeAlloc(void *apBlock)
{
    if (apBlock == NULL)
    {
        return;
    }

    unsigned char *pBlock = static_cast<unsigned char *>(apBlock);
    sLSABinItem *pItem = reinterpret_cast<sLSABinItem *>(pBlock - 1);

    // The size byte must be repeated in the zone's last byte (pBlock + size - 2), and the zone allocated.
    LSA_ASSERT(pItem->GetSize() == pBlock[pItem->GetSize() - 2] && pItem->GetAllocFlag() == 1);

    pItem->SetAllocFlag(0);

    sLSAPage *pPage = PageFind(apBlock);

    LSA_ASSERT(pPage != NULL);

    --pPage->mAllocCount;
    pPage->mAllocBytes -= pItem->GetSize();

    sLSAMerge merge;

    merge.Init(pItem, pPage);
    merge.MergeForward();
    merge.MergeBackward();
    merge.BinsBuild();

    if (pPage->mAllocCount <= 0 && !pPage->mPermanentFlag)
    {
        // The walk also stops at a page linked to itself, which is then the one unlinked.
        if (mpPages != NULL)
        {
            sLSAPage **ppLink = &mpPages;
            sLSAPage *pLinked;

            for (pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
            {
                if (pLinked == pPage || pLinked->mpNext == pLinked)
                {
                    break;
                }

                ppLink = &pLinked->mpNext;
            }

            if (pLinked != NULL)
            {
                *ppLink = pLinked->mpNext;
                pLinked->mpNext = NULL;
            }
        }

        mpAllocator->Free(pPage, 0);
    }
}

/**
  \brief Sets up a page: empty free lists, an allocated eZONE_SIZE_MIN guard zone at each end of the data
         (so merges stop there), and the bytes between them as free zones.
  \param aSize  Bytes of the page, header included.
*/
// 0x831E91B0
void sLSAPage::Init(unsigned int aSize)
{
    for (unsigned int bin = 0; bin < 255; ++bin)
    {
        mpBins[bin] = NULL;
    }

    mPermanentFlag = 0;
    mAllocCount = 0;
    mAllocBytes = 0;
    mpNext = NULL;
    mpData = reinterpret_cast<unsigned char *>(this + 1);
    mDataSize = aSize - sizeof(sLSAPage);

    sLSABinItem *pFirst = reinterpret_cast<sLSABinItem *>(mpData);

    pFirst->MarkZone(eZONE_SIZE_MIN);
    pFirst->SetPrevOff(0);
    pFirst->SetNextOff(0);
    pFirst->SetAllocFlag(1);

    sLSABinItem *pLast = reinterpret_cast<sLSABinItem *>(mpData + mDataSize - eZONE_SIZE_MIN);

    pLast->MarkZone(eZONE_SIZE_MIN);
    pLast->SetPrevOff(0);
    pLast->SetNextOff(0);
    pLast->SetAllocFlag(1);

    sLSAMerge merge;

    merge.Init(reinterpret_cast<sLSABinItem *>(mpData + eZONE_SIZE_MIN), this);
    merge.mSize = mDataSize - 2 * eZONE_SIZE_MIN;
    merge.BinsBuild();
}

/**
  \brief Allocates a page and appends it to the page list.
  \param aSize  Bytes of the page, header included.
  \return       The page, NULL when the allocation failed.
*/
// 0x831E9278
sLSAPage *PageCreate(unsigned int aSize)
{
#line 418 // the binary's allocation line
    sLSAPage *pPage = static_cast<sLSAPage *>(mpAllocator->Alloc(aSize, __FILE__, __LINE__));

    if (pPage != NULL)
    {
        pPage->Init(aSize);

        sLSAPage **ppLink = &mpPages;

        for (sLSAPage *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            ppLink = &pLinked->mpNext;
        }

        *ppLink = pPage;
    }

    return pPage;
}

/**
  \brief Starts the allocator with its first (permanent) page.
  \param apAllocator  Allocator of the pages.
  \param aMainSize    Bytes of the first page.
  \param aGrowthSize  Bytes of each page added when the others are full.
*/
// 0x831E9310
void Init(EA::Allocator::ITaggedAllocator *apAllocator, unsigned int aMainSize, unsigned int aGrowthSize)
{
    mpPages = NULL;
    mpAllocator = apAllocator;
    mMainSize = aMainSize;
    mGrowthSize = aGrowthSize;

    PageCreate(aMainSize);

    if (mpPages != NULL)
    {
        mpPages->mPermanentFlag = 1;
    }
}

/**
  \brief Allocates a block: a zone of the exact size, else a split zone, else a split zone of a new
         page of mGrowthSize bytes.
  \param aSize  Bytes wanted.
  \return       The block, NULL when even the new page could not give one.
*/
// 0x831E9378
void *Alloc(unsigned int aSize)
{
    void *pBlock = BinBestAlloc(aSize);

    if (pBlock == NULL)
    {
        pBlock = BinSplitAlloc(aSize);

        if (pBlock == NULL)
        {
            PageCreate(mGrowthSize);
            pBlock = BinSplitAlloc(aSize);
        }
    }

    return pBlock;
}

} // namespace LionSmallAlloc
