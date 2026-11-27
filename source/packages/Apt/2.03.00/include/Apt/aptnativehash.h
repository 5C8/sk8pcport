// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptNativeHash: the member hash table of Apt's script objects (name -> value, plus the
/// object's __proto__ and prototype links).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, include\apt\aptnativehash.h) and the Apt 3.02.02 AptNativeHash.h.

#ifndef APT_APTNATIVEHASH_H
#define APT_APTNATIVEHASH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"

/// One slot of an AptNativeHash (8 bytes): the member name and its value (NULL when free).
struct AptHashItem
{
    EAStringC Key;
    AptValue *mValue;
};

/// Open-addressing hash table of a script object's members (20 bytes): mnTotalSize slots in
/// mpData (allocated on the first Set), the object's __proto__ and prototype, and a mask of the
/// clip events the object handles.
class AptNativeHash
{
    static const int NUM_PROBES;

public:
    int mnTotalSize;
    AptHashItem *mpData;
    AptValue *mp__proto__;
    AptValue *mpPrototype;
    unsigned int nEventHandlers;

    AptNativeHash(const int);

    ~AptNativeHash();

    void Set(const EAStringC *const, AptValue *const);

    AptValue *Lookup(const EAStringC *const) const;

    void ClearDataNoDelete();

    /// \return  The number of slots in the table (used to size a table in advance).
    // 0x839E4748
    int GetHashSize()
    {
        return mnTotalSize;
    }

    void DestroyGCPointers();

    void RegisterReferences(const AptValue *, char *);

    void RegisterReferences(const AptValue *);

    void Unset(const EAStringC *const);

    void SetIfNotExists(const EAStringC *const, AptValue *const);

    void ClearData();

    AptHashItem *GetFirstItem();

    AptHashItem *GetNextItem(AptHashItem *);

    void UpdateObjectMethods(AptValue *, const EAStringC *, int);

    /// \return  The object's __proto__ (the prototype it inherits from).
    // 0x839E4750
    AptValue *Get__Proto__() const
    {
        return mp__proto__;
    }

    void Set__Proto__(AptValue *const);

    void Unset__Proto__();

    /// \return  The object's prototype (the members of the class it implements).
    // 0x839E4758
    AptValue *GetPrototype() const
    {
        return mpPrototype;
    }

    void SetPrototype(AptValue *const);

    void UnsetPrototype();

    /// \return  Whether the table has no slots allocated yet.
    // 0x839E4760
    bool IsEmpty() const
    {
        return mpData == NULL;
    }

    /// Marks the clip events in \a nFlag as handled by the object.
    // 0x839E4770
    void SetEventHandler(int nFlag)
    {
        nEventHandlers |= nFlag;
    }

    /// Clears the clip events in \a nFlag.
    // 0x839E4780
    void RemoveEventHandler(int nFlag)
    {
        nEventHandlers &= ~nFlag;
    }

    /// \return  The clip events of \a nFlag the object handles (0 for none).
    // 0x839E4790
    int HasEventHandler(int nFlag)
    {
        return (int)nEventHandlers & nFlag;
    }

private:
    void FirstAllocation();

    void Expand();

    void HashSet(const EAStringC *const, AptValue *const);

    AptHashItem *HashFindKey(const EAStringC *const) const;

    AptValue *GetAt(const int) const;

    static AptValue *GetAt(AptHashItem *const);

    void SetAt(const int, AptValue *const);

    static void SetAt(AptHashItem *const, AptValue *const);

    void OverwriteAt(const int, AptValue *);

    static void OverwriteAt(AptHashItem *const, AptValue *);

    void UnsetAt(AptHashItem *const);

public:
    /**
      \brief Allocates a table from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A02160
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns a table to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A02170
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);
};

#endif // APT_APTNATIVEHASH_H
