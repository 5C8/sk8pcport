// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Atomic operations on 32- and 64-bit values shared between jobs (Xenon Interlocked intrinsics).

#ifndef JOB_UTIL_ATOMIC_H
#define JOB_UTIL_ATOMIC_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Jobs {

bool AtomicCompareAndSwap(unsigned int *addressOfAtomic, unsigned int compare, unsigned int swap);

bool AtomicCompareAndSwap(unsigned __int64 *addressOfAtomic, unsigned __int64 compare, unsigned __int64 swap);

unsigned int AtomicIncrement(unsigned int *addressOfAtomic);

unsigned __int64 AtomicIncrement(unsigned __int64 *addressOfAtomic);

unsigned int AtomicDecrement(unsigned int *addressOfAtomic);

unsigned __int64 AtomicDecrement(unsigned __int64 *addressOfAtomic);

void AtomicAdd(unsigned int *addressOfAtomic, unsigned int value);

void AtomicAdd(unsigned __int64 *addressOfAtomic, unsigned __int64 value);

void AtomicSubtract(unsigned int *addressOfAtomic, unsigned int value);

void AtomicSubtract(unsigned __int64 *addressOfAtomic, unsigned __int64 value);

void AtomicStore(unsigned int *addressOfAtomic, unsigned int value);

void AtomicStore(unsigned __int64 *addressOfAtomic, unsigned __int64 value);

} // namespace Jobs
} // namespace EA

#endif // JOB_UTIL_ATOMIC_H
