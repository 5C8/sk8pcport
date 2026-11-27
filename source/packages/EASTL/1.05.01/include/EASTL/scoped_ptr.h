// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL scoped_ptr: a non-copyable owner of a single heap object, deleted (through the Deleter)
/// when the scoped_ptr is destroyed or reset.
///
/// The member set is the one the PDB lists for EASTL 1.05 (15 instantiations, 75 functions of 8
/// members in the binary): the later EASTL form without detach().

#ifndef EASTL_SCOPED_PTR_H
#define EASTL_SCOPED_PTR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/internal/smart_ptr.h"   // Defines smart_ptr_deleter
#include <stddef.h>

namespace eastl {

/// class scoped_ptr
///
/// This class implements a scoped_ptr template. This is a class which is similar to the C++
/// auto_ptr template, except that it prohibits copying of itself, for safety.
///
/// More specifically, the scoped_ptr class template stores a pointer to a dynamically allocated
/// object. The object pointed to is automatically deleted on destruction of the scoped_ptr or
/// can be manually deleted via the scoped_ptr::reset function.
///
/// scoped_ptr cannot be used in C++ Standard Library containers; use shared_ptr for that. The
/// reason is that scoped_ptr prohibits copying.
///
/// scoped_ptr cannot be used with arrays of objects, as it calls delete on the owned pointer and
/// not delete[]; use scoped_array for a dynamically allocated array.
///
template <typename T, typename Deleter = smart_ptr_deleter<T> >
class scoped_ptr
{
protected:
    /// this_type
    /// This is an alias for scoped_ptr<T, Deleter>, this class.
    typedef scoped_ptr<T, Deleter> this_type;

    /// deleter_type
    typedef Deleter deleter_type;

    /// mpValue
    /// The owned pointer.
    T *mpValue;

    /// scoped_ptr
    /// This function is protected in order to prevent copying, for safety.
    scoped_ptr(const scoped_ptr &);

    /// operator=
    /// This function is protected in order to prevent copying, for safety.
    scoped_ptr &operator=(const scoped_ptr &);

    /// operator=
    /// This function is protected in order to prevent copying, for safety.
    scoped_ptr &operator=(T *pValue);

public:
    typedef T element_type;

    /// scoped_ptr
    /// Construct a scoped_ptr from a pointer allocated via new.
    /// Example usage:
    ///    scoped_ptr<int> ptr(new int(3));
    // 0x8296D018: scoped_ptr<Sk8::Camera::ShotInstance> (and the other 14)
    explicit scoped_ptr(T *pValue = NULL)
        : mpValue(pValue) {}

    /// ~scoped_ptr
    /// Destroys the owned pointer. The destructor for the object referred to by the owned
    /// pointer will be called.
    // 0x8297E728: scoped_ptr<Sk8::Camera::ShotInstance> (and the other 14)
    ~scoped_ptr()
    {
        Deleter del;
        del(mpValue);
    }

    /// reset
    /// Deletes the owned pointer and takes ownership of the passed in pointer. If the passed in
    /// pointer is the same as the owned pointer, nothing is done.
    /// Example usage:
    ///    scoped_ptr<int> ptr(new int(3));
    ///    ptr.reset(new int(4));  // deletes int(3)
    ///    ptr.reset(NULL);        // deletes int(4)
    // 0x8297E758: scoped_ptr<Sk8::Camera::ShotInstance> (and the other 13)
    void reset(T *pValue = NULL)
    {
        if (pValue != mpValue)
        {
            Deleter del;
            del(mpValue);
            mpValue = pValue;
        }
    }

    /// swap
    /// Exchanges the owned pointer between two scoped_ptr objects.
    void swap(this_type &scopedPtr)
    {
        T *const pValue   = scopedPtr.mpValue;
        scopedPtr.mpValue = mpValue;
        mpValue           = pValue;
    }

    /// operator*
    /// Returns the owned pointer dereferenced.
    /// Example usage:
    ///    scoped_ptr<int> ptr(new int(3));
    ///    int x = *ptr;
    // 0x827FB5E8: scoped_ptr<Sk8::Physics::Island>
    T &operator*() const
    {
        return *mpValue;
    }

    /// operator->
    /// Allows access to the owned pointer via operator->().
    /// Example usage:
    ///    struct X { void DoSomething(); };
    ///    scoped_ptr<X> ptr(new X);
    ///    ptr->DoSomething();
    // 0x8296D028: scoped_ptr<Sk8::Camera::ShotInstance> (and the other 9)
    T *operator->() const
    {
        return mpValue;
    }

    /// get
    /// Returns the owned pointer. Note that this class does not provide an operator T()
    /// function, because such a thing (automatic conversion) is deemed unsafe.
    /// Example usage:
    ///    struct X { void DoSomething(); };
    ///    scoped_ptr<X> ptr(new X);
    ///    X *pX = ptr.get();
    ///    pX->DoSomething();
    // 0x8296D038: scoped_ptr<Sk8::Camera::ShotInstance> (and the other 12)
    T *get() const
    {
        return mpValue;
    }

    /// Implicit operator bool
    /// Allows for using a scoped_ptr as a boolean.
    /// Example usage:
    ///    scoped_ptr<int> ptr(new int(3));
    ///    if(ptr)
    ///        ++*ptr;
    ///
    /// Note that this is not operator bool(): booleans convert up to short, int, float, etc., so
    /// that if(scopedPtr == 1) would compile (and yield true).
    typedef T *(this_type::*bool_)() const;

    // 0x8297E930: scoped_ptr<Sk8::Physics::Island> (and the other 3)
    operator bool_() const
    {
        if (mpValue)
            return &this_type::get;
        return NULL;
    }

    /// operator!
    /// This returns the opposite of operator bool; it returns true if the owned pointer is
    /// null. Some compilers require this and some don't.
    ///    scoped_ptr<int> ptr(new int(3));
    ///    if(!ptr)
    ///        assert(false);
    // 0x827FB5F8: scoped_ptr<Sk8::Physics::Island> (and the other 2)
    bool operator!() const
    {
        return (mpValue == NULL);
    }

}; // class scoped_ptr



/// get_pointer
/// Returns scoped_ptr::get() via the input scoped_ptr.
template <typename T, typename D>
inline T *get_pointer(const scoped_ptr<T, D> &scopedPtr)
{
    return scopedPtr.get();
}


/// swap
/// Exchanges the owned pointer between two scoped_ptr objects. This non-member version is useful
/// for compatibility of scoped_ptr objects with the C++ Standard Library and other libraries.
template <typename T, typename D>
inline void swap(scoped_ptr<T, D> &scopedPtr1, scoped_ptr<T, D> &scopedPtr2)
{
    scopedPtr1.swap(scopedPtr2);
}


/// operator<
/// Returns which scoped_ptr is 'less' than the other. Useful when storing sorted containers of
/// scoped_ptr objects.
template <typename T, typename D>
inline bool operator<(const scoped_ptr<T, D> &scopedPtr1, const scoped_ptr<T, D> &scopedPtr2)
{
    return (scopedPtr1.get() < scopedPtr2.get());
}

} // namespace eastl

#endif // EASTL_SCOPED_PTR_H
