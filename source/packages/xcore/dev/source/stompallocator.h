// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::StompOverAllocator and xcore::StompUnderAllocator: heaps that give every block pages of
/// its own, so that writing past its end (over) or before its start (under) faults at once.

#ifndef SOURCE_STOMPALLOCATOR_H
#define SOURCE_STOMPALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "cheap.h"
#include "xcore/impl/assert.h"
#include "rw/core/stdc/string.h"    // rw::core::stdc::Snprintf

#include <xtl.h>

namespace xcore {

/// Written into MemInfo::sentinel of every stomp allocator block; Free breaks into the debugger
/// when it has changed.
const unsigned int kStompAllocatorSentinel = 0xBAADBAAD;

/// Granularity of VirtualAlloc and VirtualProtect.
const unsigned int kStompPageSize = 4096;

/// A heap for finding overruns (XAllocator's kHeapType_StompOverDetect): every block gets pages of
/// its own from VirtualAlloc, placed so that it ends exactly at the end of the committed pages;
/// the page after them is reserved but never committed, so the first byte written past the block
/// faults. A MemInfo (sizes, sentinel, IHeap header) sits right in front of the block.
///
/// The asserts' __LINE__ is in the binary: #line directives put them on the shipped file's lines.
class StompOverAllocator : public IHeap
{
public:
    /// What goes in front of a block.
    struct MemInfo
    {
        unsigned int available;     ///< The block's size rounded up to its alignment.
        unsigned int size;          ///< The size asked for.
        void *base;                 ///< Start of the VirtualAlloc reservation (freed by Free).
        unsigned int sentinel;      ///< kStompAllocatorSentinel.
        IHeap::tMemHeader iheap_header;
    };

private:
    bool (*mpMallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *);
    void *mMallocFailureContext;
    char mName[129];

public:
    /**
      \brief Creates the heap and names it "<name> xcore::StompOverAllocator".
      \param name  Name of the heap; must not be NULL.
    */
    StompOverAllocator(const char *name)
        : mpMallocFailureFunction(NULL)
        , mMallocFailureContext(NULL)
    {
#line 28
        XCORE_ASSERT_MSG(name != NULL, "Name must be provided for the heap!");
        rw::core::stdc::Snprintf(mName, sizeof(mName) - 1, "%s xcore::StompOverAllocator", name);
        mName[sizeof(mName) - 1] = '\0';
    }

    virtual ~StompOverAllocator()
    {
    }

    /**
      \brief Allocates a block (size rounded up to align) at the end of pages of its own, followed
             by a reserved page that is never committed. On failure the malloc failure function
             is called (or an assert fails) and NULL comes back.
      \param size         Bytes wanted.
      \param align        Alignment of the block; at least kDEFAULT_ALIGN.
      \param alignOffset  Must be 0.
      \param flags        Kept in the IHeap header.
      \param catID        Memory category, kept in the IHeap header.
      \return             The block, or NULL.
    */
    virtual void *MallocAligned(unsigned int size, unsigned int align, unsigned int alignOffset, unsigned int flags, MemCategoryID catID)
    {
#line 51
        XCORE_ASSERT(alignOffset == 0);
        XCORE_ASSERT(align >= xcore::kDEFAULT_ALIGN);

        // Commit whole pages for the block and its MemInfo; reserve one more page behind them.
        const unsigned int available = (size + align - 1) & ~(align - 1);
        const unsigned int commitSize = (available + sizeof(MemInfo) + kStompPageSize - 1) & ~(kStompPageSize - 1);
        const unsigned int reserveSize = commitSize + kStompPageSize;

        void *base = VirtualAlloc(NULL, reserveSize, MEM_RESERVE, PAGE_READWRITE);
        if (base != NULL)
        {
            void *p = VirtualAlloc(base, commitSize, MEM_COMMIT, PAGE_READWRITE);
            if (p != NULL)
            {
                // The block ends where the committed pages end.
                char *block = static_cast<char *>(p) + commitSize - available;
                MemInfo *info = reinterpret_cast<MemInfo *>(block) - 1;
                info->available = available;
                info->base = p;
                info->size = size;
                info->sentinel = kStompAllocatorSentinel;
                info->iheap_header.mCategoryID = catID.GetID();
                info->iheap_header.mFlags = flags;
                return block;
            }
        }

        // (A reservation whose commit failed is not released.)
        MallocFailed(size, reserveSize, 0);
#line 94
        XCORE_ASSERT(0);
        return NULL;
    }

