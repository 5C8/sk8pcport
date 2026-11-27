// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): the default deleters of the smart pointer classes
/// (shared_ptr and the like).
///
/// The same code as the game's EASTL 1.05 internal/smart_ptr.h (EASTL/internal/smart_ptr.h, whose
/// smart_ptr_deleter::operator() the PDB also puts on line 54), with the types this copy's PDB has:
/// smart_ptr_deleter (and its void and const void specializations) and smart_array_deleter (with its
/// void specialization); no cast tags.

#ifndef PLASMA_EASTL_INTERNAL_SMART_PTR_H
#define PLASMA_EASTL_INTERNAL_SMART_PTR_H

#if defined _MSC_VER
    #pragma once
#endif

namespace plasma_eastl {

/// smart_ptr_deleter
///
/// Deletes a pointer (of type T*) using delete. This is the default deleter for shared_ptr.
template <typename T>
struct smart_ptr_deleter
{
    typedef T value_type;

    // 0x83340CA8: smart_ptr_deleter<Fesl::GameManagerHostedGameImpl> (and the other 2, VoIPGroup
    // 0x83340D78 and SymmVoIPGroupImpl 0x8334D700; delete is a null check plus the virtual deleting
    // destructor)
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

/// smart_ptr_deleter for const void pointers: the memory is deleted as a char array.
template <>
struct smart_ptr_deleter<const void>
{
    typedef void value_type;

    void operator()(const void *p) const
        { delete[] (char *)p; } // There is no choice but to cast to a scalar type.
};

/// smart_array_deleter
///
/// Deletes a pointer (of type T*) using delete[]. This is the default deleter for array smart
/// pointers.
template <typename T>
struct smart_array_deleter
{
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

} // namespace plasma_eastl

#endif // PLASMA_EASTL_INTERNAL_SMART_PTR_H
