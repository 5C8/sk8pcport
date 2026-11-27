// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::XVectorAllocator: the arrays behind XVectorPtr, allocated from an ICoreAllocator in whole,
/// aligned cache lines.

#include "xcore/impl/assert.h"
#include "xcore/impl/xvectorallocator.h"
#include "coreallocator/icoreallocator.h"

namespace xcore {

/// How the arrays are allocated.
enum
{
    kVectorAlignment = 128,     ///< Alignment of every array, and the unit its size is rounded up to.
    kVectorPadding = 256,       ///< Bytes allocated past the end of the rounded-up array.
    kAllocFlagWriteOnly = 2     ///< ICoreAllocator flags passed instead of MEM_PERM for a write-only array.
};

/**
  \brief Allocates an array: bytes rounded up to whole kVectorAlignment units plus kVectorPadding,
         aligned to kVectorAlignment, from the core allocator (which must be set).
  \param bytes       Size of the array.
  \param debug_name  Name of the allocation.
  \param writeonly   Whether the array is only written by the CPU (allocated with
                     kAllocFlagWriteOnly instead of MEM_PERM).
  \return            The array.
*/
// 0x83919AE0
// (#line: the shipped file has this function on line 35, the assert on line 36.)
#line 34
void *__restrict XVectorAllocator::PrivateAlloc(unsigned int bytes, const char *debug_name, bool writeonly)
{
    XCORE_ASSERT(mAllocator != NULL);
    const unsigned int size = ((bytes + (kVectorAlignment - 1)) & ~(kVectorAlignment - 1)) + kVectorPadding;
    const unsigned int flags = writeonly ? kAllocFlagWriteOnly : EA::Allocator::MEM_PERM;
    return mAllocator->Alloc(size, debug_name, flags, kVectorAlignment, 0);
}

/**
  \brief Frees an array from PrivateAlloc (nothing when ptr is NULL).
*/
// 0x8391B8B8
// (#line: the shipped file has this function on line 58, the assert on line 59.)
#line 57
void XVectorAllocator::PrivateFree(void *__restrict ptr)
{
    XCORE_ASSERT(mAllocator != NULL);
    if (ptr != NULL)
        mAllocator->Free(ptr, 0);
}

} // namespace xcore
