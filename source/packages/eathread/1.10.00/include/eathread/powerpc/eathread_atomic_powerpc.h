// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AtomicInt for PowerPC (Xbox 360): an integer whose every operation is atomic, implemented
/// with the Interlocked intrinsics (lwarx/stwcx. loops, ldarx/stdcx. for 64 bits).

#ifndef EATHREAD_POWERPC_EATHREAD_ATOMIC_POWERPC_H
#define EATHREAD_POWERPC_EATHREAD_ATOMIC_POWERPC_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>

namespace EA {
namespace Thread {

/**
  \brief An integer of type T (32 or 64 bits) that can be read and changed from several threads.

  The operators are written once here; the operations themselves are specialized for each
  integer type below. Operations return the new value, except SetValue (the old value) and the
  postfix operators (the old value, as for plain integers).
*/
template <class T>
class AtomicInt
{
public:
    typedef T ValueType;

protected:
    volatile ValueType mValue;

public:
    // 0x82881FA0: AtomicInt<int>
    AtomicInt()
        { }

    // 0x82881170: AtomicInt<int>
    AtomicInt(ValueType n)
        { SetValue(n); }

    /// The value, read without synchronization.
    // 0x828BD970: AtomicInt<int>
    ValueType GetValueRaw() const
        { return mValue; }

    ValueType GetValue() const;
    ValueType SetValue(ValueType n);                                ///< \return  The previous value.
    bool      SetValueConditional(ValueType n, ValueType condition); ///< Sets n only if the value is condition; \return whether it was.
    ValueType Increment();
    ValueType Decrement();
    ValueType Add(ValueType n);

    // 0x82881198: AtomicInt<int>
    operator const ValueType() const
        { return GetValue(); }

    // 0x828811D0: AtomicInt<int>
    ValueType operator=(ValueType n)
        { return SetValue(n); }

    // 0x82882068: AtomicInt<unsigned int>
    ValueType operator+=(ValueType n)
        { return Add(n); }

    // 0x831FE8A0: AtomicInt<int>
    ValueType operator-=(ValueType n)
        { return Add(-n); }

    // 0x828C9420: AtomicInt<unsigned int>
    ValueType operator++()
        { return Increment(); }

    // 0x829B4720: AtomicInt<int>
    ValueType operator++(int)
        { return Increment() - 1; }

    // 0x831FE8F8: AtomicInt<int>
    ValueType operator--()
        { return Decrement(); }

