// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL scoped_array: a non-copyable owner of a heap array, deleted (through the Deleter, by
/// default delete[]) when the scoped_array is destroyed or reset.
///
/// The member set is the one the PDB lists for EASTL 1.05 (one instantiation,
/// scoped_array<unsigned char>, in the xcore code next to the global operator new/delete; 4
/// functions of 4 members in the binary): the later EASTL form without detach(), as scoped_ptr.

#ifndef EASTL_SCOPED_ARRAY_H
#define EASTL_SCOPED_ARRAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/internal/smart_ptr.h"   // Defines smart_array_deleter
#include <stddef.h>                     // Definition of ptrdiff_t

namespace eastl {

/// class scoped_array
///
/// A scoped_array is the same as scoped_ptr but for arrays.
///
template <typename T, typename Deleter = smart_array_deleter<T> >
class scoped_array
{
protected:
    /// this_type
    /// This is an alias for scoped_array<T, Deleter>, this class.
    typedef scoped_array<T, Deleter> this_type;

    /// deleter_type
    typedef Deleter deleter_type;

    /// mpArray
    /// The owned pointer. Points to an array of T.
    T *mpArray;

    /// scoped_array
    /// This function is protected in order to prevent copying, for safety.
    scoped_array(const scoped_array &);

    /// operator=
    /// This function is protected in order to prevent copying, for safety.
    scoped_array &operator=(const scoped_array &);

    /// operator=
    /// This function is protected in order to prevent copying, for safety.
    scoped_array &operator=(T *pValue);

public:
    typedef T element_type;

    /// scoped_array
    /// Construct a scoped_array from a pointer allocated via new[].
    /// Example usage:
    ///    scoped_array<int> ptr(new int[6]);
    // 0x839139C8: scoped_array<unsigned char>
    explicit scoped_array(T *pArray = NULL)
        : mpArray(pArray) {}

    /// ~scoped_array
    /// Destroys the owned pointer. The destructors for each of the objects in the owned array
    /// will be called.
    // 0x83918278: scoped_array<unsigned char> (the deleter's delete[] is the game's
    // operator delete[], inlined: ICoreAllocator::GetDefaultAllocator()->Free(mpArray, 0))
    ~scoped_array()
    {
        Deleter del;
        del(mpArray);
    }

    /// reset
    /// Deletes the owned pointer and takes ownership of the passed in pointer. If the passed in
    /// pointer is the same as the owned pointer, nothing is done.
    /// Example usage:
    ///    scoped_array<int> ptr(new int[6]);
    ///    ptr.reset(new int[7]);  // deletes int[6]
    ///    ptr.reset(NULL);        // deletes int[7]
    void reset(T *pArray = NULL)
    {
        if (pArray != mpArray)
        {
            Deleter del;
            del(mpArray);
            mpArray = pArray;
        }
    }

    /// swap
    /// Exchanges the owned pointer between two scoped_array objects.
    void swap(this_type &scopedArray)
    {
        T *const pArray     = scopedArray.mpArray;
        scopedArray.mpArray = mpArray;
        mpArray             = pArray;
    }

    /// operator[]
    /// Returns a reference to the specified item in the owned pointer array.
    /// Example usage:
    ///    scoped_array<int> ptr(new int[6]);
    ///    int x = ptr[2];
    T &operator[](ptrdiff_t i) const
    {
        return mpArray[i];
    }

    /// get
    /// Returns the owned array pointer.
    /// Example usage:
    ///    struct X { void DoSomething(); };
    ///    scoped_array<X> ptr(new X[8]);
    ///    X *pX = ptr.get();
    ///    pX[2].DoSomething();
    // 0x839139D0: scoped_array<unsigned char>
    T *get() const
    {
        return mpArray;
    }

    /// Implicit operator bool
    /// Allows for using a scoped_array as a boolean.
    /// Example usage:
    ///    scoped_array<int> ptr(new int[8]);
    ///    if(ptr)
    ///        ++ptr[2];
    ///
    /// Note that this is not operator bool(): booleans convert up to short, int, float, etc., so
    /// that if(scopedArray == 1) would compile (and yield true).
    typedef T *(this_type::*bool_)() const;

    operator bool_() const
    {
        if (mpArray)
            return &this_type::get;
        return NULL;
    }

    /// operator!
    /// This returns the opposite of operator bool; it returns true if the owned pointer is
    /// null. Some compilers require this and some don't.
    ///    scoped_array<int> ptr(new int(3));
    ///    if(!ptr)
    ///        assert(false);
    // 0x839139D8: scoped_array<unsigned char>
    bool operator!() const
    {
        return (mpArray == NULL);
    }

}; // class scoped_array



/// get_pointer
/// Returns scoped_array::get() via the input scoped_array.
template <typename T, typename D>
inline T *get_pointer(const scoped_array<T, D> &scopedArray)
{
    return scopedArray.get();
}


/// swap
/// Exchanges the owned pointer between two scoped_array objects. This non-member version is
/// useful for compatibility of scoped_array objects with the C++ Standard Library and other
/// libraries.
template <typename T, typename D>
inline void swap(scoped_array<T, D> &scopedArray1, scoped_array<T, D> &scopedArray2)
{
    scopedArray1.swap(scopedArray2);
}


/// operator<
/// Returns which scoped_array is 'less' than the other. Useful when storing sorted containers of
/// scoped_array objects.
template <typename T, typename D>
inline bool operator<(const scoped_array<T, D> &scopedArray1, const scoped_array<T, D> &scopedArray2)
{
    return (scopedArray1.get() < scopedArray2.get());
}

} // namespace eastl

#endif // EASTL_SCOPED_ARRAY_H
