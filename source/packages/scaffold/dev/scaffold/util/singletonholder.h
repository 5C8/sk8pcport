// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Singletons in the style of Loki's SingletonHolder. Members sit on their PDB lines (XCORE_ASSERT passes __LINE__).
#ifndef SCAFFOLD_UTIL_SINGLETONHOLDER_H
#define SCAFFOLD_UTIL_SINGLETONHOLDER_H
#pragma once
#include <new>
#include "eathread/eathread.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"

/// Traits for a singleton held in static memory (a buffer inside GetStaticMemoryBuffer; never freed).
template <typename T>
class StaticMemorySingletonTypeTraits
{
    XCORE_STATIC_ASSERT(sizeof(T) != 0);    // T complete (only the typedef this leaves is in the PDB)
public:
    // 0x8373FB18: StaticMemorySingletonTypeTraits<xcore::XAllocator>
    static void Construct(T *&instance, const char *name)
    {
        XCORE_ASSERT(instance == NULL);
        instance = reinterpret_cast<T *>(&GetStaticMemoryBuffer());
        new (instance) T;
    }

    static void Destruct(T *&);

    /**
      \brief Checks that the calling thread may use the singleton, which the thread owningThreadId
             owns. No check is made in this build.
    */
    // 0x827FBBA0: StaticMemorySingletonTypeTraits<xcore::XAllocator>
    static void CheckProtection(void *owningThreadId)
    {
    }

    /// Storage for one T, aligned for any basic type.
    union MaxAlign
    {
        char t_[sizeof(T)];
        long double longDouble_;
        long longInt_;
        short shortInt_;
        double double_;
        float float_;
        int int_;
    };

private:

    /// The buffer the singleton lives in.
    // 0x8373A1C0: StaticMemorySingletonTypeTraits<xcore::XAllocator>
    static MaxAlign &GetStaticMemoryBuffer()
    {
        static MaxAlign sMemoryBuffer;
        return sMemoryBuffer;
    }
};
enum { kSingletonMemFlags = 0x101 };   // EA::Allocator::MEM_PERM (1) | 0x100
/// Traits for a singleton allocated from the heap (memory category kMemCategory_Singleton); name is its debug name.
template <typename T>
class DynamicMemorySingletonTypeTraits
{
public:
    // 0x82882A70: DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> (and the other 80)
    static void Construct(T *&instance, const char *name)
    {
        XCORE_ASSERT(instance == NULL);
        instance = static_cast<T *>(::operator new[](sizeof(T), kMemCategory_Singleton, name, kSingletonMemFlags, __alignof(T), 0));   // the type's own alignment (4, 8 or 16 in the binary)
        new (instance) T;
    }
    /// Deletes the singleton.
    // 0x82BEEDD0: DynamicMemorySingletonTypeTraits<cVarMan> (and the other 21)
    static void Destruct(T *&instance)
    {
        delete instance;
        instance = NULL;
    }
    // 0x827FBB98: DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> (and the other 76); no check in this build
    static void CheckProtection(void *owningThreadId) {}
};

/// Traits that add a check that only the owning thread uses the singleton to the traits T (the
/// check is compiled out in this build).
template <typename T>
class ThreadProtectedSingletonTraits : public T
{
public:
    /// Checks that the calling thread owns the singleton (no check in this build).
    // 0x827FBBA8: ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> >
    static void CheckProtection(void *owningThreadId)
    {
    }
};

/// Whether SingletonHolder::Get makes the calling thread the singleton's owner.
enum eSingletonThreadOwnerShipTransfer
{
    eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership = 0,
    eSingletonThreadOwnerShipTransfer_TransferOwnership = 1
};

/// Holds the one instance of T. The traits U make and destroy it (Construct/Destruct) and check
/// that only the thread that owns it uses it (CheckProtection).
template <typename T, typename U>
class SingletonHolder
{
    typedef T SingletonType;
    typedef U SingletonTypeTraits;

public:
    /// Creates the instance and makes the calling thread its owner.
    // 0x8288C178: SingletonHolder<assman::cAssetRegistry,DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> > (and the other 81)
    static void CreateInstance()
    {
        U::Construct(sInstance, sName);
        sCreationThreadID = EA::Thread::GetThreadId();
    }
    // 0x82BF50F8: SingletonHolder<cVarMan,DynamicMemorySingletonTypeTraits<cVarMan> > (and the other 21)
    static void DestroyInstance()
    {
        U::Destruct(sInstance);
    }
    // 0x82808FB8: SingletonHolder<assman::cAssetRegistry,DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> > (and the other 78)
    static T &Get(eSingletonThreadOwnerShipTransfer transferthreadownership = eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership)
    {
        XCORE_ASSERT(sInstance != NULL);
        if (transferthreadownership == eSingletonThreadOwnerShipTransfer_TransferOwnership)
            sCreationThreadID = EA::Thread::GetThreadId();
        U::CheckProtection(sCreationThreadID);
        return *sInstance;
    }

    /**
      \brief The instance, created on first use.

      The first call creates the instance (CreateInstance), so the thread that first asks for a
      singleton owns it. CreateInstance/DestroyInstance control the lifetime explicitly; Get
      reaches an instance that must already exist (and can make the calling thread its owner).
      DestroyInstance deletes the instance through the traits; the next Instance call makes a
      new one.

      \return The instance.
    */
    // 0x82893B20: SingletonHolder<assman::cAssetRegistry,DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> > (and the other 62)
    static T &Instance()
    {
        if (sInstance == NULL)
            CreateInstance();
        return Get();
    }

    /// Whether the instance exists.
    // 0x828825E8: SingletonHolder<assman::cAssetRegistry,DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> > (and the other 67)
    static bool IsValid()
    {
        return sInstance != NULL;
    }

private:
    SingletonHolder();

    static void *sCreationThreadID;     ///< The owning thread (EA::Thread::ThreadId).
    static T *sInstance;
    static const char *sName;           ///< Debug name; each singleton's owning .cpp defines it (an explicit specialization).
};

template <typename T, typename U>
void *SingletonHolder<T, U>::sCreationThreadID = NULL;

template <typename T, typename U>
T *SingletonHolder<T, U>::sInstance = NULL;

#endif // SCAFFOLD_UTIL_SINGLETONHOLDER_H
