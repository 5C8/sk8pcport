// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptNativeHash: the member hash table of script objects. Keys are case-insensitive strings,
/// values AptValue pointers; collisions are probed on both sides of the hash slot within
/// NUM_PROBES slots before the table grows. "prototype" and "__proto__" are kept as pointers
/// outside the table.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (names of locals are
/// reconstructions); Apt 3.02.02 AptNativeHash.cpp is the model and gives the definition order.
/// The binary's asserts name this file "AptNativeHash.cpp" without a path; the #line directives
/// give that name and the binary's lines. Not in 2.03: the mpData / index asserts of SetAt,
/// OverwriteAt and the probes, metrics, CheckConsistency / SlowFindKey.

#include "_Apt.h"
#include "_AptValue.h"
#include "AptSpriteMembers.h"
#include "AptSpriteMembersConsts.h"
#include "aptnativehash.h"
#include "string/StringPool.h"

#define hashmask(n) ((n) - 1)

/// UpdateHashValue() of "prototype" and "__proto__" (the constructor checks them).
static const unsigned int HASH_VALUE_PROTOTYPE = 0x0699;
static const unsigned int HASH_VALUE_PROTO = 0x6BBD;

/// Slots probed on each side of a key's hash slot.
const int AptNativeHash::NUM_PROBES = 8;

/**
  \brief Makes an empty table; the slots are allocated by the first Set.
  \param nTotalSize  The number of slots (taken up to a power of two).
*/
// 0x839FA608
AptNativeHash::AptNativeHash(const int nTotalSize)
: mnTotalSize(nTotalSize),
  mpData(NULL),
  mp__proto__(NULL),
  mpPrototype(NULL),
  nEventHandlers(0)
{
    // If mnTotalSize is not a power of two, make it one (the hash mask needs it).
    if ((mnTotalSize & (mnTotalSize - 1)) != 0)
    {
        int nextHighestPowerOfTwo = 1;
        while (nextHighestPowerOfTwo < mnTotalSize)
        {
            nextHighestPowerOfTwo <<= 1;
        }
        mnTotalSize = nextHighestPowerOfTwo;
    }

    // Check some constants.
    const unsigned int LENGTH_PROTOTYPE = 9;
    const unsigned int LENGTH_PROTO = 9;
#line 68 "AptNativeHash.cpp"
    APT_ASSERT(StringPool::GetString(SC___proto__)->GetLength() == LENGTH_PROTOTYPE);
    APT_ASSERT(StringPool::GetString(SC_prototype)->GetLength() == LENGTH_PROTO);
    APT_ASSERT(LENGTH_PROTOTYPE == LENGTH_PROTO);     // constant: compiled out
    APT_ASSERT(StringPool::GetString(SC___proto__)->UpdateHashValue() == HASH_VALUE_PROTO);
    APT_ASSERT(StringPool::GetString(SC_prototype)->UpdateHashValue() == HASH_VALUE_PROTOTYPE);
    APT_ASSERT( ( mnTotalSize & (mnTotalSize - 1) ) == 0 && "Total Size was not made a power of Two!!!" );
}

/**
  \brief Destroys the table; its GC pointers should already have been destroyed.
*/
// 0x83A13DB0
AptNativeHash::~AptNativeHash()
{
    if (mpData)
    {
#line 81 "AptNativeHash.cpp"
        APT_ASSERT(false && "Apt GC Pointers were not destroyed before deletion. ");
        DestroyGCPointers();
    }
}

/**
  \brief Breaks the links to garbage collected objects (prototype, __proto__, every value) and
         gives the slots back to the pool.
*/
// 0x83A0DD90
void AptNativeHash::DestroyGCPointers()
{
    UnsetPrototype();
    Unset__Proto__();

    if (IsEmpty())
    {
        return;
    }

    nEventHandlers = 0;

    for (int i = 0; i < mnTotalSize; i++)
    {
        if (mpData[i].mValue)
        {
            _APT_DEC(mpData[i].mValue);
            mpData[i].mValue = NULL;
        }
        // the key is not garbage collected
        if (mpData[i].Key.IsValid())
        {
            mpData[i].Key.Invalidate();
        }
    }

    // No need to hold on to this any more: give the memory away now.
    gpNonGCPoolManager->SizeVerifyDeallocate(mpData, mnTotalSize * sizeof(AptHashItem));
    mpData = NULL;
}

