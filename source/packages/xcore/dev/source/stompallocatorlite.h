// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::StompAllocatorLite: a cCHeap that brackets every block with check values.

#ifndef SOURCE_STOMPALLOCATORLITE_H
#define SOURCE_STOMPALLOCATORLITE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "cheap.h"
#include "xcore/impl/assert.h"
#include "coreallocator/icoreallocator.h"   // EA::Allocator::MEM_PERM
#include "xcore/impl/dynamicsoa.h"  // EA::Allocator::GeneralAllocator
#include "rw/core/stdc/string.h"    // rw::core::stdc::Snprintf

#include <string.h>
#include <ppcintrinsics.h>          // __mftb32

namespace EA {
namespace Allocator {

class GeneralAllocator;

} // namespace Allocator
} // namespace EA

namespace xcore {

/// The check values written in front of (MemInfoHead::checkvalue) and right behind
/// (MemInfoTail::checkValue) every block of a StompAllocatorLite.
const unsigned int kStompAllocatorLiteCheckValueHead = 0xBAADF00D;
const unsigned int kStompAllocatorLiteCheckValueTail = 0xDECAFBAD;

/// A cCHeap for finding memory stomps cheaply (XAllocator's kHeapType_StompDetectLite): every
/// block gets a MemInfoHead (check value and IHeap header) in front of it and a MemInfoTail check
/// value right behind it, which are checked on every free, size query and validation. New blocks
/// are filled with a varying byte, freed ones with zeroes.
///
/// The asserts' __LINE__ is in the binary: #line directives put them on the shipped file's lines.
class StompAllocatorLite : public cCHeap
{
public:
    /// The check value right behind a block.
    struct MemInfoTail
    {
        unsigned int checkValue;
    };

    /// What goes in front of a block: its tail, a check value and the IHeap header.
    struct MemInfoHead
    {
        StompAllocatorLite::MemInfoTail *tail;
        unsigned int checkvalue;
        IHeap::tMemHeader iheap_header;
    };

private:
    char mName[129];

public:
    /**
      \brief Creates the heap over mem (see cCHeap) and names it "<name> xcore::StompAllocatorLite".
      \param name  Name of the heap; must not be NULL.
      \param mem   Memory of the heap.
      \param size  Size of mem in bytes.
    */
    StompAllocatorLite(const char *name, void *mem, unsigned int size)
        : cCHeap(name, mem, size)
    {
#line 23
        XCORE_ASSERT_MSG(name != NULL, "Name must be provided for the heap!");
        rw::core::stdc::Snprintf(mName, sizeof(mName) - 1, "%s xcore::StompAllocatorLite", name);
        mName[sizeof(mName) - 1] = '\0';
    }

    // The cCHeap destructor destroys the GeneralAllocator.
    virtual ~StompAllocatorLite()
    {
    }

    /**
      \brief Asserts that the check values in front of and behind a block are intact.
      \param head  The MemInfoHead in front of the block.
    */
    void CheckMemory(const StompAllocatorLite::MemInfoHead *head) const
    {
        // In front of the block: overwritten by an underrun.
#line 50
        XCORE_ASSERT(head->checkvalue == kStompAllocatorLiteCheckValueHead);

        // Behind the block: overwritten by an overrun.
        XCORE_ASSERT(GetTail(head)->checkValue == kStompAllocatorLiteCheckValueTail);
    }

    /// The tail of the block that head is in front of.
    const StompAllocatorLite::MemInfoTail *GetTail(const StompAllocatorLite::MemInfoHead *head) const
    {
        return head->tail;
    }

