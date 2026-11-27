// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::PhysicalStompAllocator: a heap of physical memory that gives every block pages of its
/// own between two read-only pages, to catch writes past either end of a block.

#ifndef SOURCE_PHYSICALSTOMPALLOCATOR_H
#define SOURCE_PHYSICALSTOMPALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "cheap.h"
#include "xcore/impl/assert.h"
#include "rw/core/stdc/string.h"    // rw::core::stdc::Snprintf, rw::core::stdc::MemFill32

#include <xtl.h>

namespace xcore {

/// Written into MemInfo::sentinel of every block; Free breaks into the debugger when it has
/// changed.
const unsigned int kPhysicalStompSentinel = 0xBAADBAAD;

/// Fills the unused end of every block (from its size up to its aligned size); Free asserts that
/// it is still there.
const unsigned int kPhysicalStompCheckValue = 0xBAADF00D;

/// Granularity of XPhysicalAlloc and XPhysicalProtect.
const unsigned int kPhysicalStompPageSize = 4096;

/// A heap of physical memory for finding stomps (XAllocator's kHeapType_PhysicalStompDetect):
/// every block gets memory of its own from XPhysicalAlloc, aligned to at least a page and placed
/// between two read-only pages, so that a write before or after it faults. The MemInfo sits at
/// the end of the first page, right in front of the block; the end of the block past its size
/// is filled with kPhysicalStompCheckValue, which Free checks.
///
/// The asserts' __LINE__ is in the binary: #line directives put them on the shipped file's lines.
class PhysicalStompAllocator : public IHeap
{
public:
    /// What goes in front of a block.
    struct MemInfo
    {
        unsigned int size;          ///< The size asked for.
        unsigned int size_reserve;  ///< Bytes allocated: the block and the two read-only pages.
        unsigned int aligned_size;  ///< The size rounded up to the alignment.
        void *base;                 ///< Start of the allocation (freed by Free).
        unsigned int sentinel;      ///< kPhysicalStompSentinel.
        IHeap::tMemHeader iheap_header;
    };

private:
    bool (*mpMallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *);
    void *mMallocFailureContext;
    char mName[129];

public:
    /**
      \brief Creates the heap and names it "<name> xcore::PhysicalStompAllocator".
      \param name  Name of the heap; must not be NULL.
    */
    // 0x83910970
    PhysicalStompAllocator(const char *name)
        : mpMallocFailureFunction(NULL)
        , mMallocFailureContext(NULL)
    {
#line 40
        XCORE_ASSERT_MSG(name != NULL, "Name must be provided for the heap!");
        rw::core::stdc::Snprintf(mName, sizeof(mName) - 1, "%s xcore::PhysicalStompAllocator", name);
        mName[sizeof(mName) - 1] = '\0';
    }

    // 0x839109F0
    virtual ~PhysicalStompAllocator()
    {
    }

