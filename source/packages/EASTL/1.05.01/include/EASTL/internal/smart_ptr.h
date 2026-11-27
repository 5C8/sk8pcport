// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL smart pointer support: the default deleters of the smart pointer classes (shared_ptr,
/// scoped_ptr, scoped_array, ...) and the tags that select a smart pointer cast.
///
/// The generated file had smart_array_deleter<unsigned char> as an explicit specialization whose
/// body called ICoreAllocator::GetDefaultAllocator()->Free(p, 0): that is the generic delete[] with
/// the game's global operator delete[] (0x8390FE98, same body) inlined, since the one instantiation
/// (0x83913A18) sits in the translation unit that defines that operator.

#ifndef EASTL_INTERNAL_SMART_PTR_H
#define EASTL_INTERNAL_SMART_PTR_H

#if defined _MSC_VER
    #pragma once
#endif

namespace eastl {

/// Tags that select the cast a smart pointer conversion constructor performs
/// (static_pointer_cast, const_pointer_cast, dynamic_pointer_cast).
struct const_cast_tag   { };
struct static_cast_tag  { };
struct dynamic_cast_tag { };

/// smart_ptr_deleter
///
/// Deletes a pointer (of type T*) using delete. This is the default deleter for shared_ptr,
/// scoped_ptr, etc.
template <typename T>
struct smart_ptr_deleter
{
    typedef T value_type;

    // 0x8296E040: smart_ptr_deleter<Sk8::Camera::ShotInstance> (and the other 15; delete is a null
    // check plus the virtual or scalar deleting destructor)
    void operator()(const value_type *p) const // A const argument type accepts the most pointer types.
        { delete const_cast<value_type *>(p); }
};

/// smart_ptr_deleter for void pointers: the memory is deleted as a char array.
template <>
struct smart_ptr_deleter<void>
{
    typedef void value_type;

    void operator()(const void *p) const
        { delete[] (char *)p; } // There is no choice but to cast to a scalar type.
};

/// smart_ptr_deleter for const void pointers: the memory is deleted as a char array. In the PDB
/// (value_type void, operator()(const void *) const); the operator is not in the binary.
template <>
struct smart_ptr_deleter<const void>
{
    typedef void value_type;

    void operator()(const void *p) const
        { delete[] (char *)p; } // There is no choice but to cast to a scalar type.
};

/// smart_array_deleter
///
/// Deletes a pointer (of type T*) using delete[]. This is the default deleter for shared_array,
/// scoped_array, etc.
template <typename T>
struct smart_array_deleter
{
    // 0x83913A18: smart_array_deleter<unsigned char>
    void operator()(T *p) const
        { delete[] p; }
};

/// smart_array_deleter for void pointers: the memory is deleted as a char array.
template <>
struct smart_array_deleter<void>
{
    void operator()(void *p) const
        { delete[] (char *)p; } // There is no choice but to cast to a scalar type.
};

} // namespace eastl

#endif // EASTL_INTERNAL_SMART_PTR_H