    /**
      \brief Allocates a block (size rounded up to align) from the GeneralAllocator, with a
             MemInfoHead in front of it and a MemInfoTail right behind it, and fills it with a
             varying byte (the low byte of the time base), so that code relying on new memory
             being zero shows up.
      \param size         Bytes wanted.
      \param align        Alignment of the block; at least kDEFAULT_ALIGN.
      \param alignOffset  Must be 0.
      \param flags        MEM_PERM allocates from the top of the heap; kept in the IHeap header.
      \param catID        Memory category, kept in the IHeap header.
      \return             The block.
    */
    virtual void *MallocAligned(unsigned int size, unsigned int align, unsigned int alignOffset, unsigned int flags, MemCategoryID catID)
    {
#line 66
        XCORE_ASSERT(alignOffset == 0);
        XCORE_ASSERT(align >= xcore::kDEFAULT_ALIGN);

        // Best fit in any case; permanent allocations from the top of the heap.
        int allocationFlags = EA::Allocator::GeneralAllocator::kAllocationFlagBestFit;
        if (flags & EA::Allocator::MEM_PERM)
            allocationFlags |= EA::Allocator::GeneralAllocator::kAllocationFlagHigh;

        // The block, its size rounded up to the alignment, sits between the head and the tail;
        // the head goes in front of the aligned address (alignment offset sizeof(MemInfoHead)).
        const unsigned int alignedSize = (size + align - 1) & ~(align - 1);
        const unsigned int realSize = alignedSize + sizeof(MemInfoHead) + sizeof(MemInfoTail);
        void *ptr = GetGeneralAllocator()->MallocAligned(realSize, align, alignOffset + sizeof(MemInfoHead), allocationFlags);
#line 80
        XCORE_ASSERT(ptr);

        MemInfoHead *head = static_cast<MemInfoHead *>(ptr);
        char *block = reinterpret_cast<char *>(head + 1);
        MemInfoTail *tail = reinterpret_cast<MemInfoTail *>(block + alignedSize);
        head->tail = tail;
        head->checkvalue = kStompAllocatorLiteCheckValueHead;
        tail->checkValue = kStompAllocatorLiteCheckValueTail;
        head->iheap_header.mCategoryID = catID.GetID();
        head->iheap_header.mFlags = flags;

        ++mAllocCount;
        mMemAlloced += GetGeneralAllocator()->GetBlockSize(ptr, false);
        if (mMemAlloced > mMemHighWater)
            mMemHighWater = mMemAlloced;
#line 98
        XCORE_ASSERT(GetGeneralAllocator()->GetBlockSize( ptr , false) >= realSize);

        memset(block, __mftb32(), alignedSize);
        return block;
    }

    /**
      \brief Frees a block after checking it: the whole GeneralAllocator block is cleared to zero,
             then freed.
      \param p  The block (NULL: nothing).
    */
    virtual void Free(void *p)
    {
        if (p != NULL)
        {
            MemInfoHead *head = static_cast<MemInfoHead *>(p) - 1;
            CheckMemory(head);
            mMemAlloced -= GetGeneralAllocator()->GetBlockSize(head, false);
            ++mFreeCount;
            memset(head, 0, GetGeneralAllocator()->GetUsableSize(head));
            GetGeneralAllocator()->Free(head);
        }
    }

    /**
      \brief The size of a block, after checking it.
      \param p        The block.
      \param netSize  true: the GeneralAllocator's net size less the head and the tail; false:
                      the gross size of the GeneralAllocator block.
      \return         The size in bytes.
    */
    virtual unsigned int GetBlockSize(const void *p, bool netSize)
    {
#line 129
        XCORE_ASSERT(p != 0);
        const MemInfoHead *head = static_cast<const MemInfoHead *>(p) - 1;
        CheckMemory(head);
        if (netSize)
            return GetGeneralAllocator()->GetBlockSize(head, true) - (sizeof(MemInfoHead) + sizeof(MemInfoTail));
        return GetGeneralAllocator()->GetBlockSize(head, false);
    }

    virtual const char *GetName() const
    {
        return mName;
    }

    /**
      \brief Whether ptr is a block of this heap; its check values are asserted when it is.
      \param ptr  The block.
      \return     false for NULL or an address the GeneralAllocator did not allocate.
    */
    virtual bool Validate(const void *ptr) const
    {
        if (ptr == NULL)
            return false;
        const MemInfoHead *head = static_cast<const MemInfoHead *>(ptr) - 1;
        if (GetGeneralAllocator()->ValidateAddress(head, EA::Allocator::GeneralAllocator::kAddressTypeSpecific) == NULL)
            return false;
        CheckMemory(head);
        return true;
    }

    /// Validates the whole GeneralAllocator heap (kHeapValidationLevelFull).
    virtual bool ValidateHeap()
    {
        return GetGeneralAllocator()->ValidateHeap(EA::Allocator::GeneralAllocator::kHeapValidationLevelFull);
    }
};

} // namespace xcore

#endif // SOURCE_STOMPALLOCATORLITE_H
