// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AttribSys support functions: memory accounting, collection lookups and accessors by pointer,
/// lower-case keys, the hash table sizing, array lengths and RefSpec.
/// AttribSys.lib shipped without debug info: this file was rebuilt from the binary (its layout and
/// the names of statics and locals are reconstructions; parameter, local and static names follow
/// the Skate 2 PDB's AttribSys where it has them).

#include "attribsys/runtime/attribsys.h"
#include "attribprivate.h"

#include <ctype.h>

namespace Attrib {

// Attribute system memory (AllocationAccounting; names from the Skate 2 PDB). The binary has the
// peak at the lower address; this compiler puts gCurrMemory first in either definition order.
static unsigned int gPeakMemory;    ///< The most ever allocated at once.
static unsigned int gCurrMemory;    ///< Allocated now.

/**
  \brief Adds bytes to (add) or removes them from (!add) the attribute system memory total, and
  keeps the peak.
*/
// 0x830E3D08
void AllocationAccounting(unsigned int bytes, bool add)
{
    if (add)
        gCurrMemory += bytes;
    else
        gCurrMemory -= bytes;
    if (gCurrMemory > gPeakMemory)
        gPeakMemory = gCurrMemory;
}

/// \return  The most attribute system memory ever allocated at once.
// 0x830E3D48
unsigned int PeakMemory()
{
    return gPeakMemory;
}

/// \return  The attribute system memory allocated now.
// 0x830E3D58
unsigned int CurrMemory()
{
    return gCurrMemory;
}

/// \return  The collection collectionKey of the class classKey, or NULL.
// 0x830E3D68
const Collection *FindCollection(unsigned __int64 classKey, unsigned __int64 collectionKey)
{
    Class *aclass = Database::Get().GetClass(classKey);
    if (aclass != NULL)
        return aclass->GetCollection(collectionKey);
    return NULL;
}

/// \return  The collection collectionKey of the class classKey (else the class's default
///          collection), or NULL.
// 0x830E3DC8
const Collection *FindCollectionWithDefault(unsigned __int64 classKey, unsigned __int64 collectionKey)
{
    Class *aclass = Database::Get().GetClass(classKey);
    if (aclass != NULL)
        return aclass->GetCollectionWithDefault(collectionKey);
    return NULL;
}

/// \return  The key of collection c (0 for NULL).
// 0x830E3E28
unsigned __int64 GetCollectionKey(const Collection *c)
{
    if (c != NULL)
        return c->GetKey();
    return 0;
}

/// \return  The key of the class of collection c (0 for NULL).
// 0x830E3E40
unsigned __int64 GetCollectionClassKey(const Collection *c)
{
    if (c != NULL)
        return c->GetClass();
    return 0;
}

/// \return  The parent of collection c (NULL for NULL).
// 0x830E3E68
const Collection *GetCollectionParent(const Collection *c)
{
    if (c != NULL)
        return c->Parent();
    return NULL;
}

/// \return  The class of collection c.
// 0x830E3E80
const Class *GetCollectionClass(const Collection *c)
{
    return c->ContainingClass();
}

/// \return  Whether collection c was loaded from vault v.
// 0x830E3E88
bool IsSourceVault(const Collection *c, const Vault *v)
{
    return c->GetSource() == v;
}

/// \return  The vault collection c was loaded from (NULL for a dynamic collection).
// 0x830E3EA0
Vault *GetCollectionSource(const Collection *c)
{
    return c->GetSource();
}

/// Drops a reference to collection c (who: key of the referrer).
// 0x830E3EA8
void ReleaseCollection(const Collection *c, unsigned __int64 who)
{
    c->Release(who);
}

/**
  \brief The key of a name in lower case.
  \param str  The name (at most 255 characters).
*/
// 0x830E3EF0
unsigned __int64 StringToLowerCaseKey(const char *str)
{
    char temp[256];
    char *out = temp;
    while (*str != '\0')
    {
        *out++ = (char)tolower(*str);
        ++str;
    }
    *out = '\0';
    return StringToKey(temp);
}

/// The size of the hash tables for requiredSize entries: requiredSize itself in this build.
// 0x830E3F68
unsigned int AdjustHashTableSize(unsigned int requiredSize)
{
    return requiredSize;
}

/// \return  The element count of the array in the layout.
// 0x830E3F70
unsigned int Private::GetLength() const
{
    return ToArray()->GetCount();
}

/// A copy of src; shares (references) src's collection.
// 0x830E3F78
RefSpec::RefSpec(const RefSpec &src)
    : mClassKey(src.mClassKey), mCollectionKey(src.mCollectionKey), mCollectionPtr(src.mCollectionPtr)
{
    // The referrer key is not used by AddRef/Release (0 throughout this file).
    if (mCollectionPtr != NULL)
        mCollectionPtr->AddRef(0);
}

/// \return  The class referred to (the cached collection's, else looked up by key), or NULL.
// 0x830E3FA8
const Class *RefSpec::GetClass() const
{
    if (mCollectionPtr != NULL)
        return mCollectionPtr->ContainingClass();
    if (mClassKey != 0)
        return Database::Get().GetClass(mClassKey);
    return NULL;
}

/// \return  The collection referred to (looked up and referenced the first time), or NULL.
// 0x830E3FE0
const Collection *RefSpec::GetCollection() const
{
    if (mCollectionKey == 0)
        return NULL;
    if (mCollectionPtr == NULL)
    {
        const Class *aclass = GetClass();
        if (aclass == NULL)
            return NULL;
        const Collection *c = aclass->GetCollection(mCollectionKey);
        const_cast<RefSpec *>(this)->mCollectionPtr = c;
        if (c != NULL)
            c->AddRef(0);
    }
    return mCollectionPtr;
}

/// \return  The collection referred to, else its class's default collection (looked up and
///          referenced the first time), or NULL.
// 0x830E4080
const Collection *RefSpec::GetCollectionWithDefault() const
{
    if (mCollectionPtr == NULL)
    {
        const Class *aclass = GetClass();
        if (aclass == NULL)
            return NULL;
        const Collection *c = aclass->GetCollectionWithDefault(mCollectionKey);
        const_cast<RefSpec *>(this)->mCollectionPtr = c;
        if (c != NULL)
            c->AddRef(0);
    }
    return mCollectionPtr;
}

/// Releases the cached collection (it is looked up again on the next GetCollection).
// 0x830E4110
void RefSpec::Clean() const
{
    if (mCollectionPtr != NULL)
    {
        mCollectionPtr->Release(0);
        const_cast<RefSpec *>(this)->mCollectionPtr = NULL;
    }
}

// 0x830E4190
ITypeHandler::~ITypeHandler()
{
}

/// Releases the cached collection, then copies rhs's keys and shares (references) its collection.
// 0x830E41A0
const RefSpec &RefSpec::operator=(const RefSpec &rhs)
{
    Clean();
    mClassKey = rhs.mClassKey;
    mCollectionKey = rhs.mCollectionKey;
    mCollectionPtr = rhs.mCollectionPtr;
    if (mCollectionPtr != NULL)
        mCollectionPtr->AddRef(0);
    return *this;
}

/// Refers to collection c (referenced; NULL clears the collection key).
// 0x830E4208
void RefSpec::SetCollection(const Collection *c)
{
    Clean();
    if (c != NULL)
    {
        mClassKey = c->GetClass();
        mCollectionKey = c->GetKey();
        mCollectionPtr = c;
        c->AddRef(0);
    }
    else
        mCollectionKey = 0;
}

} // namespace Attrib