    /**
      \brief Allocates a block of write-combined physical memory, aligned to at least a page,
             between two read-only pages; the bytes past size are filled with
             kPhysicalStompCheckValue. On failure the malloc failure function is called (or an
             assert fails), and the code goes on with the NULL allocation (as the binary does).
      \param size         Bytes wanted.
      \param align        Alignment of the block; raised to a page.
      \param alignOffset  Must be 0.
      \param flags        Kept in the IHeap header.
      \param catID        Memory category, kept in the IHeap header.
      \return             The block.
    */
    // 0x83915218
    virtual void *MallocAligned(unsigned int size, unsigned int align, unsigned int alignOffset, unsigned int flags, MemCategoryID catID)
    {
#line 63
        XCORE_ASSERT(alignOffset == 0);
        if (align < kPhysicalStompPageSize)
            align = kPhysicalStompPageSize;

        const unsigned int alignedSize = (size + align - 1) & ~(align - 1);
        const unsigned int reserveSize = alignedSize + 2 * kPhysicalStompPageSize;
        char *base = static_cast<char *>(XPhysicalAlloc(reserveSize, MAXULONG_PTR, 0, PAGE_READWRITE | PAGE_WRITECOMBINE));
        if (base == NULL)
            MallocFailed(size, reserveSize, 0);

        // The block starts after the first page; its MemInfo ends that page.
        char *block = base + kPhysicalStompPageSize;
        MemInfo *info = reinterpret_cast<MemInfo *>(block) - 1;
        info->size_reserve = reserveSize;
        info->aligned_size = alignedSize;
        info->base = base;
        info->size = size;
        info->sentinel = kPhysicalStompSentinel;
        info->iheap_header.mCategoryID = catID.GetID();
        info->iheap_header.mFlags = flags;
        rw::core::stdc::MemFill32(block, kPhysicalStompCheckValue, alignedSize);

        // The first and the last page become read-only.
        XPhysicalProtect(base, kPhysicalStompPageSize, PAGE_READONLY);
        XPhysicalProtect(base + reserveSize - kPhysicalStompPageSize, kPhysicalStompPageSize, PAGE_READONLY);
        return block;
    }

    /**
      \brief Frees a block: breaks into the debugger when its sentinel has changed, asserts that
             the fill past its size is intact, then frees its memory.
      \param p  The block.
    */
    // 0x83910A00
    virtual void Free(void *p)
    {
#line 117
        XCORE_ASSERT(p != 0);
        MemInfo *info = static_cast<MemInfo *>(p) - 1;
        if (info->sentinel != kPhysicalStompSentinel)
            DebugBreak();

        // (The walk assumes size is a multiple of 4, as the binary does.)
        const unsigned int *end = reinterpret_cast<const unsigned int *>(static_cast<char *>(p) + info->aligned_size);
        for (const unsigned int *i = reinterpret_cast<const unsigned int *>(static_cast<char *>(p) + info->size); i != end; ++i)
        {
#line 134
            XCORE_ASSERT(*i == kPhysicalStompCheckValue);
        }
        XPhysicalFree(info->base);
    }

    /**
      \brief The size of a block.
      \param p        The block.
      \param netSize  true: the size asked for (MemInfo::size); false: the bytes allocated for it
                      (MemInfo::size_reserve).
      \return         The size.
    */
    // 0x83910AB8
    virtual unsigned int GetBlockSize(const void *p, bool netSize)
    {
#line 144
        XCORE_ASSERT(p != 0);
        const MemInfo *info = static_cast<const MemInfo *>(p) - 1;
        if (!netSize)
            return info->size_reserve;
        return info->size;
    }

    // 0x83910B28
    virtual const char *GetName() const
    {
        return mName;
    }

    // 0x83910B30
    virtual void SetMallocFailureFunction(bool (*pMallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *), void *pContext)
    {
        mpMallocFailureFunction = pMallocFailureFunction;
        mMallocFailureContext = pContext;
    }

private:
    /**
      \brief Reports a failed allocation to the malloc failure function, or asserts when there is
             none.
      \param nMallocRequestedSize  The size asked for.
      \param nMaxAvailable         The size that was tried (with the read-only pages).
      \param nAvailable            Passed on to the failure function (0).
    */
    // 0x83910B40
    void MallocFailed(unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize, unsigned int nMaxAvailable)
    {
        if (mpMallocFailureFunction != NULL)
        {
            mpMallocFailureFunction(this, nMallocRequestedSize, nAllocatorRequestedSize, nMaxAvailable, mMallocFailureContext);
        }
        else
        {
#line 187
            XCORE_ASSERT_MSG(false, "**** PhysicalStompAllocator  Failed\n\t\tRequested = %d\n\t\tAttempt Reserved = %d\n", nMallocRequestedSize, nAllocatorRequestedSize);
        }
    }
};

} // namespace xcore

#endif // SOURCE_PHYSICALSTOMPALLOCATOR_H
