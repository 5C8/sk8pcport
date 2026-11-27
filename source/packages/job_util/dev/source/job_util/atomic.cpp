// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Job Util atomic operations, built on the Xenon Interlocked intrinsics (which have no memory barrier).

#include "job_util/atomic.h"

#include <xtl.h>

namespace EA {
namespace Jobs {

/**
  \brief Atomically stores swap in *addressOfAtomic if it holds compare.
  \param addressOfAtomic  The value to update.
  \param compare          The value it must hold.
  \param swap             The new value.
  \return                 True if the value held compare (and was replaced).
*/
// 0x8392D7F8
bool AtomicCompareAndSwap(unsigned int *addressOfAtomic, unsigned int compare, unsigned int swap)
{
    return static_cast<unsigned int>(InterlockedCompareExchange(reinterpret_cast<volatile LONG *>(addressOfAtomic),
                                                                static_cast<LONG>(swap), static_cast<LONG>(compare))) == compare;
}

/**
  \brief 64-bit AtomicCompareAndSwap: stores swap in *addressOfAtomic if it holds compare.
  \param addressOfAtomic  The value to update.
  \param compare          The value it must hold.
  \param swap             The new value.
  \return                 True if the value held compare (and was replaced).
*/
// 0x8392D8D8
bool AtomicCompareAndSwap(unsigned __int64 *addressOfAtomic, unsigned __int64 compare, unsigned __int64 swap)
{
    return static_cast<unsigned __int64>(InterlockedCompareExchange64(reinterpret_cast<volatile LONG64 *>(addressOfAtomic),
                                                                      static_cast<LONG64>(swap), static_cast<LONG64>(compare))) == compare;
}

/**
  \brief Atomically adds one to *addressOfAtomic.
  \param addressOfAtomic  The value to increment.
  \return                 The incremented value.
*/
// 0x8392D848
unsigned int AtomicIncrement(unsigned int *addressOfAtomic)
{
    return static_cast<unsigned int>(InterlockedIncrement(reinterpret_cast<volatile LONG *>(addressOfAtomic)));
}

/**
  \brief Atomically adds one to the 64-bit *addressOfAtomic.
  \param addressOfAtomic  The value to increment.
  \return                 The incremented value.
*/
// 0x8392D920
unsigned __int64 AtomicIncrement(unsigned __int64 *addressOfAtomic)
{
    return static_cast<unsigned __int64>(InterlockedIncrement64(reinterpret_cast<volatile LONG64 *>(addressOfAtomic)));
}

/**
  \brief Atomically subtracts one from *addressOfAtomic.
  \param addressOfAtomic  The value to decrement.
  \return                 The decremented value.
*/
// 0x8392D870
unsigned int AtomicDecrement(unsigned int *addressOfAtomic)
{
    return static_cast<unsigned int>(InterlockedDecrement(reinterpret_cast<volatile LONG *>(addressOfAtomic)));
}

/**
  \brief Atomically subtracts one from the 64-bit *addressOfAtomic.
  \param addressOfAtomic  The value to decrement.
  \return                 The decremented value.
*/
// 0x8392D948
unsigned __int64 AtomicDecrement(unsigned __int64 *addressOfAtomic)
{
    return static_cast<unsigned __int64>(InterlockedDecrement64(reinterpret_cast<volatile LONG64 *>(addressOfAtomic)));
}

/**
  \brief Atomically adds value to *addressOfAtomic.
  \param addressOfAtomic  The value to update.
  \param value            The amount to add.
*/
// 0x8392D898
void AtomicAdd(unsigned int *addressOfAtomic, unsigned int value)
{
    InterlockedExchangeAdd(reinterpret_cast<volatile LONG *>(addressOfAtomic), static_cast<LONG>(value));
}

/**
  \brief Atomically adds value to the 64-bit *addressOfAtomic.
  \param addressOfAtomic  The value to update.
  \param value            The amount to add.
*/
// 0x8392D970
void AtomicAdd(unsigned __int64 *addressOfAtomic, unsigned __int64 value)
{
    InterlockedExchangeAdd64(reinterpret_cast<volatile LONG64 *>(addressOfAtomic), static_cast<LONG64>(value));
}

/**
  \brief Atomically subtracts value from *addressOfAtomic (adds its negation).
  \param addressOfAtomic  The value to update.
  \param value            The amount to subtract.
*/
// 0x8392DA10
void AtomicSubtract(unsigned int *addressOfAtomic, unsigned int value)
{
    InterlockedExchangeAdd(reinterpret_cast<volatile LONG *>(addressOfAtomic), -static_cast<LONG>(value));
}

/**
  \brief Atomically subtracts value from the 64-bit *addressOfAtomic (adds its negation).
  \param addressOfAtomic  The value to update.
  \param value            The amount to subtract.
*/
// 0x8392DA38
void AtomicSubtract(unsigned __int64 *addressOfAtomic, unsigned __int64 value)
{
    InterlockedExchangeAdd64(reinterpret_cast<volatile LONG64 *>(addressOfAtomic), -static_cast<LONG64>(value));
}

/**
  \brief Atomically stores value in *addressOfAtomic.
  \param addressOfAtomic  The value to update.
  \param value            The new value.
*/
// 0x8392D8B8
void AtomicStore(unsigned int *addressOfAtomic, unsigned int value)
{
    InterlockedExchange(reinterpret_cast<volatile LONG *>(addressOfAtomic), static_cast<LONG>(value));
}

/**
  \brief Atomically stores value in the 64-bit *addressOfAtomic.
  \param addressOfAtomic  The value to update.
  \param value            The new value.
*/
// 0x8392D990
void AtomicStore(unsigned __int64 *addressOfAtomic, unsigned __int64 value)
{
    InterlockedExchange64(reinterpret_cast<volatile LONG64 *>(addressOfAtomic), static_cast<LONG64>(value));
}

} // namespace Jobs
} // namespace EA
