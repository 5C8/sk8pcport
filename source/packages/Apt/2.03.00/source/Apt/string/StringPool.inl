// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StringPool accessors: the constant strings by code and by text. APT_INLINE is empty in the
/// library build, so these are ordinary functions; StringPool.cpp includes this file.
/// Apt.lib shipped without debug info: rebuilt from the binary and Apt 3.02.02 StringPool.h /
/// StringPool.cpp (where the bodies later moved). The assert sits on the binary's line (#line).

#ifndef STRING_STRINGPOOL_INL
#define STRING_STRINGPOOL_INL

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>

#include "AptValue/AptValue.h"     // APT_ASSERT
#include "string/StringPool.h"

/**
  \brief A constant string.
  \param eSC  Its code.
  \return     The string.
*/
// 0x839EB300
const EAStringC *StringPool::GetString(const StringCode eSC)
{
#line 42
    APT_ASSERT(saConstant[eSC].IsEmpty() == false);
    return (&saConstant[eSC]);
}

/**
  \brief The constant string with a text (case-insensitive).
  \param pText  The text.
  \return       The string, or NULL.
*/
// 0x839EB370
const EAStringC *StringPool::GetString(const char *const pText)
{
    // Parse the whole list; compare the lengths first to speed it up.
    int length = strlen(pText);
    int i;

    for (i = SC_FIRST; i < SC_LAST; ++i)
    {
        if (saConstant[i].Size() != length)
        {
            // Not the same size, continue
            continue;
        }

        if (saConstant[i].EqualNoCase(pText))
        {
            return (&saConstant[i]);
        }
    }
    return (NULL);
}

#endif // STRING_STRINGPOOL_INL
