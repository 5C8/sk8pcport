// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleHashList: Lion's reference-counted hash list.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include "ext-include/coreallocator/itaggedallocator.h"  // ITaggedAllocator

#ifndef PARTICLEHASHLIST_H
#define PARTICLEHASHLIST_H

#if defined _MSC_VER
    #pragma once
#endif

/// Hash list of reference-counted items keyed by name hash.
class cParticleHashList
{
    unsigned int mItemCount;
    unsigned int mItemSize;
    cParticleHashListItem *mpItems;
    cParticleHashListItem *mpUniqueItems;
    EA::Allocator::ITaggedAllocator *mpAllocator;

public:
    virtual ~cParticleHashList();

    void Init(EA::Allocator::ITaggedAllocator *, const unsigned int);

    void DeInit();

    cParticleHashListItem *Register(const unsigned int);

    cParticleHashListItem *Register(const char *);

    cParticleHashListItem *GetpItem(const char *);

    cParticleHashListItem *ItemFind(const unsigned int);

    void UnRegister(cParticleHashListItem *);

    void UnRegister(const unsigned int);

    void UnRegister(const char *);

    cParticleHashListItem *GetFirst();

    static unsigned int GetHash(const char *);

    cParticleHashListItem *Find(const char *);

    virtual void ItemInit(cParticleHashListItem *) = 0;

    virtual void ItemDeInit(cParticleHashListItem *) = 0;

private:
    void ItemAdd(cParticleHashListItem *);

    void ItemRemove(cParticleHashListItem *);

public:
    cParticleHashList();
};

/// Item of a cParticleHashList (id, reference count, eFLAG_UNIQUE).
class cParticleHashListItem
{
public:
    enum
    {
        eFLAG_UNIQUE = 1,
    };

    unsigned int mID;
    cParticleHashListItem *mpNext;
    int mRefCount;
    unsigned int mFlags;
};

#endif // PARTICLEHASHLIST_H