/**
  \brief Sets the value of a slot (reference counted; the old value is released).
  \param nIndex  The slot.
  \param pValue  The value.
*/
// 0x839EDF90
void AptNativeHash::SetAt(const int nIndex, AptValue *const pValue)
{
#line 165 "AptNativeHash.cpp"
    APT_ASSERT(pValue != NULL);
    AptValue *pOldValue = mpData[nIndex].mValue;
    _APT_INC(pValue);
    if (pOldValue)
    {
        _APT_DEC(pOldValue);
    }
    mpData[nIndex].mValue = pValue;
}

/**
  \brief Sets the value of an item (reference counted; the old value is released).
  \param pItem   The item.
  \param pValue  The value.
*/
// 0x839EE028
void AptNativeHash::SetAt(AptHashItem *const pItem, AptValue *const pValue)
{
#line 194 "AptNativeHash.cpp"
    APT_ASSERT(pValue != NULL);
    AptValue *pOldValue = pItem->mValue;
    _APT_INC(pValue);
    if (pOldValue)
    {
        _APT_DEC(pOldValue);
    }
    pItem->mValue = pValue;
}

/**
  \brief Sets the value of a slot that holds none (the value is referenced, nothing released).
  \param nIndex  The slot.
  \param pValue  The value.
*/
// 0x839EE0A8
void AptNativeHash::OverwriteAt(const int nIndex, AptValue *pValue)
{
#line 224 "AptNativeHash.cpp"
    APT_ASSERT(pValue != NULL);

    _APT_INC(pValue);
    mpData[nIndex].mValue = pValue;
}

/**
  \brief Sets the value of an item that holds none (the value is referenced, nothing released).
  \param pHashItem  The item.
  \param pValue     The value.
*/
// 0x839EE118
void AptNativeHash::OverwriteAt(AptHashItem *const pHashItem, AptValue *pValue)
{
#line 251 "AptNativeHash.cpp"
    APT_ASSERT(pValue != NULL);
    _APT_INC(pValue);
    pHashItem->mValue = pValue;
}

/**
  \brief Releases the value of an item and clears it.
  \param pHashItem  The item.
*/
// 0x839EE190
void AptNativeHash::UnsetAt(AptHashItem *const pHashItem)
{
#line 277 "AptNativeHash.cpp"
    APT_ASSERT(pHashItem         != NULL);
    APT_ASSERT(pHashItem->mValue != NULL);
    _APT_DEC(pHashItem->mValue);
    pHashItem->mValue = NULL;
}

/**
  \brief Sets a member only if the table has none of that name.
  \param pKey    The name.
  \param pValue  The value.
*/
// 0x83A20868
void AptNativeHash::SetIfNotExists(const EAStringC *const pKey, AptValue *const pValue)
{
    if (Lookup(pKey) == NULL)
    {
        Set(pKey, pValue);
    }
}

/**
  \brief Sets the ActionScript __proto__ member.
  \param pValue  The value (may be NULL).
*/
// 0x839EE218
void AptNativeHash::Set__Proto__(AptValue *const pValue)
{
    if (pValue)
    {
        _APT_INC(pValue);
    }
    if (mp__proto__)
    {
        _APT_DEC(mp__proto__);
    }
    mp__proto__ = pValue;
}

/**
  \brief Clears the ActionScript __proto__ member.
*/
// 0x839EE288
void AptNativeHash::Unset__Proto__()
{
    if (mp__proto__)
    {
        _APT_DEC(mp__proto__);
        mp__proto__ = NULL;
    }
}

/**
  \brief Sets the ActionScript prototype member.
  \param pValue  The value (may be NULL).
*/
// 0x839EE2D8
void AptNativeHash::SetPrototype(AptValue *const pValue)
{
    if (pValue)
    {
        _APT_INC(pValue);
    }
    if (mpPrototype)
    {
        _APT_DEC(mpPrototype);
    }
    mpPrototype = pValue;
}

/**
  \brief Clears the ActionScript prototype member.
*/
// 0x839EE348
void AptNativeHash::UnsetPrototype()
{
    if (mpPrototype)
    {
        _APT_DEC(mpPrototype);
        mpPrototype = NULL;
    }
}

