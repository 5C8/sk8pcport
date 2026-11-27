// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL shared_ptr: a reference-counted owner of a heap object that can be copied freely; the
/// object is deleted when the last shared_ptr owning it goes away.
///
/// This is the EASTL 1.05 design, older than the reference EASTL's: shared_ptr takes its Allocator
/// and Deleter as template parameters and always owns a reference count block (ref_count_sp), even
/// when empty. The block records its own size for the allocator (mnSize) and whether it deletes the
/// pointer itself (mbCustomDispose: ref_count_sp_t) or leaves that to the shared_ptr's Deleter.
/// Member set as the PDB lists it; the binary has one instantiation,
/// shared_ptr<Sk8::Debug::GraphMenu::ChannelMenuItem> (13 functions, unoptimized).

#ifndef EASTL_SHARED_PTR_H
#define EASTL_SHARED_PTR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/internal/smart_ptr.h"   // Defines smart_ptr_deleter
#include "EASTL/allocator.h"
#include "EASTL/functional.h"
#include <stddef.h>
#include <new>

/// EASTL_SHARED_PTR_DEFAULT_NAME: the name of a shared_ptr's allocator when it is given none.
#ifndef EASTL_SHARED_PTR_DEFAULT_NAME
    #define EASTL_SHARED_PTR_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " shared_ptr"  // "EASTL shared_ptr"
#endif

#ifndef EASTL_SHARED_PTR_DEFAULT_ALLOCATOR
    #define EASTL_SHARED_PTR_DEFAULT_ALLOCATOR allocator_type(EASTL_SHARED_PTR_DEFAULT_NAME)
#endif

namespace eastl {

/// ref_count_sp
///
/// The reference count block shared by all shared_ptr objects that own the same pointer. A plain
/// ref_count_sp (what an empty shared_ptr allocates) leaves deleting the pointer to the
/// shared_ptr's Deleter; ref_count_sp_t holds the pointer and deletes it in dispose().
struct ref_count_sp
{
    int mRefCount;              /// Reference count on the contained pointer. Starts as 1 by default.
    int mWeakRefCount;          /// Reference count on contained pointer plus this ref_count_sp object itself. Starts as 1 by default.
    int mnSize : 15;            /// sizeof the most derived block, given back to the allocator when the block is freed.
    int mbCustomDispose : 1;    /// Set when dispose() deletes the contained pointer (ref_count_sp_t).

    // 0x83845510
    ref_count_sp(int refCount = 1, int weakRefCount = 1)
        : mRefCount(refCount), mWeakRefCount(weakRefCount), mnSize(sizeof(ref_count_sp)), mbCustomDispose(0) {}

    // 0x838455F0
    virtual ~ref_count_sp() {}

    // 0x83845578
    virtual void dispose() { EASTL_ASSERT(false); } // Only a ref_count_sp_t holds a pointer to dispose of.
};


/// ref_count_sp_t
///
/// A reference count block that also holds the owned pointer (as given to the shared_ptr
/// constructor) and deletes it with Deleter when the last owner goes away.
template <typename T, typename Deleter>
class ref_count_sp_t : public ref_count_sp
{
public:
    typedef ref_count_sp_t<T, Deleter> this_type;
    typedef T                          value_type;

    value_type mValue; // This is expected to be a pointer.

    // 0x83845488: ref_count_sp_t<Sk8::Debug::GraphMenu::ChannelMenuItem *,smart_ptr_deleter<Sk8::Debug::GraphMenu::ChannelMenuItem> >
    ref_count_sp_t(value_type value, int refCount, int weakRefCount)
        : ref_count_sp(refCount, weakRefCount), mValue(value)
    {
        mnSize          = sizeof(this_type);
        mbCustomDispose = 1;
    }

