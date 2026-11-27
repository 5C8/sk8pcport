// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptGlobal: the ActionScript _global object: member lookup (the game's global extension values
/// win) and set (extension names are not overridden).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary; Apt 3.02.02
/// AptObject/AptGlobalObject.cpp is the model (Lookup and Set are its AptGlobalObject.inl, which
/// this version has no file for). The binary's asserts name this file "AptObject\AptGlobalObject.cpp"
/// (a relative path; #line gives it with the binary's lines). 2.03 has no built-in global members
/// (gperf objects table).

#include "_Apt.h"
#include "AptObject/AptGlobalObject.h"
#include "AptObject/AptGlobalExtensionObject.h"

AptGlobal *gpGlobalGlobalObject = NULL;

/**
  \brief Looks up a member of _global; a defined value of the global extension object wins.
  \param pContext  Not used.
  \param pName     The member name.
  \return          The member, or NULL.
*/
// 0x839FCB80
AptValue *AptGlobal::objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const
{
#line 78 "AptObject\\AptGlobalObject.cpp"
    APT_ASSERT(this == gpGlobalGlobalObject);

    AptValue *pValue = gpGlobalExtensionObject->Lookup(pName);
    if (pValue && (pValue->isUndefined() == false))
    {
        // Found something interesting: return it
        return (pValue);
    }

    return (gpGlobalGlobalObject->Lookup(pName));
}

/**
  \brief Sets a member of _global, unless the global extension object has that name.
  \param pContext  Not used.
  \param pName     The member name.
  \param pValue    The value.
  \return          true.
*/
// 0x83A1D5D0
bool AptGlobal::objectMemberSet(AptValue *const pContext, const EAStringC *const pName, AptValue *const pValue)
{
#line 117 "AptObject\\AptGlobalObject.cpp"
    APT_ASSERT(this == gpGlobalGlobalObject);

    if (gpGlobalExtensionObject->Lookup(pName))
    {
        // The member exists in the extension object: it is not overridden
        return (true);
    }

    Set(pName, pValue);
    return (true);
}

/**
  \brief Sets a member in the hash directly.
  \param pKey    The member name.
  \param pValue  The value.
*/
// 0x83A1D5C8
void AptGlobal::Set(const EAStringC *const pKey, AptValue *const pValue)
{
    mNativeHash.Set(pKey, pValue);
}

/**
  \brief Looks up a member in the hash directly.
  \param pKey  The member name.
  \return      The member, or NULL.
*/
// 0x839FCB78
AptValue *AptGlobal::Lookup(const EAStringC *const pKey) const
{
    return (mNativeHash.Lookup(pKey));
}
