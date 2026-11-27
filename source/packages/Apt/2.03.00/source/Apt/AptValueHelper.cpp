// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValueHelper: reading members of script objects and arrays (as int, float, bool or text)
/// for code outside the library.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (names of locals are
/// reconstructions); Apt 3.02.02 AptValueHelper.cpp is the model (2.03 has only the 17 functions
/// below: no update lock, no EAStringC-keyed GetMember, no debugger helpers). The binary's asserts
/// name this file "AptValueHelper.cpp" without a path; the #line directives give that name and the
/// binary's lines. The order of the three array access functions at the end is UNPROVEN.

#include <string.h>

#include "_Apt.h"
#include "AptValue/aptarray.h"
#include "aptnativehash.h"
#include "AptValueHelper.h"

/**
  \brief A member of an object as an integer.
  \param pValue       The object.
  \param szValue      The member name.
  \param pOutInteger  Gets the value.
  \return             Whether the member exists.
*/
// 0x83A0F818
bool AptValueHelper::GetMember(AptValue *pValue, const char *szValue, int *pOutInteger)
{
#line 69 "AptValueHelper.cpp"
    APT_ASSERT(pOutInteger != NULL);

    if (pValue->ContainsNativeHashVirtual() == false || pOutInteger == NULL)
    {
        return (false);
    }

    EAStringC keyName(szValue);
    AptValue *pKey = pValue->GetNativeHashVirtual()->Lookup(&keyName);
    if (pKey == NULL)
    {
        return (false);
    }
    *pOutInteger = pKey->toInteger();

    return true;
}

/**
  \brief A member of an object as a float.
  \param pValue     The object.
  \param szValue    The member name.
  \param pOutFloat  Gets the value.
  \return           Whether the member exists.
*/
// 0x83A0F8F8
bool AptValueHelper::GetMember(AptValue *pValue, const char *szValue, float *pOutFloat)
{
#line 109 "AptValueHelper.cpp"
    APT_ASSERT(pOutFloat != NULL);

    if (pValue->ContainsNativeHashVirtual() == false || pOutFloat == NULL)
    {
        return (false);
    }

    EAStringC keyName(szValue);
    AptValue *pKey = pValue->GetNativeHashVirtual()->Lookup(&keyName);
    if (pKey == NULL)
    {
        return (false);
    }
    *pOutFloat = pKey->toFloat();

    return true;
}

/**
  \brief A member of an object as a bool.
  \param pValue    The object.
  \param szValue   The member name.
  \param pOutBool  Gets the value.
  \return          Whether the member exists.
*/
// 0x83A0F9D0
bool AptValueHelper::GetMember(AptValue *pValue, const char *szValue, bool *pOutBool)
{
#line 148 "AptValueHelper.cpp"
    APT_ASSERT(pOutBool != NULL);

    if (pValue->ContainsNativeHashVirtual() == false || pOutBool == NULL)
    {
        return (false);
    }

    EAStringC keyName(szValue);
    AptValue *pKey = pValue->GetNativeHashVirtual()->Lookup(&keyName);
    if (pKey == NULL)
    {
        return (false);
    }
    *pOutBool = pKey->toBool();

    return true;
}

/**
  \brief A member of an object as text (strncpy: pOutString must have room).
  \param pValue      The object.
  \param szValue     The member name.
  \param pOutString  Gets the text.
  \param nMaxChars   The room of pOutString.
  \return            Whether the member exists.
*/
// 0x83A238B8
bool AptValueHelper::GetMember(AptValue *pValue, const char *szValue, char *pOutString, unsigned int nMaxChars)
{
#line 188 "AptValueHelper.cpp"
    APT_ASSERT(pOutString != NULL);

    if (pValue->ContainsNativeHashVirtual() == false || pOutString == NULL)
    {
        return (false);
    }

    EAStringC keyName(szValue);
    AptValue *pKey = pValue->GetNativeHashVirtual()->Lookup(&keyName);
    if (pKey == NULL)
    {
        return (false);
    }

    EAStringC stringValue;
    pKey->toString(stringValue);
    strncpy(pOutString, stringValue.c_str(), nMaxChars);

    return true;
}