/**
  \brief Sets a member (a NULL value unsets it); the table is allocated or grows as needed.
  \param pKey    The name.
  \param pValue  The value.
*/
// 0x83A1C970
void AptNativeHash::Set(const EAStringC *const pKey, AptValue *const pValue)
{
    if (pValue == NULL)
    {
        Unset(pKey);
        return;
    }

    if (pKey->IsEmpty())
    {
        return;
    }

    unsigned int h = pKey->UpdateHashValue();

    if ((HASH_VALUE_PROTOTYPE == h) && (pKey->EqualNoCase(*StringPool::GetString(SC_prototype))))
    {
        SetPrototype(pValue);
        return;
    }
    else if ((HASH_VALUE_PROTO == h) && (pKey->EqualNoCase(*StringPool::GetString(SC___proto__))))
    {
        Set__Proto__(pValue);
        return;
    }

    if (IsEmpty())
    {
        // the table is empty: allocate it before adding a key / value
        FirstAllocation();
    }

    HashSet(pKey, pValue);
}

/**
  \brief Removes a member, as if it never existed.
  \param pKey  The name.
*/
// 0x83A0DF00
void AptNativeHash::Unset(const EAStringC *const pKey)
{
    if (pKey->IsEmpty())
    {
        return;
    }

    unsigned int h = pKey->UpdateHashValue();

    if (IsEmpty() == false)
    {
        AptHashItem *pHashItem = HashFindKey(pKey);
        if (pHashItem != NULL)
        {
            // Clear the key but keep it valid, so the slot shows a key was here: the search stops
            // at an invalid key, and inserts reuse cleared slots.
            pHashItem->Key.Clear();
            UnsetAt(pHashItem);
            return;
        }
    }

    if ((HASH_VALUE_PROTOTYPE == h) && (pKey->EqualNoCase(*StringPool::GetString(SC_prototype))))
    {
        UnsetPrototype();
    }
    else if ((HASH_VALUE_PROTO == h) && (pKey->EqualNoCase(*StringPool::GetString(SC___proto__))))
    {
        Unset__Proto__();
    }
}

/**
  \brief Looks up a member.
  \param pKey  The name.
  \return      The value, or NULL.
*/
// 0x839FA768
AptValue *AptNativeHash::Lookup(const EAStringC *const pKey) const
{
    // the hash of the key, for the search
    unsigned int h = pKey->UpdateHashValue();

    if (IsEmpty() == false)
    {
        AptHashItem *pItem = HashFindKey(pKey);
        if (pItem != NULL)
        {
            return pItem->mValue;
        }
    }

    if ((HASH_VALUE_PROTOTYPE == h) && (pKey->EqualNoCase(*StringPool::GetString(SC_prototype))))
    {
        return mpPrototype;
    }
    else if ((HASH_VALUE_PROTO == h) && (pKey->EqualNoCase(*StringPool::GetString(SC___proto__))))
    {
        return mp__proto__;
    }
    return (NULL);
}

/**
  \brief Erases the whole table and frees its slots.
*/
// 0x83A0DFF0
void AptNativeHash::ClearData()
{
    if (mpPrototype != NULL)
    {
        _APT_DEC(mpPrototype);
        mpPrototype = NULL;
    }
    if (mp__proto__ != NULL)
    {
        _APT_DEC(mp__proto__);
        mp__proto__ = NULL;
    }

    if (mpData != NULL)
    {
        for (int i = 0; i < mnTotalSize; i++)
        {
            if (mpData[i].Key.IsValid())
            {
                if (mpData[i].mValue)
                {
                    _APT_DEC(mpData[i].mValue);
                    mpData[i].mValue = NULL;
                }
                // the key is not garbage collected
                mpData[i].Key.Invalidate();
            }
        }
        gpNonGCPoolManager->SizeVerifyDeallocate(mpData, mnTotalSize * sizeof(AptHashItem));
        mpData = NULL;
    }
    nEventHandlers = 0;
}

/**
  \brief Erases the whole table but keeps its slots allocated.
*/
// 0x83A0E160
void AptNativeHash::ClearDataNoDelete()
{
    if (mpPrototype != NULL)
    {
        _APT_DEC(mpPrototype);
        mpPrototype = NULL;
    }
    if (mp__proto__ != NULL)
    {
        _APT_DEC(mp__proto__);
        mp__proto__ = NULL;
    }

    if (mpData != NULL)
    {
        for (int i = 0; i < mnTotalSize; i++)
        {
            if (mpData[i].Key.IsValid())
            {
                if (mpData[i].mValue)
                {
                    _APT_DEC(mpData[i].mValue);
                    mpData[i].mValue = NULL;
                }
                // the key is not garbage collected
                mpData[i].Key.Invalidate();
            }
        }
    }
    nEventHandlers = 0;
}

