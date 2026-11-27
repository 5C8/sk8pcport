// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptGlobalExtensionObject accessors: set, remove and look up a global extension value (members
/// of the object's hash). APT_INLINE is empty in the library build, so these are ordinary
/// functions; AptGlobalExtensionObject.cpp includes this file.
/// Apt.lib shipped without debug info: rebuilt from the binary and the Apt 3.02.02
/// AptGlobalExtensionObject.inl, which gives the definition order.

#ifndef APTOBJECT_APTGLOBALEXTENSIONOBJECT_INL
#define APTOBJECT_APTGLOBALEXTENSIONOBJECT_INL

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptGlobalExtensionObject.h"

/**
  \brief Sets a global extension value.
  \param pKey    The name.
  \param pValue  The value.
*/
// 0x83A1D5C0
void AptGlobalExtensionObject::Set(const EAStringC *const pKey, AptValue *const pValue)
{
    mNativeHash.Set(pKey, pValue);
}

/**
  \brief Removes a global extension value.
  \param pKey  The name.
*/
// 0x83A10CD0
void AptGlobalExtensionObject::UnSet(const EAStringC *const pKey)
{
    mNativeHash.Unset(pKey);
}

/**
  \brief Looks up a global extension value.
  \param pKey  The name.
  \return      The value, or NULL.
*/
// 0x839FCB70
AptValue *AptGlobalExtensionObject::Lookup(const EAStringC *const pKey)
{
    return (mNativeHash.Lookup(pKey));
}

#endif // APTOBJECT_APTGLOBALEXTENSIONOBJECT_INL
