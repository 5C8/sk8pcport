// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptSharedPtr: an intrusively reference-counted pointer to an Apt object (an AptFile).

#ifndef APTSHAREDPTR_H
#define APTSHAREDPTR_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

#include "aptdefine.h"
#include "DogmaAllocator.h"

struct AptFile;
struct AptLinkerThingy;

// Reference counting of the objects an AptSharedPtr can share, defined in the Apt library (one
// overload per shareable type). IncRef and DecRef atomically add or remove one reference to the
// count in the object's first word and return the new count; Delete destroys an object whose last
// reference went away (NULL is ignored).
int AptSharedPtrIncRef(AptFile *pFile);
int AptSharedPtrDecRef(AptFile *pFile);
void AptSharedPtrDelete(AptFile *pFile);
int AptSharedPtrIncRef(AptLinkerThingy *pLinker);
int AptSharedPtrDecRef(AptLinkerThingy *pLinker);
void AptSharedPtrDelete(AptLinkerThingy *pLinker);

// The Apt loader mutex, held while a shared pointer releases its object (defined in the Apt
// library; both are empty in this build).
void AptLoaderMutexLock();
void AptLoaderMutexUnlock();

/**
  \brief Shares ownership of an Apt object through the object's own reference count.

  Copies take a reference (AptSharedPtrIncRef); releasing the last reference deletes the object
  (AptSharedPtrDelete). Releases happen under the Apt loader mutex, so a pointer shared with the loader
  thread can be dropped from any thread.
*/
template <typename T>
class AptSharedPtr
{
public:
    T *pData;                                   ///< The shared object, or NULL.

    AptSharedPtr(const AptSharedPtr<T> &copy);

    // The binary has AptSharedPtr<AptFile>'s `default constructor closure' (0x839F2178): the
    // argument has a default (Apt 3.02.02: T *p = 0).
    AptSharedPtr(T *p = NULL);

    ~AptSharedPtr();

    AptSharedPtr<T> &operator=(const AptSharedPtr<T> &r);

    void Reset();

    T &operator*() const;

    T *operator->() const;

    T *Get() const;

    operator bool() const;

    bool operator!() const;

    static void Dispose(T *tempData);

    void SetFileSize(int);

    int GetFileSize();

    static void *operator new(unsigned int);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *);
};

// 0x8383C358
/**
  \brief Shares \a p, taking a reference to it.
  \param p  The object to share, or NULL.
*/
template <typename T>
inline AptSharedPtr<T>::AptSharedPtr(T *p)
    : pData(p)
{
    if (pData != NULL)
        AptSharedPtrIncRef(pData);
}

// 0x8383C3A8
/**
  \brief Shares the object \a copy points to, taking a reference to it.
  \param copy  The pointer to share with.
*/
template <typename T>
inline AptSharedPtr<T>::AptSharedPtr(const AptSharedPtr<T> &copy)
    : pData(copy.pData)
{
    if (pData != NULL)
        AptSharedPtrIncRef(pData);
}

// 0x8383C400
// 0x83A14D68: AptSharedPtr<AptLinkerThingy> (Apt.lib)
/**
  \brief Drops this pointer's reference; the last one deletes the object.
*/
template <typename T>
inline AptSharedPtr<T>::~AptSharedPtr()
{
    // Clear the pointer before releasing, so nothing can reach the object through it while
    // Dispose deletes it.
    T *released = pData;
    pData = NULL;
    AptSharedPtr<T>::Dispose(released);
}

// 0x8383C440
/**
  \brief Shares the object \a r points to instead of the current one.
  \param r  The pointer to share with.
  \return   This pointer.
*/
template <typename T>
inline AptSharedPtr<T> &AptSharedPtr<T>::operator=(const AptSharedPtr<T> &r)
{
    if (&r != this)
    {
        // Take the new reference before releasing the old one: both may be the same object.
        T *previous = pData;
        pData = r.pData;
        if (pData != NULL)
            AptSharedPtrIncRef(pData);
        AptSharedPtr<T>::Dispose(previous);
    }

    return *this;
}