/**
  \brief An array element as an integer.
  \param pValue       The array.
  \param nIndex       The index.
  \param pOutInteger  Gets the value.
  \return             Whether the element exists.
*/
// 0x839FBAF8
bool AptValueHelper::GetArrayMember(AptValue *pValue, int nIndex, int *pOutInteger)
{
#line 237 "AptValueHelper.cpp"
    APT_ASSERT(pOutInteger != NULL);

    if (pValue->ContainsNativeHashVirtual() == false || pOutInteger == NULL)
    {
        return (false);
    }

    if (pValue->isArray() == false)
    {
        return (false);
    }

    AptValue *pKey = pValue->c_array()->GetAt(nIndex);
    if (pKey == NULL)
    {
        return (false);
    }
    *pOutInteger = pKey->toInteger();

    return true;
}

/**
  \brief An array element as a float.
  \param pValue     The array.
  \param nIndex     The index.
  \param pOutFloat  Gets the value.
  \return           Whether the element exists.
*/
// 0x839FBBB8
bool AptValueHelper::GetArrayMember(AptValue *pValue, int nIndex, float *pOutFloat)
{
#line 280 "AptValueHelper.cpp"
    APT_ASSERT(pOutFloat != NULL);

    if (pValue->ContainsNativeHashVirtual() == false || pOutFloat == NULL)
    {
        return (false);
    }

    if (pValue->isArray() == false)
    {
        return (false);
    }

    AptValue *pKey = pValue->c_array()->GetAt(nIndex);
    if (pKey == NULL)
    {
        return (false);
    }
    *pOutFloat = pKey->toFloat();

    return true;
}

/**
  \brief An array element as a bool.
  \param pValue    The array.
  \param nIndex    The index.
  \param pOutBool  Gets the value.
  \return          Whether the element exists.
*/
// 0x839FBC70
bool AptValueHelper::GetArrayMember(AptValue *pValue, int nIndex, bool *pOutBool)
{
#line 323 "AptValueHelper.cpp"
    APT_ASSERT(pOutBool != NULL);

    if (pValue->ContainsNativeHashVirtual() == false || pOutBool == NULL)
    {
        return (false);
    }

    if (pValue->isArray() == false)
    {
        return (false);
    }

    AptValue *pKey = pValue->c_array()->GetAt(nIndex);
    if (pKey == NULL)
    {
        return (false);
    }
    *pOutBool = pKey->toBool();

    return true;
}

/**
  \brief An array element as text (strncpy: pOutString must have room).
  \param pValue      The array.
  \param nIndex      The index.
  \param pOutString  Gets the text.
  \param nMaxChars   The room of pOutString.
  \return            Whether the element exists.
*/
// 0x83A239C0
bool AptValueHelper::GetArrayMember(AptValue *pValue, int nIndex, char *pOutString, unsigned int nMaxChars)
{
#line 366 "AptValueHelper.cpp"
    APT_ASSERT(pOutString != NULL);

    if (pValue->ContainsNativeHashVirtual() == false || pOutString == NULL)
    {
        return (false);
    }

    if (pValue->isArray() == false)
    {
        return (false);
    }

    AptValue *pKey = pValue->c_array()->GetAt(nIndex);
    if (pKey == NULL)
    {
        return (false);
    }

    EAStringC stringValue;
    pKey->toString(stringValue);
    strncpy(pOutString, stringValue.c_str(), nMaxChars);

    return true;
}

/**
  \brief A named member of an array as an integer.
  \param pValue       The array.
  \param szValue      The member name.
  \param pOutInteger  Gets the value.
  \return             Whether the member exists.
*/
// 0x83A0FAB0
bool AptValueHelper::GetArrayMember(AptValue *pValue, const char *szValue, int *pOutInteger)
{
#line 415 "AptValueHelper.cpp"
    APT_ASSERT(pOutInteger != NULL);

    if (pValue->ContainsNativeHashVirtual() == false || pOutInteger == NULL || pValue->isArray() == false)
    {
        return (false);
    }

    EAStringC keyName(szValue);
    AptValue *pKey = pValue->c_array()->Lookup(&keyName);
    if (pKey == NULL)
    {
        return (false);
    }
    *pOutInteger = pKey->toInteger();

    return true;
}

/**
  \brief A named member of an array as a float.
  \param pValue     The array.
  \param szValue    The member name.
  \param pOutFloat  Gets the value.
  \return           Whether the member exists.
*/
// 0x83A0FB98
bool AptValueHelper::GetArrayMember(AptValue *pValue, const char *szValue, float *pOutFloat)
{
#line 459 "AptValueHelper.cpp"
    APT_ASSERT(pOutFloat != NULL);

    if (pValue->ContainsNativeHashVirtual() == false || pOutFloat == NULL || pValue->isArray() == false)
    {
        return (false);
    }

    EAStringC keyName(szValue);
    AptValue *pKey = pValue->c_array()->Lookup(&keyName);
    if (pKey == NULL)
    {
        return (false);
    }
    *pOutFloat = pKey->toFloat();

    return true;
}