    // 0x83845608: ref_count_sp_t<Sk8::Debug::GraphMenu::ChannelMenuItem *,smart_ptr_deleter<Sk8::Debug::GraphMenu::ChannelMenuItem> >
    virtual void dispose()
    {
        Deleter del;
        del(mValue);
        mValue = NULL;
    }
};


/// do_enable_shared_from_this
///
/// The shared_ptr constructor calls this with the new reference count block and the pointer, so
/// that an overload for enable_shared_from_this classes could hook the object up to its owner.
/// No such overload is used in the game: this empty one, taking anything, is what runs.
// 0x8383E858
inline void do_enable_shared_from_this(const ref_count_sp *, ...) {}


/// shared_ptr_traits
///
/// This exists for the sole purpose of creating a typedef called reference_type which is
/// specialized for type void. The reason for this is that shared_ptr::operator*() returns a
/// reference to T but if T is void, it needs to return void, not *void, as the latter is not
/// valid C++.
template <typename T> struct shared_ptr_traits
    { typedef T &reference_type; };

template <> struct shared_ptr_traits<void>
    { typedef void reference_type; };

template <> struct shared_ptr_traits<void const>
    { typedef void reference_type; };

template <> struct shared_ptr_traits<void volatile>
    { typedef void reference_type; };

template <> struct shared_ptr_traits<void const volatile>
    { typedef void reference_type; };


/// shared_ptr
///
/// This class implements the shared_ptr template: a pointer whose ownership is shared between
/// copies through a reference count, deleted when the last copy goes away. shared_ptr objects
/// can safely be copied and can safely be used in containers such as eastl::vector or
/// eastl::list.
///
/// Every shared_ptr has a reference count block, even an empty one, so no member checks
/// mpRefCount for NULL.
///
template <typename T, typename Allocator = EASTLAllocatorType, typename Deleter = smart_ptr_deleter<T> >
class shared_ptr
{
public:
    typedef shared_ptr<T, Allocator, Deleter>              this_type;
    typedef typename shared_ptr_traits<T>::reference_type  reference_type;   // T&, or void when T is void.
    typedef Allocator                                      allocator_type;
    typedef Deleter                                        deleter_type;
    typedef T                                              deletion_type;

protected:
    T             *mpValue;     /// The owned pointer.
    ref_count_sp  *mpRefCount;  /// Reference count block of the owned pointer.
    allocator_type mAllocator;  /// Allocates and frees the reference count block.

public:
    typedef T element_type;

    /// Initializes an "empty" shared_ptr: a NULL pointer with a reference count block of its own.
    /// Postcondition: use_count() == 1 and get() == 0
    shared_ptr(const allocator_type &allocator = EASTL_SHARED_PTR_DEFAULT_ALLOCATOR)
        : mpValue(NULL),
          mpRefCount(NULL),
          mAllocator(allocator)
    {
        void *const pMemory = mAllocator.allocate(sizeof(ref_count_sp));
        if (pMemory)
            mpRefCount = ::new(pMemory) ref_count_sp();
    }

    /// Takes ownership of the pointer and sets its reference count to 1. It is OK if the input
    /// pointer is NULL. The reference count block (a ref_count_sp_t holding pValue, which deletes it
    /// in the end) comes from an allocator with the default name.
    // 0x8383E780: shared_ptr<Sk8::Debug::GraphMenu::ChannelMenuItem,...>::shared_ptr<Sk8::Debug::GraphMenu::ChannelMenuItem>
    template <typename U>
    explicit shared_ptr(U *pValue)
        : mpValue(pValue),
          mpRefCount(NULL),
          mAllocator(EASTL_SHARED_PTR_DEFAULT_NAME)
    {
        void *const pMemory = mAllocator.allocate(sizeof(ref_count_sp_t<U *, Deleter>));
        if (pMemory)
            mpRefCount = ::new(pMemory) ref_count_sp_t<U *, Deleter>(pValue, 1, 1);
        do_enable_shared_from_this(mpRefCount, pValue, pValue);
    }

    /// Shares ownership of sharedPtr's pointer.
    // 0x8383CDF0: shared_ptr<Sk8::Debug::GraphMenu::ChannelMenuItem,...>
    shared_ptr(const shared_ptr &sharedPtr)
        : mpValue(sharedPtr.mpValue),
          mpRefCount(sharedPtr.mpRefCount),
          mAllocator(sharedPtr.mAllocator)
    {
        ++mpRefCount->mRefCount;
        ++mpRefCount->mWeakRefCount;
    }

    /// Decrements the reference count for the owned pointer. If the reference count goes to zero,
    /// the owned pointer is deleted (by the block's dispose() or by Deleter) and, when nothing
    /// refers to the block any more, the block is destroyed and freed.
    // 0x8383CE88: shared_ptr<Sk8::Debug::GraphMenu::ChannelMenuItem,...>
    ~shared_ptr()
    {
        const int newRefCount = --mpRefCount->mRefCount;

        if (newRefCount > 0)
            --mpRefCount->mWeakRefCount;
        else
        {
            if (mpRefCount->mbCustomDispose)
                mpRefCount->dispose();
            else
            {
                Deleter del;
                del(mpValue);
            }

            if (--mpRefCount->mWeakRefCount == 0)
            {
                mpRefCount->~ref_count_sp();
                mAllocator.deallocate(mpRefCount, mpRefCount->mnSize);
            }
        }
    }