/**
  \brief The first member of the table, for a GetFirstItem / GetNextItem loop (in no
         particular order).
  \return  The item, or NULL when the table is empty.
*/
// 0x839EE398
AptHashItem *AptNativeHash::GetFirstItem()
{
    if (IsEmpty())
        return NULL;
    for (int i = 0; i < mnTotalSize; ++i)
    {
        if (mpData[i].Key.IsValid() && (mpData[i].Key.IsEmpty() == false))
            return &mpData[i];
    }
    return NULL;
}

/**
  \brief The member after an item (see GetFirstItem).
  \param pItem  The item.
  \return       The next item, or NULL at the end.
*/
// 0x839EE3F8
AptHashItem *AptNativeHash::GetNextItem(AptHashItem *pItem)
{
    if (IsEmpty())
        return NULL;

#line 743 "AptNativeHash.cpp"
    APT_ASSERT((pItem >= &mpData[0]) && (pItem < &mpData[mnTotalSize]));

    while (++pItem < &mpData[mnTotalSize])
    {
        if (pItem->Key.IsValid() && (pItem->Key.IsEmpty() == false))
            return pItem;
    }
    return NULL;
}

/**
  \brief Allocates the slots (cleared); done just before the first value is set.
*/
// 0x83A06A60
void AptNativeHash::FirstAllocation()
{
#line 771 "AptNativeHash.cpp"
    APT_ASSERT(IsEmpty());
    mpData = (AptHashItem *)gpNonGCPoolManager->SizeVerifyAllocate(mnTotalSize * sizeof(AptHashItem));
    APT_ASSERT(mpData != NULL );
    memset(mpData, 0, mnTotalSize * sizeof(AptHashItem));
}

/**
  \brief Doubles the table (after too many collisions) and inserts the members again.
*/
// 0x83A13E10
void AptNativeHash::Expand()
{
    // First create a bigger table; it is filled, so allocate it.
    AptNativeHash tempHash(mnTotalSize * 2);
    tempHash.FirstAllocation();
    EAStringC *pKey;
    int i;

    // Insert the members in the larger table: there should not be many collisions, and if there
    // are, HashSet expands it again.
    for (i = 0; i < mnTotalSize; ++i)
    {
        pKey = &mpData[i].Key;
        if (pKey->IsValid() == false)
        {
            // no key to add
            continue;
        }
        if (pKey->IsEmpty())
        {
            // no point copying an erased key into a new table
            continue;
        }

        AptValue *pValue = mpData[i].mValue;
        tempHash.HashSet(pKey, pValue);
    }

    // Swap the buffers and the sizes; take tempHash's size, since it may have grown more than
    // once.
    AptHashItem *pOldItems = mpData;
    mpData = tempHash.mpData;
    tempHash.mpData = pOldItems;
    int nNewSize = tempHash.mnTotalSize;
    tempHash.mnTotalSize = mnTotalSize;
    mnTotalSize = nNewSize;

    // tempHash is destroyed at the end of the method: release the old buffer now.
    tempHash.DestroyGCPointers();
}