    /// Frees a block: breaks into the debugger when its sentinel has changed, then releases its
    /// pages.
    virtual void Free(void *p)
    {
#line 101
        XCORE_ASSERT(p != 0);
        MemInfo *info = static_cast<MemInfo *>(p) - 1;
        if (info->sentinel != kStompAllocatorSentinel)
            DebugBreak();
        VirtualFree(info->base, 0, MEM_RELEASE);
    }

    /**
      \brief The size of a block.
      \param p        The block.
      \param netSize  true: the size rounded up to the alignment (MemInfo::available); false: the
                      size asked for (MemInfo::size).
      \return         The size in bytes.
    */
    virtual unsigned int GetBlockSize(const void *p, bool netSize)
    {
#line 117
        XCORE_ASSERT(p != 0);
        const MemInfo *info = static_cast<const MemInfo *>(p) - 1;
        if (netSize)
            return info->available;
        return info->size;
    }

    virtual const char *GetName() const
    {
        return mName;
    }

    virtual void SetMallocFailureFunction(bool (*pMallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *), void *pContext)
    {
        mpMallocFailureFunction = pMallocFailureFunction;
        mMallocFailureContext = pContext;
    }

private:
    /**
      \brief Reports a failed allocation to the malloc failure function, or asserts when there is
             none.
      \param nMallocRequestedSize  Bytes asked for.
      \param nMaxAvailable         Bytes the allocator tried to reserve.
      \param nAvailable            Passed on as the failure function's fourth argument.
    */
    void MallocFailed(unsigned int nMallocRequestedSize, unsigned int nMaxAvailable, unsigned int nAvailable)
    {
        if (mpMallocFailureFunction != NULL)
        {
            mpMallocFailureFunction(this, nMallocRequestedSize, nMaxAvailable, nAvailable, mMallocFailureContext);
        }
        else
        {
#line 158
            XCORE_ASSERT_MSG(false, "**** PhysicalStompAllocator  Failed\n\t\tRequested = %d\n\t\tAttempt Reserved = %d\n", nMallocRequestedSize, nMaxAvailable);
        }
    }
};

/// A heap for finding underruns (XAllocator's kHeapType_StompUnderDetect): every block gets pages
/// of its own from VirtualAlloc and starts right after the first of them, which holds the MemInfo
/// at its end and is made read-only, so that writing before the block faults.
class StompUnderAllocator : public IHeap
{
public:
    /// What goes in front of a block (at the end of the read-only page).
    struct MemInfo
    {
        unsigned int available;     ///< The block's size rounded up to its alignment.
        unsigned int size;          ///< The size asked for.
        void *base;                 ///< Start of the VirtualAlloc allocation (freed by Free).
        unsigned int sentinel;      ///< kStompAllocatorSentinel.
        IHeap::tMemHeader iheap_header;
    };

private:
    bool (*mpMallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *);
    void *mMallocFailureContext;
    char mName[129];

public:
    /**
      \brief Creates the heap and names it "<name> xcore::StompUnderAllocator".
      \param name  Name of the heap; must not be NULL.
    */
    StompUnderAllocator(const char *name)
        : mpMallocFailureFunction(NULL)
        , mMallocFailureContext(NULL)
    {
#line 182
        XCORE_ASSERT_MSG(name != NULL, "Name must be provided for the heap!");
        rw::core::stdc::Snprintf(mName, sizeof(mName) - 1, "%s xcore::StompUnderAllocator", name);
        mName[sizeof(mName) - 1] = '\0';
    }

    virtual ~StompUnderAllocator()
    {
    }

