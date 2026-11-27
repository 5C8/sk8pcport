// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptExtObject: the base of the game's extension objects (C++ classes ActionScript sees as
/// objects), their member hash and the helpers of AptExtObject.inl.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (the asserts name
/// SDK\AptExtObject.cpp and pass the lines the #line directives restore), Skate It's
/// AptExtObject.cpp (file and order) and the Apt 3.02.02 AptExtObject.cpp, which adds update locks
/// around each body.

#include "_Apt.h"
#include "aptextobject.h"

// The helpers (parameters, new objects and functions, script variables); Skate It defines them
// ahead of this file's own functions.
#include "SDK/AptExtObject.inl"

/**
  \brief Allocates an extension object from the garbage-collected pool and records its size.

  The constructor asserts the size was filled in: a derived class with its own operator new or
  with multiple inheritance would leave it unset.

  \param size  Size of the object in bytes (the derived class's size).
  \return      The memory for the new object.
*/
// 0x83A04848
void *AptExtObject::operator new(unsigned int size)
{
    AptExtObject *retValue = (AptExtObject *)gpGCPoolManager->AllocateAptValueGC(size);
    retValue->mnObjectSize = size;
    return retValue;
}

/**
  \brief Adds a C++ function to the object's members (used by the extensions' Initialize).
  \param pKey       The member name.
  \param pFunction  The function object.
*/
// 0x83A1F1B8
void AptExtObject::SetFunction(const char *pKey, AptNativeFunction *pFunction)
{
    EAStringC pTmpStr(pKey);
    mpNativeHash->Set(&pTmpStr, (AptValue *)pFunction);
}

/**
  \brief Makes the extension object with an empty member hash.

  The hash can grow, but should start at the number of members the object will hold (at least
  its C++ functions).

  \param iNumMembers  The initial size of the member hash.
*/
// 0x83A04888
AptExtObject::AptExtObject(const int iNumMembers)
    : AptValueGC(AptVFT_Extension)
{
    // operator new filled in mnObjectSize; 0xcdcdcdcd is Dogma's fill for fresh memory, so the
    // asserts catch an object not allocated through AptExtObject::operator new.
#line 116
    APT_ASSERT(mnObjectSize != 0x00000000);
    APT_ASSERT(mnObjectSize != 0xcdcdcdcd);

    mpNativeHash = new AptNativeHash(iNumMembers);

    // Extension objects stay off the deferred release vector (they may be deleted on any thread).
    SetAllowDelayedDeletion(false);
}

/// Deletes the member hash.
// 0x83A19A30
AptExtObject::~AptExtObject()
{
    delete mpNativeHash;
}

/**
  \brief Looks a member up in the object's hash.
  \param pContext  The current context (ignored).
  \param pName     The member name.
  \return          The member, or NULL when the object has none of that name.
*/
// 0x839FD768
AptValue *AptExtObject::objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const
{
    return mpNativeHash->Lookup(pName);
}

/**
  \brief Sets a member in the object's hash unless one of that name exists.
  \param pContext  The current context (ignored).
  \param pName     The member name.
  \param pValue    The value.
  \return          true: whether set or not, the set needs no further handling.
*/
// 0x83A22250
bool AptExtObject::objectMemberSet(AptValue *const pContext, const EAStringC *const pName, AptValue *const pValue)
{
    mpNativeHash->SetIfNotExists(pName, pValue);
    return true;
}

/// \return  The object's member hash.
// 0x839E9B58
AptNativeHash *AptExtObject::GetNativeHashVirtual()
{
    return mpNativeHash;
}

/// \return  true: extension objects have a member hash.
// 0x839E9B60
bool AptExtObject::ContainsNativeHashVirtual() const
{
    return true;
}

/// Marks the values the member hash refers to for the garbage collector.
// 0x839F5158
void AptExtObject::RegisterReferences()
{
    mpNativeHash->RegisterReferences(this);
}

/// Drops the references to garbage-collected values (before the object is deleted).
// 0x83A11DF8
void AptExtObject::DestroyGCPointers()
{
    AptValueGC::DestroyGCPointers();
    mpNativeHash->DestroyGCPointers();
}

/**
  \brief Looks a member up in the object's hash.
  \param pKey  The member name.
  \return      The member, or NULL when the object has none of that name.
*/
// 0x839FD778
AptValue *AptExtObject::Lookup(const EAStringC *const pKey) const
{
    return mpNativeHash->Lookup(pKey);
}

/**
  \brief Sets a member in the object's hash unless one of that name exists.
  \param pKey    The member name.
  \param pValue  The value.
*/
// 0x83A22298
void AptExtObject::Set(const EAStringC *const pKey, AptValue *const pValue)
{
    mpNativeHash->SetIfNotExists(pKey, pValue);
}
