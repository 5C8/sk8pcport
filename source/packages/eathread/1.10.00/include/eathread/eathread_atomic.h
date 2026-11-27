// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Thread::AtomicPointer, a pointer that can be read and changed from several threads.
///
/// Declarations moved here by inc1 from source/eathread_rwmutex.h
/// (no Skate 1 module lists that file; 40+ list this one).

#ifndef EATHREAD_EATHREAD_ATOMIC_H
#define EATHREAD_EATHREAD_ATOMIC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread.h"
#include <eabase/eabase.h>
#if defined(EA_PROCESSOR_POWERPC)
    #include "eathread/powerpc/eathread_atomic_powerpc.h"
#elif defined(EA_PROCESSOR_X86) || defined(EA_PROCESSOR_X86_64)
    #include "eathread/x86/eathread_atomic_x86.h"
#else
    #error eathread_atomic.h: no AtomicInt implementation for this processor
#endif

namespace EA {
namespace Thread {

/**
  \brief A pointer that can be read and changed from several threads: an AtomicInt holding the
         pointer's value (pointers are 32 bits here).
*/
#if EA_PLATFORM_PTR_SIZE == 4
class AtomicPointer : public AtomicInt<int>
{
public:
    typedef void *PointerValueType;

    AtomicPointer(void *p = NULL)
        : AtomicInt<int>(static_cast<ValueType>(reinterpret_cast<uintptr_t>(p))) {}

    operator const void *() const
        { return (void *)AtomicInt<int>::GetValue(); }

    void *GetValue() const
        { return (void *)AtomicInt<int>::GetValue(); }

    /// The value, read without synchronization.
    void *GetValueRaw() const
        { return (void *)AtomicInt<int>::GetValueRaw(); }

    /// \return  The previous value.
    void *SetValue(void *p)
        { return (void *)AtomicInt<int>::SetValue(static_cast<ValueType>(reinterpret_cast<uintptr_t>(p))); }

    /// Sets p only if the value is pCondition. \return  Whether it was.
    bool SetValueConditional(void *p, void *pCondition)
        { return AtomicInt<int>::SetValueConditional(static_cast<ValueType>(reinterpret_cast<uintptr_t>(p)),
                                                     static_cast<ValueType>(reinterpret_cast<uintptr_t>(pCondition))); }
};
#else
// 64-bit pointers (PC port): the same class over a pointer-sized AtomicInt.
typedef AtomicInt<__int64> AtomicPointerBase;
class AtomicPointer : public AtomicPointerBase
{
public:
    typedef void *PointerValueType;

    AtomicPointer(void *p = NULL)
        : AtomicPointerBase(static_cast<ValueType>(reinterpret_cast<uintptr_t>(p))) {}

    operator const void *() const
        { return (void *)AtomicPointerBase::GetValue(); }

    void *GetValue() const
        { return (void *)AtomicPointerBase::GetValue(); }

    /// The value, read without synchronization.
    void *GetValueRaw() const
        { return (void *)AtomicPointerBase::GetValueRaw(); }

    /// \return  The previous value.
    void *SetValue(void *p)
        { return (void *)AtomicPointerBase::SetValue(static_cast<ValueType>(reinterpret_cast<uintptr_t>(p))); }

    /// Sets p only if the value is pCondition. \return  Whether it was.
    bool SetValueConditional(void *p, void *pCondition)
        { return AtomicPointerBase::SetValueConditional(static_cast<ValueType>(reinterpret_cast<uintptr_t>(p)),
                                                     static_cast<ValueType>(reinterpret_cast<uintptr_t>(pCondition))); }
};
#endif

} // namespace Thread
} // namespace EA

#endif // EATHREAD_EATHREAD_ATOMIC_H
