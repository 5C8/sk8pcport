// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::Ptr: intrusive reference counting for the network library's objects (messages, ...).

#ifndef NETPTR_H
#define NETPTR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread_atomic.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Net {

/// Base of the reference-counted objects: an object is deleted by the RmvRef that ends its
/// count. (Every function here sits on its original line: see the XCORE_ASSERT lines.)
class PtrBase
{
public:
    PtrBase() : mRefCount(0) { }

    virtual ~PtrBase() { XCORE_ASSERT(mRefCount == 0); }

    // AddRef and RmvRef are called by Ptr. The count is an AtomicInt, so references
    // may be taken and released from several threads; RmvRef deletes the object
    // (through the virtual destructor) when the count reaches 0.
    //
    // A new object starts at 0: the first Ptr to it takes the first reference.
    //

    void AddRef() { ++mRefCount; }

    // The object deletes itself: it must have been made with new.
    //

    void RmvRef() { if (--mRefCount == 0) delete this; }

    // The number of references (exact only while no other thread changes it; IsUnique
    // uses it to find objects that one Ptr alone holds).
    //
    //
    //

    int UseCount() const { return mRefCount; }

private:
    EA::Thread::AtomicInt<int> mRefCount;
};

/// Ptr
///
/// A pointer that holds a reference on the object it points at (a PtrBase), which is deleted
/// when the last Ptr to it lets go. Copying a Ptr takes another reference.
template <typename T>
class Ptr
{
    typedef Ptr<T> this_type;
    T *mPtr;

public:
    Ptr(T *ptr = 0) : mPtr(ptr)
    {
        if (mPtr)
            mPtr->AddRef();
    }

    Ptr(const Ptr<T> &src) : mPtr(src.mPtr)
    {
        if (mPtr)
            mPtr->AddRef();
    }

    template <typename U>     // from a Ptr to a type that converts to T* (a derived class)
    Ptr(const Ptr<U> &ptr) : mPtr(ptr.get())
    {
        if (mPtr)
            mPtr->AddRef();
    }

    ~Ptr()
    {
        if (mPtr)
            mPtr->RmvRef();
    }

    /// Points at p instead (releasing the current object), as assignment does.
    void reset(T *p)
    {
        XCORE_ASSERT(p == 0 || p != mPtr);
        this_type(p).swap(*this);
    }

    T &operator*() const
    {
        XCORE_ASSERT(mPtr != 0);
        return *mPtr;
    }

    T *operator->() const
    {
        XCORE_ASSERT(mPtr != 0);
        return mPtr;
    }

    T *get() const
    {
        return mPtr;
    }

    void swap(Ptr<T> &ptr)
    {
        T *const temp = mPtr; mPtr = ptr.mPtr; ptr.mPtr = temp;
    }

    Ptr<T> &operator=(const Ptr<T> &r)
    {
        this_type(r).swap(*this);   // the new reference is taken before the old one goes
        return *this;
    }

    Ptr<T> operator=(T *const ptr)  // returns a copy (another reference), as it always has
    {
        this_type(ptr).swap(*this);
        return *this;
    }

    operator bool() const
    {
        return (mPtr != 0);
    }

    bool operator!() const
    {
        return (mPtr == 0);
    }
};

/// AutoPtr
///
/// A Ptr to a new object: T::Create() makes it (with no references yet), and the AutoPtr takes
/// the first reference.
///
template <typename T>
class AutoPtr : public Ptr<T>
{
public:
    AutoPtr() : Ptr<T>(T::Create()) { }
};

/// A Ptr to the object ptr points at if it is a T (T::Cast checks the type),
/// else a null Ptr.
template <typename T>
class CastPtr : public Ptr<T>
{
public:
    template <typename U> CastPtr(const Ptr<U> &ptr) : Ptr<T>(T::Cast(ptr.get())) { }
};

/// IsUnique
///
/// Predicate: whether ptr holds the only reference to its object.
struct IsUnique
{
    template <typename T> bool operator()(const Ptr<T> &ptr) const { return ptr->UseCount() == 1; }
};

} // namespace Net
} // namespace Sk8

#endif // NETPTR_H
