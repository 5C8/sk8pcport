// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::RefCount: the atomic reference count of the memory-card objects (messages, responses, tasks).
///
/// Recreated: the PDB module file lists name this header, but the tree had no copy; the class moved here from
/// message.h (its functions are in refcount.cpp).

#ifndef REALMEMCARD_CORE_REFCOUNT_H
#define REALMEMCARD_CORE_REFCOUNT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread_atomic.h"

namespace RealmcCore {

/// Base of the reference-counted memory-card objects: an atomic count, Unreferenced is called when
/// the last reference goes.
class RefCount
{
    EA::Thread::AtomicInt<int> mRefCnt;

public:
    RefCount();

    virtual ~RefCount();

    int AddRef() const;

    int Release();

    virtual void Unreferenced();
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_REFCOUNT_H
