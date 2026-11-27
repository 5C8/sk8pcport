// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::XVectorAllocator: allocates arrays (vectors of data, e.g. animation channels) from an
/// ICoreAllocator and hands them out as XVectorPtr, a non-aliasing (__restrict) array pointer.

#ifndef XCORE_IMPL_XVECTORALLOCATOR_H
#define XCORE_IMPL_XVECTORALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

namespace EA { namespace Allocator { class ICoreAllocator; } }

namespace xcore {

class XVectorAllocator;

/// A pointer to an array allocated by XVectorAllocator. Only the allocator creates one from a raw
/// pointer; the pointer is __restrict, so code may assume no other pointer aliases the array.
template <typename T>
class XVectorPtr
{
    friend class XVectorAllocator;

    T *mVector;

    XVectorPtr(T *__restrict ptr);

public:
    XVectorPtr(const XVectorPtr<T> &src);

    XVectorPtr();

    T *__restrict GetPtr() const;

    T &operator[](unsigned int index) const;

    XVectorPtr<T> &operator=(const XVectorPtr<T> &rhs);
};

/// Allocates and frees the arrays behind XVectorPtr through an ICoreAllocator (set with
/// SetCoreAllocator).
class XVectorAllocator
{
    EA::Allocator::ICoreAllocator *mAllocator;

public:
    // 0x8390FCA0
    XVectorAllocator()
    : mAllocator(NULL)
    {
    }

    template <typename T>
    XVectorPtr<T> AllocVectorPtr(unsigned int count, const char *debug_name);

    template <typename T>
    void Free(XVectorPtr<T> ptr);

    template <typename T, typename U>
    static XVectorPtr<T> TypeCast(XVectorPtr<U> src);

    // 0x8390FCB0
    void SetCoreAllocator(EA::Allocator::ICoreAllocator *allocator)
    {
        mAllocator = allocator;
    }

private:
    void *__restrict PrivateAlloc(unsigned int bytes, const char *debug_name, bool writeonly);

    void PrivateFree(void *__restrict ptr);
};

// 0x82ACBEB8: XVectorPtr<AnimCmdSys::SQTExt> (and 11 more)
template <typename T>
inline XVectorPtr<T>::XVectorPtr()
: mVector(NULL)
{
}

// 0x82840670: XVectorPtr<Anim::SQTData> (and 14 more)
template <typename T>
inline XVectorPtr<T>::XVectorPtr(const XVectorPtr<T> &src)
: mVector(src.mVector)
{
}

// 0x82840680: XVectorPtr<Anim::SQTData> (and 14 more)
template <typename T>
inline T *__restrict XVectorPtr<T>::GetPtr() const
{
    return mVector;
}

// 0x82ACBEC8: XVectorPtr<AnimCmdSys::SQTExt> (and 7 more)
template <typename T>
inline T &XVectorPtr<T>::operator[](unsigned int index) const
{
    return mVector[index];
}

// 0x82ACBEE8: XVectorPtr<AnimCmdSys::SQTExt> (and 13 more)
template <typename T>
inline XVectorPtr<T> &XVectorPtr<T>::operator=(const XVectorPtr<T> &rhs)
{
    mVector = rhs.mVector;
    return *this;
}

// 0x82841748: XVectorPtr<Anim::SQTData> (and 14 more)
template <typename T>
inline XVectorPtr<T>::XVectorPtr(T *__restrict ptr)
: mVector(ptr)
{
}

/**
  \brief Allocates an array of count elements of T (not constructed).
  \param count       Number of elements.
  \param debug_name  Name of the allocation.
*/
// 0x82ADA4F8: AllocVectorPtr<AnimCmdSys::SQTExt> (and 13 more)
template <typename T>
inline XVectorPtr<T> XVectorAllocator::AllocVectorPtr(unsigned int count, const char *debug_name)
{
    return XVectorPtr<T>(static_cast<T *>(PrivateAlloc(sizeof(T) * count, debug_name, false)));
}

/**
  \brief Frees an array from AllocVectorPtr.
*/
// 0x82ACE448: Free<AnimCmdSys::SQTExt> (and 13 more)
template <typename T>
inline void XVectorAllocator::Free(XVectorPtr<T> ptr)
{
    PrivateFree(ptr.mVector);
}

/**
  \brief The same array seen as elements of type T (a reinterpretation, nothing is converted).
*/
// 0x828497A8: TypeCast<Anim::SQTData,AnimCmdSys::SQTExt>
// 0x837A0998: TypeCast<AnimCmdSys::SQTExt,AnimCmdSys::SQTDataInternal>
template <typename T, typename U>
inline XVectorPtr<T> XVectorAllocator::TypeCast(XVectorPtr<U> src)
{
    return XVectorPtr<T>(reinterpret_cast<T *>(src.mVector));
}

/**
  \brief The array src points at seen as elements of type T (see XVectorAllocator::TypeCast).
*/
// 0x8284D3C8: vector_cast<Anim::SQTData,AnimCmdSys::SQTExt>
// 0x837A58E8: vector_cast<AnimCmdSys::SQTExt,AnimCmdSys::SQTDataInternal>
template <typename T, typename U>
inline XVectorPtr<T> vector_cast(XVectorPtr<U> src)
{
    return XVectorAllocator::TypeCast<T>(src);
}

} // namespace xcore

#endif // XCORE_IMPL_XVECTORALLOCATOR_H
