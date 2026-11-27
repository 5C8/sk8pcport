// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValueWithHash / AptObject accessors: set and look up a member in the object's hash, and set
/// its __proto__. APT_INLINE is empty in the library build, so these are ordinary functions;
/// AptObject.cpp includes this file.
/// Apt.lib shipped without debug info: rebuilt from the binary and the Apt 3.02.02 AptObject.inl
/// (its SetPrototype is here too).

#ifndef APTOBJECT_APTOBJECT_INL
#define APTOBJECT_APTOBJECT_INL

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/**
  \brief Sets a member in the hash.
  \param pKey    The name.
  \param pValue  The value.
*/
// 0x83A1D770
void AptValueWithHash::Set(const EAStringC *const pKey, AptValue *const pValue)
{
    mNativeHash.Set(pKey, pValue);
}

/**
  \brief Looks up a member in the hash.
  \param pKey  The name.
  \return      The value, or NULL.
*/
// 0x839FCF10
AptValue *AptValueWithHash::Lookup(const EAStringC *const pKey) const
{
    return (mNativeHash.Lookup(pKey));
}

/**
  \brief Sets the object's __proto__.
  \param pValue  The prototype.
*/
// 0x839F3128
void AptObject::Set__Proto__(AptValue *const pValue)
{
    mNativeHash.Set__Proto__(pValue);
}

/**
  \brief Sets the object's prototype member.
  \param pValue  The prototype.
*/
// 0x839F3198
void AptObject::SetPrototype(AptValue *const pValue)
{
    mNativeHash.SetPrototype(pValue);
}

#endif // APTOBJECT_APTOBJECT_INL