/**
  \brief A named member of an array as a bool.
  \param pValue    The array.
  \param szValue   The member name.
  \param pOutBool  Gets the value.
  \return          Whether the member exists.
*/
// 0x83A0FC78
bool AptValueHelper::GetArrayMember(AptValue *pValue, const char *szValue, bool *pOutBool)
{
#line 503 "AptValueHelper.cpp"
    APT_ASSERT(pOutBool != NULL);

    if (pValue->ContainsNativeHashVirtual() == false || pOutBool == NULL || pValue->isArray() == false)
    {
        return (false);
    }

    EAStringC keyName(szValue);
    AptValue *pKey = pValue->c_array()->Lookup(&keyName);
    if (pKey == NULL)
    {
        return (false);
    }
    *pOutBool = pKey->toBool();

    return true;
}

/**
  \brief A named member of an array as text (strncpy: pOutString must have room).
  \param pValue      The array.
  \param szValue     The member name.
  \param pOutString  Gets the text.
  \param nMaxChars   The room of pOutString.
  \return            Whether the member exists.
*/
// 0x83A23AA8
bool AptValueHelper::GetArrayMember(AptValue *pValue, const char *szValue, char *pOutString, unsigned int nMaxChars)
{
#line 547 "AptValueHelper.cpp"
    APT_ASSERT(pOutString != NULL);

    if (pValue->ContainsNativeHashVirtual() == false || pOutString == NULL || pValue->isArray() == false)
    {
        return (false);
    }

    EAStringC keyName(szValue);
    AptValue *pKey = pValue->c_array()->Lookup(&keyName);
    if (pKey == NULL)
    {
        return (false);
    }

    EAStringC stringValue;
    pKey->toString(stringValue);
    strncpy(pOutString, stringValue.c_str(), nMaxChars);

    return true;
}

/**
  \brief A member of an object.
  \param pValue   The object.
  \param szValue  The member name.
  \return         The member, or NULL (no reference added).
*/
// 0x83A0FD60
AptValue *AptValueHelper::GetMemberAsAptValue(AptValue *pValue, const char *szValue)
{
#line 597 "AptValueHelper.cpp"
    APT_ASSERT(pValue != NULL);

    if (pValue->ContainsNativeHashVirtual() == false)
    {
        return NULL;
    }

    EAStringC keyName(szValue);
    return pValue->GetNativeHashVirtual()->Lookup(&keyName);
}

/**
  \brief A member of an object.
  \param pValue  The object.
  \param pKey    The member name.
  \return        The member, or NULL (no reference added).
*/
// 0x839FBD30
AptValue *AptValueHelper::GetMemberAsAptValue(AptValue *pValue, const EAStringC *pKey)
{
#line 631 "AptValueHelper.cpp"
    APT_ASSERT(pValue != NULL);

    if (pValue->ContainsNativeHashVirtual() == false)
    {
        return NULL;
    }

    return pValue->GetNativeHashVirtual()->Lookup(pKey);
}

/**
  \brief An array element (for code without the AptArray header).
  \param pArray  The array (NULL: none).
  \param nIndex  The index.
  \return        The element; undefined outside the array or for an empty slot, NULL for no array.
*/
// 0x839F0940
AptValue *AptValueHelper::GetFromAptArray(AptValue *pArray, int nIndex)
{
    if (pArray == NULL)
    {
        return NULL;
    }

    AptArray *pAptArray = pArray->c_array();
    if (nIndex < 0 || nIndex >= pAptArray->length())
    {
        return gpUndefinedValue;
    }

    AptValue *pElement = pAptArray->GetAt(nIndex);
    if (pElement == NULL)
    {
        return gpUndefinedValue;
    }
    return pElement;
}

/**
  \brief Sets an array element (for code without the AptArray header).
  \param pArray  The array (NULL: nothing).
  \param nIndex  The index.
  \param pValue  The value.
*/
// 0x83A07548
void AptValueHelper::SetInAptArray(AptValue *pArray, int nIndex, AptValue *pValue)
{
    if (pArray != NULL)
    {
        pArray->c_array()->set(nIndex, pValue);
    }
}

/**
  \brief The length of an array (for code without the AptArray header).
  \param pArray  The array (NULL: 0).
  \return        The length.
*/
// 0x839F09B8
int AptValueHelper::GetArrayLength(AptValue *pArray)
{
    if (pArray != NULL)
    {
        return pArray->c_array()->length();
    }
    return 0;
}
