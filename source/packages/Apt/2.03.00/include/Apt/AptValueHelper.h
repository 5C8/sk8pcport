// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValueHelper: static helpers for code outside the library to read members of script objects
/// and arrays without the library's internal headers.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary's mangled names
/// (the 17 functions of 2.03) with the Apt 3.02.02 include/Apt/AptValueHelper.h as the model
/// (member order); the Skate 2 PDB file lists name include\apt\aptvaluehelper.h.

#ifndef APT_APTVALUEHELPER_H
#define APT_APTVALUEHELPER_H

#if defined _MSC_VER
    #pragma once
#endif

class AptValue;
class EAStringC;

/// Static helpers that look members up in a value's hash or in an array (no instances).
class AptValueHelper
{
public:
    static bool GetMember(AptValue *pValue, const char *szValue, int *pOutInteger);
    static bool GetMember(AptValue *pValue, const char *szValue, float *pOutFloat);
    static bool GetMember(AptValue *pValue, const char *szValue, bool *pOutBool);
    static bool GetMember(AptValue *pValue, const char *szValue, char *pOutString, unsigned int nMaxChars);

    static bool GetArrayMember(AptValue *pValue, int nIndex, int *pOutInteger);
    static bool GetArrayMember(AptValue *pValue, int nIndex, float *pOutFloat);
    static bool GetArrayMember(AptValue *pValue, int nIndex, bool *pOutBool);
    static bool GetArrayMember(AptValue *pValue, int nIndex, char *pOutString, unsigned int nMaxChars);

    static bool GetArrayMember(AptValue *pValue, const char *szValue, int *pOutInteger);
    static bool GetArrayMember(AptValue *pValue, const char *szValue, float *pOutFloat);
    static bool GetArrayMember(AptValue *pValue, const char *szValue, bool *pOutBool);
    static bool GetArrayMember(AptValue *pValue, const char *szValue, char *pOutString, unsigned int nMaxChars);

    // array access for code that does not include the library's AptArray header
    static AptValue *GetFromAptArray(AptValue *pArray, int nIndex);
    static void SetInAptArray(AptValue *pArray, int nIndex, AptValue *pValue);
    static int GetArrayLength(AptValue *pArray);
    static AptValue *GetMemberAsAptValue(AptValue *pValue, const char *szValue);
    static AptValue *GetMemberAsAptValue(AptValue *pValue, const EAStringC *pKey);
};

#endif // APT_APTVALUEHELPER_H
