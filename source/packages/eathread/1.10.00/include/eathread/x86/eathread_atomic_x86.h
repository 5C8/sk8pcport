// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AtomicInt for PowerPC (Xbox 360): an integer whose every operation is atomic, implemented
/// with the Interlocked intrinsics (lwarx/stwcx. loops, ldarx/stdcx. for 64 bits).

#ifndef EATHREAD_X86_EATHREAD_ATOMIC_X86_H
#define EATHREAD_X86_EATHREAD_ATOMIC_X86_H

#if defined _MSC_VER
    #pragma once
#endif

// PC port: x86 / x86-64 twin of powerpc/eathread_atomic_powerpc.h (same class, same semantics).
// Microsoft platforms use the Interlocked functions like the Xenon version; other platforms
// (Linux, Android) use the GCC / clang __atomic builtins. Address comments of the powerpc
// header are not repeated here.
#include <eabase/eabase.h>
#if defined(EA_PLATFORM_MICROSOFT)
    #include <xtl.h>
#endif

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
    AtomicInt()
        { }

    AtomicInt(ValueType n)
        { SetValue(n); }

    /// The value, read without synchronization.
    ValueType GetValueRaw() const
        { return mValue; }

    ValueType GetValue() const;
    ValueType SetValue(ValueType n);                                ///< \return  The previous value.
    bool      SetValueConditional(ValueType n, ValueType condition); ///< Sets n only if the value is condition; \return whether it was.
    ValueType Increment();
    ValueType Decrement();
    ValueType Add(ValueType n);

    operator const ValueType() const
        { return GetValue(); }

    ValueType operator=(ValueType n)
        { return SetValue(n); }

    ValueType operator+=(ValueType n)
        { return Add(n); }

    ValueType operator-=(ValueType n)
        { return Add(-n); }

    ValueType operator++()
        { return Increment(); }

    ValueType operator++(int)
        { return Increment() - 1; }

    ValueType operator--()
        { return Decrement(); }

    ValueType operator--(int)
        { return Decrement() + 1; }
};

///////////////////////////////////////////////////////////////////////
#if defined(EA_PLATFORM_MICROSOFT)

// The operations of one integer type T over the Interlocked functions of width W.
#define EATHREAD_ATOMIC_X86_SPECIALIZE(T, W, SUFFIX)                                                \
    template <> inline AtomicInt<T>::ValueType AtomicInt<T>::GetValue() const                       \
        { return (ValueType)InterlockedExchangeAdd##SUFFIX((W volatile *)&mValue, 0); }             \
    template <> inline AtomicInt<T>::ValueType AtomicInt<T>::SetValue(ValueType n)                  \
        { return (ValueType)InterlockedExchange##SUFFIX((W volatile *)&mValue, (W)n); }             \
    template <> inline bool AtomicInt<T>::SetValueConditional(ValueType n, ValueType condition)     \
        { return ((ValueType)InterlockedCompareExchange##SUFFIX((W volatile *)&mValue, (W)n, (W)condition) == condition); } \
    template <> inline AtomicInt<T>::ValueType AtomicInt<T>::Increment()                            \
        { return (ValueType)InterlockedIncrement##SUFFIX((W volatile *)&mValue); }                  \
    template <> inline AtomicInt<T>::ValueType AtomicInt<T>::Decrement()                            \
        { return (ValueType)InterlockedDecrement##SUFFIX((W volatile *)&mValue); }                  \
    template <> inline AtomicInt<T>::ValueType AtomicInt<T>::Add(ValueType n)                       \
        { return ((ValueType)InterlockedExchangeAdd##SUFFIX((W volatile *)&mValue, (W)n) + n); }

EATHREAD_ATOMIC_X86_SPECIALIZE(int, LONG, )
EATHREAD_ATOMIC_X86_SPECIALIZE(unsigned int, LONG, )
EATHREAD_ATOMIC_X86_SPECIALIZE(__int64, LONG64, 64)
EATHREAD_ATOMIC_X86_SPECIALIZE(unsigned __int64, LONG64, 64)

#else // GCC / clang builtins

#define EATHREAD_ATOMIC_X86_SPECIALIZE(T)                                                           \
    template <> inline AtomicInt<T>::ValueType AtomicInt<T>::GetValue() const                       \
        { return __atomic_load_n(&mValue, __ATOMIC_SEQ_CST); }                                      \
    template <> inline AtomicInt<T>::ValueType AtomicInt<T>::SetValue(ValueType n)                  \
        { return __atomic_exchange_n(&mValue, n, __ATOMIC_SEQ_CST); }                               \
    template <> inline bool AtomicInt<T>::SetValueConditional(ValueType n, ValueType condition)     \
        { return __atomic_compare_exchange_n(&mValue, &condition, n, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST); } \
    template <> inline AtomicInt<T>::ValueType AtomicInt<T>::Increment()                            \
        { return __atomic_add_fetch(&mValue, 1, __ATOMIC_SEQ_CST); }                                \
    template <> inline AtomicInt<T>::ValueType AtomicInt<T>::Decrement()                            \
        { return __atomic_sub_fetch(&mValue, 1, __ATOMIC_SEQ_CST); }                                \
    template <> inline AtomicInt<T>::ValueType AtomicInt<T>::Add(ValueType n)                       \
        { return __atomic_add_fetch(&mValue, n, __ATOMIC_SEQ_CST); }

EATHREAD_ATOMIC_X86_SPECIALIZE(int)
EATHREAD_ATOMIC_X86_SPECIALIZE(unsigned int)
EATHREAD_ATOMIC_X86_SPECIALIZE(long long)
EATHREAD_ATOMIC_X86_SPECIALIZE(unsigned long long)

#endif

#undef EATHREAD_ATOMIC_X86_SPECIALIZE

} // namespace Thread
} // namespace EA

#endif // EATHREAD_X86_EATHREAD_ATOMIC_X86_H
