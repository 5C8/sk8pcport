// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptString accessors: copy a text into the string value. APT_INLINE is empty in the library
/// build, so these are ordinary functions; AptString.cpp includes this file.
/// Apt.lib shipped without debug info: rebuilt from the binary (two cpy overloads and
/// IsConstantString; Apt 3.02.02 AptString.inl has only IsConstantString).

#ifndef APTVALUE_APTSTRING_INL
#define APTVALUE_APTSTRING_INL

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/aptstring.h"

/**
  \brief Copies a string (shares its buffer).
  \param pString  The string.
*/
// 0x83A0A4F0
void AptString::cpy(const EAStringC *pString)
{
    str = *pString;
}

/**
  \brief Copies a C string.
  \param pText  The text.
*/
// 0x83A0A540
void AptString::cpy(const char *pText)
{
    str = pText;
}

/**
  \brief Whether the text is a string pool constant (static buffer).
  \return  True for a constant.
*/
// 0x839E8920
bool AptString::IsConstantString()
{
    return str.IsConstantString();
}

#endif // APTVALUE_APTSTRING_INL