// 0x8383D4D8
/**
  \brief Releases one reference to \a tempData, deleting it when that was the last.
  \param tempData  The object to release, or NULL.
*/
template <typename T>
inline void AptSharedPtr<T>::Dispose(T *tempData)
{
    AptLoaderMutexLock();
    if (tempData != NULL && AptSharedPtrDecRef(tempData) == 0)
        AptSharedPtrDelete(tempData);
    AptLoaderMutexUnlock();
}

// Apt.lib's inline members (map f i). Their bodies follow Apt 3.02.02 AptSharedPtr.h and its
// APT_NEW_DELETE_OPERATORS (objects come from the non-GC pool).

// 0x83A275F8: AptSharedPtr<AptFile> (Apt.lib)
/// Drops the shared object (this pointer becomes NULL).
template <typename T>
inline void AptSharedPtr<T>::Reset()
{
    T *released = pData;
    pData = NULL;
    AptSharedPtr<T>::Dispose(released);
}

/// The shared object.
template <typename T>
inline T &AptSharedPtr<T>::operator*() const
{
    return *pData;
}

// 0x839F0FB0: AptSharedPtr<AptFile> (Apt.lib)
// 0x839F1C20: AptSharedPtr<AptLinkerThingy> (Apt.lib)
/// The shared object, for member access.
template <typename T>
inline T *AptSharedPtr<T>::operator->() const
{
    return pData;
}

// 0x839F0FB8: AptSharedPtr<AptFile> (Apt.lib)
/// The shared object, or NULL.
template <typename T>
inline T *AptSharedPtr<T>::Get() const
{
    return pData;
}

// 0x839F0FC0: AptSharedPtr<AptFile> (Apt.lib)
/// True when the pointer shares an object.
template <typename T>
inline AptSharedPtr<T>::operator bool() const
{
    return pData != NULL;
}

// 0x839F0FD8: AptSharedPtr<AptFile> (Apt.lib)
/// True when the pointer is NULL.
template <typename T>
inline bool AptSharedPtr<T>::operator!() const
{
    return pData == NULL;
}

/// Allocates a pointer object from the non-GC pool.
template <typename T>
inline void *AptSharedPtr<T>::operator new(unsigned int size)
{
    return gpNonGCPoolManager->SizeVerifyAllocate(size);
}

// 0x83A012E0: AptSharedPtr<AptFile> (Apt.lib)
/// Returns a pointer object to the non-GC pool, asserting it was allocated with \a size bytes.
template <typename T>
inline void AptSharedPtr<T>::operator delete(void *p, unsigned int size)
{
    gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
}

// 0x83A079A8: AptSharedPtr<AptFile> (Apt.lib)
/// Allocates an array of pointers (its size is stored in front of it).
template <typename T>
inline void *AptSharedPtr<T>::operator new[](unsigned int size)
{
    return AptNonGCAllocSaveSize(size);
}

// 0x83A079E8: AptSharedPtr<AptFile> (Apt.lib)
/// Frees an array of pointers.
template <typename T>
inline void AptSharedPtr<T>::operator delete[](void *p)
{
    AptNonGCFreeSavedSize(p);
}

// 0x839F2428: operator==<AptFile, AptFile> (Apt.lib)
/// True when both pointers share the same object.
template <typename T, typename U>
inline bool operator==(const AptSharedPtr<T> &a, const AptSharedPtr<U> &b)
{
    return a.Get() == b.Get();
}

// 0x839F2680: operator!=<AptFile, AptFile> (Apt.lib)
/// True when the pointers share different objects.
template <typename T, typename U>
inline bool operator!=(const AptSharedPtr<T> &a, const AptSharedPtr<U> &b)
{
    return a.Get() != b.Get();
}

#endif // APTSHAREDPTR_H