    /**
      \brief Allocates a block (size rounded up to align) right after a read-only page of its
             own. On failure the malloc failure function is called (or an assert fails) and NULL
             comes back.
      \param size         Bytes wanted.
      \param align        Alignment of the block; at least kDEFAULT_ALIGN.
      \param alignOffset  Must be 0.
      \param flags        Kept in the IHeap header.
      \param catID        Memory category, kept in the IHeap header.
      \return             The block, or NULL.
    */
    virtual void *MallocAligned(unsigned int size, unsigned int align, unsigned int alignOffset, unsigned int flags, MemCategoryID catID)
    {
#line 204
        XCORE_ASSERT(alignOffset == 0);
        XCORE_ASSERT(align >= xcore::kDEFAULT_ALIGN);

        // Whole pages for the MemInfo (rounded up to the alignment) and the block, plus the page
        // that the block follows.
        const unsigned int alignMask = ~(align - 1);
        const unsigned int available = (size + align - 1) & alignMask;
        const unsigned int headerSize = (sizeof(MemInfo) + align - 1) & alignMask;
        const unsigned int allocSize = ((headerSize + available + kStompPageSize - 1) & ~(kStompPageSize - 1)) + kStompPageSize;

        void *base = VirtualAlloc(NULL, allocSize, MEM_RESERVE, PAGE_READWRITE);
        if (base != NULL)
        {
            void *p = VirtualAlloc(base, allocSize, MEM_COMMIT, PAGE_READWRITE);
            if (p != NULL)
            {
                char *block = static_cast<char *>(p) + kStompPageSize;
                MemInfo *info = reinterpret_cast<MemInfo *>(block) - 1;
                DWORD old = 0;
                info->available = available;
                info->base = p;
                info->size = size;
                info->sentinel = kStompAllocatorSentinel;
                info->iheap_header.mCategoryID = catID.GetID();
                info->iheap_header.mFlags = flags;

                // The first page, holding the MemInfo, becomes read-only (0x02: PAGE_READONLY).
#line 246
                XCORE_ASSERT(VirtualProtect( p, 4096, 0x02, &old ));
                return block;
            }
        }

        // (A reservation whose commit failed is not released.)
        MallocFailed(size, allocSize, 0);
#line 253
        XCORE_ASSERT(0);
        return NULL;
    }

    /// Frees a block: breaks into the debugger when its sentinel has changed, then releases its
    /// pages.
    virtual void Free(void *p)
    {
#line 260
        XCORE_ASSERT(p != 0);
        MemInfo *info = static_cast<MemInfo *>(p) - 1;
        if (info->sentinel != kStompAllocatorSentinel)
            DebugBreak();
        VirtualFree(info->base, 0, MEM_RELEASE);
    }

    /**
      \brief The size of a block.
      \param p        The block.
      \param netSize  true: the size rounded up to the alignment (MemInfo::available); false: the
                      size asked for (MemInfo::size).
      \return         The size in bytes.
    */
    virtual unsigned int GetBlockSize(const void *p, bool netSize)
    {
#line 276
        XCORE_ASSERT(p != 0);
        const MemInfo *info = static_cast<const MemInfo *>(p) - 1;
        if (netSize)
            return info->available;
        return info->size;
    }

    virtual const char *GetName() const
    {
        return mName;
    }

    virtual void SetMallocFailureFunction(bool (*pMallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *), void *pContext)
    {
        mpMallocFailureFunction = pMallocFailureFunction;
        mMallocFailureContext = pContext;
    }

private:
    /**
      \brief Reports a failed allocation to the malloc failure function, or asserts when there is
             none.
      \param nMallocRequestedSize  Bytes asked for.
      \param nMaxAvailable         Bytes the allocator tried to allocate.
      \param nAvailable            Passed on as the failure function's fourth argument.
    */
    void MallocFailed(unsigned int nMallocRequestedSize, unsigned int nMaxAvailable, unsigned int nAvailable)
    {
        if (mpMallocFailureFunction != NULL)
        {
            mpMallocFailureFunction(this, nMallocRequestedSize, nMaxAvailable, nAvailable, mMallocFailureContext);
        }
        else
        {
#line 317
            XCORE_ASSERT_MSG(false, "**** PhysicalStompAllocator  Failed\n\t\tRequested = %d\n\t\tAttempt Reserved = %d\n", nMallocRequestedSize, nMaxAvailable);
        }
    }
};

} // namespace xcore

#endif // SOURCE_STOMPALLOCATOR_H