/**
  \brief Sets a key / value in the table (an internal method): the hash slot, then up to
         NUM_PROBES slots after and before it; the table grows when there is no room.
  \param pKey    The name (hashed).
  \param pValue  The value.
*/
// 0x83A13EF8
void AptNativeHash::HashSet(const EAStringC *const pKey, AptValue *const pValue)
{
#line 946 "AptNativeHash.cpp"
    APT_ASSERT(pKey);

    int nBoundMin, nBoundMax;
    int nFirstFit = -1;
    unsigned int h = pKey->GetHashValue() & hashmask(mnTotalSize);

    // First the slot of the hash value.
    if (mpData[h].Key.IsValid() == false)
    {
        // The first key here: no need to test anything else.
        mpData[h].Key.Validate(*pKey);
        OverwriteAt(h, pValue);
        return;
    }

    if (mpData[h].Key.IsEmpty())
    {
        // A key was erased here: the best place for an insertion.
        nFirstFit = h;
    }
    else
    {
        // There is a key: is it the same one?
        if (mpData[h].Key.EqualNoCaseHash(*pKey))
        {
            // same key: replace the value
            SetAt(h, pValue);
            return;
        }
    }

    // Now search the sides, within NUM_PROBES slots (fewer cache misses while still giving the
    // search a wide range).
    nBoundMin = h - NUM_PROBES;
    if (nBoundMin < 0)
    {
        nBoundMin = 0;
        nBoundMax = 2 * NUM_PROBES;
        if (nBoundMax >= mnTotalSize)
        {
            nBoundMax = mnTotalSize - 1;
        }
    }
    else
    {
        nBoundMax = h + NUM_PROBES;
        if (nBoundMax > mnTotalSize - 1)
        {
            nBoundMax = mnTotalSize - 1;
            nBoundMin = nBoundMax - (2 * NUM_PROBES);
            if (nBoundMin < 0)
            {
                nBoundMin = 0;
            }
        }
    }
#line 1008 "AptNativeHash.cpp"
    APT_ASSERT(nBoundMin >= 0);     // always true here: compiled out
    APT_ASSERT(nBoundMax < mnTotalSize);
    APT_ASSERT(nBoundMin < nBoundMax);

    // The slots after the hash slot.
    int i, nCurrentH;

    nCurrentH = h;
    i = nBoundMax - h;
    while (i--)
    {
        ++nCurrentH;
        if (mpData[nCurrentH].Key.IsValid() == false)
        {
            // not the best place, but the key can go here
            mpData[nCurrentH].Key.Validate(*pKey);
            OverwriteAt(nCurrentH, pValue);
            return;
        }
        if (mpData[nCurrentH].Key.IsEmpty())
        {
            if (nFirstFit == -1)
            {
                // the first erased slot is the best fit
                nFirstFit = nCurrentH;
            }
        }
        else
        {
            if (mpData[nCurrentH].Key.EqualNoCaseHash(*pKey))
            {
                // same key: replace the value
                SetAt(nCurrentH, pValue);
                return;
            }
        }
    }

    // Still not found: the slots before.
    nCurrentH = h;
    i = h - nBoundMin;
    while (i--)
    {
        --nCurrentH;
        if (mpData[nCurrentH].Key.IsValid() == false)
        {
            // not the best place, but the key can go here
            mpData[nCurrentH].Key.Validate(*pKey);
            OverwriteAt(nCurrentH, pValue);
            return;
        }
        if (mpData[nCurrentH].Key.IsEmpty())
        {
            if (nFirstFit == -1)
            {
                // the first erased slot is the best fit
                nFirstFit = nCurrentH;
            }
        }
        else
        {
            if (mpData[nCurrentH].Key.EqualNoCaseHash(*pKey))
            {
                // same key: replace the value
                SetAt(nCurrentH, pValue);
                return;
            }
        }
    }

    // The key is not there: insert it.
    if (nFirstFit == -1)
    {
        // No room for it: expand the table and try again until there is room.
        Expand();
        HashSet(pKey, pValue);
        return;
    }

    // Put it in the best erased slot.
    mpData[nFirstFit].Key = *pKey;
    OverwriteAt(nFirstFit, pValue);
}

/**
  \brief Finds a key in the table (an internal method; same probing as HashSet).
  \param pKey  The name (hashed).
  \return      The item, or NULL.
*/
// 0x839EE4C0
AptHashItem *AptNativeHash::HashFindKey(const EAStringC *const pKey) const
{
#line 1121 "AptNativeHash.cpp"
    APT_ASSERT(pKey != NULL);

    int nBoundMin, nBoundMax;
    unsigned int h = pKey->GetHashValue() & hashmask(mnTotalSize);

    // First the slot of the hash value.
    if (mpData[h].Key.IsValid() == false)
    {
        // never a key here, so the key is not in the table
        return (NULL);
    }

    if (mpData[h].Key.IsEmpty())
    {
        // a key was erased here: continue the search
    }
    else
    {
        // There is a key: is it the same one?
        if (mpData[h].Key.EqualNoCaseHash(*pKey))
        {
            return (&mpData[h]);
        }
    }

    // Now search the sides, within NUM_PROBES slots.
    nBoundMin = h - NUM_PROBES;
    if (nBoundMin < 0)
    {
        nBoundMin = 0;
        nBoundMax = 2 * NUM_PROBES;
        if (nBoundMax >= mnTotalSize)
        {
            nBoundMax = mnTotalSize - 1;
        }
    }
    else
    {
        nBoundMax = h + NUM_PROBES;
        if (nBoundMax > mnTotalSize - 1)
        {
            nBoundMax = mnTotalSize - 1;
            nBoundMin = nBoundMax - (2 * NUM_PROBES);
            if (nBoundMin < 0)
            {
                nBoundMin = 0;
            }
        }
    }
#line 1175 "AptNativeHash.cpp"
    APT_ASSERT(nBoundMin >= 0);     // always true here: compiled out
    APT_ASSERT(nBoundMax < mnTotalSize);
    APT_ASSERT(nBoundMin < nBoundMax);

    // The slots after the hash slot.
    int i, nCurrentH;

    nCurrentH = h;
    i = nBoundMax - h;
    while (i--)
    {
        ++nCurrentH;
        if (mpData[nCurrentH].Key.IsValid() == false)
        {
            // never a key here: no need to continue
            return (NULL);
        }
        if (mpData[nCurrentH].Key.IsEmpty())
        {
            // erased: continue
        }
        else
        {
            if (mpData[nCurrentH].Key.EqualNoCaseHash(*pKey))
            {
                return (&mpData[nCurrentH]);
            }
        }
    }

    // Still not found: the slots before.
    nCurrentH = h;
    i = h - nBoundMin;
    while (i--)
    {
        --nCurrentH;
        if (mpData[nCurrentH].Key.IsValid() == false)
        {
            // never a key here: no need to continue
            return (NULL);
        }
        if (mpData[nCurrentH].Key.IsEmpty())
        {
            // erased: continue
        }
        else
        {
            if (mpData[nCurrentH].Key.EqualNoCaseHash(*pKey))
            {
                return (&mpData[nCurrentH]);
            }
        }
    }

    return (NULL);
}