    /// Copies another shared_ptr to this object: this object releases its pointer (deleting it
    /// if it was the last owner) and shares ownership of sharedPtr's. The test compares the owned
    /// pointers, not the reference count blocks.
    // 0x8384EAA0: shared_ptr<Sk8::Debug::GraphMenu::ChannelMenuItem,...>
    this_type &operator=(const shared_ptr &sharedPtr)
    {
        if (mpValue != sharedPtr.mpValue)
            this_type(sharedPtr).swap(*this);
        return *this;
    }

    /// Releases the owned pointer; this object becomes an empty shared_ptr.
    void reset()
    {
        this_type(mAllocator).swap(*this);
    }

    /// Exchanges the owned pointer (and its reference count block) between two shared_ptr
    /// objects. The allocators stay where they are.
    // 0x8384EC08: shared_ptr<Sk8::Debug::GraphMenu::ChannelMenuItem,...>
    void swap(this_type &sharedPtr)
    {
        T *const pValue   = sharedPtr.mpValue;
        sharedPtr.mpValue = mpValue;
        mpValue           = pValue;

        ref_count_sp *const pRefCount = sharedPtr.mpRefCount;
        sharedPtr.mpRefCount          = mpRefCount;
        mpRefCount                    = pRefCount;
    }

    /// operator*
    /// Returns the owned pointer dereferenced.
    /// Example usage:
    ///    shared_ptr<int> ptr(new int(3));
    ///    int x = *ptr;
    reference_type operator*() const
    {
        return *mpValue;
    }

    /// operator->
    /// Allows access to the owned pointer via operator->().
    /// Example usage:
    ///    struct X { void DoSomething(); };
    ///    shared_ptr<X> ptr(new X);
    ///    ptr->DoSomething();
    // 0x8383CFC8: shared_ptr<Sk8::Debug::GraphMenu::ChannelMenuItem,...>
    T *operator->() const
    {
        return mpValue;
    }

    /// get
    /// Returns the owned pointer. Note that this class does not provide an operator T() function,
    /// because such a thing (automatic conversion) is deemed unsafe.
    // 0x8383CFD8: shared_ptr<Sk8::Debug::GraphMenu::ChannelMenuItem,...>
    T *get() const
    {
        return mpValue;
    }

    /// use_count
    /// Returns the number of shared_ptr objects, *this included, that share ownership with *this.
    int use_count() const
    {
        return mpRefCount->mRefCount;
    }

    /// unique
    /// Returns use_count() == 1.
    bool unique() const
    {
        return (mpRefCount->mRefCount == 1);
    }

    /// Implicit operator bool
    /// Allows for using a shared_ptr as a boolean.
    /// Note that this is not operator bool(): booleans convert up to short, int, float, etc., so
    /// that if(sharedPtr == 1) would compile (and yield true).
    typedef T *(this_type::*bool_)() const;

    operator bool_() const
    {
        if (mpValue)
            return &this_type::get;
        return NULL;
    }

    /// operator!
    /// Returns true if the owned pointer is NULL.
    bool operator!() const
    {
        return (mpValue == NULL);
    }

    /// get_allocator
    /// Returns the allocator of the reference count blocks.
    allocator_type &get_allocator()
    {
        return mAllocator;
    }

    /// set_allocator
    /// Sets the allocator of the reference count blocks; the current block is freed through it.
    void set_allocator(const allocator_type &allocator)
    {
        mAllocator = allocator;
    }
};


/// get_pointer
/// Returns shared_ptr::get() via the input shared_ptr.
template <typename T, typename A, typename D>
inline T *get_pointer(const shared_ptr<T, A, D> &sharedPtr)
{
    return sharedPtr.get();
}

/// swap
/// Exchanges the owned pointer between two shared_ptr objects. This non-member version is useful
/// for compatibility of shared_ptr objects with the C++ Standard Library and other libraries.
template <typename T, typename A, typename D>
inline void swap(shared_ptr<T, A, D> &sharedPtr1, shared_ptr<T, A, D> &sharedPtr2)
{
    sharedPtr1.swap(sharedPtr2);
}

/// shared_ptr comparison operators: they compare the owned pointers.
template <typename T, typename TA, typename TD, typename U, typename UA, typename UD>
inline bool operator==(const shared_ptr<T, TA, TD> &a, const shared_ptr<U, UA, UD> &b)
{
    return (a.get() == b.get());
}

template <typename T, typename TA, typename TD, typename U, typename UA, typename UD>
inline bool operator!=(const shared_ptr<T, TA, TD> &a, const shared_ptr<U, UA, UD> &b)
{
    return (a.get() != b.get());
}

template <typename T, typename TA, typename TD, typename U, typename UA, typename UD>
inline bool operator<(const shared_ptr<T, TA, TD> &a, const shared_ptr<U, UA, UD> &b)
{
    return (a.get() < b.get());
}

} // namespace eastl

#endif // EASTL_SHARED_PTR_H
