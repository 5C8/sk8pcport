// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Atomic intrusive reference count base class.

#ifndef UTIL_REFCOUNTER_H
#define UTIL_REFCOUNTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread_atomic.h"
#include "xcore/impl/assert.h"

namespace Sk8 {

/// Base of the intrusively reference-counted objects (eastl::intrusive_ptr targets): an atomic
/// count, and Release deletes the object through the virtual destructor when it drops to zero.
class RefCounter
{
    EA::Thread::AtomicInt<int> mRefCount;

    // Not copyable: declared only (PDB: user-declared, private; no code in the binary).
    RefCounter(const RefCounter &);
    RefCounter &operator=(const RefCounter &);

public:
    // 0x829EA888
    RefCounter() : mRefCount(0)
    {
    }

    // The assert reports line 68 of the original header (#line).
    // 0x829EA8C8
#line 66
    virtual ~RefCounter()
    {
        XCORE_ASSERT(mRefCount.GetValue() == 0);
    }

    // 0x829735E0
    void AddRef()
    {
        ++mRefCount;
    }

    /// Drops a reference; the last one deletes the object.
    // 0x82973610
    void Release()
    {
        if (--mRefCount == 0)
            delete this;
    }

    // 0x82DF6E18
    int UseCount() const
    {
        return mRefCount.GetValue();
    }
};

} // namespace Sk8

#endif // UTIL_REFCOUNTER_H