/**
  \brief Updates the clip event flags when a member of a non-movie-clip object is set or
         removed: a member named for a clip event (onEnterFrame ...) marks the event handled.
  \param pContext  The object.
  \param pVar      The member name.
  \param bRemove   Nonzero when the member is removed.
*/
// 0x839EE700
void AptNativeHash::UpdateObjectMethods(AptValue *pContext, const EAStringC *pVar, int bRemove)
{
    if (pContext->isCIH()) return;

    SpriteMembers *pProp = SpriteMembersIndex::in_word_set(pVar->c_str(), pVar->Size());
    if (pProp)
    {
        if (pProp->nIndex < 200) return;    // not a method
        int nTableIndex = pProp->nIndex - AptSpriteMethod_onData;
#line 1308 "AptNativeHash.cpp"
        APT_ASSERT(nTableIndex >= 0 && nTableIndex < APT_ARRAYSIZE(aSpriteGperfToActionFlag));
        int nFlag = aSpriteGperfToActionFlag[nTableIndex];
        if (nFlag == -1)
        {
            return;
        }
        if (bRemove)
        {
            RemoveEventHandler(nFlag);
        }
        else
        {
            SetEventHandler(nFlag);
        }
    }
}

/**
  \brief Reports every reference the table holds to the reference registration callback, each
         member named with a prefix.
  \param pFromRef   The value that owns the table.
  \param pFromRefC  The prefix of the member names.
*/
// 0x83A0E278
void AptNativeHash::RegisterReferences(const AptValue *pFromRef, char *pFromRefC)
{
    APT_REGISTER_REFERENCE_FROM_SAFE(pFromRef, mp__proto__, StringPool::GetString(SC___proto__)->c_str(), APT_REFREG_IS_APTVALUE);
    APT_REGISTER_REFERENCE_FROM_SAFE(pFromRef, mpPrototype, StringPool::GetString(SC_prototype)->c_str(), APT_REFREG_IS_APTVALUE);

    if (IsEmpty())
    {
        return;
    }

    for (int i = 0; i < mnTotalSize; i++)
    {
        if (mpData[i].mValue != NULL)
        {
            EAStringC sTemp = pFromRefC + mpData[i].Key;
            APT_REGISTER_REFERENCE_FROM_SAFE(pFromRef, mpData[i].mValue, sTemp.c_str(), APT_REFREG_IS_APTVALUE);
        }
    }

    return;
}

/**
  \brief Reports every reference the table holds to the reference registration callback.
  \param pFromRef  The value that owns the table.
*/
// 0x839EE7D0
void AptNativeHash::RegisterReferences(const AptValue *pFromRef)
{
    APT_REGISTER_REFERENCE_FROM_SAFE(pFromRef, mp__proto__, StringPool::GetString(SC___proto__)->c_str(), APT_REFREG_IS_APTVALUE);
    APT_REGISTER_REFERENCE_FROM_SAFE(pFromRef, mpPrototype, StringPool::GetString(SC_prototype)->c_str(), APT_REFREG_IS_APTVALUE);

    if (IsEmpty())
    {
        return;
    }

    for (int i = 0; i < mnTotalSize; i++)
    {
        APT_REGISTER_REFERENCE_FROM_SAFE(pFromRef, mpData[i].mValue, mpData[i].Key.c_str(), APT_REFREG_IS_APTVALUE);
    }

    return;
}
