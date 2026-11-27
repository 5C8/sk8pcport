// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptBoolean accessors: the shared boolean of a value and the value of a boolean. APT_INLINE is
/// empty in the library build, so these are ordinary functions; AptBoolean.cpp includes this file.
/// Apt.lib shipped without debug info: rebuilt from the binary and the Apt 3.02.02 AptBoolean.inl
/// (where Create later moved into the header). The assert sits on the binary's line (#line).

#ifndef APTVALUE_APTBOOLEAN_INL
#define APTVALUE_APTBOOLEAN_INL

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/aptboolean.h"

/**
  \brief The shared boolean of a value.
  \param bValue  The value.
  \return        spBooleanTrue or spBooleanFalse.
*/
// 0x839E68A0
AptBoolean *AptBoolean::Create(const bool bValue)
{
#line 43
    APT_ASSERT(spBooleanFalse != NULL && spBooleanTrue != NULL);
    return bValue ? spBooleanTrue : spBooleanFalse;
}

/// \return  The boolean's value.
// 0x839E6918
bool AptBoolean::GetBool() const
{
    return (mbValue);
}

#endif // APTVALUE_APTBOOLEAN_INL