    // 0x82881FA8: AtomicInt<int>
    ValueType operator--(int)
        { return Decrement() + 1; }
};

///////////////////////////////////////////////////////////////////////
// 32-bit: InterlockedXxx on the value as a LONG
///////////////////////////////////////////////////////////////////////

// GetValue is an atomic add of 0: it reads with a reservation, as the other operations do.

// 0x828805E8
template <> inline AtomicInt<int>::ValueType AtomicInt<int>::GetValue() const
    { return (ValueType)InterlockedExchangeAdd((LONG volatile *)&mValue, 0); }

// 0x82880620
template <> inline AtomicInt<unsigned int>::ValueType AtomicInt<unsigned int>::GetValue() const
    { return (ValueType)InterlockedExchangeAdd((LONG volatile *)&mValue, 0); }

// 0x82880658
template <> inline AtomicInt<int>::ValueType AtomicInt<int>::SetValue(ValueType n)
    { return (ValueType)InterlockedExchange((LONG volatile *)&mValue, (LONG)n); }

// 0x82880680
template <> inline AtomicInt<unsigned int>::ValueType AtomicInt<unsigned int>::SetValue(ValueType n)
    { return (ValueType)InterlockedExchange((LONG volatile *)&mValue, (LONG)n); }

// 0x828BD330
template <> inline bool AtomicInt<int>::SetValueConditional(ValueType n, ValueType condition)
    { return ((ValueType)InterlockedCompareExchange((LONG volatile *)&mValue, (LONG)n, (LONG)condition) == condition); }

template <> inline bool AtomicInt<unsigned int>::SetValueConditional(ValueType n, ValueType condition)
    { return ((ValueType)InterlockedCompareExchange((LONG volatile *)&mValue, (LONG)n, (LONG)condition) == condition); }

// 0x828BD390
template <> inline AtomicInt<int>::ValueType AtomicInt<int>::Increment()
    { return (ValueType)InterlockedIncrement((LONG volatile *)&mValue); }

// 0x828806A8
template <> inline AtomicInt<unsigned int>::ValueType AtomicInt<unsigned int>::Increment()
    { return (ValueType)InterlockedIncrement((LONG volatile *)&mValue); }

// 0x828806D8
template <> inline AtomicInt<int>::ValueType AtomicInt<int>::Decrement()
    { return (ValueType)InterlockedDecrement((LONG volatile *)&mValue); }

// 0x82AC8080
template <> inline AtomicInt<unsigned int>::ValueType AtomicInt<unsigned int>::Decrement()
    { return (ValueType)InterlockedDecrement((LONG volatile *)&mValue); }

// InterlockedExchangeAdd returns the previous value; Add returns the new one.

// 0x831FD6A8
template <> inline AtomicInt<int>::ValueType AtomicInt<int>::Add(ValueType n)
    { return ((ValueType)InterlockedExchangeAdd((LONG volatile *)&mValue, (LONG)n) + n); }

// 0x82880708
template <> inline AtomicInt<unsigned int>::ValueType AtomicInt<unsigned int>::Add(ValueType n)
    { return ((ValueType)InterlockedExchangeAdd((LONG volatile *)&mValue, (LONG)n) + n); }

///////////////////////////////////////////////////////////////////////
// 64-bit: InterlockedXxx64 on the value as a LONG64
///////////////////////////////////////////////////////////////////////

template <> inline AtomicInt<__int64>::ValueType AtomicInt<__int64>::GetValue() const
    { return (ValueType)InterlockedExchangeAdd64((LONG64 volatile *)&mValue, 0); }

// 0x82880740
template <> inline AtomicInt<unsigned __int64>::ValueType AtomicInt<unsigned __int64>::GetValue() const
    { return (ValueType)InterlockedExchangeAdd64((LONG64 volatile *)&mValue, 0); }

template <> inline AtomicInt<__int64>::ValueType AtomicInt<__int64>::SetValue(ValueType n)
    { return (ValueType)InterlockedExchange64((LONG64 volatile *)&mValue, (LONG64)n); }

// 0x82880778
template <> inline AtomicInt<unsigned __int64>::ValueType AtomicInt<unsigned __int64>::SetValue(ValueType n)
    { return (ValueType)InterlockedExchange64((LONG64 volatile *)&mValue, (LONG64)n); }

template <> inline bool AtomicInt<__int64>::SetValueConditional(ValueType n, ValueType condition)
    { return ((ValueType)InterlockedCompareExchange64((LONG64 volatile *)&mValue, (LONG64)n, (LONG64)condition) == condition); }

template <> inline bool AtomicInt<unsigned __int64>::SetValueConditional(ValueType n, ValueType condition)
    { return ((ValueType)InterlockedCompareExchange64((LONG64 volatile *)&mValue, (LONG64)n, (LONG64)condition) == condition); }

template <> inline AtomicInt<__int64>::ValueType AtomicInt<__int64>::Increment()
    { return (ValueType)InterlockedIncrement64((LONG64 volatile *)&mValue); }

template <> inline AtomicInt<unsigned __int64>::ValueType AtomicInt<unsigned __int64>::Increment()
    { return (ValueType)InterlockedIncrement64((LONG64 volatile *)&mValue); }

template <> inline AtomicInt<__int64>::ValueType AtomicInt<__int64>::Decrement()
    { return (ValueType)InterlockedDecrement64((LONG64 volatile *)&mValue); }

// 0x8392D7D0
template <> inline AtomicInt<unsigned __int64>::ValueType AtomicInt<unsigned __int64>::Decrement()
    { return (ValueType)InterlockedDecrement64((LONG64 volatile *)&mValue); }

template <> inline AtomicInt<__int64>::ValueType AtomicInt<__int64>::Add(ValueType n)
    { return ((ValueType)InterlockedExchangeAdd64((LONG64 volatile *)&mValue, (LONG64)n) + n); }

// 0x828807A0
template <> inline AtomicInt<unsigned __int64>::ValueType AtomicInt<unsigned __int64>::Add(ValueType n)
    { return ((ValueType)InterlockedExchangeAdd64((LONG64 volatile *)&mValue, (LONG64)n) + n); }

} // namespace Thread
} // namespace EA

#endif // EATHREAD_POWERPC_EATHREAD_ATOMIC_POWERPC_H
