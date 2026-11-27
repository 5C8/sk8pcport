// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers that lay objects out one after another in one raw memory block: block size
/// calculation, alignment, typed pointers, and construction and destruction in place.

#ifndef UTIL_PTRUTIL_H
#define UTIL_PTRUTIL_H

#if defined _MSC_VER
    #pragma once
#endif

#include <new>

namespace PtrUtil {

inline unsigned int AlignPtrInt(unsigned int base, unsigned int alignment);

/**
  \brief Adds the size of one T, placed at T's alignment, to a running block size.
  \param base     Block size so far; advanced past the T.
  \param typePtr  Only selects T.
*/
// 0x82FC3188: <Sk8::Inventory> (and 18 other instantiations)
template <typename T>
inline void CalcSize(unsigned int &base, T *typePtr)
{
    base = AlignPtrInt(base, __alignof(T)) + sizeof(T);
}

/**
  \brief Rounds an address up to a multiple of a power-of-two alignment.
  \param base       Address or offset.
  \param alignment  Power-of-two alignment.
  \return           The aligned value.
*/
// 0x82A19370
inline unsigned int AlignPtrInt(unsigned int base, unsigned int alignment)
{
    --alignment;    // now the mask of the bits below the alignment
    return (base + alignment) & ~alignment;
}

/**
  \brief Aligns a pointer for a T.
  \param ptr  Pointer into a block.
  \return     ptr rounded up to T's alignment.
*/
// 0x82FC39C0: <Sk8::Inventory> (and 19 other instantiations)
template <typename T>
inline void *AlignPtr(void *ptr)
{
    return reinterpret_cast<void *>(AlignPtrInt(reinterpret_cast<unsigned int>(ptr), __alignof(T)));
}

/**
  \brief Aligns a pointer for a T (read-only block).
  \param ptr  Pointer into a block.
  \return     ptr rounded up to T's alignment.
*/
// 0x82A1BF48: <Sk8::Debug::eDebugShapeType> (and 27 other instantiations)
template <typename T>
inline const void *AlignPtr(const void *ptr)
{
    return reinterpret_cast<const void *>(AlignPtrInt(reinterpret_cast<unsigned int>(ptr), __alignof(T)));
}

/**
  \brief Advances a pointer past an array of T.
  \param ptr    Start of the array.
  \param count  Number of elements.
  \return       The address just past the array.
*/
// 0x82FC39D0: <Sk8::Inventory> (and 19 other instantiations)
template <typename T>
inline void *IncPtr(void *ptr, unsigned int count)
{
    return static_cast<char *>(ptr) + sizeof(T) * count;
}

/**
  \brief Advances a pointer past an array of T (read-only block).
  \param ptr    Start of the array.
  \param count  Number of elements.
  \return       The address just past the array.
*/
// 0x82A1BF58: <Sk8::Debug::eDebugShapeType> (and 28 other instantiations)
template <typename T>
inline const void *IncPtr(const void *ptr, unsigned int count)
{
    return static_cast<const char *>(ptr) + sizeof(T) * count;
}

/**
  \brief Takes an array of T from a block: aligns the cursor for T and moves it past the array.
  \param ptr    Block cursor; left just past the array.
  \param count  Number of elements.
  \return       The array.
*/
// 0x82FC5008: <Sk8::Inventory> (and 19 other instantiations)
template <typename T>
inline T *GetPtr(void *&ptr, unsigned int count)
{
    T *result = static_cast<T *>(AlignPtr<T>(ptr));
    ptr = IncPtr<T>(result, count);
    return result;
}

/**
  \brief Takes an array of T from a read-only block: aligns the cursor for T and moves it past
         the array.
  \param ptr    Block cursor; left just past the array.
  \param count  Number of elements.
  \return       The array.
*/
// 0x82A22C40: <Sk8::Debug::eDebugShapeType> (and 27 other instantiations)
template <typename T>
inline const T *GetPtr(const void *&ptr, unsigned int count)
{
    const T *result = static_cast<const T *>(AlignPtr<T>(ptr));
    ptr = IncPtr<T>(result, count);
    return result;
}

/**
  \brief Default-constructs a T in a block.
  \param ptr     Block cursor; left just past the new object.
  \param objPtr  Receives the object.
*/
// 0x82FC75E0: <Sk8::Inventory> (and 17 other instantiations)
template <typename T>
inline void New(void *&ptr, T *&objPtr)
{
    objPtr = new (GetPtr<T>(ptr, 1)) T;
}

/**
  \brief Constructs a T from one argument in a block.
  \param ptr     Block cursor; left just past the new object.
  \param objPtr  Receives the object.
  \param arg1    Constructor argument.
*/
// 0x82FC7AE8: <Sk8::Challenge::Sk8ChallengeSystem, Lua::Manager>
template <typename T, typename A1>
inline void New(void *&ptr, T *&objPtr, A1 &arg1)
{
    objPtr = new (GetPtr<T>(ptr, 1)) T(arg1);
}

/**
  \brief Destroys an object made by New (its block is not freed) and clears the pointer.
  \param ptr  The object; set to NULL.
*/
// 0x82FC3400: <Sk8::cTriggerVolumeManager> (and 18 other instantiations)
template <typename T>
inline void Destroy(T *&ptr)
{
    ptr->~T();
    ptr = NULL;
}

} // namespace PtrUtil

#endif // UTIL_PTRUTIL_H
